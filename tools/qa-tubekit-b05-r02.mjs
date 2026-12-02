import fs from 'node:fs';
import assert from 'node:assert/strict';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const base=process.argv[2]||'docs/drafts/tubekit/B05/R02';
const filter=process.argv[3];
const d=JSON.parse(fs.readFileSync(base+'/REVIEW_DATA.json','utf8'));
const click=selector=>({type:'click',selector});
const text=(selector,text)=>({type:'assertText',selector,text});
const value=(selector,value)=>({type:'assertValue',selector,value});
const fill=(selector,value)=>({type:'fill',selector,value});
const visible=selector=>({type:'waitFor',selector,timeout_ms:800});
const flows={
 'stable-geometry':['nested',[
  click('#tool-sort'),click('#sort-manual'),click('#contour-2'),click('#contour-1'),click('#manual-apply'),
  text('#context-summary','Order: 2 → 1'),visible('#contours>g:first-child #contour-1'),text('#contours>g:first-child .contour-order','2'),text('#contours>g:nth-child(2) .contour-order','1')
 ]],
 'manual-stage-locks':['nested',[
  click('#tool-sort'),click('#sort-manual'),visible('#demand-0:disabled'),visible('#result-0:disabled'),visible('#tool-nest:disabled'),visible('#sim-play:disabled'),visible('#sim-progress:disabled'),
  click('#contour-4'),click('#contour-4'),text('#sequence-hint','4'),visible('#contours>g:last-child .manual-picked'),click('#manual-cancel'),text('#context-summary','Order: 1 → 2 → 3 → 4'),visible('#demand-0:enabled'),
  click('#tool-sort'),click('#sort-manual'),click('#contour-4'),click('#contour-1'),click('#manual-apply'),text('#context-summary','Order: 4 → 1 → 2 → 3'),text('#results','3.367%'),text('#remaining-0','0 unplaced / 3 requested')
 ]],
 'face-confirm-cancel':['sort-applied',[
  click('#tool-sort'),click('#sort-face'),fill('#segment-length','0'),click('#dialog-confirm'),text('#form-error','positive'),click('#dialog-cancel'),text('#context-summary','Order: 4 → 1 → 2 → 3'),
  click('#tool-sort'),click('#sort-face'),fill('#segment-length','125'),click('#dialog-confirm'),text('#context-summary','Order: 1 → 2 → 3 → 4'),text('#context-summary','125 mm'),text('#results','5798'),
  click('#tool-sort'),click('#sort-manual'),click('#contour-4'),click('#manual-apply'),click('#tool-sort'),click('#sort-y'),text('#context-summary','Order: 1 → 2 → 3 → 4')
 ]],
 'selected-playback':['sort-applied',[
  click('#contour-4'),click('#sim-play'),text('#sim-scope','Selected 1 / 4'),visible('#contours>g:last-child .head-marker'),visible('#demand-0:disabled'),visible('#lock-1:disabled'),visible('#tool-sort:disabled'),
  fill('#sim-speed','4'),value('#sim-speed','4'),fill('#sim-progress','60'),click('#sim-stop'),text('#sim-label','Stopped'),text('#context-summary','Order: 4 → 1 → 2 → 3'),text('#results','5798'),visible('#demand-0:enabled'),
  fill('#sim-progress','42'),value('#sim-progress','42'),visible('#contours>g:last-child .head-marker'),click('#contour-4'),value('#sim-progress','0'),text('#sim-scope','All 4')
 ]],
 'all-playback-complete':['nested',[
  click('#sim-play'),text('#sim-scope','All 4'),fill('#sim-progress','100'),visible('#sim-play:enabled'),text('#sim-label','Complete'),value('#sim-progress','100'),text('#context-summary','Order: 1 → 2 → 3 → 4'),
  click('#sim-play'),text('#sim-label','Playing'),click('#sim-stop'),visible('#tool-sort:enabled'),text('#remaining-0','0 unplaced / 3 requested')
 ]],
 'stale-sort-guard':['nested',[
  fill('#demand-0','4'),text('#context-summary','STALE'),visible('#sim-play:disabled'),click('#tool-sort'),text('#dialog-content','Rebuild stale'),click('#dialog-cancel'),text('#context-summary','Order: 1 → 2 → 3 → 4'),text('#results','5798')
 ]],
 'empty-current-guard':['loaded',[
  visible('#sim-play:disabled'),click('#tool-sort'),text('#dialog-content','non-empty'),click('#dialog-cancel'),text('#results-empty','No nesting results')
 ]]
};
const out='debug_output/tubekit-b05-r02-qa-'+new Date().toISOString().replace(/[-:.]/g,'');
const jobs=d.variants.map(v=>({name:'state-'+v.state,state:v.state,actions:[]}));
for(const [name,[state,actions]]of Object.entries(flows))jobs.push({name,state,actions});
const results=[];
for(const j of jobs.filter(j=>!filter||j.name===filter)){
 const q=await capture({project:process.cwd(),width:1366,height:768,url:base+'/prototype.html?state='+j.state,out:out+'/'+j.name+'.png',actions:j.actions});
 const row={name:j.name,status:q.status,checks:q.checks.length,errors:q.errors,metrics:q.metrics,image:out+'/'+j.name+'.png'};
 results.push(row);console.log(JSON.stringify(row));
}
const report={candidate:base,status:results.every(x=>x.status==='PASS')?'PASS':'FAIL',steps:results.reduce((n,x)=>n+x.checks,0),results,visual_inspection:'NOT_RECORDED: actual PNGs must be opened separately',source_app_verification:false};
fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify(report,null,2)+'\n',{flag:'wx'});console.log(JSON.stringify({status:report.status,steps:report.steps,captures:results.length,report:out+'/SUMMARY.json'}));assert.equal(report.status,'PASS');
