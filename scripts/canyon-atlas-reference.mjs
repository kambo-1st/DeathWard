// node scripts/canyon-atlas-reference.mjs build/map-review ../test-isaac
// Run the source SVG, canvas mask and HTML/CSS on the native graph and
// native survey photograph, so the comparison isolates the map renderer.
import path from 'node:path';
import fs from 'node:fs';
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';
import {inspectSource,png} from './canyon-source-review.mjs';

const out=path.resolve(process.argv[2]||'build/map-review');
const root=path.resolve(process.argv[3]||'../test-isaac');
const range=process.argv[4]==='--range';
const inspect=process.argv[4]==='--inspect';
const routes=process.argv[4]==='--routes';
const keys=process.argv[4]==='--keys';
const rivers=process.argv[4]==='--rivers'||keys;
const read=name=>execFileSync('git',['show','ffc1a9f:'+name],{cwd:root,encoding:'utf8'});
// The original task rows address three rooms on a 21-room map. Only their
// objective indices are reassigned for this nine-room comparison.
const panels=read('atlas.js').split('const symbols =')[1].split('export async function saveMap')[0];
const atlas='const symbols ='+panels.replace('export function showAtlas','function displayMap')
    .replaceAll('[7, 5, 15]','[2, 7, 8]');
// Compare the terrain portion of atlas.js drawKey. Stop at the fixed
// legend, where the game uses its own lettering and fits the river margin.
const donorKey=read('atlas.js');
const keyLayer=donorKey.slice(donorKey.indexOf('function drawKey('),
    donorKey.indexOf('  c.fillStyle = dark;\n  c.fillRect(1276'))+'\n}';
assert.ok(keyLayer.includes('t.branch ?? t.points') && keyLayer.includes('badge(r, r.u, r.v, 16)'));
const main=read('main.js');
let survey=main.slice(main.indexOf('  const xs = rooms.map',main.indexOf('function surveyMap(')),
    main.indexOf('  const fog = scene.fog;',main.indexOf('function surveyMap(')))
    .replace('point.height || elevation(point.x, point.z)','point.height');
