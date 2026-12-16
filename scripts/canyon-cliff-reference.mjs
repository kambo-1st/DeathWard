// Usage: node scripts/canyon-cliff-reference.mjs build/rock-audit ../test-isaac
// Run the checked-in Dust Devils renderer, no edits to the source repository.
import fs from 'node:fs';
import path from 'node:path';
import {createRequire} from 'node:module';
import {execFileSync} from 'node:child_process';
const output = path.resolve(process.argv[2] || 'build/rock-audit');
const root = path.resolve(process.argv[3] || '../test-isaac');
const {chromium} = createRequire(path.join(root,'package.json'))('playwright');
const source = name => execFileSync('git',['show','ffc1a9f:'+name],{cwd:root,encoding:'utf8'});
const main = source('main.js');
// Keep the fitted y=0 fixture reproducible for earlier reports. Compare the
// actual dry cliff contact against main.js's ground box with --source-ground.
const sourceGround=process.argv.includes('--source-ground');
const groundCall=main.match(/const ground = box\(room, ([^;]+)\);/);
if(!groundCall) throw Error('Missing main.js ground');
const groundArgs=groundCall[1].split(',').map(Number);
if(groundArgs.length!==7 || !groundArgs.every(Number.isFinite)) throw Error('Unexpected ground box');
console.log(sourceGround?'main.js ground box '+groundArgs.join(' '):'Fitted Roughshod contact plane y=0');
import {slice,fittedSurvey} from './canyon-survey-reference.mjs';
const lighting = slice(main,'let light = new','const ink =')+
                 slice(main,'const climate = [','for (let j = 0; j < 68');
