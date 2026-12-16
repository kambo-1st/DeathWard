// Load the donor's full game at a fixed revision without touching its worktree.
// Only the module URLs, cosmetic seed, animation clock and review hooks change.
import path from 'node:path';
import fs from 'node:fs';
import {createRequire} from 'node:module';
import {execFileSync} from 'node:child_process';

export async function inspectSource(root,hook,inspect,seed=42,viewport={width:1280,height:800},observe=undefined) {
  const {chromium}=createRequire(path.join(root,'package.json'))('playwright');
  const source=(file,encoding='utf8')=>execFileSync('git',['show','ffc1a9f:'+file],
      {cwd:root,encoding,maxBuffer:16000000});
  const files=new Map();
  for(const name of ['three.module.js','three.core.js'])
    files.set('/'+name,fs.readFileSync(path.join(root,'node_modules/three/build',name)));
  for(const name of ['atlas','trail','frontier','atmosphere','canyon'])
    files.set('/'+name+'.js',source(name+'.js'));
  files.set('/index.html',source('index.html').replace('<head>','<head><script type="importmap">{"imports":{"three":"/three.module.js"}}</script>'));
  files.set('/sand.png',source('public/sand.png',null));
  for(const name of ['bar.ttf','rye.ttf','sunset.png']) files.set('/public/'+name,source('public/'+name,null));
  files.set('/main.js','const requestAnimationFrame=()=>{};\n'+source('main.js')
     .replace('import sandURL from "./public/sand.png?inline";','const sandURL="/sand.png";')+'\n'+hook);
  if(observe)observe(files);
  const native=process.argv.includes('--chrome');
  if(native&&process.argv.includes('--vulkan')) throw new Error('Choose a single browser backend');
  const args=native?['--enable-gpu']:['--enable-unsafe-swiftshader'];
  // Compare SVG rasterizers in the same Chrome build, leaving WebGL enabled.
  if(process.argv.includes('--cpu-raster')) {
    if(!native)throw new Error('--cpu-raster requires --chrome');
    args.push('--disable-gpu-rasterization');
  }
  if(process.argv.includes('--vulkan'))args.push('--ignore-gpu-blocklist','--use-gl=angle','--use-angle=vulkan');
  const browser=await chromium.launch({args,...(native?{channel:'chrome'}:{})});
  try {
    const page=await browser.newPage({viewport});
    page.on('pageerror',e=>console.error('Donor',e.message));
    page.on('console',m=>{if(m.type()==='error') console.error(m.text());});
    await page.route('**/*',route=>{
      const url=new URL(route.request().url());
      if(url.hostname!=='review.local'||!files.has(url.pathname))return route.abort();
      const contentType=url.pathname.endsWith('.html')?'text/html':url.pathname.endsWith('.png')?'image/png':url.pathname.endsWith('.ttf')?'font/ttf':'text/javascript';
      return route.fulfill({contentType,body:files.get(url.pathname)});
    });
    await page.addInitScript(s=>{
      Math.random=()=>{
        let n=s=(s+0x6d2b79f5)>>>0;
        n=Math.imul(n^(n>>>15),n|1);
        n^=n+Math.imul(n^(n>>>7),n|61);
        return ((n^(n>>>14))>>>0)/4294967296;
      };
    },seed);
    await page.goto('http://review.local/index.html?seed='+seed);
    await page.waitForFunction(()=>window.review?.ready(),null,{timeout:30000,polling:50});
    if(native) {
      const session=await browser.newBrowserCDPSession();
      const {gpu}=await session.send('SystemInfo.getInfo');
      console.log('Chrome',browser.version(),gpu.auxAttributes.glRenderer,
                  'rasterization',gpu.featureStatus.rasterization,'compositing',gpu.featureStatus.gpu_compositing);
      await session.detach();
    }
    await page.evaluate(()=>window.review.boot());
    return await inspect(page);
  } finally {await browser.close();}
}
export function png(file,uri) {
  fs.writeFileSync(file,Buffer.from(uri.split(',')[1],'base64'));
}
