// node scripts/canyon-dust-reference.mjs build/dust-check ../test-isaac
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {createRequire} from 'node:module';
import fs from 'node:fs';
import path from 'node:path';
import {inspectSource,png} from './canyon-source-review.mjs';

const out=path.resolve(process.argv[2]||'build/dust-check');
const root=path.resolve(process.argv[3]||'../test-isaac');
// Compare the actual airborneDust() loop, with a reproducible stream and
// flat ground in both games. Roughshod tests its own mesa heights in-game.
const worldFile=path.join(out,'world-dust.f32');
if(fs.existsSync(worldFile)) {
  const source=execFileSync('git',['show','4437289:dust.js'],{cwd:root,encoding:'utf8'});
  const T=createRequire(path.join(root,'package.json'))('three');
  const body=source.slice(source.indexOf('const width =')).replace('export function','function');
  const math=Object.assign(Object.create(Math),{random:random(42)});
  const {cloud,update}=new Function('T','rockFloor','Math',body+'\nreturn airborneDust(null);')(T,()=>0,math);
  const records=fs.readFileSync(worldFile);
  let offset=0;
  for(const time of [0,.05,1.5,26,36,73,600,3600]) {
    update(time,{x:18,y:0,z:11},24);
    const {position:p,color:c}=cloud.geometry.attributes;
    let count=0;
    for(let i=0;i<cloud.geometry.drawRange.count;i++) {
      const x=p.getX(i),z=p.getZ(i);
      if(x<0 || x>=36 || z<0 || z>=22)continue;
      for(const value of [x,p.getY(i),z,c.getW(i)]) {
        assert.equal(records.readFloatLE(offset),value,`world mote ${count} at ${time}s, byte ${offset}`);
        offset+=4;
      }
      count++;
    }
    assert.equal(count,140);
  }
  assert.equal(offset,records.length);
  console.log('PASS 4437289 dust.js,',offset/4,'matching world coordinates and opacities');
  process.exit(0);
}
// Archived player-relative recordings use the original reference loop.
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
  pointMask(values,shift,w,height,cover,probe=false) {
    flecks.set(values);
    particles.attributes.position.needsUpdate=true;
    const isolated=new T.Scene(),eye=cam.clone();
    const cloud=particlesMesh.clone();
    cloud.position.set(shift?3:0,0,shift?-4:0);
    // Independent diagnostic after the source captures. Report where the
    // browser samples the sprite texture relative to each projected centre.
    if(probe)cloud.material=new T.ShaderMaterial({
      vertexShader:'void main(){gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);gl_PointSize=2.5;}',
      fragmentShader:'void main(){gl_FragColor=vec4(gl_PointCoord,1.,1.);}',
    });
    isolated.add(cloud);
    if(cover)isolated.add(new T.Mesh(new T.BoxGeometry(6,6,6),new T.MeshBasicMaterial({color:0})));
    const h=shift?30:21.6;
    const halfWidth=.5*h*w/height;
    Object.assign(eye,{left:-halfWidth,right:halfWidth,top:h*.5,bottom:-h*.5,zoom:1});
    eye.position.copy(cameraOffset);
    eye.lookAt(0,0,0);
    eye.updateProjectionMatrix();
    const hdr=R.extensions.has('EXT_color_buffer_float');
    const target=new T.WebGLRenderTarget(w,height,{samples:2,type:hdr?T.HalfFloatType:T.UnsignedByteType});
    const old=R.getClearColor(new T.Color());
    R.setClearColor(0,1);
    R.setRenderTarget(target);
    const gl=R.getContext();
    const samples=gl.getParameter(gl.SAMPLES);
    const bits=gl.getParameter(gl.SUBPIXEL_BITS);
    R.render(isolated,eye);
    R.setRenderTarget(null);
    const bytes=hdr?new Uint16Array(w*height*4):new Uint8Array(w*height*4);
    R.readRenderTargetPixels(target,0,0,w,height,bytes);
    R.setClearColor(old,1);
    target.dispose();
    if(probe) {
      cloud.material.dispose();
      const xy=[];
      for(let i=0;i<values.length;i+=3) {
        const c=new T.Vector3().fromArray(values,i).add(cloud.position).project(eye);
        xy.push([(1+c.x)*w/2,(1-c.y)*height/2]);
      }
      const offsets=[];
      const channel=i=>hdr?T.DataUtils.fromHalfFloat(bytes[i]):bytes[i]/255;
      for(const [i,[cx,cy]] of xy.entries()) {
        if(cx<4||cy<4||cx>=w-4||cy>=height-4)continue;
        if(xy.some(([u,v],j)=>j!==i&&Math.hypot(u-cx,v-cy)<8))continue;
        const x=Math.floor(cx),y=Math.floor(cy);
        const k=4*((height-1-y)*w+x);
        if(channel(k+2)!==1)continue;
        offsets.push([(channel(k)-.5)*2.5-(x+.5-cx),(channel(k+1)-.5)*2.5-(y+.5-cy)]);
      }
      const median=axis=>offsets.map(q=>q[axis]).sort((a,b)=>a-b)[Math.floor(offsets.length/2)];
      const ext=gl.getExtension('WEBGL_debug_renderer_info');
      return {renderer:ext&&gl.getParameter(ext.UNMASKED_RENDERER_WEBGL),
              isolated:offsets.length,medianX:median(0),medianY:median(1)};
    }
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
    return {uri:canvas.toDataURL(),hdr,samples,bits};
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
  const views=Object.entries(clouds).map(([name,values])=>[name,values,1280,800]);
  views.push(['cover',clouds.start,1280,800]);
  for(const [w,h] of [[853,533],[1368,768],[1920,1080]])views.push(['width-'+w,clouds.start,w,h]);
  for(const [name,values,w,h] of views) {
    const {uri,hdr,samples,bits}=await page.evaluate(args=>window.review.pointMask(...args),
        [values,name==='shift',w,h,name==='cover']);
    png(path.join(out,name+'-source.png'),uri);
    console.log('Captured',name,hdr?'RGBA16F':'RGBA8','samples',samples,'subpixel bits',bits);
  }
  for(const name of ['sun','road']) {
    const uri=await page.evaluate(([points,road])=>window.review.world(points,road),[clouds.shift,name==='road']);
    png(path.join(out,name+'-source.png'),uri);
    console.log('Captured',name);
  }
  const probe=await page.evaluate(points=>window.review.pointMask(points,false,1280,800,false,true),clouds.start);
  assert(probe.isolated>80);
  console.log('Texture offset in pixels',JSON.stringify(probe));
});
