# GP-06 — corner/Manual scratch fixture

2026-11-19. **QUALIFIED / CONNER_AND_MANUAL_CORE_SUCCESS_RECORDED**.

- [STEP](../../../debug_output/tubekit-b02/fixtures/gp06-corner-manual-r0-20261119.step), SHA256 `621ea9e536a9db197dd252d7fe5cade4b73cea37c4201689e017468fcb7053e2`.
- [Tcl](../../../debug_output/gp06-corner-manual-20261119/create-fixture.tcl) /
  [runner](../../../debug_output/gp06-corner-manual-20261119/run-fixture.cmd).
  Existing installed DRAW console runtime, no SDK changes/new install.
- Source mm/frame: outer X/Y[-40,40],Z[0,200]; inner X/Y[-38,38],Z[-1,201].
  Rectangular80×80/R0/t2/L200, axis Z.
- C60 cutter X/Y[25,45],Z[70,130]: one connected hole across +X/+Y walls and
  their shared sharp corner; each outer-face leg15 mm, axial extent60 mm.
- F40 cutter X[-25,-5],Y[37,43],Z[80,120]: separate flat Y40 hole20×40 mm.
- DRAW checkshape: valid; reported volume119840 mm³. Tk init reports missing
  tcl_findLibrary, but console geometry/STEP writer completes exit0. Two prior
  env.bat `&&` launcher attempts exited1 without generating STEP; no retries of
  a geometry mutation in TubeKit. Existing known runtime runner succeeds.
- Auto import chooses rectangular200×80/R0 (wrong longitudinal axis); explicit
  Tube extension Z previews80×80/R0; native final adds t2/L200 (05–07).
- Native Top menu logs Bottom view; F40 is left rectangle/start3, C60 right
  boundary/start2 (09). Right view shows C60 on adjacent face (27–29).
  Source construction + these projections qualify corner-crossing geometry.
- Library checksOFF; only picked C60 receives Conner. F40 used for Manual.
  All three Conner and three Manual paths plus scratch import were undone.
  Original source files/two user parts retained; no Save/Export/Clear/delete.

[Report](../native-evidence/GP-06-corner-manual-20261119.md) /
[card](../behavior-survey/functions/GP-06-chop.md).