const trail = source('trail.js');
const {fixture,canyon,sequence}=fittedSurvey(trail,source('canyon.js'),{
  sourceTrails:!process.argv.includes('--fitted-trails')
});
// Run main.js's actual trestle layout. Record top-level anchors while
// letting its cactus and rock functions consume their normal random draws.
const dressing=`
import {ledge, rimDistance} from './trail.js';
import {seed} from './lights.js';
export function anchors(sides) {
  const rand=()=>window.variation(), range=(a,b)=>a+rand()*(b-a);
  const hits=[], top={}, stone={}, pi=Math.PI;
  let room;
  const group=(parent,x,y,z)=>{
    const g={scale:{setScalar(s){g.height=3.8*s;}},rotation:{}};
    const owner=room;
    hits.push(()=>[owner,1,x,z,g.height,g.rotation.y]);
    return g;
  };
  const box=()=>{},cyl=()=>({rotation:{}});
  const mesh=(parent,geo,color,x,y,z)=>{
    const m={scale:{set(w,h,d){m.scale.y=h;}},rotation:{}};
    const owner=room;
    if(parent===top) hits.push(()=>[owner,0,x,z,y+m.scale.y,m.rotation.y]);
    return m;
  };
  ${slice(main,'function rock(g,','let light = new')}
  ${slice(main,'function cactus(g,','function grass(g,')}
  sides.forEach((a,i)=>{
    room=i+2;
    seed(42^0x52494d00^room);
    ${slice(main,'for (let j = 0; j < 190; j++)','const side = a.mesaSide;')}
  });
  return hits.map(fn=>fn());
}
`;
// For the optional vegetation comparison, adapt the source survey window
// and trial count to the chosen half-extents. Capture top-level anchors in
// the donor functions, including all of their original cosmetic RNG calls.
const habitat = canyon
  .replace('i = -16; i <= 16','i = -node.nx; i <= node.nx')
  .replace('j = -13; j <= 13','j = -node.nz; j <= node.nz')
  // For a resized survey compare the distance to the original centre
  // plus the signed gap from the enlarged rim. Measure rim radii by
  // intersecting a unit ray with each ellipse, independently of C++.
  .replace('function thicket(g, node, shadow) {', `
    function reach(site,p) {
      const dx=site.x-p.x,dz=site.z-p.z,dist=Math.hypot(dx,dz);
      if(site.upper || !dist)return dist;
      const radius=(w,h)=>1/Math.hypot(dx/dist/w,dz/dist/h);
      return dist-radius(Math.max(site.rx,12.4),Math.max(site.rz,8.7))+radius(12.4,8.7);
    }
    function thicket(g, node, shadow) {`)
  .replace('rooms.some((n) => (n.x - p.x) ** 2 + (n.z - p.z) ** 2 < x * x + z * z)',
           'node.sites.some(n=>reach(n,p)<reach(node,p))')
  // Keep the original inner rectangle and use the same donor loop on
  // the remainder. The cactus still belongs to the actual outer edge.
  .replace('thicket(g, node, shadow);', `
    thicket(g,node,shadow);
    const inner=[Math.min(node.rx,12.4),Math.min(node.rz,8.7)];
    const domains=[[...inner,false]];
    if(inner[0]<node.rx || inner[1]<node.rz)domains.push([node.rx,node.rz,true]);
    for(const [rx,rz,extra] of domains){`)
  .replace('Math.abs(x) < 2.6 ||', '(extra && Math.abs(x)<=inner[0] && Math.abs(z)<=inner[1]) || Math.abs(x) < 2.6 ||')
  .replace('for (const sign of [-1, 1]) {', '} const rx=node.rx; for (const sign of [-1, 1]) {')
  .replace('i < 125;', 'i < Math.round(125*rx*rz/(12.4*8.7));')
  .replace('if (random() < 0.095)','g.zone=p.d<3?2:3; if (random() < 0.095)')
  .replace('const s = 0.24 + random()', 'g.zone=1; const s = 0.24 + random()')
  .replace('const border = Math.max', 'g.zone=0; const border = Math.max')
  .replace('for (let j = 0; j < 7; j++) {', 'g.grass=g.anchor(1,x,z,0,0,0); for (let j = 0; j < 7; j++) {')
  .replace('function scrub(g, x, y, z, size, tree) {',
    'function scrub(g,x,y,z,size,tree) { const root=g.anchor(tree?4:2,x,z,3.46*size,0,0);')
  .replace('const s = size * (k === 0', 'root[6]=Math.max(root[6],tip.y-y+.78*size); const s = size * (k === 0')
  .replace('pick = (a) => a[Math.floor(random() * a.length)]',
    'pick = (a) => a[Math.floor((window.pickDraw=random()) * a.length)]')
  .replace('for (let j = 0; j < (tree ? 5 : 3); j++)', 'root[7]=window.pickDraw*TAU; for (let j = 0; j < (tree ? 5 : 3); j++)')
  .replace('m.rotation.y = random() * TAU;', `m.rotation.y = random() * TAU;
    m.isPlant=geo!==pebble;
    if(geo===pebble) g.anchor(0,x,z,2*w,h+(g.zone===1?y:g.zone>1?-.12:0),m.rotation.y);
    else if(g.zone===0) {
      g.grass[5]=Math.max(g.grass[5],.31+2*Math.sin(.74)*h);
      g.grass[6]=Math.max(g.grass[6],.24+Math.cos(.74)*h);
    }`);
