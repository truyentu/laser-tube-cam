# GP master W15 — Compensation geometry

2026-11-21, Asia/Bangkok. **RECTANGLE_AND_END_RELATIVE_METRICS_RECORDED_BOUNDED / W15_BLOCKED_EVIDENCE / NEXT_W16**.
[Queue](../behavior-survey/MASTER-QUEUE.md) / [card](../behavior-survey/functions/GP-03-compensation.md) / [locator](../behavior-survey/evidence/E-GP-MASTER-W15.md).
Survey of manual and native TubeKit; no product implementation or recovered algorithm.

## Source and fresh qualification

- MANUAL: physical/printed38, text and full-page PNG reopened. Compensation is usually set to half the kerf width; Auto shrinks surface holes and expands cutoffs. White original, green output. This recommendation does not mean TubeKit halves the entered compensation again.
- OBSERVED: user-opened `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID24212/HWND48369402. Initially minimized, restored; empty workspace001, no recovery modal. Previous W14 session/history not recovered. No app launch/close/kill by agent.
- Square STEP: `debug_output/tubekit-b02/fixtures/gp08-square-array-r0-20261119.step`, SHA256 `f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`.
- Circle STEP: `debug_output/tubekit-b02/fixtures/gp08-arc-array-r0-20261119.step`, SHA256 `5e921f889526867dff40afb9d89164c99f1b644a7ad0a2d012af3b057f02898b`.
- Both explicitly imported with Tube extension **Z**, ProfileON/lead3mm; Auto preview calls these Flat steel. Native rectangular80×80/R0/t2/L200; square8 holes12×20 or circle8 holesØ12, two ends. Part checkboxesOFF, Results empty; RenderingOFF, serial/start marks visible.
- View menu Top view produces log Bottom view. Preserve this discrepancy; coordinates below are native reported XYZ, mm, not an assumed global tube frame. Main capture1382×744 at rect(-8,-8,1374,736); separate client/monitor/DPI unverified.

## Rectangle: exact corner-to-corner quantities

Selected hole5; other hole4 is visual control. All nonzero trials extendedOFF, cutoffON/holeON, selected graphic. Corner90° except explicit Round trial.

| State | Native start XYZ | Native end XYZ | Quantity X/Y | Evidence |
|---|---|---|---|---|
| Baseline |(14,70,-40)|(26,90,-40)|12×20 mm|023–025|
| Shrink2 |(16,72,-40)|(24,88,-40)|8×16 mm|017–021|
| Auto2 |(16,72,-40)|(24,88,-40)|8×16 mm|028–032|
| Expand2/90° |(12,68,-40)|(28,92,-40)|16×24 mm|036–040|

Native corner picks resolve both dimensions. In these cases each edge shifts2mm, rectangle center remains(20,80,-40). The entered2mm is the observed offset per side. Manual's half-kerf recommendation is separate. Shrink/Auto/Expand independently undone022/033/041. AX: `SHRINK-METRIC-AX.json`, `BASELINE-METRIC-AX.json`, `AUTO-METRIC-AX.json`, `EXPAND-METRIC-AX.json` under raw directory.

## Round: appearance known; exact geometry gate retained

Expand2/Round ready045/applied046 visibly rounds four outer corners, white rectangle retained. Main Measure047–048 returns(13.9265,68.0014,-40) near a junction; **not an endpoint-qualified junction/radius measurement**. Cancel measurement049. Native2D editor051–058 zoom/Measure/hover gives no endpoint label or radius result. Complete→Cancel059 exits without saving/editor geometry change. Undo061 removes Round and restores sharp baseline.

**OPEN/BLOCKED_EVIDENCE:** actual radius, junction endpoints and tangency. Do not report radius2 merely because compensation input2. Return only with a distinct qualified measurement/property route, not another equivalent free-point probe.

## End1: coordinates and relative control

Auto2/90°/extendedOFF on selected end1, ready073/applied074, native display200→202mm. Measured projected left/right corners:

| State | Left XYZ | Right XYZ | Quantity X/Y/Z | Evidence |
|---|---|---|---|---|
| Baseline |(-40,0,-40)|(40,0,40)|80/0/80 mm|065–068|
| Auto2 |(-40,0,-40)|(40,0,40)|80/0/80 mm|075–077|

Top projection overlaps faces: left/right picked corners have different Z. Interval113.1371 is a cross-section corner diagonal, **not tube length or displacement**. End Y remains0; do not claim absolute Y=-2.

Discriminating control: measure from left end corner(-40,0,-40) to the same unselected hole3 corner:

| State | Hole3 XYZ | Relative Quantity X/Y/Z | Evidence |
|---|---|---|---|
| Auto2 retained |(-26,32,-40)|14/32/0 mm|078–080|
| After own Undo081 |(-26,30,-40)|14/30/0 mm|082–084|

OBSERVED: relative longitudinal separation grows2mm; end Y remains0 and control-hole coordinate changes+2. INFERRED: consistent with rebasing the native displayed coordinates after near-end extension. Internal storage transform and every other contour's invariance are not established. AX: `END-BASELINE-AX.json`, `END-AUTO-AX.json`, `END-CONTROL-UNDO-AX.json`.

## Circle: native near-antipodal chords, not exact diameters

Circle import settled097; same hole5 and zoom, sharp90°/extendedOFF. Each mode independently applied from original baseline and undone. Green output remains circular in the inspected image; unselected4 retains its apparent geometry.

| State | Native start XYZ | Native end XYZ | Native chord mm | Evidence |
|---|---|---|---|---|
| Baseline |(20.0393,74.0003,-40)|(20.0393,85.9994,-40)|11.9991|102–104|
| Auto2 |(20.0399,76.0004,-40)|(20.0392,83.9993,-40)|7.9989|106–110|
| Shrink2 |(20.0399,76.0004,-40)|(20.0392,83.9993,-40)|7.9989|114–118|
| Expand2 |(20.0393,72.0003,-40)|(20.0393,87.9995,-40)|15.9992|122–126|

OBSERVED: Auto/Shrink produce identical reported paired points and chord; Expand increases the chord by about4mm versus baseline. INFERRED: consistent with Ø12→approximatelyØ8/Ø16 and2mm radial offset. Picks near the start marker are curve points, not proven exact cardinal/diameter snaps; no certified diameter tolerance or exact output radius claimed. Native log104 prints QuantityX=-0.0001 despite rounded endpoints sharing X20.0393; preserve display rounding discrepancy. `CIRCLE-METRIC-AX.json` retains the full native log. **Exact diameter/cardinal metrology remains BLOCKED_EVIDENCE.** Undos111/119/127 restore baseline visually.

## Evidence/tool boundary and retained state

Raw: `debug_output/gp-master-w15-20261121/`. 124 actual app PNGs001–128, except absent012/050/087/090. All existing PNGs individually opened (001–059 before context handoff,060–128 in continuation). Hash/index and structural checks in `EVIDENCE-INDEX.json` and `DOC-QA.json`; these do not prove geometry beyond the native measurements above.

- Native capture initial+one retry+reset/fresh attempt timed out: **UNVERIFIED**. Existing exact-app Pillow and nativeAX/scroll/set_value used; no helper/security changes.
-012/050 input sent, after-capture failed (wrong expected title/occlusion); recovered013/051 without replay.
-087/090 filename WM_SETTEXT failed/timed out; recovery088/091 shows blank filename. No further filename replay; selected file through observed list092–095 instead. Native list did not expose Open and mainAX was null in that modal. No fabricated dialog Window or transport extension.
-096 is an intermediate import frame; settled097 confirms the second source. No double import.
-Eight Compensate Confirms, eight own compensation Undos. Two source Imports retained. No Redo/Clear/Save/Export, no 2D geometry edit. Next Undo is circle Import: **DO NOT RUN for cleanup**.
-Final128: active circle source, original holes, zoomed4/5, no selection/modal/Measure, checksOFF/Results empty; square source also retained. Form memory last committed2mm/Selected/Expand/90°/extendedOFF, not reset to factory values.
-User-owned TubeKit24212 kept open for authorized next W16. Fresh process inventory confirms only that relevant app; no LaserTubeCam/DRAW. No product/helper/approved changes or product build/tests; Qt capability unchanged. Disk persistence unverified.

## Disposition

W15 **BLOCKED_EVIDENCE**, not DONE: rectangle metrics/entered-offset convention and end-relative behavior recorded bounded; circle chord comparisons recorded with exact-diameter gate; Round metrology still open. W14 gates retained. Eight of36 packages remain DONE_BOUNDED. Next eligible **W16 — Max/Min native geometry and kerf composition**; fresh observe and qualify F05 before input.
