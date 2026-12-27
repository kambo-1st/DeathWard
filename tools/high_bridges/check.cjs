const {chromium}=require('playwright'),assert=require('node:assert/strict');
const path=require('node:path'),{pathToFileURL}=require('node:url');
(async()=>{
 const browser=await chromium.launch({headless:true});
 try {
 const page=await browser.newPage({viewport:{width:1440,height:900}});
 const errors=[];
 page.on('pageerror',e=>errors.push(e.message));
 page.on('requestfailed',r=>errors.push(r.url()));
 await page.goto(pathToFileURL(path.resolve(process.argv[2]||path.join(__dirname,'../../docs/reports/high-bridges/Compare.html'))).href);
 async function verify(n,c,ref=null){
    await page.evaluate(()=>Promise.all([...document.querySelectorAll('figure:not([hidden]) img')].map(i=>i.decode())));
    const pairs=await page.locator('figure:not([hidden]) img').evaluateAll(imgs=>imgs.map(im=>[im.getAttribute('src'),im.naturalWidth,im.naturalHeight]));
    const targets=ref==null?[n]:[ref,n];
    assert.deepEqual(pairs,targets.map(i=>['Frames/'+i+'-'+c+'.png',1440,900]));
    assert.equal(await page.locator('#full').getAttribute('href'),'Frames/'+n+'-'+c+'.png');
 }
 await verify(2,'game');
 for(let i=0;i<6;++i){
    await page.locator('nav button').nth(i).click();
    for(let view of ['game','profile','plan']){
        await page.locator('[data-cam='+view+']').click();
        await verify(i,view);
    }
 }
 await page.locator('#pair').click();
 await page.locator('#ref').selectOption('2');
 await verify(5,'plan',2);
 await page.locator('[data-cam=game]').click();
 await verify(5,'game',2);
 await page.locator('#pair').click();
 await page.keyboard.down('Space');
 await verify(0,'game');
 await page.keyboard.up('Space');
 await verify(5,'game');
 await page.keyboard.press('ArrowRight');await verify(0,'game');
 await page.keyboard.press('ArrowDown');await verify(0,'profile');
 for(let width of [1920,1366,1024,800,412,375]){
    await page.setViewportSize({width,height:800});
    assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth),width);
 }
 assert.deepEqual(errors,[]);
 console.log('PASS   18 frames at 1440 × 900, image links, 2-up comparison, hold Space, keyboard controls and 6 viewport widths');
 } finally {await browser.close()}
})().catch(err=>{console.error(err);process.exit(1)});
