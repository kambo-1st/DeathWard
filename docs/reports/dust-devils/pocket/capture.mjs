// Record 1:1 regions of the native and CSS screenshots for the offline viewer.
import {createRequire} from 'node:module';
import path from 'node:path';
import {pathToFileURL,fileURLToPath} from 'node:url';
import {copyFile} from 'node:fs/promises';

const {chromium}=createRequire(path.resolve('../test-isaac/package.json'))('playwright');
const root=path.resolve(process.argv[2]);
const report=fileURLToPath(new URL('.',import.meta.url));
const browser=await chromium.launch();
try {
  const page=await browser.newPage({viewport:{width:640,height:480},deviceScaleFactor:1});
  await page.setContent('<style>body{margin:0;overflow:hidden}</style><img alt="">');
  for(const os of (process.argv.length>3 ? process.argv.slice(3) : ['win','linux'])) {
    for(const [scene,width,height] of [
      ['loaded-640',640,480],['loaded-minimum',330,138],['loaded-1024',330,138],
      ['loaded-1280',390,156],['loaded-1920',470,188],['hit',390,156],['cooldown',390,156]
    ]) {
      for(const version of ['after','before','source']) {
        if(scene==='hit' && version==='source' || scene==='loaded-minimum' && version==='before')continue;
        const file=path.join(root,(version==='before'?'before':'after')+'-'+os,
                             'hud-'+scene+(version==='source'?'-source':'')+'.png');
        const target=path.join(report,os+'-'+scene+'-'+version+'.png');
        if(scene==='loaded-640') {
          await copyFile(file,target);
        } else {
          await page.goto(pathToFileURL(file).href);
          await page.evaluate(async () => {
            const img=document.images[0];
            await img.decode();
            document.body.replaceChildren(img);
            document.body.style='margin:0;display:block;overflow:hidden';
            img.style='display:block;width:auto;height:auto;max-width:none;max-height:none;margin:0';
          });
          await page.screenshot({path:target,clip:{x:0,y:0,width,height}});
        }
      }
    }
  }
} finally { await browser.close(); }