assert.ok(survey.includes('new T.OrthographicCamera'));
// Dust Devils has no detached sandbar. Supply the room bounds and western
// bank limit from world space, independently of native scale and UVs.
{
  const centre='(left + right) / 2 + w * 0.071';
  assert.ok(survey.includes('const w = Math.max(') && survey.includes(centre));
  survey=survey.replace('const w = Math.max(', 'const w = Math.max(data.river?.minimum ?? 0,')
    .replace(centre,'fitBank('+centre+',w,data.river)');
}
function crossing(data) {
  const rows=data.rooms.map(r=>r.bounds);
  const [room,x,z,dx,dz,span,fx,fz]=data.ford;
  const owner=data.rooms.find(p=>p.index===room);
  const midpoint=axis=>{
    const values=data.rooms.map(p=>p[axis]);
    return (Math.min(...values)+Math.max(...values))/2;
  };
  const cx=midpoint('x'),cz=midpoint('z');
  const at=t=>[x+t*dx,z+t*dz];
  const a=at(-span-1),b=at(span+1);
  const edge=[b[0]-a[0],b[1]-a[1]];
  const fraction=Math.max(0,Math.min(1,((owner.x-a[0])*edge[0]+(owner.z-a[1])*edge[1])/
    (edge[0]**2+edge[1]**2)));
  const foot=a.map((v,i)=>v+edge[i]*fraction);
  const west=Math.min(a[0]-3.5,b[0]-3.5,fx-4);
  const minimum=Math.max(...rows.flatMap(([l,n,r,s])=>[
    (cx-l)/.429,(r-cx)/(1276/1586-.429),
    (cz-n)*.73*1586/992/(.5-.065*.73),(s-cz)*.73*1586/992/(.5+.065*.73)
  ]));
  return {room,minimum,west,paths:[[[owner.x,owner.z],foot],[a,b]]};
}
const hook=`
import {itinerary,runSeed} from './trail.js';
${atlas}
${keys?keyLayer:''}
window.review={
  ready:()=>sand.image?.width>0,
  boot() {
    muted=true;start();mode='paused';
    const style=document.createElement('style');
    style.id='proof';
    style.textContent='body>:not(#hud):not(#atlas),#hud>:not(#map){display:none!important} #hud{display:block!important}';
    document.head.append(style);
    $('hud').hidden=false;
  },
  async terrain(url) {
    const img=new Image();
    img.src=url;await img.decode();
    const canvas=document.createElement('canvas');
    canvas.width=img.width;canvas.height=img.height;
    canvas.getContext("2d").drawImage(img,0,0);
    this.canvas=canvas;
    await document.fonts.ready;
  },
  set(data,miniOnly) {
    level=data.level;
    $('atlas').hidden=true;
    rooms.splice(0,rooms.length,...data.rooms);
    for(const r of rooms) {
      r.name='Clearing '+(r.index+1);
      r.neighbors=[];
    }
    // Hidden mines leave gaps in the public indices. Keep each original
    // room identity when wiring the graph, including the first visible room
    // after a concealed pocket.
    const sites=new Map(rooms.map(r=>[r.index,r]));
    trails.splice(0,trails.length,...data.links.map(t=>{
      const r=sites.get(t.from),n=sites.get(t.to);
      if(!r || !n)throw Error('Missing public endpoint '+t.id);
      // The survey can show the way out of the active encounter, even
      // though Roughshod seals it until clear. Keep key locks in force.
      if(t.open || (data.preview && !t.locked)) {
        r.neighbors.push(n);if(t.id!==3)n.neighbors.push(r);
      }
      return {...t,r,n};
    }));
    Object.assign(crossing,{x:0,z:0,north:trails[0].r,south:trails[0].n,sides:[rooms[2],rooms[3]]});
    if(miniOnly){
      mapView();
      const el=$('map'),b=el.querySelector('svg').getBoundingClientRect();
      return {box:[b.x,b.y,b.width,b.height],svg:el.innerHTML};
    }
    // Each exported sample already contains its world elevation. Project
    // it afresh with surveyMap's Three.js camera rather than trusting u,v.
    const all=[...rooms,...trails.flatMap(t=>t.points)];
    const original=all.map(p=>[p.u,p.v]);
    const fitBank=(x,w,river)=>river ? x-Math.max(0,Math.ceil((x-w/2-river.west)*1586/w))*w/1586 : x;
    ${survey}
    this.strokes=[];
    if(data.river) {
      // Supply two local strokes to the original revealTerrain(). Neither
      // line has a destination or adds a neighbour to the travel graph.
      const owner=sites.get(data.river.room);
      this.strokes=data.river.paths.map(line=>({r:owner,n:owner,points:line.map(([x,z])=>{
        const v=new V(x,0,z).project(camera);
        return {u:(v.x+1)*793,v:(1-v.y)*496};
      })}));
    }
    this.scale=1586/w;
    const delta=Math.max(...all.map((p,i)=>Math.hypot(p.u-original[i][0],p.v-original[i][1])));
    mapView();
    const el=$('map'),b=el.querySelector('svg').getBoundingClientRect();
    return {box:[b.x,b.y,b.width,b.height],svg:el.innerHTML,delta,scale:1586/w};
  },
  key() {
    // Reconstruct trail.js buildCrossing independently from the full
    // navigation trails. Both branches start at their respective mesa.
    // The last branch point is the first point on the shared road.
    const [,stairs,deck,chute]=trails;
    const ground=trails.filter(t=>!t.r.height&&!t.n.height);
    for (const t of [stairs,chute]) {
      const path=t===stairs?t.points.slice().reverse():t.points;
      const fork=path.findIndex(p=>ground.some(g=>g.points.some(q=>q.x===p.x && q.z===p.z)));
      t.branch=fork<0?path:path.slice(0,fork+1);
    }
    deck.trestle=true;
    deck.points=[deck.r,deck.n];
    // Keep the walkable paths unchanged in the game. The source paints
    // ordinary trails, stairs and chute before the trestle.
    trails.splice(0,trails.length,...trails.filter(t=>t!==stairs&&t!==chute&&t!==deck),stairs,chute,deck);
    rooms.forEach((r,i)=>{r.index=i;});
    const original=this.canvas.getContext('2d').getImageData(0,0,3172,1984);
    for(let i=3;i<original.data.length;i+=4)original.data[i]=255;
    const render=withTrails=>{
      const canvas=document.createElement('canvas');
      canvas.width=3172;
      canvas.height=1984;
      const c=canvas.getContext('2d',{alpha:false});
      c.putImageData(original,0,0);
      const saved=withTrails?[]:trails.splice(0);
      drawKey(canvas);
      trails.push(...saved);
      return canvas.toDataURL();
    };
    return {full:render(true),base:render(false),branches:[stairs.branch.length,chute.branch.length]};
  },
  async atlas(data,reveal) {
    $('revealMap').checked=reveal;
    const count=trails.length;
    if(data.river)trails.push(...this.strokes);
    try {
      displayMap({canvas:this.canvas,pixelsPerUnit:this.scale},rooms[level],!rooms[level].cleared,()=>{});
    } finally {trails.length=count}
    const pins=[...$('pins').children];
    const visible=rooms.filter(r=>reveal||r.seen);
    pins[visible.indexOf(rooms[data.selected])].click();
    await $('landscape').decode();
    await document.fonts.ready;
    return {mask:$('landscape').src,route:$('thread').getAttribute('points'),
      status:$('status').textContent,disabled:$('ride').disabled,
      positions:pins.map(p=>{const b=p.getBoundingClientRect();return [p.textContent,b.x+b.width/2,b.y+b.height/2,b.width];}),
      // The symbol's line box can be taller than its CSS width. Measure
      // both states so the route comparison can exclude both focus rings.
      pinBoxes:pins.map(p=>{
        const {x,y,width,height}=p.getBoundingClientRect();
        return {x,y,width,height,selected:p.classList.contains('selected')};
      }),
      log:$('log').getBoundingClientRect().toJSON(),
      panels:Object.fromEntries(['log','tasks','progress','seed','exportMap','exportTerrain','devMap',
                                 'location','place','status','ride','backAtlas'].map(id=>{
        const r=$(id).getBoundingClientRect();
        return [id,[r.x,r.y,r.width,r.height]];
      }))};
  }
};
`;
const routeWidths=process.argv.includes('--displays')?[1280,1366,1440,2560,3840]:[640,1024,1280,1368,1920];
const trips=process.argv.includes('--perimeter')?['outbound','inbound','ridge']:['climb','drop','return'];
const states=inspect ? ['boss','descent','combat','chute'] :
  rivers ? ['west','wide','key','bend'] :
  routes ? routeWidths.flatMap(w=>trips.map(r=>r+'-'+w)) :
  range ? fs.readFileSync(path.join(out,'states.txt'),'utf8').trim().split(/\r?\n/) :
  ['start','road','climb','half','clear','all','w640','w1024','w1440','w1920'];
