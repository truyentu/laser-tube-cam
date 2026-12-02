import fs from 'node:fs';
import assert from 'node:assert/strict';
import {readRegistry,verifyProject} from '../docs/skills/inspire/scripts/project.mjs';
const registry=readRegistry(process.cwd()).registry;
assert.equal(registry.screens.find(s=>s.id==='TK-NEST-004').baseline_id,'TK-NEST-004-B04-R02-P1');
const banner='B04 R02 APPROVED on 2026-11-10: all 11 states / 6 contracts, baseline TK-NEST-004-B04-R02-P1 (164 artifacts). All six active baselines verify PASS. Exact decision: approval-decisions/2026-11-10-tubekit-b04-nest-r02.json. B05 Sort/Simulation source study and focused R02 review are now IN_PROGRESS; B05/B06 are NOT_REVIEWED. Preserve approved SPEC limitations and immutable packages. No Qt/CAM implementation.';
for(const file of ['docs/PROJECT_STATUS.md','docs/HANDOFF-B04-RESUME.md','docs/PROJECT_GUIDE.md','docs/TUBEKIT-UI-COVERAGE.md','docs/ROADMAP-tubekit-inspire.md']){
 let text=fs.readFileSync(file,'utf8');
 const heading=text.indexOf('\n');
 text=text.slice(0,heading+1)+'\n> CURRENT — '+banner+'\n> Active plan: docs/plan-tubekit-b05-live-r02.md. Older sections below are historical checkpoints.\n'+text.slice(heading+1);
 fs.writeFileSync(file,text);
}
let entry=fs.readFileSync('OPEN-REVIEW.html','utf8');
entry=entry.replace(/<div id="pending-notice"[\s\S]*?<\/div>/,'<div id="pending-notice" class="notice"><strong>B04 R02 APPROVED.</strong> 11 states / 6 contracts đã đóng băng. B05 Sort/Simulation đang được đối chiếu app thật + manual; B05 và B06 vẫn NOT_REVIEWED. Mỗi batch được duyệt riêng.</div>');
entry=entry.replace(/(<article class="card" id="b04">[\s\S]*?)<small>[^<]*<\/small>/,'$1<small>B04 R02-P1 · APPROVED</small>');
entry=entry.replace(/docs\/drafts\/tubekit\/B04\/review\/NEST-R02-P1/g,'docs/approved/TK-NEST-004/B04-R02-P1');
fs.writeFileSync('OPEN-REVIEW.html',entry);
fs.appendFileSync('docs/plan-tubekit-b04-live-r02.md','\n## Approval checkpoint — 2026-11-10\n\nUser explicitly approved B04. Exact NEST-R02-P1 frozen as TK-NEST-004-B04-R02-P1, 164 artifacts, UI/functions APPROVED. All six selected baselines PASS. Continue B05 per its focused plan; no scope expansion to Qt/CAM.\n');
fs.writeFileSync('docs/plan-tubekit-b05-live-r02.md',`# B05 Sort / Simulation — live source study and focused review

Date: 2026-11-10. User approved B04 and requested continuation, TubeKit ready. Work inline, no agents. Inspire / project workflow / industrial safety apply.

## Scope

TK-S01…S05: Y sorting, Face segment dialog and Cancel/Confirm, manual sequence, selected/all simulation with speed/seek/Stop, and explicit separation from Nest. English 1366×768 HTML review only. Existing R01 and all approved baselines immutable. Record OBSERVED / MANUAL / PROPOSED / OPEN separately. No production geometry or controller operation.

## Execution

- [x] Freeze the explicitly approved B04 R02 exact package; six baseline integrity checks PASS.
- [x] Read manual text and actually open PDF page images 71,72,77.
- [x] Freshly list/capture/view running TubeKit; retained unsaved Circle D100/t2/L100, demand3, two result rows.
- [ ] Inspect Y/Face/manual results, selected/all simulation, speed/seek/Stop on source app where accessible.
- [ ] Pin source captures, manual provenance, observations and remaining limitations in B05-R02-source.
- [ ] Revise focused mutable B05 R02 draft/contracts; preserve adjacent approval scope and intentional schematic limitations.
- [ ] Render all scoped states and exercise meaningful interactions; open actual rendered PNGs.
- [ ] Prepare new immutable pending SORT-R02-P1; verify links/hashes/previous packages and six baselines.
- [ ] Update entry/checkpoint and present concrete B05 review. B05 remains NOT_REVIEWED until user decision.

## Sources and control

Manual docs/raytools/TubeKit.pdf; rendered pages docs/ui-reference/tubekit/B04-B06-manual/. Live captures debug_output/tubekit-b05-live-r02/. Authorized TubeKit-only fallback tools/tubekit_desktop.py; inspect every PNG before one guarded input, never replay unknown outcome. Native screenshot timeout is not claimed fixed. Use tools/TUBEKIT_DESKTOP.md and HANDOFF-B04-RESUME.md for guard/recovery details. Do not reuse historical handles or stale captures.
`,{flag:'wx'});
const v=verifyProject(process.cwd());assert.equal(v.status,'PASS');assert.equal(v.checked.length,6);console.log(JSON.stringify(v));
