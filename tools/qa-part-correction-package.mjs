// Repeatable read-only package verification; outputs outside immutable snapshot.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import {browser} from './ui-review-browser.mjs';
import {verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const d='docs/drafts/tubekit-part-correction/R01/review/PC-R01-P1';
const out=process.argv[2]||'debug_output/part-correction-r01-final';
fs.mkdirSync(out,{recursive:true});
const read=p=>JSON.parse(fs.readFileSync(p,'utf8'));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const manifest=read(d+'/REVIEW_SNAPSHOT.json'),data=read(d+'/REVIEW_DATA.json');
function tree(p){return fs.readdirSync(p,{withFileTypes:true}).flatMap(e=>e.isDirectory()?tree(p+'/'+e.name):[p+'/'+e.name]);}
const listed=new Set(manifest.artifacts.map(a=>a.path));
for(const a of manifest.artifacts)if(sha(d+'/'+a.path)!==a.sha256)throw Error('Artifact drift '+a.path);
const actual=tree(d).map(p=>p.slice(d.length+1)).filter(p=>p!=='REVIEW_SNAPSHOT.json');
if(actual.length!==listed.size||actual.some(p=>!listed.has(p)))throw Error('Inventory drift');
for(const s of manifest.sources)if(sha('docs/'+s.path)!==s.sha256)throw Error('Reference drift '+s.path);
if(JSON.stringify(read(d+'/FUNCTIONS.json').functions)!==JSON.stringify(manifest.functions))throw Error('Contract drift');
const baseline=verifyProject('.');if(baseline.status!=='PASS')throw Error(JSON.stringify(baseline));
const b=await browser(),checks=[];
async function check(name,expr){const ok=await b.evaluate(expr);checks.push({name,status:ok?'PASS':'FAIL'});if(!ok)throw Error(name);}
async function ready(){await b.evaluate('new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(r)))');}
async function pointer(type,point,button='left',modifiers=0){await b.send('Input.dispatchMouseEvent',{type,...point,button,clickCount:1,modifiers});}
try{
 await b.navigate(d+'/REVIEW.html');await ready();
 for(const v of data.variants){
  await b.evaluate(`inspire.selectVariant(${JSON.stringify(v.id)})`);
  await b.evaluate("Promise.all([...document.images].filter(i=>i.getAttribute('src')).map(i=>i.decode()))");
  await check(v.state+' packaged source/render/contracts',`inspire.getState().variant===${JSON.stringify(v.id)}&&document.querySelector('#draft-image').naturalWidth===1366&&document.querySelector('#source-image').naturalWidth>0&&document.querySelectorAll('#function-list button').length===${v.function_ids.length}`);
 }
 await b.evaluate("inspire.selectVariant('PC-manual')");await b.evaluate("Promise.all([...document.images].filter(i=>i.getAttribute('src')).map(i=>i.decode()))");await b.capture(out+'/01-viewer.png');
 await b.evaluate("document.querySelector('[data-tab=open]').scrollIntoView({block:'center'})");await b.click('[data-tab=open]');
 await check('Open dependencies readable',"!document.querySelector('#open-panel').hidden&&document.querySelector('#open-panel').textContent.includes('collision')");
 await b.evaluate('scrollTo(0,0)');await b.click('#show-live');
 // file:// parent and child have distinct origins. Inspect the real child frame
 // via CDP instead of relying on parent contentDocument or changing browser flags.
 let liveReady=false;
 for(let i=0;i<70&&!liveReady;i++){
  const ft=await b.send('Page.getFrameTree'),f=ft.frameTree.childFrames?.find(x=>x.frame.url.includes('prototype.html'))?.frame;
  if(f){const w=await b.send('Page.createIsolatedWorld',{frameId:f.id,worldName:'PC-package-QA'});const result=await b.send('Runtime.evaluate',{contextId:w.executionContextId,expression:"document.documentElement?.dataset.pcReady==='true'&&document.querySelector('#pc-dialog')?.textContent.includes('Edit contour vector')",returnByValue:true});liveReady=result.result.value===true;}
  if(!liveReady)await b.evaluate('new Promise(r=>setTimeout(r,40))');
 }
 checks.push({name:'Packaged live iframe resolves',status:liveReady?'PASS':'FAIL'});if(!liveReady)throw Error('Child frame not ready');
 await b.click('#show-image');await check('Image/live toggles',"document.querySelector('#live-stage').hidden&&!document.querySelector('#draft-stage').hidden");
 await b.navigate(d+'/prototype.html?state=manual&fixture=rectangle');await ready();
 await b.evaluate('window.beforePC=JSON.stringify(PartCorrectionReview.snapshot().document)');
 const node=await b.evaluate("(()=>{const r=document.querySelector('.pc-node').getBoundingClientRect();return{x:r.x+r.width/2,y:r.y+r.height/2}})()");
 await pointer('mousePressed',node);await pointer('mouseMoved',{x:node.x+12,y:node.y+12});await pointer('mouseReleased',{x:node.x+12,y:node.y+12});
 await check('Pointer drag stages node edit',"PartCorrectionReview.snapshot().draft.nodes.length===8&&document.querySelector('#pc-confirm').disabled");
 const svg=await b.evaluate("(()=>{const r=document.querySelector('#pc-vector-svg').getBoundingClientRect();return{x:r.x+r.width/2,y:r.y+r.height/2}})()");
 await pointer('mousePressed',svg,'left',8);await pointer('mouseReleased',svg,'left',8);
 await check('Shift click adds node',"document.querySelectorAll('.pc-node').length===9");
 const added=await b.evaluate("(()=>{const r=[...document.querySelectorAll('.pc-node')].at(-1).getBoundingClientRect();return{x:r.x+r.width/2,y:r.y+r.height/2}})()");
 await pointer('mousePressed',added,'right',8);await pointer('mouseReleased',added,'right',8);
 await check('Shift right click removes node',"document.querySelectorAll('.pc-node').length===8");
 await b.click('#pc-detect');await check('Fixture detection explicit',"document.querySelector('#pc-detection-result').textContent.includes('no collision solver')&&!document.querySelector('#pc-confirm').disabled");
 await b.click('#pc-restore');await check('Restore invalidates detection',"document.querySelector('#pc-confirm').disabled&&JSON.stringify(PartCorrectionReview.snapshot().document)===beforePC");
 await b.click('#pc-cancel');await check('Pointer edit Cancel atomic',"!document.querySelector('#pc-dialog')&&JSON.stringify(PartCorrectionReview.snapshot().document)===beforePC");
 await b.navigate(d+'/prototype.html?state=rotate&fixture=pc-irregular');await ready();
 await b.click('[data-edge="2"]');await check('Thumbnail edge stages orientation',"PartCorrectionReview.snapshot().draft.values.angle===135&&PartCorrectionReview.snapshot().document.angle===0");
 await b.click('#pc-cancel');await check('Edge rotation Cancel atomic',"PartCorrectionReview.snapshot().document.angle===0");
 await b.capture(out+'/02-package-workflow.png');
 if(b.errors.length)throw Error(b.errors.join('\n'));
 fs.writeFileSync(out+'/VERIFY.json',JSON.stringify({status:'PASS',snapshotSha256:sha(d+'/REVIEW_SNAPSHOT.json'),artifacts:actual.length,references:manifest.sources.length,states:data.variants.length,contracts:manifest.functions.length,baselineVerification:baseline,checks,browserErrors:b.errors,captures:['01-viewer.png','02-package-workflow.png'].map(p=>({path:p,sha256:sha(out+'/'+p)})),productBuildRun:false,productTestRun:false,desktopInput:false},null,2)+'\n');
 console.log(JSON.stringify({status:'PASS',artifacts:actual.length,references:manifest.sources.length,checks:checks.length,states:data.variants.length,contracts:manifest.functions.length,report:out+'/VERIFY.json'}));
}finally{await b.close();}
