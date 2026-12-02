import fs from 'node:fs';import assert from 'node:assert/strict';import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const base=process.argv[2]||'docs/drafts/tubekit/B07/R01',filter=process.argv[3];
const C=selector=>({type:'click',selector}),F=(selector,value)=>({type:'fill',selector,value}),T=(selector,text)=>({type:'assertText',selector,text}),V=(selector,value)=>({type:'assertValue',selector,value}),W=selector=>({type:'waitFor',selector,timeout_ms:1000}),H=selector=>({type:'assertHidden',selector});
const file=n=>[C('#tool-file'),C('#file-'+n)];
const states=['workspace','part-context','selected','add-menu','display-menu','view-menu','layer','dirty','notice','chooser','diameter','parameters','diameter-error','parameter-error','circle-created','import-bridge','compensation','crafted','nested','craft-stale','locked-stale','locked-demand','retained','export-preview'];
const flows={
 'circle-to-export':['new-empty',[
  C('#tool-add'),C('#add-standard'),C('#profile-circle'),F('#outside-diameter','80'),C('#dialog-confirm'),F('#tube-wall','3'),F('#tube-length','100'),F('#left-axis','X'),F('#left-angle','25'),C('#wizard-back'),V('#outside-diameter','80'),C('#dialog-confirm'),V('#left-axis','X'),V('#left-angle','25'),C('#dialog-confirm'),T('#parts-list','Circle D80'),T('#results-empty','No nesting results'),
  C('#contour-1'),C('#tool-comp'),F('#craft-scope','selected'),F('#comp-offset','0.2'),C('#dialog-confirm'),T('#identity-summary','c1 · Compensation: outward 0.2 mm'),T('#identity-summary','c2 · Compensation: none'),F('#demand-0','3'),C('#tool-nest'),F('#stock-length-0','202'),C('#dialog-confirm'),T('#results','2'),T('#remaining-0','0 unplaced / 3 requested'),C('#result-0'),C('#tool-sort'),C('#sort-manual'),C('#contour-4'),C('#contour-1'),C('#manual-apply'),T('#context-summary','Order: 4 → 1 → 2 → 3'),C('#sim-play'),W('#tool-add:disabled'),W('#tool-comp:disabled'),F('#sim-progress','45'),C('#sim-stop'),C('#export-current'),C('#dialog-confirm'),T('#export-preview','2 placements × 1 repeats'),T('#export-preview','Craft revision: 1'),T('#export-preview','outward'),T('#export-preview','No file written')
 ]],
 'wizard-cancel-isolation':['workspace',[
  C('#contour-4'),C('#tool-add'),C('#add-standard'),C('#profile-circle'),F('#outside-diameter','0'),C('#dialog-confirm'),T('#form-error','positive'),F('#outside-diameter','70'),C('#dialog-confirm'),F('#tube-wall','50'),C('#dialog-confirm'),T('#form-error','smaller than radius'),C('#dialog-cancel'),T('#parts-list','Circle D100'),T('#results','5798'),W('#contour-4'),T('#context-summary','2 placements'),C('#tool-add'),C('#add-standard'),C('#profile-circle'),V('#outside-diameter','100'),C('#dialog-cancel'),T('#remaining-0','0 unplaced / 3 requested')
 ]],
 'craft-scope-cancel':['part-context',[
  C('#tool-comp'),F('#craft-scope','selected'),C('#dialog-confirm'),T('#form-error','at least one'),C('#dialog-cancel'),T('#identity-summary','revision 0'),C('#contour-1'),C('#tool-comp'),F('#comp-offset','-1'),C('#dialog-confirm'),T('#form-error','non-negative'),F('#comp-offset','0.3'),C('#comp-cutoffs'),C('#dialog-confirm'),T('#form-error','No matching'),C('#dialog-cancel'),T('#identity-summary','Compensation: none'),C('#tool-comp'),F('#craft-scope','selected'),F('#comp-mode','inward'),F('#comp-offset','0.3'),C('#dialog-confirm'),T('#identity-summary','c1 · Compensation: inward 0.3 mm'),T('#identity-summary','c2 · Compensation: none'),T('#results','5798')
 ]],
 'locked-craft-revision':['crafted',[
  C('#result-1'),C('#tool-sort'),T('#dialog-content','Rebuild stale'),C('#dialog-cancel'),C('#export-current'),C('#dialog-confirm'),T('#form-error','stale'),C('#dialog-cancel'),C('#tool-nest'),C('#dialog-confirm'),T('#form-error','stale Craft revision'),C('#dialog-cancel'),T('#results','5798'),C('#lock-0'),C('#tool-nest'),C('#dialog-confirm'),T('#remaining-0','0 unplaced / 3 requested'),C('#export-current'),C('#dialog-confirm'),T('#export-preview','Craft revision: 1'),T('#export-preview','0.15'),T('#export-preview','Used span: 304 mm')
 ]],
 'locked-demand-guard':['nested',[
  F('#demand-0','0'),C('#tool-nest'),C('#dialog-confirm'),T('#form-error','Locked placements exceed demand'),C('#dialog-cancel'),T('#results','5900'),T('#results','5798'),C('#lock-0'),C('#tool-nest'),C('#dialog-confirm'),T('#results-empty','No nesting results'),V('#demand-0','0')
 ]],
 'snapshot-retains-craft-and-order':['part-context',[
  C('#tool-comp'),F('#comp-offset','0.25'),C('#dialog-confirm'),C('#lock-0'),C('#tool-nest'),C('#dialog-confirm'),C('#tool-sort'),C('#sort-manual'),C('#contour-4'),C('#manual-apply'),...file('save'),F('#filename','complete.review.json'),C('#dialog-confirm'),...file('new'),T('#viewport-title','Empty CAM workspace'),...file('open'),C('#open-saved'),C('#dialog-confirm'),T('#context-summary','Order: 4 → 1'),T('#identity-summary','Craft revision 1 / current 1'),C('#part-0'),T('#identity-summary','outward 0.25 mm'),T('#parts-list','3 requested'),...file('export'),F('#export-scope','all'),C('#dialog-confirm'),T('#export-preview','0.25')
 ]],
 'import-append-isolation':['workspace',[
  C('#tool-add'),C('#add-import'),C('#dialog-confirm'),T('#form-error','Choose'),C('#choose-step'),C('#import-holes'),C('#dialog-cancel'),T('#library-note','1 part types'),T('#results','5798'),C('#tool-add'),C('#add-import'),C('#choose-step'),C('#dialog-confirm'),T('#library-note','2 part types'),T('#parts-list','D50'),T('#results','5798'),T('#identity-summary','Part p1'),C('#tool-sort'),T('#dialog-content','non-empty'),C('#dialog-cancel'),C('#result-1'),T('#context-summary','STALE')
 ]],
 'current-checks-view-separate':['workspace',[
  C('#result-check-0'),C('#part-check-0'),C('#part-0'),C('#tool-select'),C('#select-contours'),W('#contour-1[data-contour-key="p0:c1"]'),W('#contour-2[data-contour-key="p0:c2"]'),C('#tool-display'),C('#display-serial'),C('#tool-display'),C('#display-starts'),C('#tool-view'),C('#view-top'),C('#layer-4'),T('#view-state','Top schematic · Layer 4'),T('#remaining-0','3 requested'),C('#result-1'),T('#context-summary','2 placements'),C('#export-current'),F('#export-scope','selected'),C('#dialog-confirm'),T('#export-preview','1 placements × 1 repeats'),T('#export-preview','Scope: selected')
 ]],
 'pending-cancel-after-craft':['crafted',[
  ...file('new'),C('#dialog-confirm'),T('#save-next','New project'),C('#dialog-cancel'),...file('save'),C('#dialog-confirm'),H('#flow-dialog'),C('#part-0'),T('#identity-summary','0.15 mm'),T('#results','5798'),...file('open'),C('#dialog-cancel'),T('#identity-summary','0.15 mm')
 ]],
 'stable-identity-after-sort':['workspace',[
  W('#contour-1[data-contour-key="r2:slot1 → p0:c1"]'),C('#tool-sort'),C('#sort-manual'),C('#contour-4'),C('#manual-apply'),W('#contours>g:first-child #contour-1[data-contour-key="r2:slot1 → p0:c1"]'),T('#contours>g:first-child .contour-order','2'),...file('save'),C('#dialog-confirm'),...file('new'),...file('open'),C('#open-saved'),C('#dialog-confirm'),W('#contour-1[data-contour-key="r2:slot1 → p0:c1"]'),T('#context-summary','Order: 4 → 1 → 2 → 3')
 ]]
};
const out='debug_output/tubekit-b07-qa-'+new Date().toISOString().replace(/[-:.]/g,'');const jobs=states.map(state=>({name:'state-'+state,state,actions:[]}));for(const [name,[state,actions]]of Object.entries(flows))jobs.push({name,state,actions});
const results=[];for(const j of jobs.filter(j=>!filter||filter.split(',').includes(j.name))){const r=await capture({project:process.cwd(),width:1366,height:768,url:base+'/prototype.html?state='+j.state,out:out+'/'+j.name+'.png',actions:j.actions});const row={name:j.name,status:r.status,checks:r.checks.length,errors:r.errors,metrics:r.metrics,image:out+'/'+j.name+'.png'};results.push(row);console.log(JSON.stringify(row));}
const q={status:results.every(r=>r.status==='PASS')?'PASS':'FAIL',steps:results.reduce((n,r)=>n+r.checks,0),results,visual_inspection:'NOT_RECORDED'};fs.writeFileSync(out+'/SUMMARY.json',JSON.stringify(q,null,2)+'\n',{flag:'wx'});console.log(JSON.stringify({status:q.status,steps:q.steps,captures:results.length,report:out+'/SUMMARY.json'}));assert.equal(q.status,'PASS');
