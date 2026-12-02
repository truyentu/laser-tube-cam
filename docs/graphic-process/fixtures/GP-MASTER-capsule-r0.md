# GP master — capsule discriminator F09

2026-11-21. **NATIVE_RECOGNITION_AND_NEAR_FAR_DISCRIMINATOR_RECORDED_BOUNDED**.

- [STEP](../../../debug_output/tubekit-b02/fixtures/gp-master-capsule-r0-20261121.step), SHA256 `7178539265cd32049decf95aeb38eecf5c7b11c0aa93d31adf047e1882637c62`.
- [Tcl](../../../debug_output/gp-master-resume-20261121-r1/create-capsule-fixture.tcl), [runner](../../../debug_output/gp-master-resume-20261121-r1/run-capsule-fixture.cmd), [log](../../../debug_output/gp-master-resume-20261121-r1/capsule-fixture-log.txt).
- Existing installed DRAW console runtime, no install or product algorithm. Outer X/Y±40, Z0…200; inner X/Y±38, Z−1…201. Units mm.
- Capsule through positive-Y wall only: center X−20, radius6, semicircle centers source Z70/110; nominal overall12×52mm and straight spans40mm. Rectangular control: X14…26/Z80…100.
- DRAW reports valid shape, volume approximately123134mm³; Boolean builder warning retained in log. Exact topology was not independently audited.
- Native Auto initially calls it Flat steel Width200; explicit Tube extension Z recognizes Rectangular80×80/R0, final header t2/L200, two holes/two ends (frames037–041).
- Native Top menu logs Bottom view. Hole2 capsule, hole3 rectangle. All part checksOFF. Current measured face native Z−40; source Z corresponds native longitudinal Y in this qualification.
- W05 Far/Near visibly choose opposite arc ends; Measure picks near the junctions return (−19.9048,115.9992,−40) and (−20.0952,64.0008,−40). These are actual curve picks, not exact endpoint snaps or recovered junction coordinates.
- [Report](../native-evidence/GP-MASTER-W04B-W05-20261121.md). No Save/Export.
