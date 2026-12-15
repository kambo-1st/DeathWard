// Run from the repository root with a fresh --canyon-camera output directory.
import {inspectSource, png} from './canyon-source-review.mjs';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';

const out=path.resolve(process.argv[2]);
const v=JSON.parse(fs.readFileSync(path.join(out,'camera.json'))).find(o=>o.name==='stairs');
const hook=`
window.review={
  ready:()=>sand.image?.width>0,
  boot(){
    muted=true; start(); mode='paused'; ring.visible=false;
    player.p.rotation.y=0; pose(player,0,false,false,0);
  },
  capture({x,z}){
    const px=x+crossing.x,pz=z+crossing.z;
    P.set(px,elevation(px,pz),pz);
    framing.set(px,P.y+.85,pz);
    level=cell(px,pz)?.index??0;
    frame(lastFrame); frame(lastFrame);
    const photo=R.domElement.toDataURL();
    const isolated=new T.Scene();
    isolated.background=new T.Color(0);
    const stand=new T.Group();
    stand.add(player.root.clone());
    stand.position.copy(P);
    stand.scale.copy(player.p.scale);
    isolated.add(stand);
    isolated.overrideMaterial=new T.MeshBasicMaterial({color:0xffffff});
    R.render(isolated,cam);
    const mask=R.domElement.toDataURL();
    const structure=new T.Scene();
    structure.background=new T.Color(0);
    structure.add(window.stairCopy);
    const steps=window.stairCopy.children;
    for(const [i,t] of steps.entries()){
      t.material=new T.MeshBasicMaterial({color:i<17?0xff0000:0x00ff00});
    }
    R.render(structure,cam);
    return {photo,mask,coverage:R.domElement.toDataURL(),count:steps.length,
            feet:new V(px,P.y,pz).project(cam).toArray(),floor:P.y};
  }
}`;
await inspectSource(path.resolve(process.argv[3]||'../test-isaac'),hook,async page=>{
  const result=await page.evaluate(view=>window.review.capture(view),v);
  assert.equal(result.count,37);
  assert(Math.abs(result.floor-v.floor)<.00005);
  assert(Math.abs((result.feet[0]+1)*640-v.feet[0])<.003);
  assert(Math.abs((1-result.feet[1])*400-v.feet[1])<.003);
  for(const [key,file] of [['photo','source'],['mask','source-mask'],['coverage','steps']])
    png(path.join(out,'stairs-'+file+'.png'),result[key]);
  console.log('PASS 17 treads and 20 fittings at matching feet and floor height');
},42,{width:1280,height:800},files=>{
  // Copy the original west stair before instancing. Give the copy the
  // parent transforms applied to the live structure in buildTrestle.
  const key='  batch(root);';
  const main=files.get('/main.js');
  assert.equal(main.split(key).length,2);
  files.set('/main.js',main.replace(key,`
  const west=root.children.find(g=>g.position.x===-15);
  window.stairCopy=west.children.find(g=>g.rotation.y===pi && g.children.length===37).clone();
  window.stairCopy.position.set(x-15,0,z);
  batch(root);`));
});
