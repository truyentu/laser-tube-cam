import fs from 'node:fs';
import assert from 'node:assert/strict';
const base='docs/drafts/tubekit/B05/R02';
const read=p=>JSON.parse(fs.readFileSync(p,'utf8'));
const q=read('debug_output/tubekit-b05-r02-qa-20261110T022000236Z/SUMMARY.json');
const corrected=read('debug_output/tubekit-b05-r02-qa-20261110T022135775Z/SUMMARY.json');
assert.equal(q.status,'PASS');assert.equal(corrected.status,'PASS');assert.equal(q.steps,98);
q.results=q.results.map(r=>r.name==='state-sort-manual'?corrected.results[0]:r);
for(const r of q.results){assert.equal(r.metrics.scrollWidth,1366);assert.equal(r.metrics.scrollHeight,768);assert.equal(r.errors.length,0);}
q.visual_inspection='All17 selected PNGs actually opened with view_image:10states+7flowresults. Earlier overlapping manual banner was inspected and corrected; selected recapture opened.';
q.native_source_evidence='Separate source/OBSERVATIONS.json:28 native app captures +3manual pages actually inspected. Browser QA is not native solver verification.';
fs.writeFileSync(base+'/CAPTURE-REPORT.json',JSON.stringify(q,null,2)+'\n');
fs.writeFileSync(base+'/VERIFICATION.md',`# B05 R02 authoring verification

2026-11-10. **98 action/assertion steps PASS** across7flows: stable geometry9, manual staging/edit locks22, Face Confirm/Cancel/Y21, selected playback21, all playback/complete12, stale guard8, no-current guard5. Ten native1366×768 state captures plus7flow-result captures. All17 selected PNGs actually opened. Browser metrics show no document overflow, broken images or reported page errors.

RED first reproduced geometry moving with manual order: debug_output/tubekit-b05-r02-qa-20261110T021841015Z. Expected first physical contour to remain ID1 failed. Corrected B05 mutable draft passes. Physical positions now stay natural; committed ordinal labels and marker follow current order. No approved bytes changed.

Main report: debug_output/tubekit-b05-r02-qa-20261110T022000236Z/SUMMARY.json. Manual banner initially overlapped first contour; CSS moved it below the geometry. Only affected state recaptured: debug_output/tubekit-b05-r02-qa-20261110T022135775Z/SUMMARY.json, opened and selected in CAPTURE-REPORT.json. This layout change does not alter flow semantics. Playing review variants are staged35% for stable image comparison; live timer is exercised through Play in the flow checks.

Native study independently exercised Y/log, Face100mm Confirm/log, Manual mode/pick/right-click→End sort, all/current simulation, selected contour4 start, speed-button input, seek-back response and Stop.28native PNGs opened; manual text/full images71,72,77 opened. Exact optimizer/custom full order/speed multipliers/time/paths remain OPEN. Source edition/build match UNKNOWN. See source dossier/SPEC.

Helper extension had2 missing-feature failures first;16 pure tests then PASS, including matching right-button release after partial send. Native Computer Use coordinate geometry remains unavailable; fallback does not fix native capture. No Qt/CAM build was needed for HTML/docs/tooling scope. No source file save/export, machine connection or hardware operation. DOM checks do not establish physical keyboard/Escape, drag, accessibility or production acceptance; those limits remain explicit.
`);
fs.writeFileSync(base+'/VISUAL-QA.md',`# B05 R02 visual inspection

2026-11-10. Actually opened all10 selected state PNGs and7flow result PNGs listed in CAPTURE-REPORT.json. Also opened the earlier failed RED image and superseded manual banner image. Reviewed menu hierarchy, Face input/unit/Confirm/Cancel/error, manual gray/green/ordinal staging, manual edit locks, stable geometry after order changes, selected/all scope and marker positions, Stopped/Complete percentages, stale notice, empty-current guard and retained result metrics. Moved Manual banner below contours after seeing overlap; corrected native-size screenshot opened. No remaining accidental clipping, broken images or document overflow observed at1366×768. Context/log panels may scroll deliberately.

Compared to actual TubeKit native captures and manual images71,72,77 opened in this session. Source uses solid tube/head and compact ribbon popups; target uses fixed ellipses, an explicit bottom playback bar, scope text, numeric speed choices and explicit Finish/Cancel. Four target contours are spaced for readability; two native middle ends nearly coincide. Target Segment length translates native Fractional length. Target retains stopped progress, while native later slider was at left. These differences are intentional proposals; no pixel/geometric/path fidelity claim.

Inline code/spec review (no agents, per user): verified IDs remain stable, ordinal text/marker follow committed sequence, manual staging cannot edit demand/results or start playback, selected scope is filtered through current order, Face errors/Cancel are atomic, completion/restart and selection-reset semantics match SPEC. No unresolved blocking issue found within review scope. Physical keyboard Escape, slider drag, general native numeric limits and OEM optimizer correctness are unverified. B04 immutable approved scope and B06 pending scope remain separate.

UI/functions NOT_REVIEWED. Visual review and fixture tests do not confer design approval or production acceptance.
`);
console.log(JSON.stringify({status:'RECORDED',steps:q.steps,captures:q.results.length}));