if(range)assert.equal(new Set(states).size,96);
await inspectSource(root,hook,async page=>{
  if(!range && !rivers){
    const terrain='data:image/png;base64,'+fs.readFileSync(path.join(out,'land.png')).toString('base64');
    await page.evaluate(src=>window.review.terrain(src),terrain);
  }
  const observed={};
  for(const name of states) {
    const data=JSON.parse(fs.readFileSync(path.join(out,name+'.json'),'utf8'));
    if(inspect) {
      data.preview=true;
      // The public eastern mesa is the upper endpoint of the one-way chute.
      data.rooms.find(r=>r.index===data.links.find(t=>t.id===3).from).mesaSide=1;
    }
    if(data.ford)data.river=crossing(data);
    if(rivers){
      assert.ok(data.river,name+' river survey record');
      const terrain='data:image/png;base64,'+fs.readFileSync(path.join(out,name+(keys?'-clean.png':'-land.png'))).toString('base64');
      await page.evaluate(src=>window.review.terrain(src),terrain);
    }
    await page.setViewportSize({width:data.width,height:data.height});
    const model=await page.evaluate(([d,miniOnly])=>window.review.set(d,miniOnly),[data,range]);
    assert.ok(model.box.every((v,i)=>Math.abs(v-data.box[i])<.025),name+' viewport '+model.box);
    if(!range)assert.ok(model.delta<.002 && Math.abs(model.scale-data.scale)<.00001,name+' projection '+model.delta);
    if(keys) {
      const {full,base,branches}=await page.evaluate(()=>window.review.key());
      png(path.join(out,name+'-key-source.png'),full);
      png(path.join(out,name+'-base-source.png'),base);
      console.log(name,'key branches',branches,'projection delta',model.delta);
      observed[name]={branches,delta:model.delta};
      continue;
    }
    if(rivers) {
      const {mask,...metadata}=await page.evaluate(d=>window.review.atlas(d,false),data);
      png(path.join(out,name+'-source-mask.png'),mask);
      await page.screenshot({path:out+'/'+name+'-atlas-source.png'});
      observed[name]={...metadata,delta:model.delta,scale:model.scale};
      console.log(name,'river projection max delta',model.delta);
      continue;
    }
    if(routes || inspect) {
      const {mask,...metadata}=await page.evaluate(d=>window.review.atlas(d,!!d.reveal),data);
      const path=metadata.route.split(' ').map(p=>p.split(',').map(Number));
      assert.equal(path.length,data.route.length);
      const delta=Math.max(...path.map(([u,v],i)=>Math.hypot(u-data.route[i][0],v-data.route[i][1])));
      assert.ok(delta<.002,name+' route projection '+delta);
      await page.screenshot({path:out+'/'+name+'-atlas-source.png'});
      if(inspect) {
        assert.equal(metadata.disabled,!data.rooms[data.level].cleared);
        assert.equal(metadata.status,({boss:'Boss encounter',descent:'Ambush · one-way descent',
                                       combat:'Cleared',chute:'Cleared'})[name]);
        observed[name]={status:metadata.status,disabled:metadata.disabled,delta,points:path.length};
        console.log(name,path.length,'preview points max delta',delta,metadata.status);
        continue;
      }
      const empty=await page.evaluate(async d=>{
        const {route,pinBoxes}=await window.review.atlas({...d,selected:d.level},false);
        return {route,pinBoxes};
      },data);
      assert.equal(empty.route.split(' ').length,1);
      await page.screenshot({path:out+'/'+name+'-off-source.png'});
      observed[name]={positions:metadata.positions,pinBoxes:metadata.pinBoxes,offPinBoxes:empty.pinBoxes,
                      panels:metadata.panels,delta,points:path.length};
      console.log(name,path.length,'route points max delta',delta);
      continue;
    }
    const [x,y,w,h]=data.box;
    const clip={x:Math.floor(x)-10,y:Math.floor(y)-10,width:Math.ceil(w)+21,height:Math.ceil(h)+21};
    for(const [suffix,colour] of [['sand','#f7b66f'],['dark','#3c1c28']]) {
      await page.evaluate(c=>document.body.style.background=c,colour);
      await page.screenshot({path:path.join(out,name+'-'+suffix+'-source.png'),clip});
    }
    if(['start','climb','half','clear','all'].includes(name)) {
      const {mask,...metadata}=await page.evaluate(({data,reveal})=>window.review.atlas(data,reveal),
          {data,reveal:name==='all'||name==='half'});
      png(path.join(out,name+'-source-mask.png'),mask);
      Object.assign(model,metadata);
      if(name==='clear') {
        const path=metadata.route.split(' ').map(p=>p.split(',').map(Number));
        assert.equal(path.length,data.route.length);
        const error=Math.max(...path.map(([u,v],i)=>Math.hypot(u-data.route[i][0],v-data.route[i][1])));
        assert.ok(error<.002,'route projection '+error);
        console.log('Crossing travel',path.length,'points max delta',error);
      }
      await page.screenshot({path:path.join(out,name+'-atlas-source.png')});
    }
    observed[name]=model;
    console.log(name,model.box.join(' '),model.positions?.map(p=>p[0]).join('')||'');
  }
  // Overlay the actual HUD CSS on the same in-engine frame. Use native
  // ratios for both renderers, including the partially depleted boss.
  const rows=range || routes || rivers || inspect ? [] : fs.readFileSync(path.join(out,'hud.tsv'),'utf8').trim().split('\n');
  const targets=path.join(out,'hud-controls.tsv');
  const buttons=new Map();
  if(rows.length && fs.existsSync(targets)) {
    for(const line of fs.readFileSync(targets,'utf8').trim().split('\n')) {
      const [name,...values]=line.split('\t');
      buttons.set(name,values.map(Number));
    }
    assert.equal(buttons.size,rows.length);
  }
  const controls=[];
  for(const row of rows) {
    const [name,...numbers]=row.split('\t');
    const [width,height,ready,hp,fill,red]=numbers.map(Number);
    await page.setViewportSize({width,height});
    const ref=await page.evaluate(async ({width,height,ready,hp})=>{
      const $=id=>document.getElementById(id);
      const style=document.querySelector('#proof');
      style.textContent='body>:not(#hud):not(#boss), #stage {display:none!important} #hud{display:block!important} #dash div, #openAtlas {transition:none!important}';
      await document.fonts.load('17px Bar');
      $('boss').hidden=!hp;
      $('dash').firstElementChild.style.width=ready*100+'%';
      $('boss').firstElementChild.style.width=hp*100+'%';
      $('life').firstElementChild.style.width='100%';
      return ['dash','boss'].map(id=>{
        const el=$(id), box=el.getBoundingClientRect();
        return [box.x,box.y,box.width,box.height,el.firstElementChild.getBoundingClientRect().width];
      });
    },{width,height,ready,hp});
    const [bar,boss]=ref;
    const expected=[[width*.03+25,height*.035+30,Math.max(85,Math.min(170,width*.11)),10,fill],
                    hp?[width*.25,height*.94-14,width*.5,14,red]:[0,0,0,0,0]];
    const gap=Math.max(...ref.flatMap((r,i)=>r.slice(0,4).map((v,j)=>Math.abs(v-expected[i][j]))));
    assert.ok(gap<.035 && Math.abs(bar[4]-fill)<1.1 && Math.abs(boss[4]-red)<1.1,
        name+' CSS '+JSON.stringify(ref)+' vs game '+JSON.stringify(expected));
    console.log('HUD',name,'dash',bar[4],fill,'boss',boss[4],red);
    if(buttons.size) {
      const css=await page.locator('#openAtlas').boundingBox();
      const [x,y,w,h,items]=buttons.get(name);
      // The unadapted button overlaps a live boss at 640. Keep the
      // measured right/bottom anchor even in the compact layout.
      const compact=name==='loaded-640';
      const gap=Math.max(Math.abs(x+w-css.x-css.width),Math.abs(y-css.y),Math.abs(h-css.height),
                         compact?0:Math.abs(w-css.width));
      assert.ok(gap<.025 && items>0 && (!compact || (w<css.width && x>boss[0]+boss[2])),name+' '+gap);
      controls.push([name,width,height,css.x,css.y,css.width,css.height,x,y,w,h,gap].join('\t'));
    }
    const file=path.join(out,'scene-'+name+'.png');
    if(fs.existsSync(file)) {
      const scene='data:image/png;base64,'+fs.readFileSync(file).toString('base64');
      const data=JSON.parse(fs.readFileSync(path.join(out,'hud-'+name+'.json'),'utf8'));
      await page.evaluate(async ({scene,data})=>{
        window.review.set(data);
        const pic=new Image();pic.src=scene;await pic.decode();
        document.body.style.background='url("'+scene+'")';
      },{scene,data});
      await page.screenshot({path:path.join(out,'hud-'+name+'-source.png')});
    }
  }
  if(controls.length)fs.writeFileSync(path.join(out,'hud-reference.tsv'),
      ['Scene\tWidth\tHeight\tSource x\tSource y\tSource width\tSource height\tNative x\tNative y\tNative width\tNative height\tAnchor error',...controls].join('\n')+'\n');
  fs.writeFileSync(path.join(out,keys?'keys.json':inspect?'inspect.json':'reference.json'),JSON.stringify(observed,null,2)+'\n');
});
