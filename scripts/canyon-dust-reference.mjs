// node scripts/canyon-dust-reference.mjs build/dust-check ../test-isaac
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import {inspectSource,png} from './canyon-source-review.mjs';

const out=path.resolve(process.argv[2]||'build/dust-check');
const root=path.resolve(process.argv[3]||'../test-isaac');
const main=execFileSync('git',['show','ffc1a9f:main.js'],{cwd:root,encoding:'utf8'});
function block(from,to,start=0) {
  const i=main.indexOf(from,start),j=main.indexOf(to,i);
  assert(i>=0 && j>i,from);
  return main.slice(i,j);
}
// Use the unmodified range, Float32Array initialization, frame cap and
// complete integration loop. Only the draws supplied to Math.random differ.
const frame=main.indexOf('function frame(now)');
const simulate=new Function('rand',[
  'const '+block('range = (a, b)','document.body.prepend'),
  block('const flecks =','const particles ='),
  'return {flecks, step(now) {let lastFrame=0;',
  block('let dt = Math.min','lastFrame = now;',frame),
  block('for (let i = 0; i < flecks.length','particles.attributes.position.needsUpdate',frame),
  '}};'
].join('\n'));
function random(seed) {
  let n=BigInt(seed)^0x464c45434b53n;
  const u64=x=>BigInt.asUintN(64,x);
  return ()=>{
    let z=n=u64(n+0x9e3779b97f4a7c15n);
    z=u64((z^(z>>30n))*0xbf58476d1ce4e5b9n);
    z=u64((z^(z>>27n))*0x94d049bb133111ebn);
    return Number((z^(z>>31n))>>11n)/2**53;
  };
}
const steps=[1/60,1/30,1/144,1/24,0,.2,1/90,.007,.019].map(Math.fround);
const nativeFile=path.join(out,'motion.f32');
const checking=fs.existsSync(nativeFile);
const records=checking?fs.readFileSync(nativeFile):null;
const clouds={};
const moments=new Map([[0,'start'],[64,'breeze'],[2000,'wrap'],[4096,'shift']]);
let offset=0, maximum=0, differences=0;
for(let run=0;run<4;++run) {
  const {flecks,step}=simulate(random(42));
  let wraps=0;
  for(let i=0;i<=4096;++i) {
    const dt=i===0?0:steps[run===3?(i-1)%steps.length:run];
    const prev=flecks.slice();
    step(dt*1000);
    for(let n=0;n<flecks.length;n+=3) if(prev[n]>flecks[n])++wraps;
    if(checking) {
      assert.equal(records.readFloatLE(offset),dt);
      offset+=4;
      for(const value of flecks) {
        const d=Math.abs(value-records.readFloatLE(offset));
        offset+=4;
        if(d>0)++differences;
        maximum=Math.max(maximum,d);
      }
    }
    if(run===3&&moments.has(i))clouds[moments.get(i)]=Array.from(flecks);
  }
  console.log(['60 Hz','30 Hz','144 Hz','uneven'][run],wraps,'wraps');
}
if(checking) {
  assert.equal(offset,records.length);
  console.log('Compared',4*4097*420,'float values, changed',differences,'maximum error',maximum);
  assert.equal(maximum,0);
} else {
  assert(process.argv.includes('--source-only'),'First run --canyon-dust with the output directory');
}
if(process.argv.includes('--motion-only'))process.exit(0);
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
  pointMask(values,shift) {
    flecks.set(values);
    particles.attributes.position.needsUpdate=true;
    const isolated=new T.Scene(),eye=cam.clone();
    const cloud=particlesMesh.clone();
    cloud.position.set(shift?3:0,0,shift?-4:0);
    isolated.add(cloud);
    const h=shift?30:21.6;
    Object.assign(eye,{left:-h*.8,right:h*.8,top:h*.5,bottom:-h*.5,zoom:1});
    eye.position.copy(cameraOffset);
    eye.lookAt(0,0,0);
    eye.updateProjectionMatrix();
    const w=1280,height=800;
    const hdr=R.extensions.has('EXT_color_buffer_float');
    const target=new T.WebGLRenderTarget(w,height,{samples:2,type:hdr?T.HalfFloatType:T.UnsignedByteType});
    const old=R.getClearColor(new T.Color());
    R.setClearColor(0,1);
    R.setRenderTarget(target);
    const gl=R.getContext();
    const samples=gl.getParameter(gl.SAMPLES);
    R.render(isolated,eye);
    R.setRenderTarget(null);
    const bytes=hdr?new Uint16Array(w*height*4):new Uint8Array(w*height*4);
    R.readRenderTargetPixels(target,0,0,w,height,bytes);
    R.setClearColor(old,1);
    target.dispose();
    const image=new ImageData(w,height);
    for(let y=0;y<height;++y)for(let x=0;x<w;++x) {
      const i=4*(y*w+x);
      const value=bytes[4*((height-1-y)*w+x)];
      image.data[i]=image.data[i+1]=image.data[i+2]=hdr?Math.floor(255*T.DataUtils.fromHalfFloat(value)):value;
      image.data[i+3]=255;
    }
    const canvas=document.createElement('canvas');
    canvas.width=w;canvas.height=height;
    canvas.getContext('2d').putImageData(image,0,0);
    return {uri:canvas.toDataURL(),hdr,samples};
  },
  world(values,road) {
    flecks.set(values);
    const px=crossing.x+(road?-.6:0),pz=crossing.z+(road?-2:6);
    P.set(px,elevation(px,pz),pz);
    framing.set(px,P.y+.85,pz);
    level=(cell(px,pz)?.index??0);
    frame(lastFrame);
    frame(lastFrame);
    return R.domElement.toDataURL();
  }
};
`;
await inspectSource(root,hook,async page=>{
  for(const [name,values] of Object.entries(clouds)) {
    const {uri,hdr,samples}=await page.evaluate(([points,move])=>window.review.pointMask(points,move),[values,name==='shift']);
    png(path.join(out,name+'-source.png'),uri);
    console.log('Captured',name,hdr?'RGBA16F':'RGBA8','samples',samples);
  }
  for(const name of ['sun','road']) {
    const uri=await page.evaluate(([points,road])=>window.review.world(points,road),[clouds.shift,name==='road']);
    png(path.join(out,name+'-source.png'),uri);
    console.log('Captured',name);
  }
});
