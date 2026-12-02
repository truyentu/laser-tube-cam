# UI Inspire checkpoint â€” Part correction E1 / PC-09

Updated: 2026-11-16, Asia/Bangkok. Scope: `TK-PART-CORRECTION-013` / `PC-R01-P1` / `E1/PC-09`. Phase: **UI/no-op behavior card ready; qualifying segmentation and producer OPEN**.

## Result

- Manual pages 57â€“58 text and full page images inspected. Manual states OEM-Y long-hole splitting, C-type common-edge cuts, segment length and remainder tolerance merge, plus process-loss warning.
- Live TubeKit form inspected: three scope checkboxes with Selected/all, equal parts/max length, Segment length, Tolerance, warning and Confirm/Cancel.
- No-match Confirm and Cancel observed. A deterministic OCCT scratch shape with two long holes imported as Flat steel rather than a recognized tube, so its selected-contour Confirm no-op is a classifier/fixture blocker, not a native success or rejection rule.
- Follow-up probe: the PC-10-derived `Rectangular tube 80 × 80 × 200` was selected with its 10 mm H-wide contour and `equal parts / 5 mm / 0.1 mm`; Confirm still logged `Command: Split long holes` then `Cancel` with no visible geometry change. This establishes a recognized-tube no-op for a short/non-qualifying contour only.
- A 120/125 mm axial, 0.20 mm-width long-narrow probe imported as `Flat steel 200 × 80 × 80`; selecting its contour and Confirming with 5 mm also no-oped. This remains a classifier blocker, not a producer rejection.
- Max-length radio was switched. Numeric keypad popup is clipped by guarded capture bounds; temporary 60/5 edits were canceled without applying.
- The new long-narrow import was removed via one native Undo. Final TubeKit state is the retained user-owned `pc10-narrow-wide` rectangular tube context (with prior `pc02-asymmetric-mirror` still present), no modal/selection; no agent-created GUI process was launched or closed.

Artifacts: [behavior card](../part-correction/behavior-survey/PC-09-split-long-hole.md), [native matrix](../part-correction/native-evidence/PC-09-split-long-hole-20261116.md), [fixture probe](../part-correction/fixtures/PC-09-split-long-hole-fixture.md), raw runs `debug_output/part-correction-behavior-pc09-20261116/` and `debug_output/pc09-long-matrix-20261116/`.

## Limits and resume

Native screenshot transport remains `UNVERIFIED`; cited PNGs use authorized exact-app fallback and were opened. No successful qualifying recognized-tube split, divisible/remainder matrix, max-length output, geometry measurement, process remap, Result/CAM invalidation or Save/Open was claimed. No Qt source, production build/test, approved/prepared package, registry or LaserTubeCam run changed.

TubeKit PID `19852`/HWND `134390` remains user-owned and visible. LaserTubeCam R51 PID `22856` remains untouched. No agent-created GUI process was launched or closed. Scratch fixture helper is offline tooling only.

Next: find or create a TubeKit-recognized fixture whose hole is actually eligible for `Split long hole` (the 10 mm PC-10 contour is insufficient and the 120/125 mm probe is classified Flat steel); only then capture equal divisible, remainder below/at/above tolerance, max-length, scope and one-step Undo before producer design.

