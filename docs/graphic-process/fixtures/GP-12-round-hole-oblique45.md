# GP-12 — round tube, curved-wall hole and oblique end

2026-11-20. **QUALIFIED_FOR_COMMON_INTERSECT_AND_WELD_CLEAR_CORES**.

- [STEP](../../../debug_output/tubekit-b02/fixtures/gp12-round-hole-oblique45-20261120.step), SHA256 `0d4ab1dd6a9e809b7a9bde1d9c71a2ff17a0034dc2391405c52ade6ebde50ba9`.
- [Tcl definition](../../../debug_output/gp12-clear-special-20261120/create-fixture.tcl), [runner](../../../debug_output/gp12-clear-special-20261120/run-fixture.cmd), [DRAW log](../../../debug_output/gp12-clear-special-20261120/fixture-log.txt).
- Units mm. Outer cylinder radius40/Z0–200; inner radius36/Z−1–201. Lower removal box rotated Y−45° and translated Z40 gives lower boundary Z=X+40. One cylindrical cutter radius10/length60, rotated X−90°, translated Z130, passes through +Y wall only. Diagnostic input geometry; no process algorithm.
- Existing DRAW console returned `This shape seems to be valid`, volume≈151539mm³; STEP848entities/Write Done/exit0. Tcl/Tk initialization warning remains in log. Console exited; no agent-created GUI remains.
- Native Auto preview recognizes Circle D80; explicit Z kept that profile. Import header Circle D80/thickness4/length200, three contour ordinals. Original user part remains a separate library row. Scratch import undone at35.
- Hole2 selection → Common changes normal-vector display; Clear and one Undo recorded. Whole-part selection → Compensate all section changes displayed length200→196; Clear→200; Undo→196. No selection → command/Cancel/no viewport change.
- Do not treat source coordinates as native TubeKit axes, pixel locations as mm, displayed length difference4mm as a general thickness rule, or screenshot contours as exact reconstructed topology.

[Report](../native-evidence/GP-12-clear-special-20261120.md) / [GP-12 card](../behavior-survey/functions/GP-12-clear-process.md).
