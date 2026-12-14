// Compare native growth, trail samples and physical travel with trail.js.
// node scripts/canyon-road-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';

const binary=path.resolve(process.argv[2]||'build/deathward_canyon_travel_tests');
const root=path.resolve(process.argv[3]||'../test-isaac');
const js=execFileSync('git',['show','ffc1a9f:trail.js'],{cwd:root,encoding:'utf8'});
function section(start,end) {
  const a=js.indexOf(start),b=js.indexOf(end,a);
  assert(a>=0 && b>a,'missing donor code '+start);
  return js.slice(a,b);
}
// Only change the ground budget. Stop before the river, role and elevation
// reservations because those differ between the two games.
const graph=section('function plan()','  const south = shuffle').replace('function plan()', 'export function grow(count,tape)')
  .replace('  const nodes = [];','  if(tape)random=tape; const nodes = [];')
  .replace('nodes.length < 15','nodes.length < count')+
  'return nodes.map(n=>[n.col,n.row,n.x,n.z,...n.neighbors.map(m=>nodes.indexOf(m))]);}';
const seed=section('export function generate(seed','  rooms.length = 0;')
  .replace('function generate(', 'function reset(')+'return random;}';
const inject='export function roads(sites,north,south,draws){rooms.splice(0,rooms.length,...sites);'+
  'crossing={north,south}; random=()=>{assertDraw();return draws.shift()};'+
  'function assertDraw(){if(!draws.length)throw Error("missing survey draw")} survey();return {trails,shapes}}';
const three=pathToFileURL(path.join(root,'node_modules/three/build/three.module.js'));
const module=js.replace('from "three"','from "'+three.href+'"')+'\n'+[graph,seed,inject].join('\n');
const donor=await import('data:text/javascript;base64,'+Buffer.from(module).toString('base64'));

const data=binary.endsWith('.log') ? fs.readFileSync(binary,'utf8') :
    execFileSync(binary,['--roads'],{encoding:'utf8',maxBuffer:32*1024*1024});
const proposals=[],floors=[];
let edge;
for(const line of data.trim().split(/\r?\n/)){
  const [type,...raw]=line.split(' '),v=raw.map(Number);
  switch(type) {
    case 'G': proposals.push({meta:v,nodes:[]}); break;
    case 'N': proposals.at(-1).nodes.push(v); break;
    case 'F': floors.push({meta:v,sites:[],edges:[]});break;
    case 'R': {
      const [index,x,z,w,h,angle,col,row]=v;
      floors.at(-1).sites.push({index,x,z,w,h,angle,col,row,neighbors:[]});
      break;
    }
    case 'E': edge={meta:v,samples:[]};floors.at(-1).edges.push(edge);break;
    case 'P': edge.samples.push(v);break;
    default: throw Error('unexpected row '+line);
  }
}
assert.equal(proposals.length,1024);
assert.equal(new Set(proposals.map(p=>p.meta.slice(0,2).join('/'))).size,1024);
let looped=0;
for(const {meta:[key,count,ok],nodes} of proposals) {
  donor.reset(key);
  const original=donor.grow(count);
  assert.deepEqual(nodes,original,'growth for seed '+key+' budget '+count);
  assert.equal(!!ok,original.reduce((n,r)=>n+r.length-4,0)/2>=count);
  looped+=ok;
}
console.log('Growth proposals matched',proposals.length,'with loops',looped,'without loops',proposals.length-looped);

// The accepted layout consumes room rolls first, then reserves a boss
// envelope and shuffles candidate parents. Recover the independent donor
// random stream from the first lobe angle. Validate every other angle.
// No native bend, sample coordinate or width goes into the reference.
function surveyDraws(key,count,sites) {
  const next=donor.reset(key),recent=new Float64Array(512);
  let cursor=0;
  let u,v,angle;
  for(let n=0;n<16000000;++n){
    const roll=next();
    if(roll*2*Math.PI===sites[0].angle){angle=roll;break;}
    recent[cursor++%recent.length]=roll;
    u=v;v=roll;
  }
  assert.notEqual(angle,undefined,'no matching start for '+key);
  // Recover the accepted grid and jitter after the discarded proposals.
  // Between growth and the first room roll the game
  // shuffles the leaves, then selects the shop and each upgrade.
  const leaves=sites.filter(r=>r.neighbors.length===1).length;
  const end=cursor-2-(leaves-1)-(count<12?2:3);
  const candidates=[];
  for(let start=Math.max(0,cursor-recent.length);start<end;++start) {
    let at=start;
    const nodes=donor.grow(sites.length,()=>recent[at++%recent.length]);
    if(at!==end)continue;
    const ids=nodes.map(([x,z])=>sites.find(r=>r.col===x&&r.row===z));
    if(ids.includes(undefined))continue;
    if(!nodes.every((node,i)=>node.slice(4).map(n=>ids[n].index).sort().join()===
       ids[i].neighbors.map(n=>n.index).sort().join()))continue;
    candidates.push([nodes,ids]);
  }
  assert.equal(candidates.length,1,'unique source grid for '+key);
  const [nodes,ids]=candidates[0];
  for(const [i,node] of nodes.entries())ids[i].origin=node.slice(2,4);
  const roomDraws=sites.map((site,i)=> {
    const d=i?[next(),next(),next()]:[u,v,angle];
    assert.equal(d[2]*2*Math.PI,site.angle,'lobe sequence '+key+' room '+site.index);
    return d;
  });
  const extra=Math.max(0,count-12);
  const eligible=sites.length-4; // shop, two upgrades and boss stay leaves on 13–15 rooms
  for(let i=0;i<2+extra*(eligible-1);++i)next();
  const draws=[];
  for(const [i,r] of sites.entries()){
    draws.push(...roomDraws[i]);
    for(const n of r.neighbors)if(n.index>r.index)draws.push(next(),next());
  }
  return draws;
}

