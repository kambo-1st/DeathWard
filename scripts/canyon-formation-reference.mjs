// node scripts/canyon-formation-reference.mjs build/canyon_formation_samples ../test-isaac
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';
const executable=path.resolve(process.argv[2]||'build/canyon_formation_samples');
const root=path.resolve(process.argv[3]||'../test-isaac');
const source=execFileSync('git',['show','ffc1a9f:trail.js'],{cwd:root,encoding:'utf8'});
const three=pathToFileURL(path.join(root,'node_modules/three/build/three.module.js'));
const module=source.replace('from "three"', 'from "' + three.href + '"');
const trail=await import('data:text/javascript;base64,'+Buffer.from(module).toString('base64'));
const seeds=[...Array.from({length:256},(_,i)=>i),0x80000000,0xdeadbeef,0xffffffff];
const rows=execFileSync(executable,[],{input:seeds.join('\n'),encoding:'utf8',maxBuffer:8000000}).trim().split('\n');
let row=0, maxOffset=0, maxRim=0, vertices=0;
for(const seed of seeds) {
  trail.generate(seed);
  for(const s of trail.rooms.filter(r=>r.type==='upper')) {
    const [actualSeed,kind,height,offset,...rim]=rows[row++].split(' ').map(Number);
    assert.equal(actualSeed,seed);
    assert.equal(kind,s.mesaSide??s.kind);
    assert.equal(height,s.height,'height at seed '+seed);
    const parent=trail.rooms[s.parent];
    const lateral=s.mesaSide?0:s.turn?s.z-parent.z:s.x-parent.x;
    maxOffset=Math.max(maxOffset,Math.abs(offset-lateral));
    const expected=s.rim.flat();
    assert.equal(rim.length,expected.length);
    for(let i=0;i<rim.length;i++) {
      maxRim=Math.max(maxRim,Math.abs(rim[i]-expected[i]));
      assert.equal(rim[i],Math.fround(expected[i]),'rim at seed '+seed);
    }
    vertices+=s.rim.length;
    if([0,42,72,255].includes(seed)&&s.mesaSide)
      console.log('seed',seed,kind===-1?'west':'east','height',height);
  }
}
assert.equal(row,5*seeds.length);
assert.equal(rows.length,row);
assert(maxOffset<1e-12);
console.log('PASS',seeds.length,'seeds',row,'formations',vertices,'rim points, max float error',maxRim,'max lateral error',maxOffset);
