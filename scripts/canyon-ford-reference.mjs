// node scripts/canyon-ford-reference.mjs build/ford/sites ../test-isaac [other-sites-dir] [--orbit]
import assert from 'node:assert/strict';
import path from 'node:path';
import fs from 'node:fs';
import {inspectSource,png} from './canyon-source-review.mjs';

const out=path.resolve(process.argv[2]);
const root=path.resolve(process.argv[3]);
// Scope the cosmetic stream to this landmark. Leave the entire layout,
// drawing order, random calls and scales inside landmark() and rock() intact.
const hook=`
function riverRandom(){
  let n=window.riverSeed=(window.riverSeed+0x6d2b79f5)>>>0;
  n=Math.imul(n^(n>>>15),n|1);
  n^=n+Math.imul(n^(n>>>7),n|61);
  return ((n^(n>>>14))>>>0)/4294967296;
}
function recordRiver(g){
  window.riverRows=g.children.map(o=>{
    const c=o.isGroup ? 0xffcf68 : o.material.color.getHex();
    const kind=o.isGroup?7:o.geometry===stone?1:o.geometry===cube?
      (c===0x9e5731 || c===0xbd733a?(o.scale.x>1?2:6):0):
      c===0x77412b?4:o.scale.y<.03?3:5;
    const s=o.scale.clone();
    if(kind===1)s.multiplyScalar(2);
    if([3,4,5].includes(kind)){s.x*=2;s.z*=2;}
    return [kind,c,...o.position.toArray(),...s.toArray(),o.rotation.y,o.rotation.z];
  });
}
window.review={
  ready:()=>sand.image?.width>0,
  boot(){
    muted=true; start(); mode='paused'; ring.visible=false;
    player.p.rotation.y=0; pose(player,0,false,false,0);
  },
  shot(offset) {
    level=offset>0?14:12;
    const r=rooms[12];
    P.set(r.x,0,r.z+13+offset);
    framing.set(P.x,.85,P.z);
    frame(lastFrame); frame(lastFrame);
    return R.domElement.toDataURL();
  },
  spillway(turn) {
    // Same camera target as the native four-way river inspection, in
    // landmark(12)'s local coordinates. The original course stays straight.
    level=12;
    const r=rooms[12];
    P.set(r.x,0,r.z+13);
    framing.set(r.x-14.5,1.3,r.z+13);
    const base=cameraOffset.clone();
    cameraOffset.applyAxisAngle(new V(0,1,0),turn*Math.PI/2);
    cam.position.copy(framing).add(cameraOffset);
    cam.lookAt(framing);
    cam.updateMatrixWorld();
    frame(lastFrame); frame(lastFrame);
    cameraOffset.copy(base);
    return R.domElement.toDataURL();
  }
};`;
const rows=await inspectSource(root,hook,async page=>{
  for(const [name,z] of [['ford',-7],['deck',0],['bank',8]]){
    const photo=await page.evaluate(z=>window.review.shot(z),z);
    png(path.join(out,name+'-source.png'),photo);
  }
  const steps=process.argv.includes('--orbit')?30:1;
  for(let i=0;i<4*steps;++i){
    const photo=await page.evaluate(turn=>window.review.spillway(turn),i/steps);
    if(i%steps===0)png(path.join(out,'spillway-'+i/steps+'-source.png'),photo);
    if(steps>1)png(path.join(out,'orbit-'+i+'.png'),photo);
  }
  return page.evaluate(()=>window.riverRows);
},42,undefined,files=>{
  const main=files.get('/main.js')
    .replace('rand = Math.random,','rand = () => window.riverSeed===undefined ? Math.random() : riverRandom(),')
    .replace('  landmark(area, r);',`
      if(r.index===12)window.riverSeed=42^0x464f5244;
      landmark(area,r);
      if(r.index===12){
        delete window.riverSeed;
        recordRiver(area.children.at(-1));
      }`);
  assert(main.includes('recordRiver(area.'));
  files.set('/main.js',main);
});
fs.writeFileSync(path.join(out,'ford-source.tsv'),rows.map(r=>r.join('\t')).join('\n')+'\n');
assert.deepEqual(Array.from({length:8},(_,k)=>rows.filter(r=>r[0]===k).length),[343,171,21,42,10,10,4,4]);
for(const dir of [out,...process.argv.slice(4).filter(arg=>arg!=='--orbit')]){
  const native=fs.readFileSync(path.join(dir,'ford.tsv'),'utf8').trim().split(/\r?\n/).map(line=>line.split('\t').map(Number));
  assert.equal(native.length,rows.length);
  const errors=rows.map((r,i)=>{
    const p=native[i];
    assert.equal(p.length,r.length);
    assert.deepEqual(p.slice(0,2),r.slice(0,2));
    return Math.max(...r.slice(2).map((v,j)=>Math.abs(p[j+2]-v)));
  });
  const maximum=Math.max(...errors);
  assert(maximum<0.000002,'Largest error '+maximum+' at row '+errors.indexOf(maximum));
  console.log('PASS',native.length,'source components, maximum local transform difference',maximum);
}
