# UI Inspire checkpoint — Part correction E1 / PC-04 Draw text

Updated: 2026-11-16, Asia/Bangkok  
Scope/track: `TK-PART-CORRECTION-013` · `PC-R01-P1` · `E1/PC-04`  
Phase: **native behavior evidence / behavior card ready; producer still open**

## Latest user request

Continue the controlled native survey of the next TubeKit Part correction
function after PC-03, before selecting OpenCascade operations or writing
producers.

## Completed in this slice

- Read manual evidence `E-PC-054` (printed/manual page 54) and opened the full
  page PNG.
- Reused the user-owned TubeKit `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID
  `19852`, main HWND `134390`, title `EmpowerTubekit`.
- Reused the deterministic irregular section from the PC-03 fixture, documented
  in [PC-04 fixture](../part-correction/fixtures/PC-04-draw-text-fixture.md).
- Captured and inspected the Curve menu, `Insert wrapping text` dialog,
  Confirm→placement preview, valid face placement, Rotate 90° branch,
  Disrupt checkbox branch, outside-face no-op, Cancel/Escape and Undo.
- Restored the scratch text state by Undo and left the app with no modal and both
  text options unchecked.
- Wrote the [PC-04 native matrix](../part-correction/native-evidence/PC-04-draw-text-20261116.md)
  and [behavior card](../part-correction/behavior-survey/PC-04-draw-text.md).

## Classification and open gates

- `MANUAL`: configure font/text/height/layer/style, Confirm, then place text by
  mouse on the part surface; Rotate 90° and Disrupt text (when bridging) are
  visible options.
- `OBSERVED`: dialog/defaults, placement preview, successful face placement,
  Rotate 90° orientation, outside-face no-op, Cancel/Escape and Undo.
- `INFERRED`: TubeKit likely creates font glyph contours and maps them to the
  selected tube face.
- `OPEN`: exact font entry/range and glyph geometry, face parameterization and
  seam, bridge disruption, layer/process/provenance, Result/CAM invalidation,
  Save/Open and stale/locked/mixed-selection branches.

No Qt/source code, build, test, approved/prepared package or hardware state was
changed. Native CUA screenshot transport remains `UNVERIFIED`; evidence uses
the authorized exact-app Pillow/GDI fallback.

## Resume sequence

1. Build a face fixture with a verified bridge/hole and measure Disrupt text
   topology, then capture editable text/height/font behavior through an
   authorized input route.
2. Measure glyph outlines, face coordinates, seam/orientation, layer/process
   ownership and Result/CAM invalidation; check Save/Open and redo.
3. Only then write the typed PC-04 producer contract; do not start font or OCCT
   code from this raster-only behavior evidence.
4. Continue to PC-05 Drawing wrapping line after the PC-04 open gates are
   explicitly recorded.

## Process boundary

TubeKit PID `19852` is user-owned and intentionally remains open at the exact
current executable path, visible and unobstructed, with no modal. The current
scratch part is `pc03-pentagonal-irregular` / `Free-shaped tube5`. No
agent-created TubeKit process exists; no source file was created, saved or
exported.

## Evidence artifacts

Run directory: `debug_output/part-correction-behavior-pc04-20261116/`.
Final clean capture: `36-final-clean.png` with SHA256
`943A1486B8B493CBC52DB3E5053F5864CBB69C50EF1B06C9EE85DF17F3841804`.
The accepted PC-03 STEP fixture remains SHA256
`32A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187`.

