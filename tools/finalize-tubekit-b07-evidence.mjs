import fs from 'node:fs';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
const b='docs/drafts/tubekit/B07/R01',read=p=>JSON.parse(fs.readFileSync(p,'utf8')),put=(p,v)=>fs.writeFileSync(p,typeof v==='string'?v:JSON.stringify(v,null,2)+'\n');
const dirs=['120308492','120542312','120704418','120745960','120818093'].map(t=>'debug_output/tubekit-b07-qa-20261110T'+t+'Z');
const selected=new Map();for(const d of dirs){const s=read(d+'/SUMMARY.json');assert.equal(s.status,'PASS');for(const r of s.results)selected.set(r.name,{...r,report:d+'/SUMMARY.json'});}
const results=[...selected.values()];assert.equal(results.length,34);assert.equal(results.filter(x=>x.name.startsWith('state-')).length,24);assert.equal(results.reduce((s,r)=>s+r.checks,0),240);
for(const r of results){assert.equal(r.status,'PASS');assert.deepEqual(r.errors,[]);assert.deepEqual(r.metrics.brokenImages,[]);assert.equal(r.metrics.innerWidth,1366);assert.equal(r.metrics.scrollWidth,1366);assert.equal(r.metrics.innerHeight,768);assert.equal(r.metrics.scrollHeight,768);assert(fs.existsSync(r.image+'.json'));}
// All 34 selected native-resolution PNGs were actually opened in the root session.
put(b+'/CAPTURE-REPORT.json',{status:'PASS',steps:240,viewport:{width:1366,height:768},visual_inspection:'ALL_SELECTED_PNGS_OPENED',date:'2026-11-10',selection:'Later reports override only matching result names; reruns are not extra coverage.',reports:dirs.map(d=>d+'/SUMMARY.json'),results});
const files=['src/core/tube_document.h','src/ui/DocumentController.h','src/ui/DocumentController.cpp','src/ui/MainWindow.h','src/ui/MainWindow.cpp','src/pipeline/PipelineRunner.cpp'];
const findings=[
 {id:'C01',file:files[0],finding:'Single profile/imported geometry document; explicit multi-part/stock result ownership is needed.'},
 {id:'C02',file:files[2],finding:'Import replaces document geometry; target append-to-library requires a core model change.'},
 {id:'C03',file:files[3],finding:'autoGenerateEnabled_ defaults true; MainWindow importComplete can trigger Generate. Reconcile with explicit stages.'},
 {id:'C04',file:files[2],finding:'onPipelineComplete clears dirty; separate unsaved document state from derived validity.'},
 {id:'C05',file:files[5],finding:'Runner proceeds through kinematics and postprocess; enforce ADR-002/003 CAM boundary deliberately.'},
 {id:'C06',file:files[2],finding:'exportGcode and MainWindow wiring currently export G-code; no real LTCP serializer established.'}
];
put(b+'/CODE-AUDIT.json',{date:'2026-11-10',method:'Read-only full/targeted code inspection; scoped rg file search; no product source edit/build this batch.',files:files.map(p=>({path:p,sha256:createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase()})),findings,search_limit:'No src/io directory or LtcpWriter/LtcpReader filename returned in scoped repository search; external branches not searched.',implementation_verified:false});
const limitation='B07 integrated Simulation is result-only; part context shows its contour count with playback disabled. ManualPDF77 supports native part/result simulation; this is an explicit target limitation, not parity.';
const obsPath='docs/ui-reference/tubekit/B07-source/OBSERVATIONS.json',obs=read(obsPath);if(!obs.open.includes(limitation))obs.open.push(limitation);put(obsPath,obs);
for(const key of ['MAIN','PART','FLOW']){const p=b+'/REVIEW_DATA-'+key+'.json',d=read(p);if(!d.open_items.includes(limitation))d.open_items.push(limitation);put(p,d);const spec=b+'/SPEC-'+key+'.md';let s=fs.readFileSync(spec,'utf8');if(!s.includes(limitation))s+='\n'+limitation+'\n';put(spec,s);}
let source=fs.readFileSync('docs/ui-reference/tubekit/B07-source/SOURCE-STUDY.md','utf8');if(!source.includes(limitation))source+='\nTarget limitation: '+limitation+'\n';put('docs/ui-reference/tubekit/B07-source/SOURCE-STUDY.md',source);
put(b+'/VERIFICATION.md',`# B07 authoring verification

2026-11-10. PASS:240 interaction/assertion steps in10 meaningful scenarios;24 state captures plus10 scenario captures,34 unique selected PNGs. Every selected PNG actually opened at1366×768; no browser errors, broken images or page overflow. See CAPTURE-REPORT.json for exact report paths/overrides. Reruns are not added to coverage counts.

Scenarios: Circle→Craft→Nest→Sort/Simulation→Export48; wizard Back/error/Cancel23; Craft selected/all/filter/error/Cancel25; locked Craft revision22; locked demand12; snapshot Craft/order31; static import append/Cancel22; current/checks/view separation23; canceled pending New/Open after Craft16; stable identity after Sort18.

Locked-demand regression reproduced failing RED then passing GREEN in debug_output/tubekit-b07-red-20261110T115545360Z and ...115854065Z, both PNGs opened. Native helper double-left missing-feature regression also failed first;23 pure helper tests passed. No native input is performed by these browser checks.

Source evidence:23 actual native PNGs and manual text/full images physical5/13/38/77 inspected. Final source25 stopped/no modal, existing demand3 and locked1/current2 results unchanged. No B07 source create/Apply/Nest/export. Compensation canceled. Build/edition match remains UNKNOWN.

Eight selected baseline manifest/contract identities are pinned in BASELINE-AUDIT.json. CODE-AUDIT.json pins six actually inspected product source files; no product build, Qt/CAM code or real file-format acceptance claimed. Final package/inventory/link verification is recorded separately after preparation; this authoring report does not predict its result.

All B07 scopes NOT_REVIEWED: Main9states/9contracts; Circle6/5; Workflow9/6. Previously approved scopes stay selected. No CAD geometry/solver/parser/serializer/disk persistence/hardware verification.
`);
put(b+'/VISUAL-QA.md',`# B07 visual inspection

2026-11-10. All34 selected PNGs in CAPTURE-REPORT.json actually opened,1366×768. Checked ribbon/group hierarchy, library/current part/results distinction, inspector identity/Craft metadata, dialogs/footer actions, input/error text, chooser shapes, stale/locked warnings and readable export summary. No broken images or page overflow. Two-part library may scroll its inspector; long logs scroll internally.

Corrected before selection: raw JSON export became readable per-contour Compensation text; inspector opens by default; part context counter now says Part/contour count instead of0/0; Stadium chooser now uses a capsule SVG; stale warning now covers document edits instead of demand alone. Superseded PNGs remain in debug_output and are not selected.

Actual source23 native PNGs and four manual full page images were opened earlier in this task. Native solid3D is adapted to fixed schematic ellipses, HTML fields and compact dialogs; this establishes state/interaction review, not pixel/CAD fidelity. Source double-click part activation becomes target single click. Native selected source image has two highlighted contours, target selected state one. Normal form/source after Cancel is labeled context-only for proposed invalid/create/applied states.

${limitation}

Representative integrated Craft is Compensation metadata only. Circle/static STEP append and locked revision/demand policy are proposed; other B02/B03 forms remain separate approved references. Snapshot is tab-only and lost on reload; export summary creates no file. Exact empty Main source is still missing and excluded. Physical HTML keyboard, general camera/process-layer behavior and numeric OEM bounds remain OPEN.
`);
let h=fs.readFileSync('docs/handoff-tubekit-cam-implementation.md','utf8');h=h.replace('Import completion can auto-call Generate; auto-generation flag exists in MainWindow','Import completion can auto-call Generate; autoGenerateEnabled_ defaults true in MainWindow.h:105').replace('Inspect defaults/current UI wiring before changing.','Default true and importComplete wiring were inspected; preserve explicit user stage boundaries in the implementation plan.');put('docs/handoff-tubekit-cam-implementation.md',h);
console.log(JSON.stringify({status:'EVIDENCE_RECORDED',steps:240,captures:34,codeFiles:6}));
