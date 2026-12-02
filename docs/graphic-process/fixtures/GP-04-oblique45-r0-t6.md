# GP-04 — slanted hole through a thick planar tube wall

2026-11-19. **QUALIFIED / MAX_MIN_CORE_RECORDED_BOUNDED**.

- [STEP](../../../debug_output/tubekit-b02/fixtures/gp04-oblique45-r0-t6-20261119.step), SHA256 `de43523a8da042cb66c18d2eb536e6bb8a14ca8190a4d389dfd48636ca8df65d`.
- [Tcl source](../../../debug_output/gp04-extended-20261119/create-fixture.tcl), [runner](../../../debug_output/gp04-extended-20261119/run-fixture.cmd), [DRAW log](../../../debug_output/gp04-extended-20261119/fixture-log.txt). Existing installed runtime; checkshape valid, mass≈352534mm³, STEP writer done/exit0. Tcl/Tk initialization warning retained. No compensation implementation.
- Source mm/frame: outerX/Y[-40,40],Z[0,200]; innerX/Y[-34,34],Z[-1,201]. Rectangular80×80/R0/t6/L200, source extensionZ.
- Cylinder radius10/height50, rotatedX−45°, translated(0,25,85): axis(0,1/√2,1/√2), passes outer+Y40 at(0,40,100), inner+Y34 at(0,34,94). Distinct shifted ellipse sections, source axial center difference6mm. These are CAD construction facts, not native output-coordinate measurements.
- Cutter affects only+Y wall and stays clear of ends/corners. No rounded-corner, seam, curved-wall or multi-hole qualification.
- Native Auto preview Flat steel Width200 is unsuitable; explicit extensionZ previews Rectangular80×80/R0. Settled header confirms t6/L200; labels1/end,2/hole,3/end. Top menu logs Bottom view and shows face-on ellipse; Right shows it edge-on. Rendering63 shows wall lip.
- One picked hole, checksOFF/Results empty. Max/Min at0 and0.5mm, OFF controls, Cancel and Undo/Redo recorded. All in-memory scratch undone; STEP retained; PID13724 normally closed.

[Behavior report](../native-evidence/GP-04-extended-20261119.md) · [card](../behavior-survey/functions/GP-04-compensation-extended-style.md).
