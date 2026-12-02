import fs from 'node:fs';import path from 'node:path';import vm from 'node:vm';import {browser} from './ui-review-browser.mjs';
const base='docs/drafts/tubekit/settings-layers-v1/R02',phase=process.argv[2]||'all',attempt=process.argv[3]||'r01',out=base+'/qa/'+phase+'-'+attempt;
if(fs.existsSync(out))throw Error('Unique attempt required');fs.mkdirSync(out,{recursive:true});
// Reuse the original acceptance definitions unchanged; adapt only real entry paths and wrapper inspection.
const old=fs.readFileSync('tools/qa-settings-layers-v1.mjs','utf8'),start=old.indexOf('const C='),end=old.indexOf('let list=');
const {scenarios,screenStates}=vm.runInNewContext(old.slice(start,end)+';({scenarios,screenStates})');
const report={checked_at:new Date().toISOString(),status:'FAIL',phase,scenarios:[],screens:[],input:[],errors:[],limits:['Local HTML fixture; no native/engine/disk/hardware acceptance','Behavior checks do not establish visual fidelity']};let b;
const aliases={'#parts':'#parts-list','#swatches':'#layer-colors','#geometry':'#tube-scene','#nest':'#tool-nest','#playback':'#sim-play'};
const menus={'#assign':'#tool-process','#select-all':'#tool-select','#deselect':'#tool-select','#create':'#tool-add','#import':'#tool-add','#save':'#tool-file','#open':'#tool-file','#new':'#tool-file','#export':'#tool-file'};
const fixtureIds=['reset-fixture','empty-fixture','result-context','clear-selection','late-context','busy-fixture','mixed-import','reader-capability','corrupt-snapshot','no-op-state','numeric-invalids','invalid-names','assign-invalids'];
async function readyMenu(selector){if(menus[selector]&&!await b.evaluate(`!!document.querySelector(${JSON.stringify(selector)})?.getClientRects().length`))await b.click(menus[selector]);}
async function action(a){let selector=aliases[a.selector]||a.selector;const js=JSON.stringify(selector),value=JSON.stringify(a.value),text=JSON.stringify(a.text);
 if(a.type==='click'){
  if(['#review-toggle','#review-close'].includes(selector))return;
  if(fixtureIds.includes(selector.slice(1))){await b.evaluate(`SLReview.run(${JSON.stringify(selector.slice(1))})`);return;}
  await readyMenu(selector);if(selector==='#sim-play'&&await b.evaluate(`document.querySelector('#sim-play').disabled`)){if(!await b.evaluate(`document.querySelector('#sim-play').title.includes('stale')`))throw Error('Playback unexpected disabled');return;}
  await b.click(selector);return;
 }
 if(a.type==='fill'){await b.fill(selector,a.value);return;}
 let expression;
 if(selector==='#inspect')expression=`SLReview.inspect().includes(${text})`;
 else if(selector==='#fixture-message')expression=`SLReview.fixtureMessage().includes(${text})`;
 else if(a.type==='assertText'&&selector==='#layer-colors')expression=`!!document.querySelector('#swatch-8')`;
 else if(a.type==='assertText'&&selector==='#result-rA'&&a.text==='Locked')expression=`document.querySelector('[data-lock="rA"]').checked`;
 else if(a.type==='assertText'&&selector==='#message'&&a.text==='stale result')expression=`document.querySelector('#message').textContent.includes('stale result')||document.querySelector('#sim-play').title.includes('stale result')`;
 else if(a.type==='assertText')expression=`document.querySelector(${js})?.textContent.includes(${text})`;
 else if(a.type==='assertValue')expression=`document.querySelector(${js})?.value===${value}`;
 else if(a.type==='assertHidden')expression=`!document.querySelector(${js})?.getClientRects().length`;
 else if(a.type==='waitFor'){await readyMenu(selector.split(':')[0]);expression=`!!document.querySelector(${js})`;}
 else throw Error('Unknown action '+a.type);
 if(!await b.evaluate(expression))throw Error('Assertion failed '+JSON.stringify(a));
}
async function check(label,expression){if(!await b.evaluate(expression))throw Error('Input check: '+label);report.input.push({label,status:'PASS'});}
try{
 b=await browser();report.profile=b.profile;
 if(['all','scenarios'].includes(phase))for(const [id,state,actions]of scenarios){const result={id,state,status:'FAIL',actions:0};try{await b.navigate(base+'/prototype.html?state='+state+'&review=1');for(const a of actions){await action(a);result.actions++;}result.status='PASS';}catch(error){result.error=error.message;}await b.capture(out+'/'+id+'.png');report.scenarios.push(result);console.log(JSON.stringify(result));}
 if(['all','screens','package'].includes(phase))for(const state of screenStates){const url=phase==='package'?'docs/drafts/tubekit/settings-layers-v1/review/SL-R02-P1/prototype.html':base+'/prototype.html';await b.navigate(url+'?state='+state);const metrics=await b.evaluate(`({width:innerWidth,height:innerHeight,dpr:devicePixelRatio,overflow:document.documentElement.scrollWidth>innerWidth||document.documentElement.scrollHeight>innerHeight,broken:[...document.images].filter(i=>!i.complete||!i.naturalWidth).length,dialogs:[...document.querySelectorAll('.overlay:not([hidden]) .dialog')].map(x=>{const r=x.getBoundingClientRect();return {x:r.x,y:r.y,width:r.width,height:r.height}})})`);await b.capture(out+'/'+state+'.png');report.screens.push({state,file:'qa/'+phase+'-'+attempt+'/'+state+'.png',status:metrics.overflow||metrics.broken||metrics.dialogs.some(r=>r.x<0||r.y<0||r.x+r.width>1366||r.y+r.height>768)?'FAIL':'PASS',metrics});}
 if(['all','input'].includes(phase)){
 await b.navigate(base+'/prototype.html?review=1');await b.click('#contour-c1');await check('Pointer deselects SVG',`document.querySelector('#selection-summary').textContent.includes('0 selected')`);await b.click('#contour-c1');await check('Pointer selects SVG',`document.querySelector('#selection-summary').textContent.includes('1 selected')`);
 await b.click('#settings');await check('Editor focuses name',`document.activeElement.id==='layer-name'`);await b.key('Tab','Tab',9,8);await check('Shift Tab stays in modal',`!!document.activeElement.closest('#editor-overlay')`);
 await b.click('#edit-row-2');await b.fill('#layer-name','Abandoned');await b.key('Escape','Escape',27);await check('Escape discards/clean',`document.querySelector('#editor-overlay').hidden&&document.querySelector('#document-status').textContent.includes('clean')`);
 await b.click('#settings');await b.click('#edit-row-2');await check('Draft discarded',`document.querySelector('#layer-name').value==='Layer 2'`);await b.fill('#layer-name','');await b.click('#editor-apply');await check('Invalid Apply focuses bad field',`document.activeElement.id==='layer-name'&&!document.querySelector('#editor-error').hidden`);await b.key('Escape','Escape',27);
 await action({type:'click',selector:'#assign'});await b.key('Escape','Escape',27);await check('Escape Assign preserves selection',`document.querySelector('#assign-overlay').hidden&&document.querySelector('#selection-summary').textContent.includes('1 selected')`);
 await action({type:'click',selector:'#import'});await b.key('Escape','Escape',27);await check('Escape Import preserves parts',`document.querySelector('#import-overlay').hidden&&document.querySelector('#part-count').textContent.includes('2 types')`);
 await b.click('#settings');await b.click('#edit-row-2');await b.fill('#layer-name','Committed');await b.click('#editor-apply');await action({type:'click',selector:'#new'});await b.key('Escape','Escape',27);await check('Escape dirty keeps document',`document.querySelector('#dirty-overlay').hidden&&document.querySelector('#part-count').textContent.includes('2 types')`);
 await b.click('#settings');for(let i=0;i<35;i++)await b.key('Tab','Tab',9);await check('Repeated Tab cannot escape',`!!document.activeElement.closest('#editor-overlay')`);await check('Apply visible within client',`(()=>{const r=document.querySelector('#editor-apply').getBoundingClientRect();return r.x>=0&&r.y>=0&&r.right<=1366&&r.bottom<=768})()`);await b.capture(out+'/pointer-keyboard.png');
 }
 report.errors=b.errors;report.status=!report.errors.length&&report.scenarios.every(r=>r.status==='PASS')&&report.screens.every(r=>r.status==='PASS')?'PASS':'FAIL';
}catch(error){report.errors.push(error.stack);}finally{if(b)await b.close();}
fs.writeFileSync(out+'/REPORT.json',JSON.stringify(report,null,2)+'\n',{flag:'wx'});console.log(JSON.stringify({status:report.status,scenarios:report.scenarios.length,actions:report.scenarios.reduce((n,r)=>n+r.actions,0),screens:report.screens.length,input:report.input.length,errors:report.errors,out}));process.exitCode=report.status==='PASS'?0:1;
