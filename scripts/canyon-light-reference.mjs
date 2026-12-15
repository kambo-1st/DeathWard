// Compare the same triangles with Dust Devils character paint or earth lighting.
// node scripts/canyon-light-reference.mjs build/ridge/light ../test-isaac
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {inspectSource,png} from './canyon-source-review.mjs';

const out=path.resolve(process.argv[2]||'build/ridge/light');
const root=path.resolve(process.argv[3]||'../test-isaac');
const rows=JSON.parse(fs.readFileSync(path.join(out,'targets.json'),'utf8'));
const scenery=rows[0].centerY!==undefined;
assert(rows.every(row=>(row.centerY!==undefined)===scenery));
const hook=`
window.review={
  ready:()=>sand.image?.width>0,
  boot(){
    muted=true;
    start();
    mode='paused';
    const chart=new T.Scene();
    chart.fog=scene.fog;
    let paint;
    player.p.traverse(obj=>{
      if(obj.isMesh && obj.material.roughness===0.78 && obj.material.flatShading)
        paint=obj.material;
    });
    if(!paint || !paint.onBeforeCompile.toString().includes('outgoingLight+=edge'))
      throw Error('Expected frontier.js paint');
    if(${scenery}){
      // Isolate lighting from the two games' different dirt and tracks.
      // MeshStandardMaterial.clone omits the custom albedo hook.
      paint=earth.clone();
      paint.map=null;
      paint.color.set(0xffffff);
      paint.vertexColors=true;
      if(paint.roughness!==1 || paint.metalness!==0 ||
         paint.onBeforeCompile.toString().includes('groundPos'))
        throw Error('Expected plain earth with the original lighting');
    }
    // Keep the original three light objects and the actual lighting() updates.
    chart.add(light,light.target,rim,hemi);
    const camera=new T.OrthographicCamera(-16,16,10,-10,.1,150);
    // The donor mixes fog in a linear world target. Rendering straight
    // to the canvas would instead mix the display-encoded colours.
    const renderChart=lens(R,chart,camera,light);
    const render=R.render.bind(R);
    let target;
    R.render=(s,c)=>{
      if(s===chart)target=R.getRenderTarget();
      render(s,c);
    };
    const display=new T.Scene(),eye=new T.OrthographicCamera(-1,1,1,-1,0,2);
    const preview=new T.MeshBasicMaterial({toneMapped:false});
    display.add(new T.Mesh(new T.PlaneGeometry(2,2),preview));
    this.facets=encoded=>{
      const bytes=Uint8Array.from(atob(encoded),c=>c.charCodeAt(0));
      const data=new DataView(bytes.buffer);
      const positions=[],colors=[];
      for(let i=0;i<bytes.length;i+=16){
        positions.push(...[0,4,8].map(j=>data.getFloat32(i+j,true)));
        const rgba=data.getUint32(i+12,false);
        if((rgba&255)!==255)throw Error('Expected opaque paint');
        const rgb=new T.Color(rgba>>>8);
        colors.push(rgb.r,rgb.g,rgb.b);
      }
      for(let i=0;i<colors.length;++i)
        if(colors[i]!==colors[720*Math.floor(i/720)+i%3])throw Error('Row colour mismatch');
      if(this.grid){
        chart.remove(this.grid);
        this.grid.geometry.dispose();
      }
      const g=new T.BufferGeometry();
      g.setAttribute('position',new T.Float32BufferAttribute(positions,3));
      g.setAttribute('color',new T.Float32BufferAttribute(colors,3));
      g.computeVertexNormals();
      this.grid=new T.Mesh(g,paint);
      chart.add(this.grid);
    };
    this.draw=row=>{
      P.set(row.radius,0,0);
      lighting();
      camera.position.fromArray(row.eye);
      camera.lookAt(0,row.centerY??0,0);
      renderChart(0,P);
      const graded=R.domElement.toDataURL();
      if(!target||target.texture.type!==T.HalfFloatType)throw Error('Missing linear HDR target');
      preview.map=target.texture;
      render(display,eye);
      return {graded,image:R.domElement.toDataURL(),sun:light.color.toArray(),sky:hemi.color.toArray(),
              fog:chart.fog.color.toArray(),intensity:light.intensity,fill:hemi.intensity};
    };
  }
};`;

assert.equal(rows.length,14);
assert.equal(new Set(rows.map(r=>r.name)).size,rows.length);
await inspectSource(root,hook,async page=>{
  let last;
  const source=[];
  for(const row of rows){
    if(last!==row.geometry){
      const triangles=fs.readFileSync(path.join(out,row.geometry));
      assert.equal(triangles.length,16*6000);
      await page.evaluate(b=>window.review.facets(b),triangles.toString('base64'));
      last=row.geometry;
    }
    const {image,graded,...values}=await page.evaluate(r=>window.review.draw(r),row);
    png(path.join(out,row.name+'-source.png'),image);
    png(path.join(out,row.name+'-graded-source.png'),graded);
    source.push({name:row.name,...values});
    for(const key of Object.keys(values)){
      const a=[values[key]].flat(),b=[row[key]].flat();
      assert.equal(a.length,b.length);
      assert.ok(a.every((v,i)=>Math.abs(v-b[i])<1e-6),row.name+' '+key);
    }
    console.log('PASS',row.name,'sun, sky, fog, intensity, fill');
  }
  fs.writeFileSync(path.join(out,'source.json'),JSON.stringify(source,null,2)+'\n');
});
