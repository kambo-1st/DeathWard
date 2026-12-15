// Take one 256 × 192 crop per pose and renderer. Stack twelve unscaled crops per file.
import {createRequire} from 'node:module';
import path from 'node:path';
import fs from 'node:fs';
import {fileURLToPath} from 'node:url';
import assert from 'node:assert/strict';
const {chromium}=createRequire(path.resolve('../test-isaac/package.json'))('playwright');
const out=path.dirname(fileURLToPath(import.meta.url));
const root=path.resolve(process.argv[2]);
const browser=await chromium.launch();
try {
  const page=await browser.newPage({viewport:{width:1280,height:800},deviceScaleFactor:1});
  for(const build of ['source','before','linux','win']) {
    const dir=path.join(root,build==='source'?'linux':build);
    for(const route of [0,1]) {
      const poses=Array.from({length:12},(_,i)=>(route?'down-3':'up-2')+
        (build==='before'?'':'-right')+'-'+(i+(route?60:3)));
      const files=poses.map(p=>{
        const name=route+'-'+p+(build==='source'?'-source':'')+'.png';
        return 'data:image/png;base64,'+fs.readFileSync(path.join(dir,name)).toString('base64');
      });
      const data=await page.evaluate(async files=>{
        const canvas=document.createElement('canvas');
        canvas.width=256;canvas.height=192*files.length;
        const ctx=canvas.getContext('2d');
        for(const [i,url] of files.entries()){
          const img=new Image();
          img.src=url;
          await img.decode();
          if(img.naturalWidth!==1280||img.naturalHeight!==800)throw Error('Unexpected image size '+url);
          ctx.drawImage(img,512,300,256,192,0,i*192,256,192);
        }
        return canvas.toDataURL('image/webp',1);
      },files);
      assert(data.startsWith('data:image/webp;base64,'));
      const encoded=Buffer.from(data.split(',')[1],'base64');
      assert(encoded.includes('VP8L'),'The comparison needs lossless WebP');
      fs.writeFileSync(path.join(out,[build,route].join('-')+'.webp'),encoded);
    }
    console.log(build,'24 frames');
  }
  fs.copyFileSync(path.join(root,'linux/0-up-2-right-10.png'),path.join(out,'approach.png'));
} finally {await browser.close();}
