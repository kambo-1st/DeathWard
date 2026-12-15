// Test the original image sizing on its own. The full route comparisons
// retain all the filters, vignette, terrain, pins and controls.
import fs from 'node:fs';
import {execFileSync} from 'node:child_process';
import path from 'node:path';
import {createRequire} from 'node:module';
import assert from 'node:assert/strict';

const cwd=path.resolve(process.argv[3] || '../test-isaac');
const dir=path.resolve(process.argv[2]);
const {chromium}=createRequire(path.join(cwd,'package.json'))('playwright');
const source=execFileSync('git',['show','ffc1a9f:index.html'],{cwd,encoding:'utf8'});
const html=source.slice(source.indexOf('<style>'),source.indexOf('</style>')+8)
    +'<style>html,body,#atlas,#valley{background:transparent!important}'
    +'#valley:after{display:none!important} #landscape{filter:none}</style>'
    +source.slice(source.indexOf('<section id="atlas"'),source.indexOf('<aside id="log"'))
        .replace(' hidden','')+'</section>';
const browser=await chromium.launch({args:['--enable-unsafe-swiftshader']});
const rows=[];
try {
    const page=await browser.newPage();
    await page.setContent(html);
    const data=fs.readFileSync(path.join(dir,'land.png')).toString('base64');
    await page.evaluate(async src=>{
        const img=document.querySelector('#landscape');
        img.src='data:image/png;base64,'+src;
        await img.decode();
    },data);
    for(const width of [640,700,745,760,770,786,790,791,792,793,794,795,800,860,900,930,
                        958,975,980,990,1000,1010,1024,1060,1120,1180,1240,1279,1280,1368,1920]) {
        const height=Math.ceil(width*.75);
        await page.setViewportSize({width,height});
        const [x,y,w,h]=await page.evaluate(()=>{
            const b=document.querySelector('#landscape').getBoundingClientRect();
            return [b.x,b.y,b.width,b.height];
        });
        assert.equal(w,width);
        rows.push([width,height,x,y,w,h].join(' '));
        const clip={x:Math.floor(width*.5)-96,y:Math.floor(height*.5)-65,width:192,height:130};
        await page.screenshot({path:path.join(dir,'survey-'+width+'.png'),clip,omitBackground:true});
    }
    fs.writeFileSync(path.join(dir,'survey.log'),rows.join('\n')+'\n');
} finally {await browser.close();}
