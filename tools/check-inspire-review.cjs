// Authoring smoke check only. Existing pressbrake images are fixtures, not new designs.
const fs = require('node:fs');
const path = require('node:path');
const assert = require('node:assert/strict');
const {spawnSync} = require('node:child_process');
const {pathToFileURL} = require('node:url');
const workspace = path.resolve(__dirname, '..');
const out = path.join(workspace, 'debug_output/inspire-validation');
const sourceRoot = path.resolve(process.argv[2]);
const browserPath = process.argv[3];
assert.ok(browserPath && fs.existsSync(browserPath), 'Supply an installed headless browser');
fs.mkdirSync(out, {recursive:true});
fs.writeFileSync(path.join(out,'result.json'), JSON.stringify({status:'RUNNING',scope:'comparison template only'},null,2));
for (const [source, target] of [
  ['docs/ui-reference/assets/embedded/R01/xref-00043.png', 'source.png'],
  ['docs/ui-reference/assets/pages/R01/pdf-012.png', 'source-page.png'],
  ['docs/approved/PB01/B01/layout.png', 'draft.png']
]) fs.copyFileSync(path.join(sourceRoot, source), path.join(out, target));
fs.writeFileSync(path.join(out, 'draft.html'), '<!doctype html><html lang="vi"><meta charset="utf-8"><title>Ảnh fixture có sẵn</title><p>Kiểm tra template Inspire bằng ảnh PB01 đã có; không phải UI mới được triển khai.</p><img style="max-width:100%" src="draft.png" alt="Ảnh PB01 có sẵn"></html>');
fs.writeFileSync(path.join(out, 'functions.md'), '# Fixture kiểm tra template\n\nĐây là liên kết thử của bộ kiểm tra; không thay function map hay phê duyệt trong pressbrake.\n');
const tokens = {
  SCREEN_TITLE: 'Inspire · kiểm tra trang đối chiếu',
  STATUS: 'FIXTURE · KIỂM TRA TEMPLATE',
  SOURCE_LABEL: 'R01 · PDF12 · ảnh X00043',
  SOURCE_IMAGE_URL: 'source.png', SOURCE_PAGE_URL:'source-page.png',
  DRAFT_IMAGE_URL:'draft.png', DRAFT_URL:'draft.html', FUNCTION_MAP_URL:'functions.md',
  REVIEW_NOTE:'Ảnh nguồn và ảnh PB01 có sẵn dùng để kiểm tra template. Đây không phải một bản thiết kế mới hoặc một quyết định phê duyệt.'
};
const escape = value => value.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;').replace(/"/g,'&quot;');
let html = fs.readFileSync(path.join(workspace, 'docs/skills/inspire/assets/REVIEW.html'), 'utf8')
  .replace(/\{\{([A-Z_]+)\}\}/g, (_, key) => escape(tokens[key]));
assert.ok(!html.includes('{{'), 'Unsubstituted token');
for (const match of html.matchAll(/(?:href|src)="([^"]+)"/g)) {
  const destination = path.resolve(out, match[1]);
  assert.ok(destination.startsWith(out + path.sep), 'Fixture link escapes output');
  assert.ok(fs.existsSync(destination), `Missing local target: ${match[1]}`);
}
// Test-only instrumentation never goes into the skill template or installed package.
html = html.replace('</html>', `<script>
addEventListener('load', () => {
 const probe = document.createElement('pre'); probe.id = 'inspire-probe'; probe.hidden = true;
 probe.textContent = JSON.stringify({viewport:{width:innerWidth,height:innerHeight},panels:[...document.querySelectorAll('.panel')].map(p=>({y:p.getBoundingClientRect().y})),images:[...document.images].map(i=>({loaded:i.complete&&i.naturalWidth>0,width:i.naturalWidth})),overflow:document.documentElement.scrollWidth>innerWidth});
 document.body.append(probe);
});
</script></html>`);
fs.writeFileSync(path.join(out, 'review.html'), html);
const results = [];
// Chrome's native headless window has a minimum CSS viewport above 390px.
// Verify an actual 800px narrow layout instead of mislabeling a clipped capture as mobile.
for (const [name, width, height] of [['desktop',1800,1100], ['narrow',800,1100]]) {
  const shot = path.join(out, `${name}.png`);
  const run = spawnSync(browserPath, ['--headless=new', '--disable-gpu', '--no-first-run', '--no-default-browser-check',
    '--disable-extensions', '--disable-background-networking', '--disable-component-update',
    `--user-data-dir=${path.join(out, 'browser-profile')}`, `--crash-dumps-dir=${path.join(out,'crashes')}`,
    `--window-size=${width},${height}`, '--hide-scrollbars', '--virtual-time-budget=3000',
    `--screenshot=${shot}`, '--dump-dom', pathToFileURL(path.join(out,'review.html')).href],
    {encoding:'utf8',timeout:45000,windowsHide:true,maxBuffer:4*1024*1024});
  fs.writeFileSync(path.join(out,`${name}-browser.log`), run.stderr || String(run.error || ''));
  assert.equal(run.status, 0, run.error?.message || `Browser failed: ${run.stderr}`);
  assert.ok(fs.existsSync(shot) && fs.statSync(shot).size > 10000, 'Screenshot missing or empty');
  const match = run.stdout.match(/<pre id="inspire-probe" hidden="">([^<]+)<\/pre>/);
  assert.ok(match, 'Browser did not execute the image/layout probe');
  const probe = JSON.parse(match[1]);
  assert.ok(probe.viewport.width <= width, 'Screenshot clips the actual CSS viewport');
  if (name === 'desktop') assert.equal(probe.panels[0].y, probe.panels[1].y, 'Wide layout should place the panels side by side');
  else assert.ok(probe.panels[1].y > probe.panels[0].y, 'Narrow layout should stack the panels');
  assert.equal(probe.images.length, 2);
  assert.ok(probe.images.every(i=>i.loaded), 'Image failed to load');
  assert.equal(probe.overflow, false, 'Horizontal overflow');
  results.push({name,width,height,actualViewport:probe.viewport,images:probe.images.length,horizontalOverflow:probe.overflow,screenshot:shot});
}
fs.writeFileSync(path.join(out,'result.json'), JSON.stringify({status:'PASS',scope:'comparison template only',results}, null, 2));
console.log(JSON.stringify({status:'PASS',scope:'comparison template only',results}, null, 2));
