// Probe the original page styles with separate buttons for all six symbols.
// Usage with Windows Node, Playwright and installed desktop Chrome:
// node geometry.cjs PATH_TO_DUST_DEVILS
const path = require('node:path');
const {execFileSync} = require('node:child_process');
const root = process.argv[2];
const {chromium} = require(path.resolve(root, 'node_modules/playwright'));
const html = execFileSync('git', ['show', 'ffc1a9f:index.html'], {cwd: root, encoding: 'utf8'});
const css = html.slice(html.indexOf('<style'), html.indexOf('</style>') + 8);
const sizes = [
  [640,480], [850,600], [851,600], [930,600], [960,600], [984,650], [1000,700],
  [1024,768], [1080,768], [1120,800], [1152,864], [1200,768], [1280,720], [1280,480],
  [1366,768], [1440,900], [1600,900], [1920,1080], [3840,2160]
];

async function probe() {
  const browser = await chromium.launch({channel: 'chrome', args: ['--enable-gpu']});
  try {
    const page = await browser.newPage();
    await page.route('**/*', route => route.abort());
    await page.setContent('<!doctype html><meta charset="utf-8">' + css +
      '<section id="atlas"><div id="valley"><div id="pins"></div></div></section>');
    for (const [width, height] of sizes) {
      await page.setViewportSize({width, height});
      const boxes = await page.evaluate(() => {
        const area = document.querySelector('#pins');
        area.replaceChildren();
        return [...'✦✓▲★☠•'].map((symbol, i) => {
          const pin = document.createElement('button');
          pin.className = 'pin';
          pin.textContent = symbol;
          pin.style.left = (i+1)*12 + '%';
          pin.style.top = '50%';
          area.append(pin);
          const box = pin.getBoundingClientRect();
          const range = document.createRange();
          range.selectNodeContents(pin);
          return {symbol, width: box.width, height: box.height,
                  text: range.getBoundingClientRect().height, em: parseFloat(getComputedStyle(pin).fontSize)};
        });
      });
      console.log(width, height, boxes[0].em, boxes[0].width,
                  boxes.map(b => b.symbol + b.height + '/' + b.text).join(' '));
    }
  } finally {
    await browser.close();
  }
}
probe().catch(error => {console.error(error); process.exitCode = 1;});