const groundPlants=`
import * as T from "three";
import {seed} from "./lights.js";
import {canyon} from "./habitat.js";
const pi=Math.PI, rand=()=>window.variation(), range=(a,b)=>a+rand()*(b-a);
const cache={},geos={};
${slice(main,'function paint(size, draw)','const timber = paint')}
${slice(main,'const shade = new T.MeshBasicMaterial','const glows =')}
${slice(main,'function group(parent','let world = group()')}
${slice(main,'function mesh(g,','let light = new')}
${slice(main,'function cactus(g,','function grass(g,')}
export function scatter(scene,v) {
  const shadows=[], planes=[];
  const anchors=[], sites=v.habitats.map(([x,z,rx,rz,upper])=>({x,z,rx,rz,upper}));
  sites.forEach((site,id)=>{
    if(site.upper) return;
    const g=group(scene,site.x,0,site.z);
    const nx=16+Math.ceil(Math.max(0,site.rx-12.4)/1.21);
    const nz=13+Math.ceil(Math.max(0,site.rz-8.7)/1.21);
    g.anchor=(k,x,z,w,h,yaw)=>{
      const row=[id,k,g.zone,site.x+x,site.z+z,w,h,yaw];
      anchors.push(row);
      return row;
    };
    seed(v.seed^Math.imul(id,0x9e3779b9)^0x54484943);
    canyon(g,{...site,sites,nx,nz},(parent,x,z,size)=>{
      shadow(parent,x,z,size);
      const plane=parent.children.at(-1);
      if(plane.material!==shade || plane.position.y!==.012)throw Error('Unexpected root shade');
      shadows.push([id,site.x+plane.position.x,site.z+plane.position.z,plane.scale.x]);
      planes.push(plane);
    },(parent,x,z,s)=>{
      cactus(parent,x,z,s);
      const plant=parent.children.at(-1);
      plant.traverse(m=>m.isPlant=true);
      g.zone=0;
      g.anchor(3,x,z,2.1*s,3.8*s,plant.rotation.y);
    });
  });
  return {anchors,shadows,planes};
}
`;
const files = new Map([
  ['/habitat.js',habitat],['/plants.js',groundPlants],
  ['/dressing.js',dressing],
  ['/trail.js',trail+fixture],['/canyon.js',canyon],
  ['/lights.js',`import * as T from "three";export function add(scene,P){${lighting} lighting();return light;}
    export function seed(runSeed){${sequence}}`],
  ...['three.module.js','three.core.js'].map(name=>['/'+name,fs.readFileSync(path.join(root,'node_modules/three/build',name))])
]);
// SwiftShader exposes 4 subpixel bits here. An optional second pass with
// ANGLE's Vulkan backend measures raster precision on the same fixtures.
const native=process.argv.includes('--chrome');
const expectedSamples=process.argv.includes('--two-samples') ? 2 : 4;
if(native && process.argv.includes('--vulkan')) throw new Error('Choose a single browser backend');
const args=native?['--enable-gpu']:['--enable-unsafe-swiftshader'];
if(process.argv.includes('--vulkan'))args.push('--ignore-gpu-blocklist','--use-gl=angle','--use-angle=vulkan');
const browser=await chromium.launch({args,...(native?{channel:'chrome'}:{})});
try {
  if(native) console.log('Chrome '+browser.version());
  const page=await browser.newPage({viewport:{width:1280,height:800}});
  page.on('console',m=>{
    if(m.type()==='error')console.error(m.text());
    if(m.text().startsWith('Rasterizer '))console.log(m.text());
  });
  await page.route('**/*',route=>{
    const url=new URL(route.request().url());
    if(url.pathname==='/') return route.fulfill({contentType:'text/html',body:
      '<script type="importmap">{"imports":{"three":"/three.module.js"}}</script>'});
    if(!files.has(url.pathname)) return route.abort();
    return route.fulfill({contentType:'text/javascript',body:files.get(url.pathname)});
  });
  await page.goto('http://cliffs.local/');
  for(const view of JSON.parse(fs.readFileSync(path.join(output,'views.json')))) {
    // Repeat the same controlled road geometry with each seed's own mesa profiles.
    const {photo,mask,points,walls,anchors,plants,shadows,control,stone,coverage,uncut}=await page.evaluate(async v=>{
      const T=await import('three');
      const {isolate}=await import('/trail.js');
      const {add,seed}=await import('/lights.js');
      const {basin,mesa,lens}=await import('/canyon.js');
      const [x0,z0,w,h]=v.grid;
      Object.assign(window,{x0,z0,x1:x0+w,z1:z0+h});
      const sides=isolate(v);
      const scene=new T.Scene(),P=new T.Vector3(...v.target.map(Math.fround));
      const sun=add(scene,P);
      const camera=new T.OrthographicCamera(-17.28,17.28,10.8,-10.8,.1,150);
      camera.position.set(...v.eye.map(Math.fround)); camera.lookAt(P);
      const renderer=window.renderer??=new T.WebGLRenderer({preserveDrawingBuffer:true});
      if(!window.reported) {
        const gl=renderer.getContext(),info=gl.getExtension('WEBGL_debug_renderer_info');
        console.log('Rasterizer '+(info?gl.getParameter(info.UNMASKED_RENDERER_WEBGL):'unknown')+
                    ', subpixel bits '+gl.getParameter(gl.SUBPIXEL_BITS));
        window.reported=true;
      }
      renderer.setSize(1280,800);
      renderer.shadowMap.enabled=true;
      renderer.shadowMap.type=T.PCFShadowMap;
      seed(v.seed);
      basin(scene);
      const plateaus=new Map();
      sides.forEach((a,i)=>{
        const g=new T.Group();
        g.position.set(a.x,0,a.z);
        if(a.turn) g.rotation.y=Math.PI/2;
        seed(v.seed^Math.imul(a.nativeRoom??(i+2),0x4d455341));
        mesa(g,a);
        plateaus.set(g,Math.fround(a.height));
        scene.add(g);
      });
      let points,walls,uncut;
      const survey=!v.habitats && /^(mouth|west|ridge|floor)-/.test(v.name);
      const basinOnly=v.contours && !v.elevated;
      if(survey || basinOnly) {
        const xyz=[],ordered=[],all=[];
        scene.updateMatrixWorld(true);
        scene.traverse(m=>{
          if(!m.isMesh) return;
          const p=m.geometry.getAttribute('position'), world=new T.Vector3();
          const height=plateaus.get(m.parent);
          let wall=false;
          for(let i=0;i<p.count;i++) {
            if(height!==undefined && i%3===0)
              wall=p.getY(i)!==height || p.getY(i+1)!==height || p.getY(i+2)!==height;
            world.fromBufferAttribute(p,i).applyMatrix4(m.matrixWorld);
            if(basinOnly) all.push(world.x,world.y,world.z);
            if(world.y>0) xyz.push(world.x,world.y,world.z);
            if(wall) ordered.push(world.x,world.y,world.z);
          }
        });
        if(survey) points=new Uint8Array(new Float32Array(xyz).buffer).toBase64();
        if(basinOnly) uncut=new Uint8Array(new Float32Array(all).buffer).toBase64();
        if(ordered.length)walls=new Uint8Array(new Float32Array(ordered).buffer).toBase64();
      }
      // Only the depth of the ground contributes to the rock coverage.
      const ground=new T.Mesh(v.groundArgs?new T.BoxGeometry():new T.PlaneGeometry(500,500),
                              new T.MeshStandardMaterial({color:0xd9a16a}));
      if(v.groundArgs) {
        const [,x,y,z,w,h,d]=v.groundArgs;
        ground.position.set(x,y,z);
        ground.scale.set(w,h,d);
      } else ground.rotation.x=-Math.PI/2;
      ground.receiveShadow=true;
      scene.add(ground);
      const dressing=v.habitats ? (await import('/plants.js')).scatter(scene,v) : null;
      const plants=dressing?.anchors, shadows=dressing?.shadows;
      const render=lens(renderer,scene,camera,sun);
      // The WebGL sample count is implementation dependent. Inspect the
      // actual lens framebuffer before Three renders the first scene.
      let world;
      if (!window.lensSamples || v.contours) {
        const draw=renderer.render;
        renderer.render=function(scene,camera) {
          renderer.render=draw;
          const gl=renderer.getContext(), target=renderer.getRenderTarget();
          if(!target || !target.depthTexture ||
             gl.checkFramebufferStatus(gl.FRAMEBUFFER)!==gl.FRAMEBUFFER_COMPLETE)
            throw Error('Missing canyon lens framebuffer');
          world=target;
          const samples={requested:target.samples,actual:gl.getParameter(gl.SAMPLES),
                              halfFloat:target.texture.type===T.HalfFloatType};
          if(!window.lensSamples) console.log('Rasterizer lens '+JSON.stringify(samples));
          if(v.contours && (samples.requested!==2 || samples.actual!==v.expectedSamples || !samples.halfFloat || dressing))
            throw Error('Expected the dry half-float lens with '+v.expectedSamples+' samples');
          window.lensSamples=samples;
          return draw.call(this,scene,camera);
        };
      }
      render(0,P);
      const photo=renderer.domElement.toDataURL();
      let stone,coverage;
      if(v.contours) {
        // Change just the colour of the floor. Keep the same depth,
        // projection, fog on the rock, shadows and final lens.
        ground.material=new T.MeshBasicMaterial({color:0,fog:false});
        render(0,P);
        stone=renderer.domElement.toDataURL();
      }
      // Isolate main.js shadow() while retaining the same random draws,
      // sunlight, camera and meshes. A plane must never join a plant mask.
      let control;
      if(dressing) {
        for(const plane of dressing.planes) plane.removeFromParent();
        render(0,P);
        control=renderer.domElement.toDataURL();
      }
      scene.fog=null;
      renderer.shadowMap.enabled=false;
      const white=new T.MeshBasicMaterial({side:T.DoubleSide});
      const black=new T.MeshBasicMaterial({side:T.DoubleSide,color:0});
      scene.traverse(m=>{if(m.isMesh && m!==ground) m.material=plants&&!m.isPlant ? black : white;});
      ground.material=new T.MeshBasicMaterial({color:0x000000});
      renderer.render(scene,camera);
      const mask=renderer.domElement.toDataURL();
      if(v.contours) {
        // Read linear coverage from canyon.js's own resolved scene target.
        // The default canvas would silently measure single-sample edges.
        renderer.setRenderTarget(world);
        renderer.render(scene,camera);
        renderer.setRenderTarget(null);
        const {width:w,height:h}=world, data=new Uint16Array(w*h*4);
        renderer.readRenderTargetPixels(world,0,0,w,h,data);
        const canvas=document.createElement('canvas');
        canvas.width=w; canvas.height=h;
        const ctx=canvas.getContext('2d'), pixels=ctx.createImageData(w,h);
        const values=new Map(Array.from({length:v.expectedSamples+1},(_,i)=>{
          const x=i/v.expectedSamples;
          return [T.DataUtils.toHalfFloat(x),Math.round(255*x)];
        }));
        for(let y=0;y<h;y++) for(let x=0;x<w;x++) {
          const i=4*(y*w+x), shade=values.get(data[4*((h-1-y)*w+x)]);
          if(shade===undefined) throw Error('Unexpected non-coverage value');
          pixels.data[i]=pixels.data[i+1]=pixels.data[i+2]=shade;
          pixels.data[i+3]=255;
        }
        ctx.putImageData(pixels,0,0);
        coverage=canvas.toDataURL();
      }
      scene.traverse(m=>{ if(m.isMesh) m.geometry.dispose(); });
      sun.shadow.dispose();
      const anchors=v.name==='west-110' ? (await import('/dressing.js')).anchors(sides) : null;
      return {photo,mask,points,walls,anchors,plants,shadows,control,stone,coverage,uncut};
    },{...view,expectedSamples,contours:process.argv.includes('--contours'),groundArgs:sourceGround?groundArgs:null});
    if(stone) for(const [suffix,uri] of [['stone',stone],['coverage',coverage]])
      fs.writeFileSync(path.join(output,view.name+'-dust-devils-'+suffix+'.png'),Buffer.from(uri.split(',')[1],'base64'));
    if(uncut) fs.writeFileSync(path.join(output,view.name+'-uncut.xyz'),Buffer.from(uncut,'base64'));
    if(anchors) fs.writeFileSync(path.join(output,'mesa-dust-devils.txt'),anchors.map(a=>a.join(' ')).join('\n')+'\n');
    if(plants) fs.writeFileSync(path.join(output,view.name+'-source.txt'),plants.map(a=>a.join(' ')).join('\n')+'\n');
    if(shadows) {
      fs.writeFileSync(path.join(output,view.name+'-source-shade.txt'),shadows.map(a=>a.join(' ')).join('\n')+'\n');
      fs.writeFileSync(path.join(output,view.name+'-dust-devils-control.png'),Buffer.from(control.split(',')[1],'base64'));
    }
    if(points) fs.writeFileSync(path.join(output,view.name+'-dust-devils.xyz'),Buffer.from(points,'base64'));
    if(walls) fs.writeFileSync(path.join(output,view.name+'-dust-devils.walls'),Buffer.from(walls,'base64'));
    for(const [suffix,uri] of [['',photo],['-mask',mask]])
      fs.writeFileSync(path.join(output,view.name+'-dust-devils'+suffix+'.png'),Buffer.from(uri.split(',')[1],'base64'));
    console.log(view.name);
  }
} finally { await browser.close(); }
