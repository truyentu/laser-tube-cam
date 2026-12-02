import fs from 'node:fs';
import assert from 'node:assert/strict';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const base=process.argv[2]||'docs/drafts/tubekit/B06/R02',filter=process.argv[3];
const d=JSON.parse(fs.readFileSync(base+'/REVIEW_DATA.json','utf8'));
const click=selector=>({type:'click',selector}),text=(selector,text)=>({type:'assertText',selector,text}),value=(selector,value)=>({type:'assertValue',selector,value}),fill=(selector,value)=>({type:'fill',selector,value}),visible=selector=>({type:'waitFor',selector,timeout_ms:900}),hidden=selector=>({type:'assertHidden',selector});
const file=(id)=>[click('#tool-file'),click('#file-'+id)];
const flows={
 'selected-regression':['export-selected',[click('#dialog-confirm'),text('#export-preview','Results: 1'),text('#export-preview','1 placements × 1 repeats'),text('#results','5798'),text('#context-summary','2 placements / stock')]],
 'scope-read-only':['nested',[
  click('#result-check-0'),...file('export'),fill('#export-scope','selected'),click('#dialog-confirm'),text('#export-preview','Scope: selected'),text('#export-preview','Results: 1'),text('#export-preview','Used span: 100 mm'),text('#export-preview','Remnant: 5900 mm'),click('#dialog-confirm'),
  text('#context-summary','2 placements / stock'),text('#dirty-label','Unsaved changes'),...file('export'),click('#dialog-confirm'),text('#export-preview','Scope: current'),text('#export-preview','2 placements × 1 repeats'),text('#export-preview','Used span: 202 mm'),text('#export-preview','Order: 1→2→3→4'),click('#dialog-cancel'),
  ...file('export'),fill('#export-scope','all'),click('#dialog-confirm'),text('#export-preview','Results: 2'),text('#export-preview','1 placements × 1 repeats'),text('#export-preview','2 placements × 1 repeats'),text('#export-preview','Stock: 6000 mm'),text('#export-preview','No file written'),click('#dialog-confirm'),text('#remaining-0','0 unplaced / 3 requested')
 ]],
 'dirty-cancel-clears-pending':['nested',[
  ...file('new'),text('#dialog-title','Unsaved changes'),click('#dialog-cancel'),text('#results','5798'),...file('open'),click('#dialog-confirm'),text('#save-next','Open project'),fill('#filename','bad.epf'),click('#dialog-confirm'),text('#form-error','.review.json'),click('#dialog-cancel'),text('#document-title','Untitled'),
  ...file('save'),fill('#filename','retained.review.json'),click('#dialog-confirm'),hidden('#flow-dialog'),text('#document-title','retained.review.json'),text('#results','5798'),text('#dirty-label','retained in this tab'),...file('new'),text('#viewport-title','Empty CAM workspace'),text('#results-empty','No nesting results')
 ]],
 'save-new-open-retained':['sort-applied',[
  ...file('new'),click('#dialog-confirm'),text('#save-next','New project'),fill('#filename','source.review.json'),click('#dialog-confirm'),text('#viewport-title','Empty CAM workspace'),...file('open'),click('#open-saved'),text('#open-preview','2 results'),click('#dialog-confirm'),text('#context-summary','Order: 4 → 1 → 2 → 3'),text('#results','3.367%'),value('#demand-0','3'),visible('#result-check-0:not(:checked)'),
  fill('#demand-0','4'),...file('open'),click('#discard-changes'),click('#open-saved'),click('#dialog-confirm'),value('#demand-0','3'),text('#context-summary','Order: 4 → 1 → 2 → 3')
 ]],
 'dirty-discard-fixture':['nested',[
  ...file('open'),click('#discard-changes'),click('#open-fixture'),text('#open-preview','3-part'),click('#dialog-confirm'),text('#library-note','3 part types'),text('#results-empty','No nesting results'),text('#document-title','Tube job fixture'),...file('new'),text('#viewport-title','Empty CAM workspace')
 ]],
 'snapshot-keeps-stale':['nested',[
  fill('#demand-0','4'),...file('save'),click('#dialog-confirm'),...file('new'),...file('open'),click('#open-saved'),click('#dialog-confirm'),value('#demand-0','4'),text('#context-summary','STALE'),...file('export'),click('#dialog-confirm'),text('#form-error','stale'),click('#dialog-cancel'),text('#results','5798')
 ]],
 'invalid-and-unchecked':['export-current',[
  fill('#filename','folder/name.ltcp'),click('#dialog-confirm'),text('#form-error','no path'),fill('#filename','wrong.epf'),click('#dialog-confirm'),text('#form-error','.ltcp'),fill('#filename','valid.ltcp'),fill('#export-scope','selected'),click('#dialog-confirm'),text('#form-error','at least one'),click('#dialog-cancel'),text('#context-summary','2 placements'),
  ...file('export'),fill('#export-scope','all'),click('#dialog-cancel'),...file('export'),value('#export-scope','current'),text('#results','5798'),click('#dialog-cancel')
 ]],
 'empty-and-no-current':['new-empty',[
  ...file('export'),click('#dialog-confirm'),text('#form-error','non-empty'),click('#dialog-cancel'),...file('open'),click('#dialog-confirm'),...file('export'),click('#dialog-confirm'),text('#form-error','non-empty'),click('#dialog-cancel'),text('#results-empty','No nesting results')
 ]],
 'open-cancel-does-not-restore':['open-retained',[
  click('#dialog-cancel'),fill('#demand-0','4'),...file('open'),click('#discard-changes'),click('#open-saved'),click('#dialog-cancel'),value('#demand-0','4'),text('#context-summary','STALE'),text('#dirty-label','Unsaved changes')
 ]]
};
const out='debug_output/tubekit-b06-r02-qa-'+new Date().toISOString().replace(/[-:.]/g,'');
const jobs=d.variants.map(v=>({name:'state-'+v.state,state:v.state,actions:[]}));for(const [name,[state,actions]]of Object.entries(flows))jobs.push({name,state,actions});
const results=[];for(const j of jobs.filter(j=>!filter||j.name===filter)){
 const q=await capture({project:process.cwd(),width:1366,height:768,url:base+'/prototype.html?state='+j.state,out:out+'/'+j.name+'.png',actions:j.actions});
 const row={name:j.name,status:q.status,checks:q.checks.length,errors:q.errors,metrics:q.metrics,image:out+'/'+j.name+'.png'};results.push(row);console.log(JSON.stringify(row));
}
const report={candidate:base,status:results.every(x=>x.status==='PASS')?'PASS':'FAIL',steps:results.reduce((n,x)=>n+x.checks,0),results,visual_inspection:'NOT_RECORDED',source_app_verification:false};fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify(report,null,2)+'\n',{flag:'wx'});console.log(JSON.stringify({status:report.status,steps:report.steps,captures:results.length,report:out+'/SUMMARY.json'}));assert.equal(report.status,'PASS');
