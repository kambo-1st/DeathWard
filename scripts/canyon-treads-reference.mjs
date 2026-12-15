// node scripts/canyon-treads-reference.mjs OUTPUT_FROM_CANYON_TREADS ../test-isaac
import path from 'node:path';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {inspectSource,png} from './canyon-source-review.mjs';

const out=path.resolve(process.argv[2]);
const root=path.resolve(process.argv[3]||'../test-isaac');
const diagonal=process.argv.includes('--diagonal');
const rows=fs.readFileSync(path.join(out,diagonal?'diagonal.tsv':'treads.tsv'),'utf8').trim().split(/\r?\n/);
const keys=rows.shift().split('\t');
const samples=rows.map(row=>Object.fromEntries(row.split('\t').map((x,i)=>[keys[i],+x])));
const hook=`
import {rises as places} from './trail.js';
function anchor({route,run:distance,sign,lateral=0,side=0,dodge}) {
  const place=places[route-1];
  const dx=place?.turn?-1:0,dz=place?(place.turn?0:-1):1;
  const u=(place?half+run:ledge+spanRun)-distance;
  const x=(place?place.x-dx*u:crossing.x-mesaOffset)+dz*lateral;
  const z=(place??crossing).z-dz*u-dx*lateral;
  const cross=dodge>0?side:0;
  return {x,z,floor:elevation(x,z),dx:dx*sign,dz:dz*sign,
          yaw:Math.atan2((dx+dz*cross)*sign,(dz-dx*cross)*sign)};
}
window.review={
  ready:()=>sand.image?.width>0,
  boot(){muted=true; start(); mode='paused'; ring.visible=false;},
  ground(rows){return rows.map(row=>anchor(row).floor);},
  view(row){
    const {x,z,floor,dx,dz,yaw}=anchor(row);
    P.set(x,floor,z);
    framing.set(x+.63*dx,floor+.85,z+.63*dz);
    level=cell(x,z)?.index??0;
    player.p.rotation.y=yaw;
    pose(player,0,true,false,0);
    frame(lastFrame); frame(lastFrame);
    return R.domElement.toDataURL();
  }
}`;
await inspectSource(root,hook,async page=>{
  const floors=await page.evaluate(rows=>window.review.ground(rows),samples);
  const paths=new Map();
  let pictures=0;
  for(const [i,s] of samples.entries()) {
    const id=[s.route,s.sign===1?'up':'down',s.input].join('-')+
      (diagonal?(s.side>0?'-right':'-left'):'');
    const diff=Math.abs(floors[i]+.85-s.y);
    assert(Number.isFinite(floors[i]) && diff<.00005,id+' tick '+s.tick+' height error '+diff);
    paths.set(id,Math.max(paths.get(id)??0,diff));
    const file=path.join(out,id+'-'+s.tick);
    if(!fs.existsSync(file+'.png'))continue;
    const photo=await page.evaluate(row=>window.review.view(row),s);
    png(file+'-source.png',photo);
    ++pictures;
  }
  for(const [id,error] of paths)console.log(id,'maximum floor error',error);
  assert.equal(paths.size,diagonal?32:40);
  assert.equal(pictures,diagonal?24:48);
  console.log('PASS',samples.length,'heights',paths.size,'paths',pictures,'views, maximum error',Math.max(...paths.values()));
});
