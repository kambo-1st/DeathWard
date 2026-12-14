// Replay the pinned buildTrestle loop on the published native deck inputs.
import {execFileSync} from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import vm from 'node:vm';
import assert from 'node:assert/strict';
import {pathToFileURL} from 'node:url';

const output=path.resolve(process.argv[2]||'build/trestle');
const root=path.resolve(process.argv[3]||'../test-isaac');
const read=name=>execFileSync('git',['show','ffc1a9f:'+name],{cwd:root,encoding:'utf8'});
const main=read('main.js'),trail=read('trail.js');
const T=await import(pathToFileURL(path.join(root,'node_modules/three/build/three.module.js')).href);
function slice(text,start,stop){
  const a=text.indexOf(start),b=text.indexOf(stop,a+1);
  assert(a>=0&&b>a,start);
  return text.slice(a,b);
}
function fn(source,name){
  return slice(source,'function '+name+'(','\n}')+'\n}';
}
// The source uses Math.random for cosmetics. Supply the game's private
// board stream, then let the original range(), lantern() and freezeLights()
// functions run. A unit camera rotation leaves billboard sizes measurable.
const setup=[
  'const '+slice(main,'range = (a, b)',';')+';',
  slice(main,'const ink =',';')+';',
  slice(main,'const lanternMat =','const shade ='),
  'const flat=new T.PlaneGeometry(),V=T.Vector3,glows={};',
  fn(main,'glow'),fn(main,'lantern'),fn(main,'freezeLights'),
  slice(trail,'const spanHalf =',';')+';',
  fn(trail,'bridgeY'),fn(main,'group'),fn(main,'mesh'),
  'const cube=new T.BoxGeometry();',fn(main,'box'),fn(main,'cyl'),
  slice(main,'function buildTrestle()','  for (const a of sides)'),
  'freezeLights(root);return {deck,lights:root.children.find(o=>o.isInstancedMesh)};} buildTrestle();',
].join('\n');
for(const seed of [42,72,255]){
  const lines=fs.readFileSync(path.join(output,'bridge-'+seed+'.tsv'),'utf8').trim().split(/\r?\n/);
  const [id,west,east]=lines.shift().split('\t').map(Number);
  assert.equal(id,seed);
  const crossing={x:0,z:0,sides:[{height:west},{height:east}]};
  let state=(seed^0x4445434b)>>>0;
  const {deck,lights}=vm.runInNewContext(setup,{
    crossing,T,world:new T.Group(),cache:{},geos:{},
    soft:new T.Texture(),cam:new T.OrthographicCamera(),
    rand:()=>{
      let n=state=(state+0x6d2b79f5)>>>0;
      n=Math.imul(n^(n>>>15),n|1);
      n^=n+Math.imul(n^(n>>>7),n|61);
      return ((n^(n>>>14))>>>0)/4294967296;
    }
  });
  const members=deck.children.filter(o=>o.isMesh);
  const anchors=deck.children.filter(o=>o.isGroup);
  assert.equal(members.length,166);
  assert.equal(lines.length,members.length);
  assert.equal(anchors.length,4);
  assert.equal(lights.count,8);
  assert.equal(lights.material.color.getHex(),0xff870f);
  assert.equal(lights.material.blending,T.AdditiveBlending);
  assert.ok(lights.material.transparent && !lights.material.depthWrite);
  let sprite=0;
  for(const anchor of anchors){
    const {x,y,z}=anchor.position,scale=anchor.scale.x;
    assert.equal(Math.abs(x),6);assert.equal(Math.abs(z),1.56);assert.equal(scale,.78);
    assert.ok(Math.abs(y-(x<0?west:east)-1.4)<1e-6);
    for(const [dy,dz,width] of [[.18,.12,2.4],[.2,.17,1]]){
      const m=new T.Matrix4();
      lights.getMatrixAt(sprite++,m);
      const centre=new T.Vector3(x+.1*scale,y+dy*scale,z+dz*scale);
      assert.ok(new T.Vector3().setFromMatrixPosition(m).distanceTo(centre)<1e-6);
      assert.ok(new T.Vector3().setFromMatrixScale(m).distanceTo(new T.Vector3().setScalar(width*scale))<1e-6);
    }
  }
  let max=0;
  for(const [i,child] of members.entries()){
    const [kind,paint,...observed]=lines[i].split('\t').map(Number);
    const isBolt=child.geometry.type==='CylinderGeometry';
    const scale=child.scale.toArray();
    if(isBolt){scale[0]*=2;scale[2]*=2;}
    const type=isBolt?1:scale[2]>3?0:scale[1]>2?2:scale[0]<1?3:scale[0]>2.1?5:4;
    assert.equal(kind,type);
    assert.equal(paint,child.material.color.getHex());
    const expected=[...child.position.toArray(),...scale,child.rotation.z];
    assert.equal(observed.length,expected.length);
    for(const [k,v] of expected.entries())max=Math.max(max,Math.abs(observed[k]-v));
  }
  assert.ok(max<.000005,'positions, dimensions or rotations differ: '+max);
  console.log('PASS',seed,lines.length,'members, 4 anchors, 8 additive sprites, maximum member transform error',max);
}
