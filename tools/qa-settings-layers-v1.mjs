import fs from 'node:fs';
import path from 'node:path';
import {capture} from '../docs/skills/inspire/scripts/capture.mjs';
const base='docs/drafts/tubekit/settings-layers-v1/R01';
const [phase='scenarios',attempt='r01',only='']=process.argv.slice(2);
if(!['scenarios','screens','package'].includes(phase)||!/^[-a-zA-Z0-9]+$/.test(attempt))throw Error('Invalid phase or attempt');
const C=selector=>({type:'click',selector}),F=(selector,value)=>({type:'fill',selector,value}),T=(selector,text)=>({type:'assertText',selector,text}),V=(selector,value)=>({type:'assertValue',selector,value}),H=selector=>({type:'assertHidden',selector}),W=selector=>({type:'waitFor',selector});
const tools=[C('#review-toggle')],end=[C('#review-close')];
const inspect=(...texts)=>[...tools,...texts.map(t=>T('#inspect',t)),...end];
const row2=[C('#settings'),C('#edit-row-2')];
const scenarios=[
 ['SL-A01','empty',[T('#part-count','0 types'),T('#swatches','L8'),T('#document-status','clean'),C('#settings'),T('#layer-rows','Default Cut'),T('#role-badge','Default Cut'),C('#edit-row-8'),T('#role-badge','Default Mark'),W('#layer-intent:disabled'),C('#editor-cancel')]],
 ['SL-A02','workspace',[...row2,F('#layer-name','Default Cut'),F('#layer-color','#abcdef'),C('#editor-apply'),...inspect('contentRevision: 1','pA craft: 0','c2:L2','rA locked: true | Fresh'),...row2,V('#layer-color','#ABCDEF')]],
 ['SL-A03','invalid',[T('#editor-error','Name requires'),...tools,C('#invalid-names'),T('#fixture-message','4/4 rejected'),...end,F('#layer-name','Valid'),F('#layer-color','#123'),C('#editor-apply'),T('#editor-error','Color requires')]],
 ['SL-A04','editor',[F('#layer-name','Abandoned'),C('#edit-row-3'),C('#edit-row-2'),V('#layer-name','Abandoned'),C('#editor-cancel'),...row2,V('#layer-name','Layer 2'),C('#editor-close'),...tools,C('#no-op-state'),...end,...row2,F('#feedrate','3000.0'),T('#editor-apply','No changes'),W('#editor-apply:disabled'),C('#editor-cancel'),...inspect('contentRevision: 0')]],
 ['SL-A05','workspace',[C('#swatch-4'),T('#document-status','clean'),C('#create'),T('#bindings','L1'),T('#active-layer-label','L4'),...inspect('contentRevision: 1','autoOperations: 0','p3 craft: 0','c1:L1')]],
 ['SL-A06','assign',[T('#matched','1'),T('#changed','1'),C('#assign-apply'),T('#message','Assigned 1 of 1'),T('#result-rA','Stale'),T('#result-rC','Fresh'),...inspect('pA craft: 1 demand: 3 | c1:L2','pB craft: 0 demand: 2 | c1:L2','rA locked: true | LayerAssignmentChanged','order: c1,c2,c3')]],
 ['SL-A07','all',[T('#matched','1'),T('#changed','1'),C('#assign-apply'),...inspect('pA craft: 1 demand: 3 | c1:L1, c2:L3, c3:L8','pB craft: 0 demand: 2 | c1:L2, c2:L2')]],
 ['SL-A08','no-selection',[T('#matched','0'),T('#assign-state','No matching'),W('#assign-apply:disabled'),C('#assign-cancel'),C('#select-all'),C('#assign'),F('#assign-filter','cutoff'),T('#assign-state','Already assigned'),W('#assign-apply:disabled'),C('#assign-cancel'),C('#deselect'),C('#assign'),F('#assign-filter','mark'),T('#matched','0'),C('#assign-cancel')]],
 ['SL-A09','workspace',[...tools,C('#result-context'),...end,W('#assign:disabled'),T('#assign-reason','Activate a source part'),C('#settings'),T('#editor-title','Project layers'),C('#editor-cancel'),...tools,C('#empty-fixture'),...end,W('#assign:disabled'),C('#settings'),T('#role-badge','Default Cut')]],
 ['SL-A10','mixed',[T('#before-layer','Mixed'),T('#matched','3'),T('#changed','2'),C('#assign-cancel'),...inspect('contentRevision: 0','c1:L1, c2:L2, c3:L8'),C('#assign'),C('#scope-all'),F('#assign-target','layer-02'),C('#assign-apply'),...inspect('contentRevision: 1','c1:L2, c2:L2, c3:L2')]],
 ['SL-A11','assign',[...tools,C('#assign-invalids'),T('#fixture-message','3/3 rejected'),C('#late-context'),...end,C('#assign-apply'),T('#assign-error','Context changed'),...inspect('contentRevision: 0','pA craft: 0')]],
 ['SL-A12','editor',[F('#feedrate','1200'),F('#power','500'),F('#pierceTime','0'),F('#layer-intent','engrave'),V('#feedrate',''),V('#power',''),W('#pierceTime:disabled'),T('#intent-notice','cleared'),T('#edit-impact','2 affected part(s) · 3 result(s), 1 locked'),C('#editor-apply'),...inspect('pA craft: 1','pB craft: 1','L2 Layer 2 #FFFF00 engrave | feedrate=unset power=unset pierce=unset')]],
 ['SL-A13','editor',[C('#edit-row-7'),F('#feedrate','50'),T('#edit-impact','0 affected part(s)'),C('#editor-apply'),...inspect('contentRevision: 1','pA craft: 0','pB craft: 0','rA locked: true | Fresh')]],
 ['SL-A14','editor',[T('#readiness','Not set: Feedrate, Power, Pierce time'),F('#feedrate','1200'),T('#readiness','Power, Pierce time'),C('#editor-apply'),...inspect('L2 Layer 2 #FFFF00 cut | feedrate=1200 power=unset pierce=unset'),C('#settings'),C('#edit-row-2'),T('#readiness','Preview unavailable')]],
 ['SL-A15','editor',[...tools,C('#numeric-invalids'),T('#fixture-message','7/7 rejected'),...end,F('#feedrate','1200'),F('#power','0'),C('#editor-apply'),T('#editor-error','greater than 0'),F('#power','500'),F('#pierceTime','-1'),C('#editor-apply'),T('#editor-error','at least 0'),F('#pierceTime','0'),C('#editor-apply'),...inspect('feedrate=1200 power=500 pierce=0')]],
 ['SL-A16','engrave',[W('#pierceTime:disabled'),T('#pierce-note','Not applicable'),F('#feedrate','800'),F('#power','80'),T('#readiness','engine capability not verified'),C('#editor-apply'),...inspect('L8 Mark / Engrave #FF7F38 engrave | feedrate=800 power=80 pierce=unset')]],
 ['SL-A17','editor',[F('#power','50'),T('#edit-impact','3 result(s), 1 locked'),C('#editor-apply'),...inspect('rA locked: true | LayerSuggestionsChanged','rB locked: false | LayerSuggestionsChanged','rC locked: false | LayerSuggestionsChanged','autoOperations: 0')]],
 ['SL-A18','assign',[C('#assign-cancel'),...row2,F('#layer-name','Abandoned'),F('#power','NaN'),C('#editor-apply'),T('#editor-error','complete en-US'),C('#editor-cancel'),...inspect('contentRevision: 0 | savedRevision: 0','selection: c1','pA craft: 0')]],
 ['SL-A19','import',[T('#import-preview','New contour → L8'),F('#import-mapping','layer-03'),T('#import-preview','overrides recognized default'),C('#recognize'),T('#import-preview','Recognition OFF'),C('#recognize'),F('#import-mapping',''),F('#import-source','unknown'),T('#import-preview','Acknowledge'),W('#import-apply:disabled'),C('#import-ack'),T('#import-preview','New contour → L1'),C('#import-cancel'),T('#part-count','2 types'),C('#import'),C('#import-apply'),T('#part-count','3 types'),...inspect('p3 craft: 0 demand: 1 | c1:L8')]],
 ['SL-A20','import-blocked',[T('#import-preview','MixedSegmentMappingUnsupported'),C('#recognize'),T('#import-preview','MixedSegmentMappingUnsupported'),C('#import-cancel'),...tools,C('#mixed-import'),C('#reader-capability'),...end,C('#import'),W('#recognize:disabled'),T('#import-preview','Reader capability unavailable'),C('#import-cancel'),T('#part-count','2 types')]],
 ['SL-A21','stale',[C('#nest'),T('#message','stale locked'),C('#export'),T('#message','stale result'),C('#playback'),T('#message','stale result'),C('#save'),T('#document-status','clean'),T('#result-rA','Locked'),T('#result-rA','Stale'),...inspect('contentRevision: 1 | savedRevision: 1','rA locked: true | LayerAssignmentChanged')]],
 ['SL-A22','editor',[F('#layer-name','Shared cut'),F('#power','40'),C('#edit-row-8'),F('#feedrate','100'),C('#editor-apply'),...inspect('contentRevision: 1','pA craft: 1','pB craft: 1','rA locked: true | LayerSuggestionsChanged')]],
 ['SL-A23','editor',[F('#pierceTime','0'),C('#editor-apply'),C('#save'),C('#swatch-4'),C('#select-all'),C('#open'),...tools,T('#inspect','selection: none'),T('#inspect','activeView: L1'),T('#inspect','pierce=0'),T('#inspect','rA locked: true | LayerSuggestionsChanged'),C('#corrupt-snapshot'),T('#fixture-message','Invalid snapshot rejected'),T('#inspect','contentRevision: 1 | savedRevision: 1'),...end]],
 ['SL-A24','workspace',[C('#save'),...row2,F('#layer-name','Changed'),C('#editor-apply'),C('#new'),T('#dirty-destination','New project'),C('#dirty-cancel'),T('#part-count','2 types'),C('#open'),C('#dirty-save'),T('#document-status','clean'),...row2,V('#layer-name','Layer 2'),T('.settings-summary','English (en-US)'),F('#layer-name','Abandoned draft'),C('#editor-close'),C('#new'),T('#part-count','0 types'),C('#settings'),V('#layer-name','Default Cut')]]
];
const screenStates=['workspace','empty','editor','metadata','invalid','assign','all','mixed','no-selection','suggestions','intent','engrave','result','stale','import','import-blocked','dirty'];
let list=phase==='scenarios'?scenarios:screenStates.map(state=>[state,state,[]]);
if(only)list=list.filter(x=>only.split(',').includes(x[0]));
const outDir=path.join(base,'qa',phase+'-'+attempt);fs.mkdirSync(outDir,{recursive:true});
const results=[];
for(const [id,state,actions] of list){
 const actionFile=path.join(outDir,id+'.actions.json');fs.writeFileSync(actionFile,JSON.stringify(actions,null,2)+'\n',{flag:'wx'});
 const url=phase==='package'?'docs/drafts/tubekit/settings-layers-v1/review/SL-R01-P1/prototype.html':base+'/prototype.html';
 try{const r=await capture({project:'.',url:url+'?state='+state,width:1366,height:768,out:path.join(outDir,id+'.png'),actions});results.push({id,state,status:r.status,checks:r.checks.length,failed:r.checks.filter(c=>c.status==='FAIL'),errors:r.errors,image:r.image,metrics:r.metrics});}
 catch(error){results.push({id,state,status:'FAIL',error:error.message});}
 console.log(JSON.stringify(results.at(-1)));
}
const report={phase,attempt,checked_at:new Date().toISOString(),status:results.every(r=>r.status==='PASS')?'PASS':'FAIL',unique_scenarios:results.length,total_actions:results.reduce((n,r)=>n+(r.checks||0),0),results,limits:['In-tab review fixture only; no native parity, product engine, real file I/O or machine acceptance','Capture PASS is separate from model visual inspection']};
fs.writeFileSync(path.join(outDir,'REPORT.json'),JSON.stringify(report,null,2)+'\n',{flag:'wx'});
process.exitCode=report.status==='PASS'?0:1;
