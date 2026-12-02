# Settings/Layers — remaining dialog details

User accepted continuing the remaining R02 visual details, followed by a new
build, normalized comparison and desktop QA. Execute inline in the existing
workspace. Authority remains TK-LAYERS-008-SL-R02-P1; no approved bytes change.

## Reproduction and scope

Opened the exact approved Assign PNG and retained control-r02 Assign/Engrave
pairs, radio/chevron enlargements. Current radio captions are too close to the
indicator; the All indicator is 1px right. The chevron path clips at its top
and has a shorter footprint. Combo text is left of the approved position.
Assign counts are 1px shorter. These observed images are the visual RED;
do not add tests of QSS constants or pixel-tolerance acceptance shortcuts.
Native font rasterization is assessed separately from geometry drift.

The first detail comparison also measured header/footer separators 1px off and
Cancel 1px too narrow. Corrected in detail-r02. Inspecting bordered labels then
identified QLabel automatic indent adding 2–3px beyond the reviewed QSS padding;
set explicit indent0 in the existing label factory and verify in detail-r03.

- [x] Read checkpoint/authority/findings and open exact reference/actual images.
- [x] Fresh desktop capture, close the existing QA app, verify no Qt process.
  After-close capture found no target; retain receipt, do not repeat input.
- [x] Fix scoped artwork/padding/radio spacing/count geometry. Preserve widgets,
  model, revisions, engine and shell. Inspect new rendered result before accepting.
- [x] Build Debug/Machine OFF and run existing relevant CTests; retain logs.
- [x] Capture five normalized states (editor/engrave/invalid/assign/no-selection)
  with unique names. Open all actuals, references and pairs; record residuals.
- [x] Fresh desktop QA of exact new executable, using guarded Pillow/GDI.
- [x] New review/evidence, read-only hash/link and approval integrity checks;
  update CURRENT and status with actual results and remaining gates.

No persistence, solver/export, hardware, agents, commits/worktrees or cleanup.
Full workspace remains CONTEXT_MISMATCH without the approved production context.

## Result and limits

Current [detail-r05 comparison](../../reviews/qt-layers-details-r04/FINDINGS.md):
binary44ed3a93c26f40efb300e801ba069eed728258ac7a443e6e526b49f735edc97b,
Debug/MachineOFF build exit0/57relevant CTests PASS. Five final clients/pairs opened.
Also corrected QLabel automatic indent and final right-aligned summary label.
Strict whole-dialog FAIL remains for fine text metrics/raster/control edge coverage;
no global visual PASS. Full production context remains CONTEXT_MISMATCH.

Extended detail-r04 desktop DXF/Assign QA:28PNGs/24receipts, L1→L2/Craft0→1,
reopen/no-op/disabled Apply/Cancel. Then closed app and changed only summary QLabel
alignment. Final detail-r05 editor desktop:6PNGs/5receipts, right alignment/eight rows/
L8/disabled intent/Cancel verified. Assign desktop was not repeated on the final hash;
final tests and normalized captures cover it. Exact-binary provenance stays separate.
Final app clean/empty/no modal/job, left running. No source changes after final build.
The checklist records the implementation/verification cycle, not strict acceptance.
