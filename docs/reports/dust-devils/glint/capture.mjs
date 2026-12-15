// node docs/reports/dust-devils/glint/capture.mjs ROOT
// ROOT/before also contains the pinned Dust Devils source captures.
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {createRequire} from 'node:module';
import fs from 'node:fs';
import assert from 'node:assert/strict';
const {chromium}=createRequire(path.resolve('../test-isaac/package.json'))('playwright');
const out=path.dirname(fileURLToPath(import.meta.url));
const root=path.resolve(process.argv[2]);
const entries=[
  ["road", "camera", 320, 190],
  ["stairs", "camera", 320, 190],
  ["scrub", "camera", 320, 190],
  ["buffalo", "actors", 477, 190],
  ["buffalo-deck", "wildlife", 430, 255],
  ["honeybee", "actors", 477, 190],
  ["bumblebee-camp", "wildlife", 477, 190],
  ["bumblebee-step", "wildlife", 241, 190],
  ["bee-near", "firelight", 489, 206],
  ["bee-track", "visibility", 489, 221]
];
// Camera and cast both have a "stairs" frame with different subjects.
const [header,...data]=fs.readFileSync(path.join(out,'contrast.tsv'),'utf8').trimEnd().split('\n');
const columns=header.split('\t');
const rows=data.map(line=>line.split('\t'));
const readings=JSON.parse(fs.readFileSync(path.join(out,'readings.js'),'utf8').split(' = ')[1].trim().slice(0,-1));
for(const [name,mode] of entries) {
 const matches=rows.filter(([group,view])=>group===mode && view===name);
 assert.equal(matches.length,1);
 for(const build of ['before','linux','win','source']) {
  const gap=Number(matches[0][columns.indexOf(build+'_gap')]);
  assert(Math.abs(readings[name][build]-gap)<.00501,mode+'/'+name+' '+build);
 }
}
const browser=await chromium.launch();
try{
 const page=await browser.newPage();
 for(const [name,mode,x,y] of entries) {
  for(const build of ['before','linux','win','source']) {
   const reference=build==='source';
   const dir=reference?'before':build;
   const under=path.join(root,dir,mode,name+'-source-under.png');
   const input=reference && fs.existsSync(under)?under:
      path.join(root,dir,mode,name+(reference?'-source':'-roughshod')+'.png');
   const data=await page.evaluate(async ({url,x,y})=>{
    const img=new Image();
    img.src=url;
    await img.decode();
    if(img.naturalWidth!==1280||img.naturalHeight!==800)throw Error('Expecting 1280 × 800');
    const canvas=document.createElement('canvas');
    canvas.width=640;canvas.height=400;
    const context=canvas.getContext('2d',{willReadFrequently:true});
    context.drawImage(img,x,y,640,400,0,0,640,400);
    const original=context.getImageData(0,0,640,400).data;
    const result=canvas.toDataURL('image/webp',1);
    img.src=result;
    await img.decode();
    context.clearRect(0,0,640,400);
    context.drawImage(img,0,0);
    const decoded=context.getImageData(0,0,640,400).data;
    if(!original.every((v,i)=>v===decoded[i]))throw Error('Pixel mismatch');
    return result;
   },{url:'data:image/png;base64,'+fs.readFileSync(input).toString('base64'),x,y});
   const bytes=Buffer.from(data.split(',')[1],'base64');
   assert(bytes.includes('VP8L'));
   fs.writeFileSync(path.join(out,name+'-'+build+'.webp'),bytes);
   console.log('PASS',name,build,x,y,'640 400');
  }
 }
}finally{await browser.close()}
