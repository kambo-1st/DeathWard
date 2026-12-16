import fs from 'node:fs';
import path from 'node:path';
import {createRequire} from 'node:module';
import {pathToFileURL,fileURLToPath} from 'node:url';
import assert from 'node:assert/strict';
const {chromium}=createRequire(path.resolve('../test-isaac/package.json'))('playwright');
const build=path.resolve(process.argv[2]);
const browser=await chromium.launch();
const keys=['perch','camp','ford','span','dust','pursuit','landing','rail-yard','northwest','guardian'];
try {
 const page=await browser.newPage({viewport:{width:1290,height:800}});
 const failures=[];
 page.on('pageerror',e=>failures.push(e.message));
 for(const [tag,file] of [['windows',build+'/Review.html'],['linux','build/waypoint/Review.html'],['repo','docs/reports/dust-devils/review.html']]){
  for(const width of [1290,390]) {
   await page.setViewportSize({width,height:800});
   await page.goto(pathToFileURL(path.resolve(file)).href);
   let count=0;
   for(let n=0;n<10;n++){
    await page.locator('#shot').evaluate(el=>el.decode());
    const row=await page.evaluate(()=>({
     area:document.querySelector('[aria-current=true]').textContent,
     windows:document.querySelector('#powershell').textContent,
     linux:document.querySelector('#linux').textContent,
     cmd:document.querySelector('#preview-title').textContent.split(' ·')[0],
     links:[...document.querySelectorAll('a')].map(a=>a.href),
     fit:document.documentElement.scrollWidth<=innerWidth}));
    assert(row.windows.includes('E:\\Roughshod\\canyon-transfer\\waypoint'),row.windows);
    assert.equal(row.linux,'python3 scripts/canyon-review.py --step '+(n+1)+' --root build/waypoint');
    assert(fs.existsSync(path.join(build,row.cmd)),row.cmd);
    for(const link of row.links) {
     const actual=fileURLToPath(link);
     assert(fs.existsSync(actual),link);
     count++;
    }
    assert(row.fit,JSON.stringify(row));
    await page.selectOption('#status',{label:'Needs changes'});
    await page.fill('#notes','Automated test '+n);
    await page.click('#next');
   }
   assert.equal(await page.inputValue('#notes'),'Automated test 0');
   const [download]=await Promise.all([page.waitForEvent('download'),page.click('#export')]);
   const obj=JSON.parse(fs.readFileSync(await download.path(),'utf8'));
   assert(obj.build==='Waypoint' && obj.notes.length===10 && obj.notes.every((v,n)=>v.notes==='Automated test '+n && v.status==='Needs changes' && v.checkpoint===(n===6?'--landing':'--site '+keys[n])));
   console.log('PASS',tag,width,'10 pages, notes export and',count,'links');
  }
 }
 assert(!failures.length,failures.join('\n'));
} finally {await browser.close()}
