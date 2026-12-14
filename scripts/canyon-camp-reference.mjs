import path from 'node:path';
import fs from 'node:fs';
import {execFileSync} from 'node:child_process';
import {inspectSource,png} from './canyon-source-review.mjs';
// Inspect the same locations and current-room fallback as the two complete
// frames in canyon-dust-reference. Positions are relative to the bridge.
const root=path.resolve(process.argv[2]??'../test-isaac');
const out=process.argv[3];
const main=execFileSync('git',['show','ffc1a9f:main.js'],{cwd:root,encoding:'utf8'});
const lamp=main.match(/fireLight\.position\.set\(r\.x[\s\S]*?fireLight\.intensity\s*=[^;]*;/)?.[0];
if(!lamp)throw Error('Missing source point light');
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
    this.start=terrain.find(a=>a.userData.burn && a.position.x===rooms[0].x && a.position.z===rooms[0].z);
    this.flames=this.start.children.find(o=>o.isGroup && o.children.length===28 && o.children[27].isSprite);
  },
  trace(first,count) {
    const data=[];
    for(let i=first;i<first+count;i++){
      const time=i/64;
      const r=rooms[i%4===3 ? 2 : 0];
      ${lamp}
      this.start.userData.burn(time);
      data.push(fireLight.intensity,this.flames.children[27].scale.x);
      for(const o of this.flames.children.slice(0,27))
        data.push(...o.position.toArray(),...o.scale.toArray(),o.rotation.z);
    }
    return data;
  },
  world(px,pz,t,from,local) {
    time=t;
    level=from;
    px+=crossing.x;pz+=crossing.z;
    P.set(px,elevation(px,pz),pz);
    framing.set(px,P.y+.85,pz);
    if(local)framing.set(rooms[0].x-4,.89,rooms[0].z-5.7);
    frame(lastFrame);
    frame(lastFrame);
    return R.domElement.toDataURL();
  },
  isolate(t,h) {
    this.start.userData.burn(t);
    const isolated=new T.Scene(),eye=cam.clone();
    const group=this.flames.clone();
    group.position.set(0,0,0);
    isolated.add(group);
    Object.assign(eye,{left:-h*.8,right:h*.8,top:h*.5,bottom:-h*.5,zoom:1});
    eye.position.copy(cameraOffset);
    eye.lookAt(0,0,0);
    eye.updateProjectionMatrix();
    // Remove shafts of sunlight and real terrain. Keep the donor lens.
    const lightOff={shadow:light.shadow,color:new T.Color(0,0,0)};
    const old=R.getClearColor(new T.Color());
    R.setClearColor(0,1);
    lens(R,isolated,eye,lightOff)(t,P);
    R.setClearColor(old,1);
    return R.domElement.toDataURL();
  },
  roles(){
    const report=r=>({name:r.name,id:r.index,type:r.type,x:r.x-crossing.x,z:r.z-crossing.z});
    return {
     crossing:[crossing.south,crossing.north].map(report),
     camps:rooms.filter(r=>r.type==='start'||r.type==='rest').map(report),
     fire:terrain.filter(a=>!!a.userData.burn).map(a=>{
       const flames=a.children.find(o=>o.isGroup && o.children.length===28 && o.children[27].isSprite);
       if(!flames)throw Error('Missing source campsite');
       return [a.position.x-crossing.x+flames.position.x,a.position.z-crossing.z+flames.position.z];
     }),
     views:[false,true].map(road=>{
       const px=crossing.x+(road?-.6:0),pz=crossing.z+(road?-2:6);
       P.set(px,elevation(px,pz),pz);
       framing.set(px,P.y+.85,pz);
       const site=cell(px,pz);
       level=site?.index??0;
       frame(lastFrame);
       frame(lastFrame);
       return {view:road?'road':'sun',site:site?.index??null,level,type:rooms[level].type,intensity:fireLight.intensity};
     })
    }
  }
};
`;
await inspectSource(root,hook,async page=>{
  const report=JSON.stringify(await page.evaluate(()=>window.review.roles()),null,2);
  if(!out){console.log(report);return;}
  fs.mkdirSync(out,{recursive:true});
  fs.writeFileSync(path.join(out,'camp-roles.json'),report+'\n');
  const native=path.join(out,'camp.f32');
  if(fs.existsSync(native)) {
    const b=fs.readFileSync(native);
    const values=new Float32Array(b.buffer,b.byteOffset,b.byteLength/4);
    if(values.length!==4096*191)throw Error('Native trace length');
    let index=0,different=0,maximum=0;
    for(let first=0;first<4096;first+=128) {
      const row=await page.evaluate(i=>window.review.trace(i,128),first);
      for(const js of row) {
        const d=Math.abs(Math.fround(js)-values[index++]);
        if(d>0)different++;
        if(!Number.isFinite(d)||d>1e-6)throw Error('Unexpected error '+d+' at value '+index);
        maximum=Math.max(maximum,d);
      }
    }
    console.log('PASS',index,'values, changed',different,'max difference',maximum);
  }
  for(const [name,x,z,t,from,local] of [['south',0,6,0,0,false],['north',0,6,0,2,false],['near',0,8.6,.625,0,true]]) {
    png(path.join(out,name+'-source.png'),await page.evaluate(v=>window.review.world(...v),[x,z,t,from,local]));
    console.log('Captured',name);
  }
  for(const [name,t,h] of [['kindle',0,8],['spark',.625,8],['distant',1.875,21.6]]) {
    png(path.join(out,name+'-source.png'),await page.evaluate(v=>window.review.isolate(...v),[t,h]));
    console.log('Captured',name);
  }
});
