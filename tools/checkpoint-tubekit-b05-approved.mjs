import fs from 'node:fs';import assert from 'node:assert/strict';
import {readRegistry,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const r=readRegistry(process.cwd()).registry;assert.equal(r.screens.find(x=>x.id==='TK-SORT-005').baseline_id,'TK-SORT-005-B05-R02-P1');
const notice='**B05 R02 APPROVED** on2026-11-10:10states/5contracts, baseline TK-SORT-005-B05-R02-P1,137artifacts. [Approved B05](approved-view/TK-SORT-005.html), [decision](approval-decisions/2026-11-10-tubekit-b05-sort-r02.json), [registry](APPROVALS.md). Seven selected baselines PASS. **Next: B06 Files/Export**, focused actual TubeKit + manual study before a new HTML review. B06R01 remains NOT_REVIEWED; focused B06R02 work is PLANNED, not executed in this approval turn. No Qt/CAM implementation. [B06 plan](plan-tubekit-b06-live-r02.md).';
let status=fs.readFileSync('docs/PROJECT_STATUS.md','utf8');
status=status.replace(/## Latest checkpoint — B04 approved \/ B05 ready[\s\S]*?(?=## Historical checkpoint — B04 R02 before approval)/,'## Latest checkpoint — B05 approved / B06 next\n\n'+notice+'\n\nThe exact previously reviewed SORT-R02-P1 bytes were frozen; target proposals and source/solver limits in SPEC remain effective. Main/part function contracts are still NOT_REVIEWED. Approval does not cover B06 or Qt/CAM. Previous B05 review-ready evidence remains in HANDOFF-B05-RESUME.md and its final QA. Reobserve app before any future input; last recorded source image29 was stopped with unsaved Circle fixture and contour4 selected.\n\nOlder checkpoints below are historical.\n\n');
status=status.replace(/## Current Phase\n[\s\S]*?(?=\n## Current Task)/,'## Current Phase\nB04 and B05 R02 APPROVED. B06 Files/Export is next focused source/review task, PLANNED. B06R01 pending, no Qt/CAM implementation.\n');
status=status.replace(/## Current Task\n[\s\S]*?(?=\nHistorical R02 checkpoint)/,'## Current Task\nExecute docs/plan-tubekit-b06-live-r02.md when continuing the review roadmap: actual TubeKit/manual New/Open/Save/dirty flow and explicit Export scope/file boundary, then a new B06 HTML review if changes are needed. Seven selected baselines stay immutable.\n');fs.writeFileSync('docs/PROJECT_STATUS.md',status);
for(const file of ['docs/PROJECT_GUIDE.md','docs/TUBEKIT-UI-COVERAGE.md','docs/ROADMAP-tubekit-inspire.md']){
 let t=fs.readFileSync(file,'utf8').replace(/^[^\n]*/,'Current checkpoint2026-11-10: '+notice);
 t=t.replace(/\| Sort\/Simulation — P4 \|[^\n]*/,'| Sort/Simulation — P4 | B05 R02 APPROVED10states/5contracts, TK-SORT-005-B05-R02-P1,137artifacts | Source optimizer/full custom order/multipliers/timing/path limitations remain OPEN; approved target adaptations remain effective |');
 t=t.replace('B05/B06 add5each pending','B05 adds5APPROVED contracts; B06 adds5pending contracts');fs.writeFileSync(file,t);
}
fs.appendFileSync('docs/plan-tubekit-b05-live-r02.md','\n## Approval checkpoint —2026-11-10\n\nUser explicitly approved B05. Exact SORT-R02-P1 frozen as TK-SORT-005-B05-R02-P1,137artifacts. All10states/5contracts UI/functions APPROVED; source/solver gaps stay OPEN. Seven selected baselines PASS. Next task is focused B06 Files/Export (plan-tubekit-b06-live-r02.md); it remains NOT_REVIEWED.\n');
let handoff=fs.readFileSync('docs/HANDOFF-B05-RESUME.md','utf8');handoff=handoff.replace(/^[^\n]*/,'# Resume handoff — B05 approved / B06 next\n\n> CURRENT2026-11-10: B05 R02 APPROVED, TK-SORT-005-B05-R02-P1,137artifacts. All10states/5contracts approved, source/solver limits retained. Seven baselines PASS. Next focused task B06 Files/Export per plan-tubekit-b06-live-r02.md, currently PLANNED. Do not rerun old B05 pending publish/checkpoint scripts or exclusive approval command. The earlier review-ready record below is historical; source/control guidance remains useful.');fs.writeFileSync('docs/HANDOFF-B05-RESUME.md',handoff);
fs.writeFileSync('docs/plan-tubekit-b06-live-r02.md',`# B06 Files / Export — focused source and review plan

Date2026-11-10. PLANNED next task after explicit B05 approval. No B06 native interaction or new HTML revision performed in the approval turn. Work inline; no agents. Preserve all seven selected baselines and prepared snapshots. No Qt/CAM implementation or hardware scope.

## Scope and method

Continue TK-E01…TK-E05 from the existing B06 R01 SPEC. Read relevant manual text AND open page images; freshly list/capture/view TubeKit before any input. Use the existing TubeKit-only guarded helper and current desktop/handoff instructions. Record OBSERVED / MANUAL / PROPOSED / OPEN separately. Existing export-dialog evidence is context, not proof of generated file semantics.

- [x] Read B06 R01 SPEC and identify source gaps: native New/Open/project Save/dirty prompts, actual export bytes/round-trip; target serializer remains unimplemented.
- [ ] Inspect actual New/Open/Save and Save/Discard/Cancel where available, preserving the current unsaved reference fixture. Use a workspace scratch copy if a file experiment is necessary; never overwrite user source files.
- [ ] Inspect current/checked/all Export scope and Cancel/error behavior. Distinguish OEM .epf task package and .eedf part drawing from target .ltcp decision (ADR-002/003). Confirm actual available controls before assuming parity.
- [ ] Record source evidence, observed file effects and unresolved format/round-trip dependencies. No machine-ready output or downstream acceptance claim from screenshots.
- [ ] Revise only mutable/new B06 draft as needed, with explicit dirty-flow/data/file contracts. Current HTML summary/tab-only snapshot remains a proposal until reviewed; no hidden claim of a serializer.
- [ ] Render states and meaningful confirm/cancel/error/scope flows; open rendered PNGs. Prepare a new exact pending package if changed; verify old snapshots and seven baselines.
- [ ] Present B06 for separate scoped review. B06 remains NOT_REVIEWED until explicit user decision.

## Current references

Existing candidate: drafts/tubekit/B06/review/FILES-R01-P1/REVIEW.html and SPEC.md. Current entry ../OPEN-REVIEW.html; authority APPROVALS.md. Source/manual provenance in ui-reference/tubekit/B04-B06-source/ and B04-B06-manual/. Direct TubeKit/control recovery: HANDOFF-B05-RESUME.md and ../tools/TUBEKIT_DESKTOP.md. Reobserve process/window/foreground every resume; no historical handle/coordinate reuse.
`,{flag:'wx'});
let h=fs.readFileSync('OPEN-REVIEW.html','utf8');
h=h.replace(/<div id="pending-notice"[\s\S]*?<\/div>/,'<div id="pending-notice" class="notice"><strong>B04 và B05 R02 APPROVED.</strong> B05:10states/5contracts đã đóng băng đúng gói review. Task tiếp theo: B06 Files/Export — đối chiếu app thật + manual cho New/Open/Save, dirty flow và export scope/file boundary. B06 R01 vẫn NOT_REVIEWED.</div>');
h=h.replace('B04 APPROVED · B05 REVIEW · B06 PENDING','B04 APPROVED · B05 APPROVED · B06 NEXT');h=h.replaceAll('docs/drafts/tubekit/B05/review/SORT-R02-P1','docs/approved/TK-SORT-005/B05-R02-P1').replaceAll('docs/approved/TK-SORT-005/B05-R02-P1/REVIEW.html','docs/approved-view/TK-SORT-005.html').replace('B05 R02-P1 · NOT_REVIEWED','B05 R02-P1 · APPROVED');fs.writeFileSync('OPEN-REVIEW.html',h);
const v=verifyProject(process.cwd());assert.equal(v.status,'PASS');assert.equal(v.checked.length,7);console.log(JSON.stringify({status:'CHECKPOINTED',next:'B06 Files/Export',baselines:v.checked}));
