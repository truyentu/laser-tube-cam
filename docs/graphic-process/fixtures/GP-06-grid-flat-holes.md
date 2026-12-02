# GP-06 — flat-hole Grid fixture

2026-11-19. **QUALIFIED / GRID_SUCCESS_RECORDED**.

- Scratch [gp06-grid-flat-holes-20261119.step](../../../debug_output/tubekit-b02/fixtures/gp06-grid-flat-holes-20261119.step).
- Byte-identical copy of [PC-09 source](../../../debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-long-v2-returnpass.step);
  [existing Tcl definition](../../../debug_output/part-correction-returnpass-20261116/pc09-fixture-z/create-v2.tcl)
  retained. Both STEP SHA256:
  `C046000D4B862D1F03A4768287822271448F97F7A9DF9A430A1D71CBE2085F80`.
- Source axes/mm: outer X/Y[-40,40],Z[0,200]; inner X/Y[-38,38],Z[0,200].
 80×80/R0/wall2/length200.
- H120 tool X[-5,5],Y[37,43],Z[40,160]; H125 tool X[15,25],Y[37,43],Z[40,165].
  Both10 mm wide on same flat Y40 wall. These are fixture, not OEM coordinates.
- Observed: Auto Flat steel Width200; **Tube extension Z** previews rectangular
 80×80/R0, final t2/L200. Top-view menu exposes holes; shorter H120 left on
  captured view received all trials. All library checksOFF.
- Coincide1/1, Coincide2/0 and Offset5mm/2/0 succeeded. Fourth Confirm restores
  initial settings. Each Grid and the import undone; source files retained.
- No corner-crossing hole: does not qualify Conner or Manual branch behavior.

[Native report](../native-evidence/GP-06-grid-20261119.md) /
[card](../behavior-survey/functions/GP-06-chop.md).
