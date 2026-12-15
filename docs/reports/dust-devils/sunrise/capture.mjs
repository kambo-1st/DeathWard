// node docs/reports/dust-devils/sunrise/capture.mjs ROOT
// ROOT/{linux,win,before}/{camera,sites,ford} are the actual game captures.
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {createRequire} from 'node:module';
import fs from 'node:fs';
import assert from 'node:assert/strict';
const {chromium}=createRequire(path.resolve('../test-isaac/package.json'))('playwright');
const out=path.dirname(fileURLToPath(import.meta.url));
const root=path.resolve(process.argv[2]);
const browser=await chromium.launch();
const entries=[
  ['sun',345,90],['scrub',310,110],['deck',300,138],['road',300,148],
  ['stairs',294,162],['west',318,129],['chute',290,172],['shade',300,144],
  ['shore-falls',462,76,'ford'],['ford-bank',306,166,'ford'],
  ['camp',243,174,'sites'],['fires',130,88,'sites']
];
try{
 const page=await browser.newPage();
 for(const [name,x,y,mode='camera'] of entries) {
  for(const build of ['before','linux','win',...(mode==='camera'?['source']:[])]) {
   const reference=build==='source';
   const suffix=reference?(['road','shade'].includes(name)?'-source-under':'-source'):mode==='camera'?'-roughshod':'';
   const dir=reference?'linux':build;
   const input=path.join(root,dir,mode,name+suffix+'.png');
   const data=await page.evaluate(async ({url,x,y})=>{
    const img=new Image();
    img.src=url;
    await img.decode();
    if(img.naturalWidth!==1280||img.naturalHeight!==800)throw Error('Expecting 1280 × 800');
    const canvas=document.createElement('canvas');
    canvas.width=704;canvas.height=432;
    const context=canvas.getContext('2d',{willReadFrequently:true});
    context.drawImage(img,x,y,704,432,0,0,704,432);
    const original=context.getImageData(0,0,704,432).data;
    const result=canvas.toDataURL('image/webp',1);
    img.src=result;
    await img.decode();
    context.clearRect(0,0,704,432);
    context.drawImage(img,0,0);
    const decoded=context.getImageData(0,0,704,432).data;
    if(!original.every((v,i)=>v===decoded[i]))throw Error('Pixel mismatch');
    return result;
   },{url:'data:image/png;base64,'+fs.readFileSync(input).toString('base64'),x,y});
   const bytes=Buffer.from(data.split(',')[1],'base64');
   assert(bytes.includes('VP8L'));
   fs.writeFileSync(path.join(out,name+'-'+build+'.webp'),bytes);
   console.log('PASS',name,build,x,y,'704 432');
  }
 }
}finally{await browser.close()}
