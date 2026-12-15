// Measure the donor's unblurred Canvas coverage for a translated trail.
import assert from 'node:assert/strict';
import path from 'node:path';
import {createRequire} from 'node:module';
import {execFileSync} from 'node:child_process';
const root = path.resolve(process.argv[2] || '../test-isaac');
const {chromium} = createRequire(path.join(root, 'package.json'))('playwright');
const source = execFileSync('git', ['show','ffc1a9f:atlas.js'], {cwd:root, encoding:'utf8'});
const mask = source.slice(source.indexOf('function revealTerrain('), source.indexOf('  const view = mask.cloneNode();'));
assert(mask.includes('c.lineWidth = 7 * scale;'));
const browser = await chromium.launch();
try {
  const page = await browser.newPage();
  await page.addScriptTag({content:'let rooms=[{seen:false}], trails=[];\n' + mask + 'return mask;}'});
  const rows = await page.evaluate(() => {
    const canvas = document.createElement('canvas');
    canvas.width = canvas.height = 256;
    const seen = {seen:true};
    function coverage(x1, y1, x2, y2, x, y) {
      trails = [{r:seen, n:seen, points:[{u:x1,v:y1}, {u:x2,v:y2}]}];
      const image = revealTerrain({canvas, pixelsPerUnit:32/7}, false);
      return image.getContext('2d').getImageData(x,y,1,1).data[3];
    }
    return Array.from({length:65}, (_,i) => {
      const t=i/64;
      return [t, coverage(20,84+t,200,84+t,110,100), coverage(20,116+t,200,116+t,110,100),
        coverage(200,84+t,20,84+t,110,100), coverage(84+t,20,84+t,200,100,110),
        coverage(116+t,20,116+t,200,100,110)];
    });
  });
  console.log('offset\tbottom\ttop\treverse_bottom\tright\tleft');
  for(const row of rows) {
    const [offset,bottom,top,reverse,right,left] = row;
    const levels = Math.round(offset*4);
    assert(Math.abs(bottom-Math.min(255,levels*64))<=1);
    assert(Math.abs(top-Math.min(255,(4-levels)*64))<=1);
    assert.equal(reverse,bottom);
    assert(Math.abs(right-offset*255)<=1 && Math.abs(left-(1-offset)*255)<=1);
    console.log(row.join('\t'));
  }
} finally {
  await browser.close();
}
