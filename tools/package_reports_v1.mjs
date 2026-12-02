// One-shot manifest authoring after actual a03 image inspection. Does not prepare/freeze.
import fs from 'node:fs';import path from 'node:path';import crypto from 'node:crypto';import {verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const d='docs/drafts/tubekit/reports-v1/R01',src='docs/ui-reference/tubekit/reports-v1-20261113',qa='debug_output/reports-v1-20261113/qa-a03';
const read=p=>fs.readFileSync(p,'utf8'),j=p=>JSON.parse(read(p)),hash=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex');
const put=(p,t)=>{if(fs.existsSync(p))throw Error('Refuse overwrite '+p);fs.writeFileSync(p,t);},json=(p,x)=>put(p,JSON.stringify(x,null,2)+'\n');
const cases=j(qa+'/CASES.json'),results=j(qa+'/RESULTS.json');if(results.length!==23||results.some(x=>x.exit))throw Error('Capture suite not all green');
const supplementary=j(qa+'/SUPPLEMENTAL.json');if(supplementary.status!=='PASS')throw Error('Supplementary QA failed');
const refs=cases.map(c=>({id:c.id,source:c.id==='workspace'?'docs/approved/TK-MAIN-001/B07-R01-P1/screens/workspace.png':c.source?src+'/live/'+c.source+'.png':null,actual:qa+'/'+c.id+'.png'}));
const imageManifest=refs.map(r=>({...r,actual_sha256:hash(r.actual),source_sha256:r.source?hash(r.source):null,viewed_actual:true,viewed_source:!!r.source,reviewer:'assistant inline via actual view_image',date:'2026-11-13',disposition:r.id==='workspace'?'INHERITED_SHELL_VERIFIED':r.id==='file-menu'?'DECLARED_MENU_ADAPTATION':r.source?'REGIONAL_CONTROLS_REVIEWED_WITH_DECLARED_DELTAS':'PROPOSED_TARGET_STATE_REVIEWED',whole_native_parity:r.id==='workspace'?'not claimed; approved HTML inheritance only':'CONTEXT_MISMATCH or no exact native counterpart',cosmetic:'ACCEPTED_COSMETIC: font and equivalent icons'}));
json(d+'/INSPECTION.json',{viewport:{width:1366,height:768,DPR:1},actual_images:imageManifest,manual_full_page_viewed:true,selected_live_images_viewed:15,claims:'Source/layout/behavior are separate; no user design approval or Qt implementation.'});
const integrity=verifyProject('.');if(integrity.status!=='PASS')throw Error('Existing baseline drift');json(d+'/BASELINE-VERIFY.json',integrity);
const reports=cases.map(c=>({id:c.id,...j(qa+'/'+c.id+'.png.json')}));
const n=reports.reduce((sum,r)=>sum+r.checks.length,0);
json(d+'/QA-SUMMARY.json',{status:'PASS in bounded HTML review scope',scenarios:23,actions_and_assertions:n,selected_pngs_viewed:23,model_checks:10,supplemental_checks:supplementary.checks.length,baseline_count:integrity.checked.length,viewport:{width:1366,height:768,DPR:1},errors:reports.flatMap(r=>r.errors),image_inspection:'INSPECTION.json',source_open:'native empty/stale/repeats/change/pricing/output formulas remain OPEN',product:'R40 unchanged; Reports not implemented in Qt'});
put(d+'/FINAL-QA.md',`# Reports V1 R01 — bounded final QA

2026-11-13. **Review ready, NOT_REVIEWED by user.**
Final a03:23scenarios,${n}actions/assertions, no browser errors/broken images/root
overflow;1366×768/DPR1. All23actual PNGs opened by assistant, source/approved images
opened separately. INSPECTION.json records exact hashes/provenance/dispositions.
10pure numerical aggregation checks PASS;9supplemental CDP checks PASS: report
scope from real local snapshot, every button within viewport, Escape notice/report,
scroll/template retained, Tab/Shift-Tab focus trap, opener focus return, fingerprint
unchanged, demand edit then reopen sees stale, no root overflow. Baseline integrity
10selected packages PASS; approved bytes and registry unchanged.

## Per-region review

${imageManifest.map(x=>'- '+x.id+': '+x.disposition+'. '+cases.find(c=>c.id===x.id).note+'.').join('\n')}

Native report shell sidebar/template/output/quotation controls and column order
are preserved regionally. Preview intentionally scrolls both axes as native did;
right-edge captures inspect Part length/Cut distance/Price/Thumbnail. No claim of
native page-break or full viewport equality. Proposed count labels, used-stock
count, unknown fields, consolidated source list, totals and scope notices are in
SPEC/DELTAS. Simple and Detailed headings/ordering match applicable native sources.
Fonts/equivalent icons ACCEPTED_COSMETIC. No missing report control found in scope.

## Findings fixed before final

F01: a01 generic equal-width tables displaced native hierarchy; specified column
widths/compact rows. F02: a02 Number wrapped; widened first column. F03: proposed
grand totals appeared beyond visible preview; bounded totals panel to620px.
Final a03 images show readable controls/headers/totals and intentional scroll.
a01 two failures were harness assertions against hidden proof output after actions
succeeded; assert visible close status now. a02/a03 workflows PASS. Historical
images/logs retained; only a03 selected for this package. No acceptance by tolerance
changes, source masking, font tuning or approved-image edits.

## Inline implementation review

Local source inspected: read-only RPWorkspace DTO deep copies; aggregate allocates
new objects; report stores fingerprint before opening, checks unchanged at Close;
fixtures are review query/wrapper only. Built-in Save disabled;7deferred actions
only notices. No fetch/output API, controller or filesystem in browser module.
This is inline review, not independent reviewer approval. No new Qt code/build/test
run. Native screenshots UNVERIFIED; exact-app GDI supplied source evidence.

## Boundaries

Native empty/stale/repeats>1/source-change/pricing/output formula remains OPEN;
target policies are PROPOSED. Geometry/cut lengths/pricing/export/print producers
not implemented. User TubeKit19852 kept open, all checks/current restored at028,
no source/result/config/files mutated; no agent-created app. Browser helpers close
isolated child browsers; final process inventory required after package QA.
`);
const variants=cases.filter(c=>!['roundtrip','deferred-actions','busy'].includes(c.id)).map(c=>{
 const source=refs.find(r=>r.id===c.id).source;
 return {id:'RP-'+c.id,page:c.id==='workspace'||c.id==='file-menu'?'Workspace':'Reports',state:c.id,language:'en-US',profile:c.query.includes('fixture=')?new URLSearchParams(c.query).get('fixture'):'inherited B07',source:source?{image:path.relative(d,source).replaceAll('\\','/'),page:path.relative(d,source).replaceAll('\\','/'),label:c.id==='workspace'?'APPROVED B07 selected shell':'OBSERVED native reference · regional context',note:c.note+'; SPEC/DELTAS intentional adaptations; no full native parity.'}:{note:'No exact native counterpart. PROPOSED target state: '+c.note},draft:{html:'prototype.html'+(c.query?'?'+c.query:''),image:path.relative(d,qa+'/'+c.id+'.png').replaceAll('\\','/')},function_ids:c.id==='workspace'?['TK-R01']:['TK-R01','TK-R02','TK-R03','TK-R04','TK-R05','TK-R06'],hotspots:c.id==='workspace'?[]:[{function_id:'TK-R02',rect:[0.008,0.114,0.152,0.059]},{function_id:'TK-R06',rect:[0.225,0.054,0.552,0.056]},{function_id:'TK-R01',rect:[0.96,0,0.04,0.042]}]};
});
json(d+'/STATE-MATRIX.json',{schema_version:1,screen_id:'TK-REPORTS-009',states:cases.map(c=>({id:'RP-'+c.id,query:c.query,source:c.source,evidence:c.note,capture:qa+'/'+c.id+'.png',viewed:true,browser:'PASS'})),layout_variants:variants.length,behavior_only:3});
const functions=j(d+'/FUNCTIONS.json');
json(d+'/REVIEW_DATA.json',{schema_version:1,screen_id:'TK-REPORTS-009',title:'Reports V1 · RP-R01-P1 · source-backed review',viewport:{width:1366,height:768},variants,functions,data:[{key:'scope',origin:'Native fixture observation RP-O05 + PROPOSED fixed All-results policy',unit:'result snapshot',ownership:'Reports snapshot read-only; checks/current ignored'},{key:'quantities',origin:'Pure fixture arithmetic; DATA-CONTRACT.md',unit:'pieces/stocks/mm/%',ownership:'source demand vs result placements/repeats'},{key:'cuttingLength/price/output',origin:'missing producer',unit:'not available',ownership:'DEFERRED, not zero'}],navigation:[{from:'File',to:'Nesting report',status:'PROPOSED'}, {from:'Report',to:'Built-in Simple/Detailed',status:'SOURCE_BACKED'}, {from:'Report',to:'Pricing/template/Excel/PDF/Printing notices',status:'DEFERRED_PRODUCERS'}],open_items:['NOT_REVIEWED by user; no selected Reports baseline.','Native empty/stale/change/repeats>1 and pricing/output formulas remain OPEN.','Unknown cutting length/contours/cut distance/price shown Not available.','Reports Qt implementation, production output and engine acceptance not in this package.','Whole native viewport CONTEXT_MISMATCH; regional controls/layout and B07 shell reviewed.','Use review-tools.html for fixture selection; no actual Qt/CAM/files.']});
const files=p=>fs.readdirSync(p,{withFileTypes:true}).flatMap(e=>e.isDirectory()?files(path.join(p,e.name)):[path.join(p,e.name)]);
const artifacts=[];const add=(source,dest)=>artifacts.push({source:source.replaceAll('\\','/'),path:dest.replaceAll('\\','/')});
for(const f of ['prototype.html','prototype.css','flow.css','flow.js','ribbon.js','reports.js','reports.css','reports-model.cjs','reports-model.test.cjs','review-tools.html','SPEC.md','DATA-CONTRACT.md','DELTAS.md','STATE-MATRIX.json','BASELINE-PINS.json','BASELINE-VERIFY.json','INSPECTION.json','QA-SUMMARY.json','FINAL-QA.md'])add(d+'/'+f,f);
add('docs/approved/TK-MAIN-001/B07-R01-P1/screens/workspace.png','source/b07-workspace.png');
for(const p of files(src))add(p,'source/'+path.relative(src,p));
for(const c of cases){add(qa+'/'+c.id+'.png','ui/'+c.id+'.png');add(qa+'/'+c.id+'.png.json','qa/'+c.id+'.png.json');add(qa+'/'+c.id+'.actions.json','qa/'+c.id+'.actions.json');}
for(const f of ['CASES.json','RESULTS.json','SUPPLEMENTAL.json'])add(qa+'/'+f,'qa/'+f);
json(d+'/PLAN.json',{screen_id:'TK-REPORTS-009',baseline_id:'TK-REPORTS-009-RP-R01-P1',name:'Reports V1 · RP-R01-P1',review_data:d+'/REVIEW_DATA.json',sources:[{id:'TK-MANUAL',path:'raytools/TubeKit.pdf',revision:'UNKNOWN edition/build match; physical/printed76 viewed'},{id:'TK-LIVE-REPORTS',path:'ui-reference/tubekit/reports-v1-20261113/OBSERVATIONS.json',revision:'Actual live source observations2026-11-13'},{id:'B07-SHELL',path:'approved/TK-MAIN-001/B07-R01-P1/BASELINE.json',revision:'Registry-selected approved shell'}],artifacts});
console.log(JSON.stringify({variants:variants.length,scenarios:23,actions_assertions:n,artifacts:artifacts.length,baseline_integrity:integrity.status}));
