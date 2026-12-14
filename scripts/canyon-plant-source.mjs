import path from 'node:path';
import fs from 'node:fs';
import {inspectSource} from './canyon-source-review.mjs';

// Observe the actual unresized game. Do not change the order of its random
// draws or substitute the Roughshod graph, cameras or occupancy checks.
const out=path.resolve(process.argv[2]??'build/brush-witness');
const root=path.resolve(process.argv[3]??'../test-isaac');
const seed=Number(process.argv[4]??42);
fs.mkdirSync(out,{recursive:true});
const hook=`
window.review={
  ready:()=>sand.image?.width>0,
  boot(){muted=true;start();mode='paused';},
  read(){
    const camp=rooms[0];
    return {seed:window.runSeed,home:[camp.x-crossing.x,camp.z-crossing.z],
      crossing:[crossing.south.index,crossing.north.index],
      centres:rooms.map(o=>[o.index,o.x-crossing.x,o.z-crossing.z,o.type]),
      points:window.roots};
  }
}`;
const observe=files=>{
  let code=files.get('/canyon.js');
  const insert=(key,text)=>{
    if(code.split(key).length!==2)throw Error(key);
    code=code.replace(key,text);
  };
  insert('const random = Math.random,',`
    window.roots=[];
    let owner;
    function trace(kind,zone,x,z,size){
      window.roots.push([owner.index,kind,zone,owner.x-crossing.x+x,owner.z-crossing.z+z,size]);
    }
    const random = Math.random,`);
  insert('  thicket(g, node, shadow);','  window.runSeed=runSeed;owner=node; thicket(g, node, shadow);');
  insert('function scrub(g, x, y, z, size, tree) {',
    'function scrub(g, x, y, z, size, tree) {trace(tree?4:2,y===0?1:y<3?2:3,x,z,3.46*size);');
  insert('for (let j = 0; j < 7; j++) {','trace(1,0,x,z,1); for (let j = 0; j < 7; j++) {');
  insert('    cactus(g, sign * (rx - 0.65), z, 0.63 + random() * 0.3);',`
    const size=.63+random()*.3;
    trace(3,0,sign*(rx-.65),z,size*2.1);
    cactus(g,sign*(rx-.65),z,size);`);
  files.set('/canyon.js',code);
};
await inspectSource(root,hook,async page=>{
  const data=await page.evaluate(()=>window.review.read());
  console.log(data.home,data.crossing,data.points.length);
  fs.writeFileSync(path.join(out,'reference-'+seed+'.json'),JSON.stringify(data)+'\n');
},seed,undefined,observe);
