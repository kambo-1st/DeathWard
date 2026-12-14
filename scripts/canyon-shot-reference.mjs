// Re-render the source game cue. Requires the sibling checkout and its
// Playwright Chromium. No browser, JS, or sibling tree is used at runtime.
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {createRequire} from 'node:module';
import fs from 'node:fs';
import path from 'node:path';
import {fileURLToPath} from 'node:url';

const base=path.resolve(path.dirname(fileURLToPath(import.meta.url)),'..');
const root=path.resolve(process.argv[2]||path.join(base,'../test-isaac'));
const out=path.join(base,'assets/audio');
const write=process.argv[3]==='--write';
assert(write||!process.argv[3],'usage: node scripts/canyon-shot-reference.mjs ../test-isaac [--write]');
const revision='ffc1a9f47f9fe37650a531d46defe373f3f12757';
const main=execFileSync('git',['show',revision+':main.js'],{cwd:root,encoding:'utf8'});
const start=main.indexOf('function tone('),stop=main.indexOf('function soundIcon()',start);
assert(start>0&&stop>start);
const tone=main.slice(start,stop);
const block=main.slice(main.indexOf('if (cool <= 0 && (nearest || manual.length() || down))'));
const invocation=block.slice(0,block.indexOf('for (let i = 0; i < count; i++)')).match(/tone\([^;]+\);/g);
assert.deepEqual(invocation,['tone(270, 0.11, "sawtooth", 42, 0.037);']);
const {chromium}=createRequire(path.join(root,'package.json'))('playwright');
const browser=await chromium.launch();
try {
    const page=await browser.newPage();
    console.log(revision,'Chromium',browser.version(),invocation[0]);
    for(const rate of [44100,48000]) {
        const frames=rate*11/100;
        // Leave an extra render block after stop() and check for a silent tail.
        const samples=await page.evaluate(async ({rate,frames,tone,call})=>{
            const context=new OfflineAudioContext(1,frames+256,rate);
            new Function('audio','muted',tone+'\n'+call)(context,false);
            const rendered=await context.startRendering();
            return Array.from(rendered.getChannelData(0));
        },{rate,frames,tone,call:invocation[0]});
        assert(samples.length===frames+256 && samples.slice(frames).every(x=>x===0));
        const data=Buffer.alloc(frames*4);
        for(let i=0;i<frames;++i) {
            assert(Number.isFinite(samples[i]) && Math.abs(samples[i])<.06);
            data.writeFloatLE(samples[i],i*4);
        }
        const file=path.join(out,'canyon-shot-'+rate+'.f32');
        if(write)fs.writeFileSync(file,data);
        const stored=fs.readFileSync(file);
        assert.equal(stored.length,data.length);
        const error=Math.max(...samples.slice(0,frames).map((x,i)=>Math.abs(x-stored.readFloatLE(i*4))));
        console.log('rate',rate,'frames',frames,'peak',Math.max(...samples.map(Math.abs)),
                    'max absolute error',error,'SHA256',createHash('sha256').update(data).digest('hex'));
        assert(data.equals(stored),'Source PCM differs. Inspect the browser revision before regenerating.');
    }
} finally {await browser.close();}
