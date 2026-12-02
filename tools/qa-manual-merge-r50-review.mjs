import fs from 'node:fs';
import path from 'node:path';
import {browser} from './ui-review-browser.mjs';
const attempt=process.argv[2];if(!/^[a-z0-9]+$/i.test(attempt||''))throw Error('New attempt required');
const out=`debug_output/manual-merge-r50-viewer-${attempt}`;fs.mkdirSync(out);
const b=await browser(),checks=[];
try {
 await b.navigate('docs/reviews/qt-manual-merge/R50-REVIEW.html');
 const states=await b.evaluate("[...document.querySelector('#state').options].map(o=>o.value)");
 if(states.length!==20)throw Error('Expected20states');
 for(const state of states) {
  await b.fill('#state',state);
  for(let i=0;i<100&&!await b.evaluate("document.querySelector('#comparison').complete&&document.querySelector('#comparison').naturalWidth===2732");i++)await new Promise(r=>setTimeout(r,30));
  const actual=await b.evaluate("({note:document.querySelector('#note').textContent,src:document.querySelector('#comparison').src,broken:[...document.images].filter(i=>!i.complete||!i.naturalWidth).length})");
  if(actual.broken||!decodeURI(actual.src).endsWith('/'+state+'.png')||!actual.note.startsWith(state+' · '))throw Error('Wrong state '+state);
  checks.push({state,status:'PASS'});
 }
 const anchors=await b.evaluate("[...document.querySelectorAll('a[href]')].map(a=>a.href)");
 for(const href of anchors)if(href.startsWith('file:')&&!fs.existsSync(new URL(href)))throw Error('Broken link '+href);
 checks.push({state:'all-current-local-links',status:'PASS'});
 for(const state of ['context-menu','advanced-pseudo']) {
  await b.fill('#state',state);
  for(let i=0;i<100&&!await b.evaluate("document.querySelector('#comparison').complete&&document.querySelector('#comparison').naturalWidth===2732");i++)await new Promise(r=>setTimeout(r,30));
  await b.capture(path.join(out,state+'.png'));
 }
 if(b.errors.length)throw Error(b.errors.join('\n'));
 fs.writeFileSync(path.join(out,'QA.json'),JSON.stringify({status:'PASS',checks,browserErrors:b.errors,productRun:false},null,2)+'\n',{flag:'wx'});
 console.log('PASS '+checks.length+' viewer checks;2PNGs require visual inspection');
}finally{await b.close();}
