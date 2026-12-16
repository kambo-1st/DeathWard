// node scripts/canyon-camera-reference.mjs build/camera ../test-isaac
import path from 'node:path';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {inspectSource,png} from './canyon-source-review.mjs';

const out=path.resolve(process.argv[2]||'build/camera');
const root=path.resolve(process.argv[3]||'../test-isaac');
fs.mkdirSync(out,{recursive:true});
const hook=`
window.review={
  ready:()=>sand.image?.width>0,
  boot() {
    muted=true;
    start();
    mode='paused';
    ring.visible=false;
    player.p.rotation.y=0;
    pose(player,0,false,false,0);
  },
  view({x,z,deck},camp=false) {
    let anchor=crossing;
    if(camp) {
      const start=terrain.find(o=>o.userData.burn && o.position.x===rooms[0].x && o.position.z===rooms[0].z);
      anchor=start.children.find(o=>o.isGroup && o.children.length===28 && o.children[27].isSprite)
        .getWorldPosition(new V());
      time=0;
    }
    const px=x+anchor.x,pz=z+anchor.z;
    P.set(px,deck?bridgeY(px,pz):elevation(px,pz),pz);
    framing.set(px,P.y+.85,pz);
    level=(cell(px,pz)?.index??0);
    // Resolve any material state changes on entry into the underpass.
    frame(lastFrame);
    frame(lastFrame);
    if(camp && (fireLight.intensity!==15 || Math.hypot(fireLight.position.x-anchor.x,fireLight.position.z-anchor.z)>1e-5))
      throw Error('Expected the active entrance fire');
    const photo=R.domElement.toDataURL();
    const box=new T.Box3().setFromObject(player.root,true);
    const position=new V(px,P.y,pz).project(cam);
    const metadata={x,z,floor:P.y,height:box.max.y-box.min.y,sole:box.min.y-P.y,
      width:cam.right-cam.left,span:cam.top-cam.bottom,
      eye:cam.position.clone().sub(framing).toArray(),
      feet:[(position.x+1)*innerWidth/2,(1-position.y)*innerHeight/2],
      alpha:spanMaterials[0].opacity,depthWrite:spanMaterials[0].depthWrite};
    const isolated=new T.Scene();
    isolated.overrideMaterial=new T.MeshBasicMaterial({color:0xffffff});
    const body=player.root.clone();
    const stand=new T.Group();
    stand.add(body);
    stand.position.copy(P);
    stand.scale.copy(player.p.scale);
    isolated.add(stand);
    R.render(isolated,cam);
    const mask=R.domElement.toDataURL();
    isolated.overrideMaterial.dispose();
    return {photo,mask,metadata};
  }
};
`;
const views=JSON.parse(fs.readFileSync(path.join(out,'camera.json'),'utf8'));
if(process.argv.includes('--lanterns')){
  const {inspectLamps}=await import('./canyon-lantern-control.mjs');
  await inspectLamps(root,out,hook,views);
  process.exit(0);
}
await inspectSource(root,hook,async page=>{
  const rows=[];
  for(const view of views) {
    const {photo,mask,metadata}=await page.evaluate(v=>window.review.view(v),view);
    png(path.join(out,view.name+'-source.png'),photo);
    png(path.join(out,view.name+'-source-mask.png'),mask);
    rows.push({name:view.name,...metadata});
    console.log(view.name,'height',metadata.height,'floor',metadata.floor,'alpha',metadata.alpha);
  }
  fs.writeFileSync(path.join(out,'donor.json'),JSON.stringify(rows,null,2)+'\n');
  for(const [i,view] of views.entries()) {
    assert.ok(Number.isFinite(view.height),'Missing native measurement for '+view.name);
    const ref=rows[i];
    for(const k of ['height','floor','sole','width','span','alpha','feet','eye']) {
      const expected=[ref[k]].flat(),got=[view[k]].flat();
      assert.equal(expected.length,got.length);
      // The collision anchor still matches the donor. An incline can push
      // the drawn soles up to keep the boots above the raised Synty boards.
      const knee=view.kneeLift??0;
      assert(knee>=-.00001 && knee<.09 && (!knee||view.name==='chute'));
      if(k==='height')got[0]+=knee;
      if(k==='sole') {
        const lift=view.boardLift??0;
        assert(lift>=0 && lift<.35 && (!lift||['stairs','chute','deck'].includes(view.name)));
        got[0]-=lift+knee;
      }
      const error=Math.max(...expected.map((x,j)=>Math.abs(x-got[j])));
      assert(error<(k==='feet'?.003:.00005),view.name+' '+k+' delta '+error);
    }
    assert.equal(view.depthWrite,ref.depthWrite);
  }
  const fire=path.join(out,'camp-player.json');
  if(fs.existsSync(fire)) {
    const poses=JSON.parse(fs.readFileSync(fire,'utf8'));
    assert.equal(poses.length,5);
    for(const v of poses) {
      const {photo,mask,metadata:m}=await page.evaluate(v=>window.review.view(v,true),v);
      assert(Math.abs(m.floor-v.floor)<.00005 && Math.abs(m.span-21.6)<.00005);
      assert(m.feet.every((x,i)=>Math.abs(x-v.feet[i])<.003));
      png(path.join(out,v.name+'-source.png'),photo);
      png(path.join(out,v.name+'-source-mask.png'),mask);
      console.log(v.name,'feet',m.feet,'fire intensity',15);
    }
  }
});
// Some Three builds reuse the opaque deck program after entering the shadow.
// Keep the original walkthrough and also start a fresh scene underneath.
// Both samples use the unchanged material and frame() from the donor.
const faded=views.filter(v=>v.alpha<1);
if(faded.length)await inspectSource(root,hook,async page=>{
  for(const v of faded) {
    const {photo,metadata}=await page.evaluate(v=>window.review.view(v),v);
    assert.equal(metadata.alpha,.19);
    assert.equal(metadata.depthWrite,false);
    png(path.join(out,v.name+'-source-under.png'),photo);
  }
});
