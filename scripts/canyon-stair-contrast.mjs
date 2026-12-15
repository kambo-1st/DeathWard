// node scripts/canyon-stair-contrast.mjs CAMERA AUDIT/views.json ../test-isaac
// Keep the full donor game. Replace only the cliff field with the one from
// the four-room test or a resized floor. The original tread and hero stay put.
import {inspectSource,png} from './canyon-source-review.mjs';
import {fittedSurvey} from './canyon-survey-reference.mjs';
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';

const out=path.resolve(process.argv[2]);
const read=file=>JSON.parse(fs.readFileSync(file,'utf8'));
const views=read(path.join(out,'camera.json'));
const stair=views.find(v=>v.name==='stairs');
const sites=read(process.argv[3]).filter(v=>v.seed===42 &&
    (v.name==='west-110' || v.name.startsWith('floor-')));
assert.ok(sites.some(v=>v.name==='floor-110-rooms9-seed42'));
assert.ok(sites.some(v=>v.name==='west-110'));
const hook=`
window.review={
  ready:()=>sand.image?.width>0,
  boot(){
    muted=true; start(); mode='paused'; ring.visible=false;
    player.p.rotation.y=0; pose(player,0,false,false,0);
  },
  async shoot({x,z},site,yaw=0){
    if(site){
      const {isolate,seed}=await import('./survey.js');
      const {basin:fittedBasin}=await import('./survey-canyon.js');
      const [x0,z0,w,h]=site.grid;
      Object.assign(window,{x0,z0,x1:x0+w,z1:z0+h});
      for(const child of cliffs.children)child.geometry.dispose();
      cliffs.clear();
      isolate(site);
      seed(site.seed);
      fittedBasin(cliffs);
      cliffs.position.set(crossing.x,0,crossing.z);
    }
    const px=x+crossing.x,pz=z+crossing.z;
    player.p.rotation.y=yaw;
    P.set(px,elevation(px,pz),pz);
    framing.set(px,P.y+.85,pz);
    level=cell(px,pz)?.index??0;
    frame(lastFrame); frame(lastFrame);
    const anchor=new V(px,P.y,pz).project(cam);
    const image=R.domElement.toDataURL();
    const isolated=new T.Scene(), stand=new T.Group();
    isolated.overrideMaterial=new T.MeshBasicMaterial({color:0xffffff});
    stand.add(player.root.clone());
    stand.position.copy(P);
    stand.scale.copy(player.p.scale);
    stand.rotation.y=yaw;
    isolated.add(stand);
    R.render(isolated,cam);
    const mask=R.domElement.toDataURL();
    isolated.overrideMaterial.dispose();
    return {image,mask,floor:P.y,
            feet:[(anchor.x+1)*innerWidth/2,(1-anchor.y)*innerHeight/2]};
  }
};`;
await inspectSource(path.resolve(process.argv[4]||'../test-isaac'),hook,async page=>{
  // Match the material and particle state of canyon-camera-reference.mjs.
  for(const view of views.slice(0,views.indexOf(stair)))
    await page.evaluate(v=>window.review.shoot(v,null),view);
  for(const site of [null,...sites]){
    const {image,feet,floor}=await page.evaluate(([v,s])=>window.review.shoot(v,s),[stair,site]);
    assert.ok(Math.abs(floor-stair.floor)<.00005 && feet.every((x,i)=>Math.abs(x-stair.feet[i])<.003));
    const label=site?.name??'original';
    const target=path.join(out,'stairs-control-'+label+'.png');
    png(target,image);
    if(!site)assert.ok(fs.readFileSync(target).equals(fs.readFileSync(path.join(out,'stairs-source.png'))));
    console.log(label,feet,floor);
    if(label==='west-110')for(let i=0;i<8;i++){
      const turn=await page.evaluate(([v,j])=>window.review.shoot(v,null,j*Math.PI/4),[stair,i]);
      if(i===0)assert.equal(turn.image,image);
      png(path.join(out,'turn-'+i+'-source.png'),turn.image);
      png(path.join(out,'turn-'+i+'-source-mask.png'),turn.mask);
    }
  }
},42,{width:1280,height:800},files=>{
  const trail=files.get('/trail.js');
  const {fixture,canyon,sequence}=fittedSurvey(trail,files.get('/canyon.js'));
  // An independent module keeps the native survey and RNG intact.
  files.set('/survey.js',trail+fixture+`export function seed(runSeed){${sequence}}`);
  files.set('/survey-canyon.js',canyon.replace('"./trail.js"','"./survey.js"'));
});
