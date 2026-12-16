// Match the source actor and camera on the actual seed 42 crossing.
import path from 'node:path';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {inspectSource,png} from './canyon-source-review.mjs';
import {fittedSurvey} from './canyon-survey-reference.mjs';

const input=path.resolve(process.argv[2]||'build/actors');
const noContact=process.argv.includes('--no-contact');
const fitBasin=process.argv.includes('--fit-basin');
const out=fitBasin?path.join(input,'survey'):noContact?path.join(input,'no-contact'):input;
if(fitBasin) {
  assert.ok(!noContact && !['--camp-control','--lamp-control','--lanterns'].some(k=>process.argv.includes(k)),
            'Use one control at a time');
  fs.mkdirSync(out,{recursive:true});
}

// Keep the full donor game, including its original lighting, scenery and
// actor poses. Change only the basin against which the actors are seen.
// The second module owns a private survey so the donor's traversal,
// population and room transforms still use its untouched trail.js.
function fitBackdrop(files) {
  const floor=JSON.parse(fs.readFileSync(path.join(input,'floor.json'),'utf8'));
  assert.equal(floor.seed,42);
  assert.ok(floor.survey && floor.grid.length===4 && floor.grid.every(Number.isInteger));
  const trail=files.get('/trail.js');
  const {fixture,canyon,sequence}=fittedSurvey(trail,files.get('/canyon.js'));
  files.set('/actor-trail.js',trail+fixture);
  const binding='from "./trail.js"';
  assert.equal(canyon.split(binding).length,2);
  files.set('/actor-canyon.js',canyon.replace(binding,'from "./actor-trail.js"'));
  const call='  basin(cliffs);';
  const main=files.get('/main.js');
  assert.equal(main.split(call).length,2);
  // Build the ordinary basin first. It consumes cosmetic random draws
  // needed by the original rooms, trestle, decorations and moving dust.
  files.set('/main.js',`
    import {isolate as prepareBasin} from './actor-trail.js';
    import {basin as fittedBasin} from './actor-canyon.js';
    function replaceBasin() {
      const v=${JSON.stringify(floor)},runSeed=v.seed;
      const [x0,z0,w,h]=v.grid;
      Object.assign(window,{x0,z0,x1:x0+w,z1:z0+h});
      prepareBasin(v);
      ${sequence}
      for (const child of cliffs.children) child.geometry.dispose();
      cliffs.clear();
      cliffs.position.set(crossing.x,0,crossing.z);
      fittedBasin(cliffs);
    }
  `+main.replace(call,call+'\n  replaceBasin();'));
}
if(noContact) {
  assert.ok(!process.argv.includes('--camp-control'),'Use one control at a time');
  fs.mkdirSync(out,{recursive:true});
}
const root=path.resolve(process.argv[3]||'../test-isaac');
const hook=`
window.review={
  ready:()=>sand.image?.width>0,
  boot(){
    muted=true; start(); mode='paused'; ring.visible=false;
    player.p.rotation.y=0; pose(player,0,false,false,0);
  },
  view({x,z,playerX,playerZ,deck,role,ring,yaw=0,moving=false,phase=yaw}){
    // The entrance room can be farther from the bridge in Roughshod.
    // Read the donor flame group's actual world origin before framing.
    let anchor;
    if(ring){
      const start=terrain.find(a=>a.userData.burn && a.position.x===rooms[0].x && a.position.z===rooms[0].z);
      anchor=start.children.find(o=>o.isGroup && o.children.length===28 && o.children[27].isSprite)
        .getWorldPosition(new V());
      time=0;
    }
    const place=(x,z)=>{
      x+=(anchor??crossing).x; z+=(anchor??crossing).z;
      return new V(x,deck?bridgeY(x,z):elevation(x,z),z);
    };
    P.copy(place(playerX,playerZ));
    framing.copy(P);framing.y+=.85;
    level=ring?0:cell(P.x,P.z)?.index??0;
    const actors=packs.flatMap(a=>a.members);
    const e=actors.find(a=>a.type===role);
    for(const a of actors)a.p.visible=a===e;
    e.p.position.copy(place(x,z));
    e.p.rotation.y=yaw;
    // Keep the sun shadow, contact geometry and all random draws intact.
    // The control hides just the two scaled planes from main.js cowboy().
    if(${noContact})for(const actor of [e,player]){
      const planes=actor.p.children.filter(o=>o.material===shade);
      if(planes.length!==1 || planes[0].scale.x!==5.4 || planes[0].position.y!==.012 ||
         shade.opacity!==.85 || shade.depthWrite || shade.map!==soft || shade.color.getHex()!==0x230f18)
        throw Error('Unexpected actor shadow');
      planes[0].visible=false;
    }
    // Sample one eighth of each game's own walk cycle per heading.
    if(moving)e.phase=phase;
    pose(e,0,moving,!!(e.boss||e.ranged),0);
    frame(lastFrame); frame(lastFrame);
    const photo=R.domElement.toDataURL();
    e.p.updateMatrixWorld(true);
    const box=new T.Box3().setFromObject(e.root,true);
    const pos=e.p.position.clone().project(cam);
    const metadata={role:e.type,scale:e.p.scale.x,height:box.max.y-box.min.y,sole:box.min.y-e.p.position.y,
      alpha:spanMaterials[0].opacity,depthWrite:spanMaterials[0].depthWrite,
      floor:e.p.position.y,feet:[(pos.x+1)*innerWidth/2,(1-pos.y)*innerHeight/2]};
    let away;
    if(ring){
      if(fireLight.intensity!==15 || Math.hypot(fireLight.position.x-anchor.x,fireLight.position.z-anchor.z)>1e-5)
        throw Error('Source camp light and flames disagree');
      metadata.ring=[anchor.x-crossing.x,anchor.z-crossing.z];
      level=crossing.north.index;
      frame(lastFrame); frame(lastFrame);
      if(fireLight.intensity!==0 || time!==0)throw Error('Source light control');
      away=R.domElement.toDataURL();
    }
    const isolated=new T.Scene();
    isolated.overrideMaterial=new T.MeshBasicMaterial({color:0xffffff});
    const add=(p,yaw)=>{
      const g=new T.Group();
      g.add(e.root.clone());
      g.scale.copy(e.p.scale);
      g.position.copy(p);
      g.rotation.y=yaw;
      isolated.add(g);
    };
    add(e.p.position,yaw);
    R.render(isolated,cam);
    const mask=R.domElement.toDataURL();
    isolated.clear();
    for(let i=0;i<8;i++){
      const u=(i%4-1.5)*8,w=i<4?-6:6;
      add(P.clone().add(new V((u+w)*Math.SQRT1_2,0,(w-u)*Math.SQRT1_2)),i*Math.PI/4);
    }
    R.render(isolated,cam);
    const turn=R.domElement.toDataURL();
    isolated.overrideMaterial.dispose();
    return {photo,mask,turn,metadata,away};
  }
}`;
const views=JSON.parse(fs.readFileSync(path.join(input,'actors.json'),'utf8'));
const underpass=process.argv.includes('--underpass');
if(underpass){
  assert.equal(views.length,10);
  for(const [i,v] of views.entries()){
    assert(v.moving && !v.deck && v.yaw===0 && v.name==='pass-'+i);
    assert.deepEqual([v.x,v.z,v.playerX,v.playerZ],[3,i-7-(i>=8 ? .5 : 0),-1,i-6-(i>=8 ? .5 : 0)]);
    v.phase=(i%8)*Math.PI/4;
  }
}
// In the original layout a low shrub is visible behind the pursuer at the
// bridge. Isolate that shrub and its own shadow without moving either actor,
// changing the generation stream or disturbing the transparent deck.
if(process.argv.includes('--lamp-control')) {
  assert.ok(!noContact && !process.argv.includes('--camp-control'));
  // The first and last walking views have an opaque deck. Enter directly
  // under the span in both runs to avoid inheriting the opaque program.
  const lamp=underpass?views.slice(1,-1):views.filter(v=>v.name==='coat-lamp'||v.name==='bee-lamp');
  assert.equal(lamp.length,underpass?8:2);
  const dropBush=files=>{
    const call='if (random() < 0.42) scrub(g, x, 0, z, s * 0.66, false);';
    const code=files.get('/canyon.js');
    assert.equal(code.split(call).length,2);
    files.set('/canyon.js',code.replace(call,`
      if (random() < 0.42) {
        const index=g.children.length-1;
        scrub(g,x,0,z,s*.66,false);
        const u=node.x+x-crossing.x, v=node.z+z-crossing.z;
        if(Math.hypot(u-3,v+4)<2.5) {
          const parts=g.children.slice(index);
          if(parts.length!==13 || parts[0].position.y!==.012)throw Error('Unexpected root');
          g.remove(...parts);
          (window.lampRoots??=[]).push([u,v,s*3]);
        }
      }`));
  };
  for(const control of [false,true])await inspectSource(root,hook,async page=>{
    if(control){
      const roots=await page.evaluate(()=>window.lampRoots??[]);
      console.log('Removed shrubs [x, z, diameter]',roots);
      assert.equal(roots.length,1);
      fs.writeFileSync(path.join(out,'lamp-root.json'),JSON.stringify(roots[0])+'\n');
    }
    for(const v of lamp) {
      const {photo,metadata,mask,turn}=await page.evaluate(v=>window.review.view(v),v);
      assert.equal(metadata.alpha,.19);
      assert.equal(metadata.depthWrite,false);
      assert(Math.hypot(...metadata.feet.map((p,j)=>p-v.feet[j]))<.003);
      for(const [suffix,uri] of [['-mask',mask],['-turn',turn]]) {
        const file=path.join(out,v.name+'-lamp'+suffix+'.png');
        if(control)assert.ok(fs.readFileSync(file).equals(Buffer.from(uri.split(',')[1],'base64')));
        else png(file,uri);
      }
      png(path.join(out,v.name+(control?'-lamp-control':'-lamp-full')+'.png'),photo);
    }
  },42,undefined,control?dropBush:undefined);
  process.exit(0);
}
// A diagnostic second render of the entrance. Generate the same shrubs and
// consume the same random draws before detaching them and their ground shade.
// Never overwrite the original reference with the control.
const campControl=process.argv.includes('--camp-control');
function withoutCampScrub(files){
  const code=files.get('/canyon.js');
  const call='if (random() < 0.42) scrub(g, x, 0, z, s * 0.66, false);';
  assert.equal(code.split(call).length,2);
  files.set('/canyon.js',code.replace(call,`
    if (random() < 0.42) {
      const shade=g.children.length-1;
      scrub(g, x, 0, z, s * 0.66, false);
      if(node===rooms[0] && Math.hypot(x+4,z+5.7)<7){
        const parts=g.children.slice(shade);
        if(parts.length!==13 || parts[0].position.y!==.012)throw Error('Unexpected shrub');
        g.remove(...parts);
        (window.removedScrub??=[]).push([x,z]);
      }
    }`));
}
if(campControl)assert.ok(views.length===10 && views.every(v=>v.ring));
// On stairs both actors look along the flight while the eight samples
// advance by one eighth of a cycle. Heading alone cannot identify the pose.
if(process.argv.includes('--pursuit')){
  assert.deepEqual(views.map(v=>v.name),['lower','ascent','stride','turn','upper','descent','return','last']);
  for(const [i,v] of views.entries()){
    assert(v.moving && Math.abs(v.yaw-(i<4?0:Math.PI))<1e-6);
    v.phase=i*Math.PI/4;
  }
}
if(process.argv.includes('--span')){
  assert.deepEqual(views.map(v=>v.name),['west-end','west-span','east-span','east-end',
    'top-mark','mid-mark','low-mark','beneath']);
  for(const [i,v] of views.entries()){
    assert(v.moving && v.deck===(i<4) && Math.abs(v.yaw-(i<2?Math.PI/2:i<4?-Math.PI/2:0))<1e-6);
    v.phase=i*Math.PI/4;
  }
}
if(process.argv.includes('--lanterns')){
  const {inspectLamps}=await import('./canyon-lantern-control.mjs');
  await inspectLamps(root,out,hook,views.filter(v=>underpass || v.name.endsWith('-lamp') || v.name==='beneath'));
  process.exit(0);
}
const under=[];
await inspectSource(root,hook,async page=>{
  // Many Roughshod actors share a Dust Devils role at the same spot.
  // Render each distinct reference once in this browser session.
  const rows=[],frames=new Map();
  if(campControl){
    const roots=await page.evaluate(()=>window.removedScrub);
    assert.equal(roots.length,2);
    console.log('Removed two entrance shrubs',roots);
  }
  for(const v of views) {
    const key=JSON.stringify([v.x,v.z,v.playerX,v.playerZ,v.deck,v.role,!!v.ring,v.yaw,v.moving,v.phase]);
    if(!frames.has(key))frames.set(key,await page.evaluate(v=>window.review.view(v),v));
    const {photo,mask,turn,metadata,away}=frames.get(key);
    if(noContact)for(const [suffix,uri] of [['-mask',mask],['-turn',turn]])
      assert.ok(fs.readFileSync(path.join(input,v.name+'-source'+suffix+'.png'))
          .equals(Buffer.from(uri.split(',')[1],'base64')),v.name+' changed pose');
    if(campControl){
      for(const [suffix,uri] of [['-mask',mask],['-turn',turn]])
        assert.ok(fs.readFileSync(path.join(out,v.name+'-source'+suffix+'.png'))
            .equals(Buffer.from(uri.split(',')[1],'base64')),v.name+' changed pose');
      png(path.join(out,v.name+'-control.png'),photo);
      png(path.join(out,v.name+'-control-away.png'),away);
      continue;
    }
    if(v.ring)png(path.join(out,v.name+'-source-away.png'),away);
    for(const [suffix,uri] of [['',photo],['-mask',mask],['-turn',turn]])
      png(path.join(out,v.name+'-source'+suffix+'.png'),uri);
    rows.push({name:v.name,...metadata});
    if(metadata.alpha<1)under.push(v);
    console.log(v.name,metadata.height,metadata.sole,metadata.floor,'feet',metadata.feet);
  }
  if(campControl)return;
  fs.writeFileSync(path.join(out,'donor.json'),JSON.stringify(rows,null,2)+'\n');
  for(const [i,v] of views.entries()) {
    assert.equal(rows[i].role,v.role);
    for(const field of ['feet','floor']) {
      const expected=[rows[i][field]].flat(),got=[v[field]].flat();
      assert.equal(expected.length,got.length);
      const delta=Math.max(...expected.map((x,j)=>Math.abs(x-got[j])));
      assert(delta<(field==='feet'?.003:.00005),v.name+' '+field+' delta '+delta);
    }
  }
},42,undefined,fitBasin?fitBackdrop:campControl?withoutCampScrub:undefined);
// Match the camera comparison. Three can keep an opaque span program
// after its material switches to transparent. Retain the walkthrough
// frame and also capture the same pose starting under the bridge.
if(under.length)await inspectSource(root,hook,async page=>{
  const frames=new Map();
  for(const v of under) {
    const key=JSON.stringify([v.x,v.z,v.playerX,v.playerZ,v.deck,v.role,v.yaw,v.moving,v.phase]);
    if(!frames.has(key))frames.set(key,await page.evaluate(v=>window.review.view(v),v));
    const {photo,metadata,mask}=frames.get(key);
    assert.equal(metadata.alpha,.19);
    assert.equal(metadata.depthWrite,false);
    assert(Math.hypot(...metadata.feet.map((p,j)=>p-v.feet[j]))<.003);
    assert(fs.readFileSync(path.join(out,v.name+'-source-mask.png'))
        .equals(Buffer.from(mask.split(',')[1],'base64')),v.name+' changed pose');
    png(path.join(out,v.name+'-source-under.png'),photo);
  }
},42,undefined,fitBasin?fitBackdrop:undefined);
