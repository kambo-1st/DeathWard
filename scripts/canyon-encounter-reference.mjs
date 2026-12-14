// node scripts/canyon-encounter-reference.mjs build/deathward_gds_tests ../test-isaac
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';

const executable=path.resolve(process.argv[2]||'build/deathward_gds_tests');
const root=path.resolve(process.argv[3]||'../test-isaac');
const original=name=>execFileSync('git',['show','ffc1a9f:'+name],{cwd:root,encoding:'utf8'});
const three=pathToFileURL(path.join(root,'node_modules/three/build/three.module.js'));
const module=original('trail.js').replace('from "three"', 'from "' + three.href + '"');
const trail=await import('data:text/javascript;base64,'+Buffer.from(module).toString('base64'));
const main=original('main.js');
const fragment=(start,end)=>{
  const a=main.indexOf(start),b=main.indexOf(end,a);
  assert(a>=0 && b>a);
  return main.slice(a,b);
};
// Use the donor's actual populate(), lookout cover sites and trail.js collision
// functions. Presentation-only Three objects have no effect on the positions.
const makePopulation=new Function('rooms','constrain','elevation','traversable','V',`
    const packs=[],blocks=[],last=15,pi=Math.PI,room={},dangerGeo={},dangerMat={};
    const T={Mesh:class {rotation={};position={};}};
    const cowboy=()=>({p:{position:new V(),rotation:{},scale:{setScalar(){}},add(){}}});
    const range=()=>1,glow=()=>({});
    ${fragment('function populate(level)', 'const haze =')}
    return a=>{
        if(!a.mesaSide){
            const stone=a.kind===9,h=a.height;
            ${fragment('const coverSites =','    shadow(top, x, z, 3.5);')}
            }
        }
        populate(a.index);
        return packs.at(-1).members.map(e=>e.p.position);
    };
`);
const {Vector3}=await import(three.href);
const seeds=[...Array.from({length:256},(_,i)=>i),0x80000000,0xdeadbeef,0xffffffff];
const rows=execFileSync(executable,['--canyon-slots'],{input:seeds.join('\n'),encoding:'utf8',maxBuffer:8000000}).trim().split('\n');
let i=0,maximum=0;
for(const seed of seeds) {
    trail.generate(seed);
    const population=makePopulation(trail.rooms,trail.constrain,trail.elevation,trail.traversable,Vector3);
    for(const s of trail.rooms.filter(r=>r.type==='upper')) {
        const points=population(s);
        for(const [slot,p] of points.entries()) {
            const [sample,level,index,x,y,z]=rows[i++].split(' ').map(Number);
            assert.deepEqual([sample,level,index],[seed,s.index,slot]);
            const error=Math.max(Math.abs(x-p.x+s.x),Math.abs(y-p.y),Math.abs(z-p.z+s.z));
            maximum=Math.max(maximum,error);
            assert(error<.00003,JSON.stringify({seed,level,slot,error,x,y,z,expected:[p.x-s.x,p.y,p.z-s.z]}));
        }
        if(seed===42)console.log(s.name,points.map(p=>[p.x-s.x,p.z-s.z]));
    }
}
assert.equal(rows.length,i);
console.log('PASS',seeds.length,'seeds',i,'authored positions, max world coordinate error',maximum);
