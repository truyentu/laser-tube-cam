# UI Inspire checkpoint — Part correction E1 / PC-10

Updated: 2026-11-16 20:09, Asia/Bangkok.
Scope: `TK-PART-CORRECTION-013` / E1 behavior survey / PC-10 Replace as line.
Phase: bounded survey recorded; precise geometry and implementation remain OPEN.

## User steering and current cursor

Survey **what each Part correction function does**, using manual + native app,
before algorithm research/producer design. User agreed to leave PC-09 OPEN
and move to PC-10. Do not spend the sequential survey trying to resolve every
algorithm, geometry tolerance or persistence detail. Next ordered feature:
**PC-11 Quick set special toolpath**. No producer or OCCT algorithm selection.

## Result

- Reopened manual physical/printed page 58 text and full PNG.
- Fresh original PC-10 STEP import: Auto previews Flat steel; X yields the
  recognized `80×80×200 mm` rectangular tube.
- Select all hole, with no checked library row: at `0.1 mm`, H-narrow 0.05 mm
  becomes line-like/start2 while H-wide 0.20 mm retains selected contour.
- After Undo, `0.201 mm` run shows line-like results/start2 and start3 at both
  positions. Both successful commands have no trailing Cancel.
- Retained previously converted copies yielded no-op; those runs are context
  diagnostics, not contrary threshold/mixed-selection evidence.
- One Undo per successful Replace was logged; Undo Add from file removed the
  scratch copy. Exact Undo topology was not measured (magenta markers lingered).

Artifacts: [behavior card](../part-correction/behavior-survey/PC-10-replace-as-line.md),
[fresh native follow-up](../part-correction/native-evidence/PC-10-replace-as-line-20261116-followup.md),
[earlier native matrix](../part-correction/native-evidence/PC-10-replace-as-line-20261115.md),
[fixture](../part-correction/fixtures/PC-10-narrow-hole-fixture.md).
Raw run: `debug_output/part-correction-pc10-e2-20261116/` (suffix is a batch name,
not roadmap E2). 56 PNGs opened; 37 fallback receipts/36 sent inputs.

## Final app and capability boundary

TubeKit `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID19852/HWND134390,
`EmpowerTubekit`, visible, bounds `[6,0,1370,726]`. Final image `51-final.png`
SHA256 `b03cabc5bb7819024c7183cd693a00d2a90cede8cf04a709097d4595a9645517`.
Prior purple PC-10 current; three-member group retained; no modal/active tool.
No input after final capture. Scratch Replace operations/import undone;
history/library view and remembered width changed. No save/export/source file
mutation. TubeKit is user-owned/retained for the next survey; R51 PID22856
untouched/retained. No new GUI process and no running job.

Native AX read/setValue worked; indexed click geometry unavailable and native
screenshot timeout; screenshots remain UNVERIFIED. Authorized exact-app
Pillow/GDI supplied the inspected frames. One sent menu click had a failed
main capture because the modal opened; exact modal inventory/capture recovered
without input replay. See native evidence for refused/invalidated attempts.
Client-only rectangle/monitor/DPI were not remeasured.

No Qt capability upgraded: no production source/build/test or LaserTubeCam run.
PC-10 endpoints/direction/length, tolerance, provenance/layer/process,
Result/CAM, Save/Open and exact Undo/Redo remain OPEN. No approval or
approved/prepared snapshot changed.

## Resume

Final documentation QA: repaired newly introduced encoding loss; local links,
all 56 PNG manifest hashes, five key-image pins, manual/fixture hashes and seven
current cursors checked. See [verification report](../../debug_output/part-correction-pc10-e2-20261116/DOC-VERIFICATION.json).
Process-only inventory reconfirmed TubeKit PID19852 and R51 PID22856; no further
GUI input/capture, production build/test or LaserTubeCam QA during this closeout.

1. Read CURRENT, latest PROJECT_STATUS and QT_CAPABILITY_STATUS.
2. Continue PC-11: locate its manual text/full image, create its behavior card
   from the shared template, then fresh native inventory/capture.
3. Run a bounded zero-radius rectangular fixture and an unsupported/no-match
   branch; record workflow/toolpath behavior, warnings and Undo.
4. Keep PC-09 and all precise geometry/metadata research gaps explicit for the
   later return pass. Do not write producers during this ordered survey.
5. Never reuse this checkpoint's handles/coordinates/snapshots as live input.
