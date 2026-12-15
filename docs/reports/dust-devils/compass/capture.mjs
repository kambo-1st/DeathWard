// Save the original small screenshots and unscaled lower HUDs at desktop size.
import {createRequire} from 'node:module';
import path from 'node:path';
import fs from 'node:fs';
import {fileURLToPath,pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const {chromium}=createRequire(path.resolve('../test-isaac/package.json'))('playwright');
const out=path.dirname(fileURLToPath(import.meta.url));
const root=path.resolve(process.argv[2]);
const browser=await chromium.launch();
try {
  const page=await browser.newPage({deviceScaleFactor:1});
  for(const [name,width,height] of [['full-640',640,480],['loaded-640',640,480],
      ['loaded-1024',1024,768],['damaged',1280,800]]) {
    await page.setViewportSize({width,height});
    for(const tag of ['linux','win','source','before']) {
      if(name.startsWith('loaded-') && tag==='before')continue;
      const source=tag==='source';
      const input=path.join(root,source?'linux':tag,'hud-'+name+(source?'-source':'')+'.png');
      const output=path.join(out,name+'-'+tag+'.png');
      if(width===640) {
        fs.copyFileSync(input,output);
        continue;
      }
      await page.goto(pathToFileURL(input).href);
      await page.evaluate(async ()=>{
        const img=document.images[0];
        await img.decode();
        img.style.cssText='position:absolute;inset:0;max-width:none;max-height:none';
      });
      assert.deepEqual(await page.locator('img').boundingBox(),{x:0,y:0,width,height});
      await page.screenshot({path:output,clip:{x:0,y:height-168,width,height:168}});
    }
    console.log(name,width,height);
  }
} finally {await browser.close();}
