# GP-08 — circular-hole Arc flycut fixture

2026-11-19. **QUALIFIED / ARC_XY_SUCCESS_RECORDED**.

- [STEP](../../../debug_output/tubekit-b02/fixtures/gp08-arc-array-r0-20261119.step),
  SHA256 `5e921f889526867dff40afb9d89164c99f1b644a7ad0a2d012af3b057f02898b`.
- [Tcl definition](../../../debug_output/gp08-arc-20261119/create-fixture.tcl),
  [runner](../../../debug_output/gp08-arc-20261119/run-fixture.cmd),
  [DRAW log](../../../debug_output/gp08-arc-20261119/fixture-log.txt).
  Existing DRAW console; checkshape valid, volume≈122990mm³, STEP completed;
  Tcl initialization warning retained in log, not silently treated as no error.
- Source unitsmm: outerX/Y[-40,40],Z[0,200]; innerX/Y[-38,38],Z[-1,201].
  Hollow rectangular80×80/R0/t2/L200, tube extensionZ.
- Eight cylindrical cutters radius6/height6, rotateX−90°, translate(x,37,z),
  x∈{−20,+20}, z∈{40,80,120,160}. Ø12 holes through+Y wall,2×4 array,
  center pitch40 in both directions. Source coordinates are not native UI axes.
- Native Auto preview Flat steel Width200 is unsuitable; explicitly chooseZ
  to obtain80×80/R0; final header verifies t2/L200. Native flat view shows all8.
- At accuracy0.001/max50/segmentOFF/surfaceOFF, selected8 holes give one Arc
  group in X and Y with different routes. Two Confirms/Undos recorded. No
  selection → requirements not met/Cancel. Scratch import undone; STEP retained.
- Use same fixture for proposed threshold around40; source center pitch alone
  does not settle native start-point metric/equality. Only one flat face; this
  does not qualify surface/multiple-face, curved-tube or Square flycut behavior.

[Report](../native-evidence/GP-08-arc-20261119.md) /
[behavior card](../behavior-survey/functions/GP-08-flycut.md).
