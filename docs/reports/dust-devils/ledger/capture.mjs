// Native-size browser captures of the same regions of the exported PNGs.
import {createRequire} from 'node:module';
import path from 'node:path';
import {fileURLToPath,pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const {chromium}=createRequire(path.resolve('../test-isaac/package.json'))('playwright');
const out=path.dirname(fileURLToPath(import.meta.url));
const root=path.resolve(process.argv[2]);
const browser=await chromium.launch();
try {
  const page=await browser.newPage({viewport:{width:720,height:496},deviceScaleFactor:1});
  // The white and charcoal swatches in the viewer sit behind these
  // unscaled captures so a translucent export changes with the backing.
  for(const [name,x,y,legend] of [['west',744,736],['wide',1940,1220],['key',690,246],['bend',896,629],['key',2797,0,true]]) {
    if(legend)await page.setViewportSize({width:375,height:1260});
    for(const [tag,dir,suffix] of [['before','before','key'],['source','linux','key-source'],
                                 ['linux','linux','key'],['win','win','key']]) {
      if(legend && tag!=='linux')continue;
      const url=pathToFileURL(path.join(root,dir,name+'-'+suffix+'.png')).href;
      await page.goto(url);
      await page.evaluate(async ({x,y})=>{
        const img=document.images[0];
        await img.decode();
        document.documentElement.style.cssText='background:transparent;overflow:hidden';
        document.body.style.cssText='margin:0;background:transparent';
        img.style.cssText='position:absolute;max-width:none;max-height:none;left:-'+x+'px;top:-'+y+
            'px;width:3172px;height:1984px;background:transparent';
      },{x,y});
      const box=await page.locator('img').boundingBox();
      assert.deepEqual(box,{x:-x,y:-y||0,width:3172,height:1984});
      await page.screenshot({path:path.join(out,legend?'legend.png':name+'-'+tag+'.png'),omitBackground:true});
    }
    console.log(name,x,y);
  }
} finally {
  await browser.close();
}
