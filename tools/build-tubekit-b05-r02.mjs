import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import assert from 'node:assert/strict';
import {prepareSnapshot,buildReview,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const base='docs/drafts/tubekit/B05/R02',source='docs/ui-reference/tubekit/B05-R02-source',raw='debug_output/tubekit-b05-live-r02',manual='docs/ui-reference/tubekit/B04-B06-manual';
const assets=['prototype.html','prototype.css','ribbon.js','flow.js','flow.css'];
const read=p=>JSON.parse(fs.readFileSync(p,'utf8'));
const sha=p=>crypto.createHash('sha256').update(fs.readFileSync(p)).digest('hex').toUpperCase();
const rel=p=>path.relative(base,p).replaceAll('\\','/');
const put=(p,v)=>{fs.mkdirSync(path.dirname(p),{recursive:true});fs.writeFileSync(p,typeof v==='string'?v:JSON.stringify(v,null,2)+'\n');};
const openItems=[
 'Manual edition/build match UNKNOWN. The retained source session was previously identified as 2.0.0.53437; About was not rechecked.',
 'Y and Face100mm commands were observed in the log on a simple Circle result. Geometric Y/clockwise correctness, face grouping/S-shaped travel, multi-profile behavior and arbitrary contour optimization remain OPEN. Target auto sorting uses natural fixture IDs only.',
 'Native Manual mode, contour color/number changes and right-click → End sort were observed. Full custom order, Back, Set starting point and native cancellation semantics remain OPEN. Explicit target Finish/Cancel, duplicate suppression and appending remaining natural IDs are PROPOSED.',
 'All/current and selected-contour4 simulation, moving virtual head, disabled editing, speed-button input, seek-back response and Stop were observed. Exact speed multipliers/timing, slider drag, full selected path isolation and arbitrary CAD trajectories remain OPEN. Target1/2/4× and timer/marker are schematic proposals.',
 'Native Stop restored editing and retained demand/result metrics. A later controls capture showed progress at the left. Target retains stopped percentage; this is a deliberate PROPOSED difference. Static target seek shows an ordinal marker only, not computed geometry.',
 'Positive finite face-segment validation, stale blocking and manual/playback edit locks are target proposals. Native numeric editing/errors and broad input limits were not tested.',
 'No Qt/CAM implementation, solver, path/time/collision/interference acceptance, disk persistence, machine connection or machine operation. B06 remains separate pending scope. B04 approved baseline remains immutable.',
 'Native Computer Use coordinate/right-click failed with coordinate input geometry unavailable. Authorized TubeKit-only Win32/Pillow fallback supports guarded right-click;16 pure helper tests PASS. This does not repair native capture.'
];
if(process.argv.includes('--init')){
 assert(!fs.existsSync(base),'Do not overwrite mutable R02');fs.mkdirSync(base,{recursive:true});
 for(const n of assets)fs.copyFileSync('docs/drafts/tubekit/B04/R02/'+n,base+'/'+n,fs.constants.COPYFILE_EXCL);
 put(base+'/prototype.html',fs.readFileSync(base+'/prototype.html','utf8').replace('B04 R02 · NEST REVIEW','B05 R02 · SORT / SIMULATION REVIEW'));
 fs.mkdirSync(source,{recursive:true});
 const images=[];
 for(const file of fs.readdirSync(raw).filter(n=>n.endsWith('.png')).sort()){
  const meta=read(raw+'/'+file+'.json');assert.equal(sha(raw+'/'+file),meta.sha256.toUpperCase());
  for(const ext of ['', '.json','.json.action.json'])if(fs.existsSync(raw+'/'+file+ext))fs.copyFileSync(raw+'/'+file+ext,source+'/'+file+ext,fs.constants.COPYFILE_EXCL);
  images.push({file,sha256:sha(raw+'/'+file),width:meta.image_size[0],height:meta.image_size[1],captured_at:meta.captured_at,window:meta.window,viewed:true,view_method:'Actually opened each native PNG using view_image during B05 source study on 2026-11-10.'});
 }
 const obs={schema_version:1,date:'2026-11-10',source_exe:'C:/RayToolSoftWare/TubeKit/TubeKit.exe',manual:{path:'docs/raytools/TubeKit.pdf',sha256:sha('docs/raytools/TubeKit.pdf'),physical_pages:[71,72,77],printed_labels:[71,72,77],images_viewed:true},images,
 observed:[
  'Fresh main image01: retained CircleD100/t2/L100, demand3. Locked row:1part/6000/5900/1.667%; current unlocked row:2parts/6000/5798/3.367%. Four numbered contours, two middle end contours nearly coincident.',
  'Compact Sort ribbon expands to Sort/Simulate/arrows/slider. Strategy dropdown shows Sort along Y Axis, Sort by face, Manual sort. Y command logs Sort along Y Axis (04). No established change from already natural order.',
  'Face opens titled Set sort by face, Fractional length100mm, Confirm/Cancel (08). Confirm closes/logs Sort by face (09), retains demand/result metrics. Initial after-title capture used wrong expected title; input was sent once and dialog was recovered by fresh list/capture. No replay.',
  'Manual start13 removes solid rendering and disables editing; contours initially white. Click14 changes colors and numbering. Geometry/cardinality of a full custom sequence was not established.',
  'Native Computer Use indexed right-click failed before observed mutation;15/16 remain in manual mode. Guarded fallback right-click17 opens Back / checked Set starting point / End sort / Zoom. End sort18 restores solid rendering/editing and logs Command: End manual sort. Filename17 is not proof of finish:18 establishes it.',
  'Blank viewport click19 clears selection and refreshes part group header to un-nested0. All/current Simulation21 shows virtual red head at front contour;22 shows progress/head further along, Stop simulation and disabled editing.',
  'Single-forward speed button23 accepted, but no multiplier label/timing verification. Slider click-back24 moves thumb back and head returns toward first contour. Stop25 removes head and re-enables editing; counts/metrics preserved.',
  'Contour4 selection26 has purple number and dotted boundary. Selected Simulation28 begins at that far contour while earlier contours remain green. Later29 returns to editing with selection retained after short playback; full trajectory/time isolation was not audited.'
 ],manual_facts:[
  'PDF71-72: Y is tube extension direction, increasing from start toward other end; equal-Y starts sorted clockwise, spring-like ordering.',
  'PDF72: Face grouping applies within specified tube-length segments, Y/clockwise within each face; face changes optimize travel in an S shape. This is documentation, not an implemented target optimizer.',
  'PDF72: Manual mode disables rendering, unpicked contours gray, picked green; right-click ends. Current app additionally exposes End sort in its context menu.',
  'PDF77: no selection simulates all current part/result; selection restricts contours. Arrows adjust speed while playing and static order when stopped; draggable progress and Stop. Static reorder and special-profile interference deferred.'
 ],open:openItems};
 put(source+'/OBSERVATIONS.json',obs);
 put(source+'/SOURCE-STUDY.md',`# B05 Sort / Simulation R02 — actual TubeKit and manual\n\n2026-11-10. ${images.length} native PNGs actually opened, plus full manual images/text physical PDF71,72,77 (printed labels match). Original manual SHA256 ${obs.manual.sha256}. Current app is retained unsaved in-memory session; no source file saved/exported.\n\n## OBSERVED\n${obs.observed.map(x=>'- '+x).join('\n')}\n\n## MANUAL\n${obs.manual_facts.map(x=>'- '+x).join('\n')}\n\n## PROPOSED / OPEN\n${openItems.map(x=>'- '+x).join('\n')}\n\n## Control provenance\nExact EXE/PID/window, PNG hashes, timestamps and single-attempt input receipts are retained with each capture. Fallback right-click uses Microsoft MOUSEINPUT flags, same foreground/hit/root/held-key/freshness/hash guards as left click. API reference read: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-mouseinput (2026-11-10). Two missing-feature tests failed first;16 tests then PASS, including matching-button release after partial SendInput. No OS/security settings changed.\n\n## Images\n${images.map(x=>'- '+x.file+' · '+x.width+'×'+x.height+' · '+x.sha256).join('\n')}\n`);
 const d=read('docs/drafts/tubekit/B05/review/SORT-R01-P1/REVIEW_DATA.json');d.title='B05 Sort / Simulation · R02 actual-app study';d.open_items=openItems;
 const [f1,f2,f3,f4,f5]=d.functions;
 f1.evidence='OBSERVED Y command/log on simple Circle; MANUAL Y/clockwise rule. Geometric result OPEN; natural-ID demo PROPOSED.';f1.source='03-strategies.png;04-sort-y-result.png;PDF71-72';
 f2.evidence='OBSERVED Fractional length100mm dialog and Confirm/log. Target Segment label/validation/natural fixture sequence PROPOSED; native face optimization OPEN.';f2.source='08-face-dialog.png;09-face-confirmed.png;PDF72';
 f3.evidence='OBSERVED mode/color/number changes and right-click menu → End sort/log. Full custom order/cancel OPEN; target explicit controls/remaining-ID rule PROPOSED.';f3.source='13-manual-start.png;14-manual-picked.png;17-manual-right-finished.png;18-manual-end-sort.png;PDF72';f3.cancel='Cancel/Escape discards staged order. Target explicit Finish replaces right-click → End sort; native Back/cancel semantics OPEN.';
 f4.evidence='OBSERVED all/current and selected4 starts, head/edit locks, speed-button input, seek response and Stop. Exact multipliers/timing and full paths OPEN; target timer/retained percentage PROPOSED.';f4.source='21-simulation-all.png;22-simulation-controls.png;23-speed-forward.png;24-seek-back.png;25-simulation-stopped.png;26-contour-selected.png;28-selected-simulation.png;29-selected-progress.png;PDF77';f4.data_effect='Transient ordinal marker/timer only; static seek marks a contour ordinal, not a computed toolpath. Target retains stopped progress; native later slider was at left.';
 f5.evidence='ADR-003; OBSERVED demand/result metrics retained after Sort/Simulation/Stop. Stale and staged-manual safeguards PROPOSED.';f5.source='01-ready.png;18-manual-end-sort.png;25-simulation-stopped.png;ADR-003';
 d.navigation[0].status='B04 R02 approved separately, immutable baseline TK-NEST-004-B04-R02-P1';
 d.data.push({key:'manual staged IDs / selected IDs / simulation scope',origin:'Explicit contour picks and Play',unit:'contour IDs / ordinal percent',ownership:'Separate staging/selection/playback; geometry positions stable while order numbers change'});
 const map={
 'sort-menu':['03-strategies.png','OBSERVED · three strategies','Target keeps a centered menu and explicit controls. Source compact ribbon popup differs.'],
 'sort-face':['08-face-dialog.png','OBSERVED · Face100mm','Fractional length becomes Segment length; target validator/fixture order is proposed.'],
 'sort-manual':['14-manual-picked.png','OBSERVED · staged manual mode','Native colors/numbers change; target stable contour positions, picked green, explicit Finish/Cancel; full native custom order remains OPEN.'],
 'sort-applied':['18-manual-end-sort.png','OBSERVED CONTEXT · End manual sort','Target custom4→1→2→3 is proposed, not the native result in this image.'],
 'simulation-playing':['22-simulation-controls.png','OBSERVED · current-result playback','Native solid head versus schematic ordinal marker/timer; no trajectory/time validation.'],
 'simulation-selected':['28-selected-simulation.png','OBSERVED · selected contour4 starts','Source selected4 begins at far end; target explicit selected scope and schematic marker.'],
 'simulation-stopped':['25-simulation-stopped.png','OBSERVED · Stop returns editing','Target retains35% for inspection; native later slider at left. Deliberate target difference.'],
 'sort-face-invalid':['08-face-dialog.png','CONTEXT ONLY · normal Face form','No native error captured. Positive finite validation is PROPOSED.'],
 'sort-stale':['01-ready.png','CONTEXT ONLY · normal current result','Native stale blocking not established. Target demand change blocks Sort/Simulate until Nest rebuild.'],
 'simulation-complete':['29-selected-progress.png','OBSERVED CONTEXT · editing restored later','Target Complete100% label and static ordinal marker are proposals; native image has no target percentage label.']
 };
 for(const state of ['sort-face-invalid','sort-stale','simulation-complete'])d.variants.push({id:state,page:state.startsWith('sort')?'Sort':'Simulation',state,language:'en-US',function_ids:[state==='sort-face-invalid'?'TK-S02':state==='sort-stale'?'TK-S05':'TK-S04']});
 for(const v of d.variants){const [file,label,note]=map[v.state];v.profile='Circle D100 · source-derived fixture';v.source={image:rel(source+'/'+file),page:rel(source+'/'+file),label,note};v.note=note;v.draft={html:'prototype.html?state='+v.state};}
 put(base+'/REVIEW_DATA.json',d);put(base+'/FUNCTIONS.json',{functions:d.functions});
 put(base+'/SPEC.md',`# TK-SORT-005 — B05 Sort / Simulation R02\n\nEnglish en-US1366×768. **UI/functions NOT_REVIEWED.** ${d.variants.length} states: ${d.variants.map(x=>x.state).join(', ')}. Five contracts TK-S01…TK-S05. B04 remains separately APPROVED; B06 pending. No Qt/CAM implementation.\n\n## Source and fixture\nManual text and full images71,72,77 inspected;${images.length} native captures opened, hashes in source/OBSERVATIONS.json. Source current CircleD100/t2/L100 fixture has demand3, locked1part result and current2part result (span202, stock6000, remnant5798, utilization3.367%). B05 R02 uses that source-derived fixture; four schematic contour IDs are distinct even where native middle ends overlap. Geometry is fixed schematic ellipses, not CAD. Old R01 three-profile snapshot is preserved.\n\n## Target behavior and deliberate adaptations\nSort acts only on a current nonempty fresh result while stopped, with no placement/demand/count mutation. Y and Face apply natural ID order, **not geometric optimization**; Face stores a positive finite Segment length (native label Fractional length100mm). Cancel/error preserves prior order.\n\nContour IDs and physical positions remain stable; displayed ordinal numbers follow committed order. Manual mode shows unpicked gray/picked green; unique picks stage an order. Finish commits clicked IDs then unclicked natural IDs; Cancel/Escape restores prior committed order. Editing and simulation are blocked while staging. Native uses right-click → End sort; explicit Finish/Cancel is a target adaptation. Native full custom order and Back/cancel behavior are OPEN.\n\nPlay freezes selected contour IDs in current-order sequence, otherwise all. Speed1/2/4× and seek0..100 drive an ordinal timer/marker only. Editing is disabled until Stop/complete. **Target Stop retains percentage**, selection, order, placements and demand; source restored editing and later showed slider at left. Static seek marks an ordinal contour but does not trace its path. Changing contour selection resets the target percentage; switching results also resets it. Completing playback keeps100% until restart; Play then restarts at0. No toolpath/time/collision/kinematics correctness is implied.\n\nDemand edits mark results stale and block Sort/Simulation pending deliberate Nest rebuild; no automatic Nest→Sort→Export. Preserve CAM/Machine separation and .ltcp primary per ADR-002/003. Shared B04/B06 navigation is supporting context, not additional approval scope.\n\n## OPEN and exclusions\n${openItems.map(x=>'- '+x).join('\n')}\n\n## Verification\nRead VERIFICATION.md / VISUAL-QA.md / CAPTURE-REPORT.json after QA. Each scoped PNG must actually be opened. Approval requires an explicit user decision on this exact new prepared snapshot.\n`);
 console.log(JSON.stringify({status:'INIT',base,states:d.variants.length,source_images:images.length}));
}
if(process.argv.includes('--prepare')){
 const q=read(base+'/CAPTURE-REPORT.json');assert.equal(q.status,'PASS');assert(fs.existsSync(base+'/VISUAL-QA.md'));
 const d=read(base+'/REVIEW_DATA.json');for(const v of d.variants){const r=q.results.find(x=>x.name==='state-'+v.state);assert(r);v.draft.image=rel(r.image);}put(base+'/REVIEW_DATA.json',d);
 buildReview(process.cwd(),base+'/REVIEW_DATA.json',base+'/REVIEW.html');
 const artifacts=[...assets,'SPEC.md','VERIFICATION.md','VISUAL-QA.md','CAPTURE-REPORT.json'].map(n=>({source:base+'/'+n,path:n}));
 for(const n of fs.readdirSync(source))artifacts.push({source:source+'/'+n,path:'source/'+n});
 for(const p of [71,72,77])for(const ext of ['.png','.png.json','.txt']){const n='TK-MANUAL-pdf-'+String(p).padStart(3,'0')+ext;artifacts.push({source:manual+'/'+n,path:'manual/'+n});}
 for(const r of q.results)for(const ext of ['', '.json'])artifacts.push({source:r.image+ext,path:(r.name.startsWith('state-')?'screens/'+r.name.slice(6):'qa/'+r.name)+'.png'+ext});
 const plan={screen_id:'TK-SORT-005',baseline_id:'TK-SORT-005-B05-R02-P1',name:d.title,review_data:base+'/REVIEW_DATA.json',sources:[{id:'TK-MANUAL',path:'raytools/TubeKit.pdf',revision:'UNKNOWN edition/build match'},{id:'TK-LIVE-B05-R02',path:source.replace('docs/','')+'/OBSERVATIONS.json',revision:'Focused Sort/Simulation study2026-11-10'}],artifacts};put(base+'/PLAN.json',plan);
 assert.equal(verifyProject(process.cwd()).status,'PASS');console.log(JSON.stringify(prepareSnapshot(process.cwd(),plan,'docs/drafts/tubekit/B05/review/SORT-R02-P1')));
}
