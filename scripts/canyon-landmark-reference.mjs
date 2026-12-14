// node scripts/canyon-landmark-reference.mjs build/beacon/camera ../test-isaac [second-camera-dir]
import assert from 'node:assert/strict';
import path from 'node:path';
import fs from 'node:fs';
import {inspectSource,png} from './canyon-source-review.mjs';

const output=path.resolve(process.argv[2]);
const root=path.resolve(process.argv[3]);
const directories=[output,...process.argv.slice(4).map(p=>path.resolve(p))];
// Optional second exposure. The cliff survey targets world(0,3,1) on the
// three lookouts, one unit from where the player stands in this comparison.
// Only the perch is turned. Undo that offset to recover the lighting input.
const survey=path.join(output,'..','floor-audit','views.json');
const views=fs.existsSync(survey)?JSON.parse(fs.readFileSync(survey,'utf8')):[];
// Observe the original scene graph before batch() merges meshes. Record in
// cap-local space so the donor's absolute room positions stay independent.
const hook=`
function observeTop(site,top) {
  const rows=[];
  const emit=(kind,colour,centre,size)=>rows.push([site.index,kind,colour,...centre,...size]);
  const colour=o=>o.material?.color.getHex();
  const flag=site.mesaSide ? top : top.children.find(g=>g.children.some(o=>colour(o)===0xcd2318));
  for (const o of flag.children) {
    const c=colour(o);
    const centre=o.position.clone();
    if(flag!==top) centre.add(flag.position);
    const s=o.scale;
    if(c===0x663425 && s.y>3.8)emit('mast',c,centre.toArray(),[2*s.x,s.y,2*s.z]);
    if(c===0xcd2318 || c===0xdc2316)emit('flag',c,centre.toArray(),s.toArray());
    if(!site.mesaSide && c===gold && o.rotation.z) {
      const d=new T.Box3().setFromObject(o).getSize(new V());
      emit('badge',c,centre.toArray(),d.toArray());
    }
  }
  if(site.mesaSide)for(const o of top.children) {
    const c=colour(o),p=o.position,s=o.scale;
    if(c===0x663425 && s.y===1.08)emit('post',c,p.toArray(),s.toArray());
    if(c===0xbc7037 && s.z===1.36)emit('rail',c,p.toArray(),s.toArray());
    if(c===0x914625) {
      const pieces=top.children.filter(k=>Math.hypot(k.position.x-p.x,k.position.z-p.z)<.01);
      const width=2*pieces.find(k=>colour(k)===0x372533).scale.x;
      const height=Math.max(...pieces.map(k=>k.position.y+.5*k.scale.y));
      emit('barrel',0,[p.x,height/2,p.z],[width,height,width]);
    }
    if(c===0x88442b) {
      const trim=top.children.find(k=>k.isGroup && k.position.x===p.x && k.position.z===p.z);
      const edge=trim.children.find(k=>colour(k)===0xc17b41);
      const height=edge.position.y+edge.scale.y/2;
      emit('crate',0,[p.x,height/2,p.z],[s.x,height,s.z]);
    }
    if(o.isGroup && s.x===.88)emit('cactus',0,p.toArray(),[0,3.8*s.y,0]);
  }
  if(!site.mesaSide){
    // Inspect the same sprites freezeLights() consumes. Undo only the outer
    // room transform, retaining the cart's turn and every lamp's own scale.
    top.parent.updateWorldMatrix(true,true);
    const local=o=>top.worldToLocal(o.getWorldPosition(new V()));
    top.parent.traverse(o=>{
      if(o.isSprite)emit('glow',0,local(o).toArray(),[o.getWorldScale(new V()).x,0,0]);
    });
    if(site.kind===0) {
      const tower=top.children.find(o=>o.isGroup && o.children.some(c=>colour(c)===0xbf763f && c.scale.x>2));
      const roof=tower.children.find(c=>colour(c)===0xbf763f && c.scale.x>2);
      const size=new T.Box3().setFromObject(roof,true).getSize(new V());
      const height=roof.position.y+size.y/2;
      emit('tower',0,[tower.position.x,height/2,tower.position.z],[size.x,height,size.z]);
    }
    if(site.kind===13) {
      const cart=top.children.find(o=>o.isGroup && o.children.some(c=>colour(c)===0x914625));
      emit('cart',0,cart.position.toArray(),new V(0,0,1).applyQuaternion(cart.quaternion).toArray());
      for(const [type,c] of [['load-barrel',0x914625],['load-crate',0xbf7137]]){
        const p=local(cart.children.find(o=>colour(o)===c));
        emit(type,0,[p.x,0,p.z],[0,0,0]);
      }
      for(const o of top.children)if(colour(o)===0x914625 && o.position.z<-3) {
        const p=o.position;
        const pieces=top.children.filter(k=>Math.hypot(k.position.x-p.x,k.position.z-p.z)<.01);
        const width=2*pieces.find(k=>colour(k)===0x372533).scale.x;
        const height=Math.max(...pieces.map(k=>k.position.y+.5*k.scale.y));
        emit('barrel',0,[p.x,height/2,p.z],[width,height,width]);
      }
    }
  }
  (window.capRecords??={})[site.index]=rows;
}
window.review={
  ready:()=>sand.image?.width>0,
  boot(){
    muted=true; start(); mode='paused'; ring.visible=false;
    player.p.rotation.y=0; pose(player,0,false,false,0);
  },
  site(id,radius) {
    window.reviewRadius=radius;
    level=id;
    const r=rooms[id];
    P.set(r.x,r.height,r.z);
    framing.set(P.x,P.y+.85,P.z);
    frame(lastFrame); frame(lastFrame);
    const point=P.clone().project(cam);
    const lens=[id,'lens',0,(point.x+1)*innerWidth/2,(1-point.y)*innerHeight/2,P.y,
      ...cam.position.clone().sub(framing).toArray()];
    return {rows:[...window.capRecords[id],lens],photo:R.domElement.toDataURL(),
      native:Math.hypot(P.x,P.z),intensity:light.intensity};
  }
};`;
const names=['ridge','perch','temple','west','east'];
const rows=await inspectSource(root,hook,async page=>{
  const data=[];
  for(let id=16;id<=20;id++){
    const {photo,rows,native,intensity}=await page.evaluate(i=>window.review.site(i),id);
    png(path.join(output,'site-'+id+'-source.png'),photo);
    data.push(...rows);
    console.log(id,names[id-16],rows.length-1,'members and camera');
    if(views.length && id<=18) {
      const view=views.find(v=>v.name===names[id-16]+'-110-floor');
      assert.equal(view.seed,42);
      const [x,,z]=view.target;
      const radius=Math.hypot(x-(id===17?1:0),z-(id===17?0:1));
      const matched=await page.evaluate(([i,r])=>window.review.site(i,r),[id,radius]);
      assert.deepEqual(matched.rows,rows);
      png(path.join(output,'site-'+id+'-radius.png'),matched.photo);
      console.log('LIGHT',id,'original distance',native,'sun',intensity,
        'Roughshod distance',radius,'sun',matched.intensity);
    }
  }
  return data;
},42,undefined,files=>{
  const main=files.get('/main.js');
  const code=main.replace('Math.hypot(P.x, P.z) / 136','(window.reviewRadius ?? Math.hypot(P.x, P.z)) / 136')
    .replace('\n}\nlet spanMaterials =', '\n  observeTop(a,top);\n}\nlet spanMaterials =')
    .replace('  }\n  // The span alone fades','    observeTop(a,top);\n  }\n  // The span alone fades');
  assert.equal(code.split('observeTop(a,top)').length,3);
  assert.ok(code.includes('window.reviewRadius ??'));
  files.set('/main.js',code);
});
assert.equal(rows.length,74);
fs.writeFileSync(path.join(output,'landmarks-source.tsv'),rows.map(r=>r.join('\t')).join('\n')+'\n');
for(const dir of directories) {
  const actual=fs.readFileSync(path.join(dir,'landmarks.tsv'),'utf8').trim().split(/\r?\n/)
    .map(line=>line.split('\t').map((x,i)=>i===1?x:Number(x)));
  let max=0,projection=0;
  for(const [id,kind,rgb,...values] of rows){
    const row=actual.findIndex(([site,type,c,...v])=>site===id && type===kind && c===rgb &&
      Math.hypot(...v.slice(0,3).map((x,i)=>x-values[i]))<.003);
    assert.ok(row>=0,JSON.stringify([id,kind,rgb,values]));
    const vals=actual.splice(row,1)[0].slice(3);
    assert.equal(vals.length,6);
    for(const [i,x] of vals.entries()){
      const delta=Math.abs(x-values[i]),pixel=kind==='lens'&&i<2;
      if(pixel)projection=Math.max(delta,projection);else max=Math.max(max,delta);
      assert.ok(delta<(pixel ? .003 : .00005),JSON.stringify({id,kind,i,x,expected:values[i]}));
    }
  }
  assert.equal(actual.length,0);
  console.log('PASS 49 geometry and placement records, 20 lantern sprites, 5 cameras, maximum world delta',max,'projection',projection,'px');
}