assert.equal(floors.length,28);
assert.deepEqual([...new Set(floors.map(f=>f.meta[1]))],[9,10,11,12,13,14,15]);
let maxPoint=0,maxWidth=0,maxGap=0,total=0,roads=0;
const groups=new Map();
for(const {meta:[key,count,size,north,south],sites,edges} of floors) {
  const id=new Map(sites.map(r=>[r.index,r]));
  assert.equal(sites.length,Math.min(10,count-2));
  for(const {meta:[a,b]} of edges){
    id.get(a).neighbors.push(id.get(b));
    id.get(b).neighbors.push(id.get(a));
  }
  const tape=surveyDraws(key,count,sites);
  const {trails,shapes}=donor.roads(sites,id.get(north),id.get(south),tape);
  assert.equal(tape.length,0);
  assert.equal(trails.length,edges.length);
  // In Roughshod each column has one half-width and each row one
  // half-depth. Match each to its first original survey ellipse.
  const cols=new Map(),rows=new Map();
  let shape=0;
  for(const r of sites){
    const c=shapes[shape];
    if(!cols.has(r.col))cols.set(r.col,c.w);
    if(!rows.has(r.row))rows.set(r.row,c.h);
    shape+=2;
    for(const t of trails)if(t.r===r)shape+=t.points.length;
  }
  let cursor=0,k=0;
  for(const r of sites) {
    cursor+=2;
    for(const n of r.neighbors)if(n.index>r.index) {
      const {meta:[a,b,bend,forward,back],samples}=edges[k];
      const trail=trails[k++];
      assert.equal(a,trail.r.index); assert.equal(b,trail.n.index);
      assert.equal(samples.length,trail.points.length);
      const horizontal=r.row===n.row;
      const gap=horizontal?Math.abs(r.x-n.x)-r.w-n.w:Math.abs(r.z-n.z)-r.h-n.h;
      const donorGap=horizontal?Math.abs(r.origin[0]-n.origin[0])-cols.get(r.col)-cols.get(n.col)
                               :Math.abs(r.origin[1]-n.origin[1])-rows.get(r.row)-rows.get(n.row);
      maxGap=Math.max(maxGap,Math.abs(gap-donorGap));
      assert(Math.abs(gap-donorGap)<1e-10,'donor edge gap '+key+' '+a+' '+b);
      assert(gap>0 && Math.min(forward,back)>gap-.01);
      const name=[key,count,a,b].join('/');
      if(!groups.has(name))groups.set(name,[]);
      groups.get(name).push({size,gap,forward,back,bend});
      for(const [j,[x,z,w]] of samples.entries()){
        const p=trail.points[j],c=shapes[cursor++];
        const error=Math.hypot(x-p.x,z-p.z);
        assert(error<.00002 && Math.abs(c.w-w)<1e-10,'survey '+name+' sample '+j+' error '+error);
        maxPoint=Math.max(maxPoint,error);maxWidth=Math.max(maxWidth,Math.abs(c.w-w));++total;
      }
      ++roads;
    }
  }
  assert.equal(cursor,shapes.length);
}
console.log('Matched surveys',floors.length,'roads',roads,'samples',total);
console.log('Maximum sample displacement',maxPoint,'width difference',maxWidth,'edge gap difference',maxGap);
console.log('seed/rooms/from/to\tgap\tout75\tout110\tout111\tout150\tback75\tback110\tback111\tback150\tmax drift');
let worst=0;
for(const [name,rows] of groups) {
  assert.deepEqual(rows.map(r=>r.size),[75,110,111,150]);
  const range=a=>Math.max(...a)-Math.min(...a);
  assert(range(rows.map(r=>r.gap))<1e-10 && range(rows.map(r=>r.bend))===0,'changed spacing '+name);
  const change=Math.max(...['forward','back'].map(s=>range(rows.map(r=>r[s]))));
  worst=Math.max(worst,change);
  console.log([name,rows[0].gap.toFixed(5),...rows.map(r=>r.forward.toFixed(5)),
    ...rows.map(r=>r.back.toFixed(5)),change.toFixed(5)].join('\t'));
}
console.log('Two-way paths',roads*2,'max size drift',worst);
assert(worst<.25,'walked length changed by at least 0.25 units');
