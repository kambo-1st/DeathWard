// Isolate the deck fixtures in the original browser render. Keep freezeLights'
// additive sprites on, and remove only the three instanced cylinder groups.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {inspectSource,png} from './canyon-source-review.mjs';

export async function inspectLamps(root,out,hook,views) {
  const control=hook+`;
window.review.fixture=function(v) {
  const {photo,metadata}=this.view(v);
  const parts=[];
  world.traverse(o=>{
    if(o.isInstancedMesh && spanMaterials.includes(o.material) &&
       [0xffcf68,0x24171d].includes(o.material.color.getHex()))parts.push(o);
  });
  const glass=parts.find(o=>o.material.color.getHex()===0xffcf68);
  if(parts.length!==3 || parts.some(o=>o.count!==4) || glass.material.emissive.getHex()!==0xffbe41)
    throw Error('Deck fixture groups '+parts.map(o=>o.count));
  const centers=[];
  for(let i=0;i<4;i++){
    const m=new T.Matrix4();
    glass.getMatrixAt(i,m);
    const p=new V().setFromMatrixPosition(m).applyMatrix4(glass.matrixWorld).project(cam);
    centers.push([(p.x+1)*innerWidth/2,(1-p.y)*innerHeight/2]);
  }
  for(const p of parts)p.visible=false;
  frame(lastFrame);
  const control=R.domElement.toDataURL();
  for(const p of parts)p.visible=true;
  return {photo,control,centers,alpha:metadata.alpha};
};`;
  const rows=[];
  for(const faded of [true,false]) {
    const group=views.filter(v=>fs.existsSync(path.join(out,v.name+'-source-under.png'))===faded);
    if(!group.length)continue;
    await inspectSource(root,control,async page=>{
      for(const v of group){
        const {photo,control,centers,alpha}=await page.evaluate(x=>window.review.fixture(x),v);
        const full=path.join(out,v.name+(faded?'-source-under.png':'-source.png'));
        assert(fs.readFileSync(full).equals(Buffer.from(photo.split(',')[1],'base64')),v.name+' changed source frame');
        assert.equal(alpha,faded?.19:1);
        png(path.join(out,v.name+'-source-no-housings.png'),control);
        rows.push({name:v.name,alpha,centers});
        console.log(v.name,alpha,centers.length,'verified lights');
      }
    });
  }
  fs.writeFileSync(path.join(out,'lamps.json'),JSON.stringify(rows,null,2)+'\n');
}
