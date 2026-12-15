// node scripts/canyon-visibility-reference.mjs ../test-isaac
// Retain the materials used for each crossing before Three batches the boxes.
// The game still constructs the scene, moves its camera and decides when to fade.
import assert from 'node:assert/strict';
import path from 'node:path';
import {inspectSource} from './canyon-source-review.mjs';

const root=path.resolve(process.argv[2]||'../test-isaac');
const hook=`
import {rises as views} from './trail.js';
window.review={
  ready:()=>sand.image?.width>0,
  boot(){muted=true;start();mode='paused';ring.visible=false;},
  readings(){
    const at=(x,z)=>[x+crossing.x,z+crossing.z];
    const sites=[['west',...at(-mesaOffset,-9)],['road',...at(-.6,-2)],
      ['deck',...at(0,0)],['chute',...at(mesaOffset,9)],['shade',...at(2,-5)],
      ...views.map((v,i)=>['rise'+i,v.x+(v.turn?11:0),v.z+(v.turn?0:11)])];
    return sites.map(([name,x,z])=>{
      const y=name==='deck'?bridgeY(x,z):elevation(x,z);
      P.set(x,y,z);
      framing.set(x,y+.85,z);
      level=cell(x,z)?.index??0;
      frame(lastFrame);
      const state=materials=>[materials.length,...new Set(materials.map(m=>[m.opacity,m.transparent,m.depthWrite].join('/')))];
      const ramps=Object.fromEntries(Object.entries(window.approaches).map(([id,list])=>[id,state(list)]));
      return {name,y,deck:state(spanMaterials),ramps};
    });
  }
};`;
function observe(files) {
  let main='window.approaches={};\n'+files.get('/main.js');
  const insert=(where,what)=>{
    assert.equal(main.split(where).length,2,where);
    main=main.replace(where,what+where);
  };
  insert('    }\n    if (side < 0) {\n      cyl(top, oak, -5.3',`
      const parts=window.approaches[slide?'chute':'west']=[];
      stairs.traverse(o=>{if(o.isMesh)parts.push(o.material)});
`);
  insert('  const steps = 16;', '  const prior=g.children.length;\n');
  insert('}\nlet spanMaterials = [];',`
  window.approaches['lookout'+a.kind]=g.children.slice(prior)
    .filter(o=>o.isMesh&&o.geometry===cube).map(o=>o.material);
`);
  files.set('/main.js',main);
}
await inspectSource(root,hook,async page=>{
  const rows=await page.evaluate(()=>window.review.readings());
  assert.equal(rows.length,8);
  console.log('Dust Devils ffc1a9f, seed 42. Each material state is opacity / transparent / depthWrite.');
  for(const {name,y,deck,ramps} of rows){
    const under=name==='road'||name==='shade';
    assert(deck[0]>0);
    assert.deepEqual(deck.slice(1),[under?'0.19/true/false':'1/false/true']);
    assert.equal(Object.keys(ramps).length,5);
    for(const [id,[count,...states]] of Object.entries(ramps)){
      assert(count>0,id);
      assert.deepEqual(states,['1/false/true'],name+' '+id);
    }
    console.log(name,y,deck[1],JSON.stringify(ramps));
  }
  console.log('PASS',rows.length,'views, all five stair and chute groups opaque');
},42,{width:1280,height:800},observe);
