// node scripts/canyon-motion-reference.mjs build/deathward_canyon_travel_tests ../test-isaac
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
const rows=execFileSync(executable,['--motion'],{encoding:'utf8'}).trim().split(/\r?\n/);
const {Vector3}=await import(three.href);
trail.generate(42);
const {crossing,rises,shapes}=trail;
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
let routes=0,waypoints=0,drift=0;
for(const row of rows) {
    const [type,...args]=row.split(' ');
    const [x,y,z,h]=args.map(Number);
    if(type==='field') shapes.push({x,z:y,w:z,h});
    if(type==='rise') {
        const a=rises[rise++];
        Object.assign(a,{x,z:y});
        addCover(a,blocks,Vector3);
    }
    if(type==='route') {
        const [name,...numbers]=args;
        const points=[];
        for(let i=0;i<numbers.length;i+=3)points.push(new Vector3(...numbers.slice(i,i+3).map(Number)));
        const [start,end,...actual]=points;
        const expected=trail.route(start,end,blocks);
        assert.equal(actual.length,expected.length,name+' waypoint count');
        let error=0;
        for(const [i,p] of expected.entries())error=Math.max(error,p.distanceTo(actual[i]));
        assert(error<.0002,name+' route error '+error);
        console.log('route',name,actual.length,'maximum error',error);
        drift=Math.max(error,drift);
        ++routes;
        waypoints+=actual.length;
    }
    if(type==='start') {
        const [name,px,py,pz,dx,dz]=args;
        start=new Vector3(+px,+py,+pz);
        delta=new Vector3(+dx,0,+dz);
        group={name,steps:0,error:0};
        metrics.set(name,group);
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
assert.equal(rise,3);
assert.equal(blocks.length,8);
assert.equal(routes,14);
console.log('PASS',routes,'routes,',waypoints,'waypoints, maximum error',drift);
assert.equal(metrics.size,15);
assert(total>700);
for(const {name,steps,error} of metrics.values())console.log(name,steps,'maximum displacement error',error);
assert(max<.0002,'position drift in world units '+max);
console.log('PASS',total,'moves,',metrics.size,'paths, maximum displacement error',max);
