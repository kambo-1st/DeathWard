// Keep the same unscaled 544 × 288 window on every 1280 × 800 game capture.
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
  const page=await browser.newPage({viewport:{width:1280,height:800},deviceScaleFactor:1});
  for(const build of ['before','linux','win']) {
    const dir=path.join(root,build==='before'?'before':build+'-moments/canyon-play-42');
    if(build==='linux')fs.copyFileSync(path.join(dir,'floor-1-boss.png'),path.join(out,'guardian.png'));
    for(const frame of [0,10,20,21,35,65,'10-helpers','35-helpers']) {
      if(build==='before' && String(frame).includes('helpers'))continue;
      const input=path.join(dir,'floor-1-volley-'+frame+'.png');
      await page.goto(pathToFileURL(input).href);
      await page.evaluate(async ()=>{
        const img=document.images[0];
        await img.decode();
        img.style.cssText='position:absolute;inset:0;max-width:none;max-height:none';
      });
      assert.deepEqual(await page.locator('img').boundingBox(),{x:0,y:0,width:1280,height:800});
      await page.screenshot({path:path.join(out,build+'-'+frame+'.png'),clip:{x:520,y:198,width:544,height:288}});
    }
    console.log(build,'captures ready');
  }
} finally {await browser.close();}
