import fs from 'node:fs';import assert from 'node:assert/strict';
import {readRegistry,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const base='docs/drafts/tubekit/B05/R02',prepared='docs/drafts/tubekit/B05/review/SORT-R02-P1';
const q=JSON.parse(fs.readFileSync(base+'/FINAL-PACKAGE-QA.json','utf8'));assert.equal(q.status,'PASS');assert.equal(q.steps,82);assert.equal(q.results.length,7);
const m=JSON.parse(fs.readFileSync(prepared+'/REVIEW_SNAPSHOT.json','utf8'));assert.equal(m.artifacts.length,136);
const r=readRegistry(process.cwd()).registry;assert.equal(r.screens.find(x=>x.id==='TK-NEST-004').layout,'APPROVED');assert.equal(r.screens.find(x=>x.id==='TK-SORT-005').layout,'NOT_REVIEWED');
fs.writeFileSync(base+'/FINAL-QA.md',`# B05 R02 final review QA

2026-11-10. Exact candidate **SORT-R02-P1**, TK-SORT-005, UI/functions NOT_REVIEWED.10English1366×768 states /5contracts TK-S01…S05;136pinned artifacts. Source28native PNGs and3manual pages71,72,77 actually opened. Main manual docs/raytools/TubeKit.pdf. Native algorithm/path/time and proposed-validation limitations remain in frozen candidate SPEC.

Authoring:98action/assertion steps PASS;17selected rendered PNGs actually opened (10states+7flows). Corrected Manual banner moved away from contour; only affected state recaptured. Exact prepared package/entry/viewers:82steps /7scenarios PASS; all7PNGs opened. Total24selected target/wrapper PNGs inspected. Final report: ${q.report}. No reported page errors/broken images. Native-size product states/flows have no document overflow; entry/viewer wrappers scroll vertically by design.

Package hashes/inventory/local links PASS. Previous B04/B05/B06R01 snapshots preserved. B04 exact approved baseline verified equal to reviewed bytes; all6active approved baselines PASS. B04 approval decision saved with user's exact statement and scope. B05 remains pending. No Qt/CAM changes, machine connection, source Save/Export or hardware operation.

Useful native findings: Y and Face100mm commands/logs; Manual color/number mode and right-click → End sort; current/all and selected4 simulation starts; speed-button input, seek-back response, Stop restores editing and preserves result metrics. Full optimizer/custom sequence/multiplier/timing and trajectory/collision validation remain OPEN. Target retains stopped percentage and uses explicit Finish/Cancel; both are declared adaptations.
`);
const current='**B04 R02 APPROVED; B05 R02 READY FOR REVIEW (NOT_REVIEWED).** [Open entry](../OPEN-REVIEW.html), [B05 exact viewer](drafts/tubekit/B05/review/SORT-R02-P1/REVIEW.html), [B05 SPEC](drafts/tubekit/B05/review/SORT-R02-P1/SPEC.md), [final QA](drafts/tubekit/B05/R02/FINAL-QA.md), [registry](APPROVALS.md). B05:10states/5contracts,28native captures+3manual pages,98authoring+82package steps PASS;24selected rendered PNGs opened. Six active approved baselines PASS; B06 remains R01 pending. No Qt/CAM implementation. [Resume handoff](HANDOFF-B05-RESUME.md).';
for(const file of ['docs/PROJECT_GUIDE.md','docs/TUBEKIT-UI-COVERAGE.md','docs/ROADMAP-tubekit-inspire.md']){
 let text=fs.readFileSync(file,'utf8');text=text.replace(/^[^\n]*/,'Current checkpoint2026-11-10: '+current).replace('> CURRENT —','> Historical checkpoint —').replace('> Active plan:','> Historical plan reference:');
 if(file.endsWith('TUBEKIT-UI-COVERAGE.md')){
  text=text.replace(/\| Nest\/Results — P3 \|[^\n]*/,'| Nest/Results — P3 | B04 R02 APPROVED11states/6contracts; baseline TK-NEST-004-B04-R02-P1,164artifacts | Source move/remove/rotation, numeric errors/repeats/solver and multi-profile policy OPEN; approved target scope remains effective |');
  text=text.replace(/\| Sort\/Simulation — P4 \|[^\n]*/,'| Sort/Simulation — P4 | B05 R02 pending10states/5contracts; actual Y/Face commands, Manual → End sort, all/selected simulation, seek/Stop;98authoring+82package checks PASS | User review; geometric optimizer/full custom order/speed multipliers/timing/path correctness OPEN; target validation/stale/Stop-progress proposals |');
  text=text.replace('B04 adds6NOT_REVIEWED contracts in11states','B04 adds6APPROVED contracts in11states');
 }
 fs.writeFileSync(file,text);
}
let status=fs.readFileSync('docs/PROJECT_STATUS.md','utf8');
status=status.replace(/\n> CURRENT —[^\n]*\n> Active plan:[^\n]*\n/,'\n');
status=status.replace('## Latest checkpoint — B04 R02 ready for scoped review','## Historical checkpoint — B04 R02 before approval');
status=status.replace(/(Updated:[^\n]*\n)/,'$1\n## Latest checkpoint — B04 approved / B05 ready\n\n'+current+'\n\nB04 exact NEST-R02-P1 was approved by user on2026-11-10 and frozen as TK-NEST-004-B04-R02-P1 (164artifacts). Decision: approval-decisions/2026-11-10-tubekit-b04-nest-r02.json. B05 new136artifact candidate remains NOT_REVIEWED; review exact SORT-R02-P1 before any freeze. Source control helper now supports guarded right-click; native Computer Use coordinate/screenshot recovery is not claimed. Last observed app image29 shows software playback ended and editing restored, contour4 selected, unsaved Circle fixture/results retained. Reobserve before any future native input.\n\nActive plan: [B05 focused plan](plan-tubekit-b05-live-r02.md). Next: B05 scoped review/revision/approval, then focused B06 Files/Export actual app+manual. Preserve all approved and prepared bytes. Older checkpoints below are historical.\n');
status=status.replace(/## Current Phase\n[\s\S]*?(?=\n## Current Task)/,'## Current Phase\nB04 R02 APPROVED. B05 R02 prepared review READY, UI/functions NOT_REVIEWED. B06 R01 remains pending. No Qt/CAM implementation.\n');
status=status.replace(/## Current Task\n[\s\S]*?(?=\nHistorical R02 checkpoint)/,'## Current Task\nReview exact SORT-R02-P1 (10states/5contracts). Source/HTML/package QA complete with limitations in SPEC. Active plan docs/plan-tubekit-b05-live-r02.md; resume docs/HANDOFF-B05-RESUME.md. Next focused source/review batch B06 after B05 review checkpoint.\n');
fs.writeFileSync('docs/PROJECT_STATUS.md',status);
let plan=fs.readFileSync('docs/plan-tubekit-b05-live-r02.md','utf8').replaceAll('- [ ]','- [x]');plan+='\n## Delivery checkpoint\n\n2026-11-10: SORT-R02-P1 prepared/selected pending,10states/5contracts/136artifacts.28native PNGs+3manual pages viewed.98authoring+82package steps PASS;24selected target/wrapper images opened. All6baselines and R01 snapshots preserved. UI/functions NOT_REVIEWED; no Qt/CAM implementation. See final QA and HANDOFF-B05-RESUME.md.\n';fs.writeFileSync('docs/plan-tubekit-b05-live-r02.md',plan);
fs.appendFileSync('docs/HANDOFF-B04-RESUME.md','\n## Superseding checkpoint2026-11-10\n\nB04 R02 is APPROVED/frozen. B05 R02 is now ready for separate review, NOT_REVIEWED. Read [current handoff](HANDOFF-B05-RESUME.md) and registry before continuing. Old pending/source instructions above remain historical; do not rerun old pending publication/checkpoint scripts.\n');
fs.writeFileSync('docs/HANDOFF-B05-RESUME.md',`# Resume handoff — B04 approved / B05 ready

Updated2026-11-10, Asia/Bangkok. Workspace C:/Users/admin/Documents/coding_project/general_asking/laser_asking. Reply Vietnamese. Work inline, no agents. User requires actual TubeKit + manual text AND images before inspiring UI. Read current registry/status first. Preserve every approved baseline and prepared snapshot byte; revise mutable/new packages only. No Qt/CAM implementation or hardware scope.

## Current user request and decisions

User: “approved B04 và tiếp tục,app tubekit vẫn đang ready”. B04 exact just-presented NEST-R02-P1 approval recorded with quote/date/scope at approval-decisions/2026-11-10-tubekit-b04-nest-r02.json. Frozen baseline approved/TK-NEST-004/B04-R02-P1/BASELINE.json,164artifacts;11states/6contracts TK-N01…N06. UI/functions APPROVED, source/solver gaps still OPEN in SPEC. All six selected baselines PASS: main/part51each, import86, profiles96, craft140, nest164. Main/part functions remain NOT_REVIEWED.

B05 exact pending candidate drafts/tubekit/B05/review/SORT-R02-P1/REVIEW.html,136artifacts;10English1366×768 states and5contracts TK-S01…S05. UI/functions NOT_REVIEWED. Entry ../OPEN-REVIEW.html now links approved B04 viewer, new B05R02 and preserved B06R01. Mutable authoring drafts/tubekit/B05/R02/. Plan plan-tubekit-b05-live-r02.md. Final QA drafts/tubekit/B05/R02/FINAL-QA.md.

Next: collect scoped B05 review; freeze only explicit approval of exact candidate. Any revision goes in mutable/new snapshot. Then focused B06 Files/Export actual app/manual work. B06R01 is old pending10states/5contracts, not approved. No automatic inference of approval from continue/PASS.

## B05 source / observations

Original manual raytools/TubeKit.pdf (77pages, SHA25625C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8). Full text and page PNGs71,72,77 actually opened in this task. Rendered assets ui-reference/tubekit/B04-B06-manual/. Edition/current-build match UNKNOWN. Prior About2.0.0.53437 not rechecked.

New dossier ui-reference/tubekit/B05-R02-source/OBSERVATIONS.json + SOURCE-STUDY.md:28native PNGs actually viewed and pinned. Raw debug_output/tubekit-b05-live-r02/. Do not modify pinned source after prepare. Actual retained unsaved fixture: CircleD100/t2/L100/Z0 ends, demand3; locked row1part/stock6000/remnant5900/util1.667%; current unlocked row2parts/6000/5798/3.367%, span202 includes gap2. Four numbered contours (middle2 nearly coincident). Source01 confirms fixture.

OBSERVED: compact Sort popup → Y/Face/Manual; Y logs command04. Face title Set sort by face, Fractional length100mm08, Confirm/log09. Wrong expected title after initial Face input caused capture failure, not repeat input; fresh list/capture recovered. Native general editing/errors and geometric optimization OPEN.

Manual13 disables rendering/editing; click14 changes colors/labels. Native indexed right-click failed coordinate geometry. Fresh15/16 still manual. New guarded right-click17 opens Back / checked Set starting point / End sort / Zoom;18 End sort restores solid/editing/log. **17 filename is not evidence of finish;18 is**. Full native custom order, Back/cancel and starting-point semantics OPEN. Target uses explicit Finish/Cancel and clickedIDs+remainingnaturalIDs proposal.

Simulation21 current/all begins at front;22progress/Stop and editing locked;23forward speed input accepted (multiplier/timing not established);24slider click-back changes thumb/head toward front;25Stop restores editing and metrics unchanged.26contour4 dotted/purple selection;28selected simulation begins there.29later editing restored/selection retained; full trajectory isolation not audited. No source app file save/export. App left stopped/ready with this unsaved fixture; future restart can lose it. Do not presume current UI from old capture.

## Target behavior and QA

R02 uses one source-derived Circle/two-result fixture rather than old R01 three profiles. Four fixed ellipses spaced for readability, not CAD. Sort preserves physical positions and changes ordinal labels; original R01 visual-reorder mismatch reproduced RED at debug_output/tubekit-b05-r02-qa-20261110T021841015Z. Corrected mutableB05 only. Manual unpickedgray/pickedgreen, edit/playback locks. Selected/all scope filtered through current order;1/2/4×timer and ordinal static marker are proposals. **Target Stop retains percent**; native later slider was left. Positive finite validation/stale guards proposed. Playing review states staged35% without timer; Stop→Simulate exercises live timer. Source solver/path/time/collision/interference not validated.

Authoring98steps/17selected captures PASS: debug_output/tubekit-b05-r02-qa-20261110T022000236Z/SUMMARY.json. Manual banner initially overlapped; moved below geometry and recaptured manualstate only at debug_output/tubekit-b05-r02-qa-20261110T022135775Z. CAPTURE-REPORT selects corrected frame. All17opened. Package82steps/7scenarios PASS: debug_output/tubekit-b05-r02-package-qa-20261110T022446665Z/SUMMARY.json; all7opened (entry/viewer/B04approved/toolbar/manualFace/selectedStop/stale). Total24selected target/wrapper images inspected. Physical keyboard Escape/drag/accessibility behavior not established by DOM checks. Old R01 snapshots B04=133,B05=131,B06=135 artifacts preserved.

## Direct TubeKit control / data extraction

Fixed allowed EXE C:/RayToolSoftWare/TubeKit/TubeKit.exe; main title EmpowerTubekit. Use current tools/TUBEKIT_DESKTOP.md and older HANDOFF-B04-RESUME.md for full guards. Native @oai/sky list/activate/accessibility available through node_repl; capture/coordinate geometry still NOT_FIXED. User already authorized TubeKit-only Win32/Pillow fallback. Do not change OS/UAC/security or installed app files. Initial High-integrity blocker resolved by user restart; current observedPID8080 was Medium. Admin account does not imply every process High. NEVER reuse historical PID/HWND without fresh list.

Runtime C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe. Commands via tools/exec_command require_escalated desktop-access route (not UAC elevation). First list, capture fresh exact title to unique debug_output PNG, actually open with view_image, one input, actually open after PNG. Snapshot max120s, oneattempt including failure; hashes and exact EXE/PID/window/bounds/foreground/hit/heldkeys guards remain. Wrong after-title/occlusion → list/capture, do not replay input. popup-click only pinned contained same-PID untitled menus. Titled modal gets separate capture/title. Use current snapshot native pixel dimensions, not displayed scaling.

click now supports --button right (defaultleft), same guards.16pure helper tests PASS with two missing-feature RED first; partial SendInput releases matching injected button, never replays. Native manual finish requires right-click then separate popup-click End sort. No drag/arbitrary typing fallback. filename confined to existing B02 fixture Open control only. Command examples:

    & 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/tubekit_desktop.py list
    & 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/tubekit_desktop.py capture --title 'EmpowerTubekit' --out 'debug_output/NEW/file.png'
    & 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/tubekit_desktop.py click --snapshot 'debug_output/NEW/file.png.json' --x X --y Y --button right --reviewed --after-title 'EmpowerTubekit' --after-out 'debug_output/NEW/after.png'

Data extraction: screenshots+sidecar window/hash/timestamps and separate inputreceipts; accessibility is supplementary for exact text/log/disabled states, not visual proof. Copy observed values/action outcomes into source dossier with evidence labels. Filelabel/send success alone never proves intended result. No native .epf parsing/export was performed. Source manual+images prove documented behavior, not production algorithm.

## Tools / resume checks

Node C:/Program Files/nodejs/node.exe. Run tools/verify-tubekit-b05-r02.mjs, tools/verify-tubekit-b04-r02.mjs, tools/verify-tubekit-b04-b06.mjs. They preserve old hashes and current6baselines. Browser QA needs authorized require_escalated route for isolated Chrome process. No install/network needed for local HTML/manual. Helper unit command: python -m unittest discover -s tools/tests -p test_tubekit_desktop.py -v.

Already executed exclusive commands: approve-tubekit-b04.mjs; build-tubekit-b05-r02.mjs --init / --prepare. Do not rerun them over existing decisions/packages. revise-tubekit-b05-r02.mjs is a one-shot original revision script; edit mutable draft directly for future changes. Old B04 publish/checkpoint scripts force pending assumptions: do not rerun. New publish B05 script can also reset pending links; read before reuse. Approval registry is single authority; generated approved-view UI can be rebuilt, baseline bytes cannot.
`,{flag:'wx'});
const v=verifyProject(process.cwd());assert.equal(v.status,'PASS');assert.equal(v.checked.length,6);console.log(JSON.stringify({status:'CHECKPOINTED',steps:q.steps,baselines:v.checked.length}));
