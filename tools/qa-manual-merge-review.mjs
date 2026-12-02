import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import {browser} from './ui-review-browser.mjs';
const dir='docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P2',out='debug_output/manual-merge-r02-review-'+(process.argv[2]||'v01');
fs.mkdirSync(out); // Exclusive evidence run. Do not replay the same attempt.
const manifest=JSON.parse(fs.readFileSync(dir+'/REVIEW_SNAPSHOT.json','utf8'));
const data=JSON.parse(fs.readFileSync(dir+'/REVIEW_DATA.json','utf8'));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const checks=[];
for(const a of manifest.artifacts){if(sha(dir+'/'+a.path)!==a.sha256)throw Error('Snapshot drift: '+a.path);}
checks.push({name:'All '+manifest.artifacts.length+' prepared artifacts match pinned hashes',status:'PASS'});
const prior='docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P1';
for(const p of ['prototype.html','prototype.css','flow.css','ribbon.js','layers.css','viewport.js','viewport.css','view.js','view.css','manual-merge.css','manual-merge.js'])if(sha(dir+'/'+p)!==sha(prior+'/'+p))throw Error('Product demo changed since116checks: '+p);
checks.push({name:'P2 executable HTML dependencies identical to116-check package p01 run',status:'PASS'});
const b=await browser();let failure=null;const captures=[];
async function clickVisible(selector){await b.evaluate(`document.querySelector(${JSON.stringify(selector)}).scrollIntoView({block:'center'})`);await b.click(selector);}
try{
 await b.navigate(dir+'/REVIEW.html');
 for(const v of data.variants){await b.fill('#select-state',v.state);for(let i=0;i<80;i++){if(await b.evaluate("[document.querySelector('#source-image'),document.querySelector('#draft-image')].every(i=>i.complete&&i.naturalWidth)"))break;await new Promise(r=>setTimeout(r,30));}
  const info=await b.evaluate("({state:inspire.getState(),source:document.querySelector('#source-image').src,draft:document.querySelector('#draft-image').src,broken:[...document.images].filter(i=>!i.complete||!i.naturalWidth).length,functions:[...document.querySelectorAll('#function-list button')].length})");
  if(info.state.variant!==v.id||info.broken||info.functions!==6||!decodeURI(info.draft).endsWith(v.draft.image))throw Error('Wrong package variant '+v.id);
  checks.push({name:'Packaged viewer '+v.id,status:'PASS'});
 }
 await b.fill('#select-state','context-menu');await b.capture(out+'/01-context-review.png');captures.push('01-context-review.png');
 await clickVisible('[data-function-id="MM-03"]');
 if(!await b.evaluate("document.querySelector('#function-detail').textContent.includes('Guarded Merge commit')&&document.querySelector('#function-detail').textContent.includes('PROPOSED')"))throw Error('Function review status');
 checks.push({name:'Function contract status remains PROPOSED',status:'PASS'});
 await clickVisible('[data-tab="open"]');if(!await b.evaluate("document.querySelector('#open-panel').textContent.includes('Exact design decision')"))throw Error('Open gate missing');
 checks.push({name:'Exact design and Qt gates visible',status:'PASS'});
 await clickVisible('#show-live');
 let liveReady=false;
 for(let i=0;i<60;i++){
  const frames=await b.send('Page.getFrameTree');const frame=frames.frameTree.childFrames?.find(x=>x.frame.name==='draft-frame')?.frame;
  if(frame&&decodeURI(frame.url).includes('MM-R02-P2/prototype.html')){
   const world=await b.send('Page.createIsolatedWorld',{frameId:frame.id,worldName:'merge-review-verification'});
   const inside=await b.send('Runtime.evaluate',{expression:"document.documentElement.dataset.manualMergeReady==='true'",contextId:world.executionContextId,returnByValue:true});
   if(inside.result.value===true){liveReady=true;break;}
  }
  await new Promise(r=>setTimeout(r,50));
 }
 if(!liveReady)throw Error('Packaged live demo navigation/readiness missing');
 checks.push({name:'Packaged iframe runs actual bundled dependencies',status:'PASS'});
 await clickVisible('#show-image');await b.fill('#select-state','advanced-pseudo');await b.evaluate("scrollTo(0,0);new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))");await b.capture(out+'/02-advanced-review.png');captures.push('02-advanced-review.png');
 await b.navigate('docs/reviews/qt-manual-merge/REVIEW.html');if(!await b.evaluate("document.querySelector('#title').textContent.includes('MM-R02-P2')"))throw Error('Tracked viewer target');
 checks.push({name:'Tracked review entry references P2',status:'PASS'});
 const links=await b.evaluate("[...document.querySelectorAll('a[href]')].map(a=>a.href)");for(const href of links)if(href.startsWith('file:')&&!fs.existsSync(new URL(href)))throw Error('Broken file link '+href);
 checks.push({name:'Rendered local review links resolve',status:'PASS'});
 if(b.errors.length)throw Error(b.errors.join('\n'));
}catch(e){failure=e.stack;console.error(failure);}finally{await b.close();fs.writeFileSync(out+'/QA.json',JSON.stringify({status:failure?'FAIL':'PASS',failure,checks,captures,snapshot:dir,manifest_sha256:sha(dir+'/REVIEW_SNAPSHOT.json'),browserErrors:b.errors,claim:'Prepared HTML/source viewer only. No new Qt build/test or implementation approval.'},null,2));}
console.log((failure?'FAIL':'PASS')+' '+checks.length+' checks;'+captures.length+' viewer screenshots');if(failure)process.exitCode=1;
