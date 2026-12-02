// Approval metadata/viewer smoke check; no native Qt acceptance and no re-authoring.
import fs from 'node:fs';
import path from 'node:path';
import {browser} from './ui-review-browser.mjs';
const attempt = process.argv[2] || 'browser-r01';
if (!/^browser-r\d{2}$/.test(attempt)) throw Error('Use a unique browser-rNN attempt');
const output = path.resolve('docs/reviews/settings-layers-v1-r02-approval',attempt);
fs.mkdirSync(output);
const checks = [], shots = []; let b, failure;
function assert(ok,label) { checks.push({label,pass:Boolean(ok)}); if (!ok) throw Error(label); }
async function capture(name) { const file = path.join(output,name+'.png'); await b.capture(file); shots.push(file); }
async function loaded() {
  for (let i=0;i<50;i++) {
    if (await b.evaluate("[...document.images].filter(i=>i.getAttribute('src')&&!i.hidden).every(i=>i.complete&&i.naturalWidth>0)")) return;
    await new Promise(resolve=>setTimeout(resolve,50));
  }
  throw Error('Visible images failed to load');
}
try {
  b = await browser();
  await b.navigate('OPEN-REVIEW.html'); await loaded();
  const entry = await b.evaluate("({badge:document.querySelector('.badge').textContent,review:document.querySelector('#exact-review').getAttribute('href'),text:document.body.innerText,images:[...document.images].map(i=>i.naturalWidth)})");
  assert(entry.badge.includes('UI / FUNCTIONS APPROVED'),'Entry labels R02 approved');
  assert(entry.review==='docs/approved-view/TK-LAYERS-008.html?variant=SL-editor','Entry selects approved viewer');
  assert(entry.text.includes('Qt chưa được sửa') && entry.text.includes('17 states / 4 contracts'),'Entry preserves implementation boundary and scope');
  await capture('entry');
  await b.navigate('docs/approved-view/TK-LAYERS-008.html?variant=SL-editor'); await loaded();
  const payload = await b.evaluate("JSON.parse(document.querySelector('#inspire-data').textContent)");
  assert(payload.mode==='approved' && payload.meta.layout==='APPROVED' && payload.meta.functions==='APPROVED','Viewer approval metadata');
  assert(payload.data.variants.length===17 && payload.meta.approved_function_ids.length===4 && payload.meta.unreviewed_function_ids.length===0,'Viewer exact 17 states / 4 approved functions');
  assert(payload.meta.implementation_verified===false,'Viewer retains unverified product implementation');
  assert(payload.data.variants.every(v=>v.draft.image.startsWith('../approved/TK-LAYERS-008/SL-R02-P1/')),'Viewer images come from frozen package');
  assert(await b.evaluate("document.querySelector('#kind').textContent.includes('Approved package') && document.querySelector('#draft-heading').textContent==='UI đã chốt'"),'Rendered approved labels');
  await capture('approved-header');
  for (const id of ['SL-01','SL-03','SL-04']) {
    await b.evaluate('window.inspire.selectVariant("SL-editor")');
    await b.evaluate(`document.querySelector('[data-function-id="${id}"]').click()`);
    assert(await b.evaluate("document.querySelector('#function-detail dd').textContent==='APPROVED'"),'Rendered '+id+' approval status');
  }
  await b.evaluate('window.inspire.selectVariant("SL-editor")'); await loaded();
  await b.evaluate("document.querySelector('#source-stage').closest('section').scrollIntoView({block:'start'})");
  await capture('approved-editor');
  // Viewer page selector filters state choices; select the exact reviewed variant across pages.
  await b.evaluate('window.inspire.selectVariant("SL-assign")'); await loaded();
  await b.evaluate("document.querySelector('[data-function-id=\"SL-02\"]').click()");
  assert(await b.evaluate("window.inspire.getState().variant==='SL-assign' && window.inspire.getState().function==='SL-02' && document.querySelector('#function-detail dd').textContent==='APPROVED'"),'Assign state / SL-02 approved contract');
  await capture('approved-assign');
  await b.navigate('docs/drafts/INDEX.html');
  assert(await b.evaluate("[...document.querySelectorAll('a')].some(a=>a.getAttribute('href')==='../approved-view/TK-LAYERS-008.html')"),'Index includes selected R02 viewer');
  assert(b.errors.length===0,'No browser runtime errors');
} catch(error) { failure = error.stack || error.message; }
finally { if (b) { try { await b.close(); } catch(error) { failure ||= error.message; } } }
const report = {checked_at:new Date().toISOString(),status:failure?'FAIL':'PASS',scope:'Approval labels, frozen references, representative states and local entry; no Qt acceptance',checks,screenshots:shots,visual_inspection:'NOT_RECORDED',profile:b?.profile,error:failure};
fs.writeFileSync(path.join(output,'REPORT.json'),JSON.stringify(report,null,2)+'\n',{flag:'wx'});
console.log(JSON.stringify(report,null,2)); process.exitCode = failure?1:0;
