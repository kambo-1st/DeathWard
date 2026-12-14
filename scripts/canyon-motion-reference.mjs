// node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac [--ford]
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {execFileSync} from 'node:child_process';
import assert from 'node:assert/strict';

const executable=path.resolve(process.argv[2]||'build/deathward_canyon_travel_tests');
const root=path.resolve(process.argv[3]||'../test-isaac');
const original=name=>execFileSync('git',['show','ffc1a9f:'+name],{cwd:root,encoding:'utf8'});
const three=pathToFileURL(path.join(root,'node_modules/three/build/three.module.js'));
const module=original('trail.js').replace('from "three"', 'from "' + three.href + '"');
const trail=await import('data:text/javascript;base64,'+Buffer.from(module+'\nexport { shapes };').toString('base64'));
const main=original('main.js');
const fragment=(start,end)=>{
  const a=main.indexOf(start),b=main.indexOf(end,a);
  assert(a>=0 && b>a);
  return main.slice(a,b);
};

// Supply the selected Roughshod dimensions and origins, while retaining the
// source rims, gradients, collision tests, block offsets and step integrator.
const ford=process.argv.includes('--ford');
const rows=execFileSync(executable,[ford?'--ford-motion':'--motion'],
    {encoding:'utf8',maxBuffer:16*1024*1024}).trim().split(/\r?\n/);
const {Vector3}=await import(three.href);
trail.generate(42);
const {crossing,rises,shapes}=trail;
const profiles=new Map(rises.map(a=>[a.kind,a]));
crossing.x=crossing.z=0;
for(const [i,s] of crossing.sides.entries())Object.assign(s,{x:i?15:-15,z:0});
shapes.length=0;
const blocks=[];
const addCover=new Function('a','blocks','V',`
    const stone=a.kind===9,h=a.height;
    ${fragment('const coverSites =','    shadow(top, x, z, 3.5);')}
    }
`);
const move=new Function('V','stepFloor','constrain','blocks',
    fragment('function moveGround(', 'function update(dt)')+'\nreturn moveGround;'
)(Vector3,trail.stepFloor,trail.constrain,blocks);
let start,delta,group,total=0,max=0,rise=0;
const metrics=new Map();
let site='',samples=0,wet=0,sites=0;
for(const row of rows) {
    const [type,...args]=row.split(' ');
    const [x,y,z,h]=args.map(Number);
    if(type==='ford') {
        site=args[0]+'/';
        shapes.length=blocks.length=rises.length=0;
        ++sites;
    }
    if(type==='field') shapes.push({x,z:y,w:z,h});
    if(type==='rise') {
        const a=ford?profiles.get(z):rises[rise++];
        if(ford)rises.push(a);
        Object.assign(a,{x,z:y});
        addCover(a,blocks,Vector3);
    }
    if(type==='water') {
        // Use the exact same world-space float coordinates as the native
        // probe. The reference classifies each point with trail.js inside().
        const mask=args[2];
        let i=0;
        for(let v=-18;v<=18;++v)for(let u=-67;u<=67;++u) {
            const px=Math.fround(x+u*.25),pz=Math.fround(y+v*.25);
            const blocked=!trail.inside(px,pz);
            assert.equal(mask[i++],blocked?'1':'0',site+' water at '+px+','+pz);
            if(v===0)assert.equal(blocked,Math.abs(u*.25)>2.08,site+' crossing at midstream');
            wet+=Number(blocked);
            ++samples;
        }
        assert.equal(i,mask.length);
    }
    if(type==='start') {
        const [name,px,py,pz,dx,dz]=args;
        start=new Vector3(+px,+py,+pz);
        delta=new Vector3(+dx,0,+dz);
        group={name,steps:0,error:0};
        metrics.set(site+name,group);
    }
    if(type==='step') {
        move(start,delta,1);
        const error=start.distanceTo(new Vector3(x,y,z));
        max=Math.max(max,error);
        group.error=Math.max(group.error,error);
        ++total;
        ++group.steps;
    }
}
if(ford) {
    assert.equal(sites,32);
    assert.equal(samples,sites*135*37);
    assert.equal(metrics.size,sites*6);
    assert.equal(total,sites*400);
    assert(wet>0 && wet<samples);
    console.log('PASS',sites,'bridges,',samples,'water samples,',wet,'blocked,',samples-wet,'walkable');
    for(const [name,group] of metrics)if(group.error===max)console.log(name,'maximum displacement error',max);
} else {
    assert.equal(rise,3);
    assert.equal(blocks.length,8);
    assert.equal(metrics.size,15);
    assert(total>700);
    for(const {name,steps,error} of metrics.values())console.log(name,steps,'maximum displacement error',error);
}
assert(max<.0002,'position drift in world units '+max);
console.log('PASS',total,'moves,',metrics.size,'paths, maximum displacement error',max);
