import fs from 'node:fs';
import path from 'node:path';
import {browser} from './ui-review-browser.mjs';
const out='debug_output/view-r49-review-c04';fs.mkdirSync(out);
const manifest=JSON.parse(fs.readFileSync('docs/reviews/qt-view/comparisons-r49c03/PAIRS.json','utf8'));
const b=await browser(),checks=[];
try {
 await b.navigate('docs/reviews/qt-view/R49-REVIEW.html');
 for(const row of manifest.states) {
  await b.fill('#state',row.state);
  for(let i=0;i<100;i++) {
   if(await b.evaluate("document.querySelector('#comparison').complete&&document.querySelector('#comparison').naturalWidth>0"))break;
   await new Promise(r=>setTimeout(r,30));
  }
  const state=await b.evaluate("({image:document.querySelector('#comparison').src,note:document.querySelector('#note').textContent,broken:[...document.images].filter(i=>!i.complete||!i.naturalWidth).length})");
  if(state.broken||!decodeURI(state.image).endsWith(row.pair||row.actual)||!state.note.includes(row.state))throw Error('Wrong or missing image '+row.state);
  checks.push({state:row.state,status:'PASS'});
 }
 const anchors=await b.evaluate("[...document.querySelectorAll('a[href]')].map(a=>a.href)");
 for(const href of anchors)if(href.startsWith('file:')&&!fs.existsSync(new URL(href)))throw Error('Broken viewer link '+href);
 checks.push({state:'all-current-local-links',status:'PASS'});
 await b.fill('#state','select');await b.capture(path.join(out,'01-select.png'));
 await b.fill('#state','pseudo-advanced');
 for(let i=0;i<100&&!await b.evaluate("document.querySelector('#comparison').complete&&document.querySelector('#comparison').naturalWidth>0");i++)await new Promise(r=>setTimeout(r,30));
 await b.capture(path.join(out,'02-pseudo-advanced.png'));
 if(b.errors.length)throw Error(b.errors.join('\n'));
 fs.writeFileSync(path.join(out,'QA.json'),JSON.stringify({status:'PASS',checks,browserErrors:b.errors,productRun:false},null,2)+'\n',{flag:'wx'});
 console.log('PASS '+checks.length+' viewer checks; 2 PNGs require visual inspection');
}finally{await b.close();}
