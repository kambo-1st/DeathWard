// Sample the flat earth response of Dust Devils at the origin. At fixed
// roughness and zero metalness its linear output is affine in the albedo.
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {inspectSource} from './canyon-source-review.mjs';

const root=path.resolve(process.argv[2]||'../test-isaac');
const hook=`
window.review={
  ready:()=>sand.image?.width>0,
  boot(){
    muted=true;
    start();
    mode='paused';
    P.set(0,0,0);
    lighting();
    const world=new T.Scene();
    world.add(light,light.target,rim,hemi);
    world.fog=scene.fog;
    const camera=new T.OrthographicCamera(-1,1,1,-1,.1,150);
    camera.position.copy(cameraOffset);
    camera.lookAt(0,0,0);
    const paint=earth.clone();
    // The chosen soil and trail supply albedo. Keep the donor lights,
    // camera and material response without the donor map or track hook.
    paint.map=null;
    if(paint.metalness!==0||paint.roughness!==1||cameraOffset.length()>=scene.fog.near)
      throw Error('Unexpected earth or camera');
    const plane=new T.Mesh(new T.PlaneGeometry(8,8),paint);
    plane.rotation.x=-Math.PI/2;
    world.add(plane);
    const target=new T.WebGLRenderTarget(17,17,{type:T.FloatType});
    R.setRenderTarget(target);
    this.sample=rgb=>{
      paint.color.fromArray(rgb);
      R.render(world,camera);
      const sample=new Float32Array(4);
      R.readRenderTargetPixels(target,8,8,1,1,sample);
      return [...sample];
    };
  }
};`;

const samples=[[0,0,0],[1,1,1],[.5,.5,.5],[.735,.423,.204],[.39,.177,.087]];
const pixels=await inspectSource(root,hook,page=>
  page.evaluate(samples=>samples.map(rgb=>window.review.sample(rgb)),samples));
const black=pixels[0].slice(0,3);
const diffuse=black.map((v,i)=>pixels[1][i]-v);
assert(black.every(v=>v>0 && v<.05) && diffuse.every(v=>v>.1 && v<2));
for(const [i,pixel] of pixels.entries()){
  assert.equal(pixel[3],1);
  for(let c=0;c<3;c++)
    assert(Math.abs(black[c]+diffuse[c]*samples[i][c]-pixel[c])<1e-6);
}
console.log(JSON.stringify({samples,pixels,black,diffuse},null,2));
if(process.argv.includes('--check')){
  const file=fs.readFileSync(new URL('../src/render/CanyonScene.cpp',import.meta.url),'utf8');
  for(const [name,triple] of Object.entries({soilBlack:black,soilDiffuse:diffuse})){
    const match=file.match(new RegExp(name+' *= *vec3[(]([^)]+)[)]'));
    assert(match,name);
    const actual=match[1].split(',').map(Number);
    assert.equal(actual.length,3);
    assert(triple.every((v,i)=>Math.abs(v-actual[i])<1e-6),name);
  }
}
