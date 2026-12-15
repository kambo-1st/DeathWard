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
const routes=process.argv[4]==='--routes';
const read=name=>execFileSync('git',['show','ffc1a9f:'+name],{cwd:root,encoding:'utf8'});
// The original task rows address three rooms on a 21-room map. Only their
// objective indices are reassigned for this nine-room comparison.
const panels=read('atlas.js').split('const symbols =')[1].split('export async function saveMap')[0];
const atlas='const symbols ='+panels.replace('export function showAtlas','function displayMap')
    .replaceAll('[7, 5, 15]','[2, 7, 8]');
const main=read('main.js');
const survey=main.slice(main.indexOf('  const xs = rooms.map',main.indexOf('function surveyMap(')),
    main.indexOf('  const fog = scene.fog;',main.indexOf('function surveyMap(')))
    .replace('point.height || elevation(point.x, point.z)','point.height');
assert.ok(survey.includes('new T.OrthographicCamera'));
const hook=`
import {itinerary,runSeed} from './trail.js';
${atlas}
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
      if(t.open) {r.neighbors.push(n);if(t.id!==3)n.neighbors.push(r);}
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
    ${survey}
    this.scale=1586/w;
    const delta=Math.max(...all.map((p,i)=>Math.hypot(p.u-original[i][0],p.v-original[i][1])));
    mapView();
    const el=$('map'),b=el.querySelector('svg').getBoundingClientRect();
    return {box:[b.x,b.y,b.width,b.height],svg:el.innerHTML,delta,scale:1586/w};
  },
  async atlas(data,reveal) {
    $('revealMap').checked=reveal;
    displayMap({canvas:this.canvas,pixelsPerUnit:this.scale},rooms[level],!rooms[level].cleared,()=>{});
    const pins=[...$('pins').children];
    const visible=rooms.filter(r=>reveal||r.seen);
    pins[visible.indexOf(rooms[data.selected])].click();
    await $('landscape').decode();
    await document.fonts.ready;
    return {mask:$('landscape').src,route:$('thread').getAttribute('points'),
      positions:pins.map(p=>{const b=p.getBoundingClientRect();return [p.textContent,b.x+b.width/2,b.y+b.height/2,b.width];}),
      log:$('log').getBoundingClientRect().toJSON(),
      panels:Object.fromEntries(['log','tasks','progress','seed','exportMap','exportTerrain','devMap',
                                 'location','place','status','ride','backAtlas'].map(id=>{
        const r=$(id).getBoundingClientRect();
        return [id,[r.x,r.y,r.width,r.height]];
      }))};
  }
};
`;
const states=routes ? [640,1024,1280,1368,1920].flatMap(w=>['climb','drop','return'].map(r=>r+'-'+w)) :
  range ? fs.readFileSync(path.join(out,'states.txt'),'utf8').trim().split(/\r?\n/) :
  ['start','road','climb','half','clear','all','w640','w1024','w1440','w1920'];
if(range)assert.equal(new Set(states).size,96);
await inspectSource(root,hook,async page=>{
  if(!range){
    const terrain='data:image/png;base64,'+fs.readFileSync(path.join(out,'land.png')).toString('base64');
    await page.evaluate(src=>window.review.terrain(src),terrain);
  }
  const observed={};
  for(const name of states) {
    const data=JSON.parse(fs.readFileSync(path.join(out,name+'.json'),'utf8'));
    await page.setViewportSize({width:data.width,height:data.height});
    const model=await page.evaluate(([d,miniOnly])=>window.review.set(d,miniOnly),[data,range]);
    assert.ok(model.box.every((v,i)=>Math.abs(v-data.box[i])<.025),name+' viewport '+model.box);
    if(!range)assert.ok(model.delta<.002 && Math.abs(model.scale-data.scale)<.00001,name+' projection '+model.delta);
    if(routes) {
      const {mask,...metadata}=await page.evaluate(d=>window.review.atlas(d,false),data);
      const path=metadata.route.split(' ').map(p=>p.split(',').map(Number));
      assert.equal(path.length,data.route.length);
      const delta=Math.max(...path.map(([u,v],i)=>Math.hypot(u-data.route[i][0],v-data.route[i][1])));
      assert.ok(delta<.002,name+' route projection '+delta);
      await page.screenshot({path:out+'/'+name+'-atlas-source.png'});
      const empty=await page.evaluate(async d=>(await window.review.atlas({...d,selected:d.level},false)).route,data);
      assert.equal(empty.split(' ').length,1);
      await page.screenshot({path:out+'/'+name+'-off-source.png'});
      observed[name]={positions:metadata.positions,panels:metadata.panels,delta,points:path.length};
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
  const rows=range || routes ? [] : fs.readFileSync(path.join(out,'hud.tsv'),'utf8').trim().split('\n');
  for(const row of rows) {
    const [name,...numbers]=row.split('\t');
    const [width,height,ready,hp,fill,red]=numbers.map(Number);
    await page.setViewportSize({width,height});
    const ref=await page.evaluate(({width,height,ready,hp})=>{
      const $=id=>document.getElementById(id);
      const style=document.querySelector('#proof');
      style.textContent='body>:not(#hud):not(#boss), #stage {display:none!important} #hud{display:block!important} #dash div {transition:none!important}';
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
  fs.writeFileSync(path.join(out,'reference.json'),JSON.stringify(observed,null,2)+'\n');
});
