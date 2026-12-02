# GP master W11 — staggered near-corner return

2026-11-21. **SURFACE_COUNTEREXAMPLE_INCONCLUSIVE / BLOCKED_EVIDENCE**.

Raw evidence: `debug_output/gp-master-w11-return-20261121/`.
This report reconciles the prior model's live run with its handoff. In this
continuation, 013 and 018 were actually opened alongside fresh W13/001; the
remaining prior screenshots are supporting evidence, not newly viewed here.

The W12 diagnostic `gp-master-arc-seam-stagger-r0-20261121` STEP was imported
with explicit tube Z. Main header recognizes rectangular80×80/R0/t2/L200;
009 shows eight holes selected. Arc settings012/017 retain Max200, accuracy0.001,
X, SegmentOFF60; Surface is the changed flag. Both result013/018 show two
apparently linked groups along the staggered holes, serials2/3 and end4.
This second geometry does not distinguish Surface behavior. Do not conclude
that Surface is ineffective or that group metadata is identical.

Receipts/logs014/019 confirm each Flycut independently undone;020 removes only
this diagnostic import. Fresh W13/001 confirms original square eight-hole array,
no Flycut edit applied, no modal/Measure/selection, part checksOFF, Result1 with
two placements retained. Do not Undo the older retained import or Draw edits.
Arc form memory Max200/accuracy0.001/X/SegmentOFF60/SurfaceON remains session state.

W11 is BLOCKED_EVIDENCE: exact Segment anchor and Surface semantics remain
observable behavior questions. Unblock with a manual explanation/native context
that establishes what Surface constrains, or a genuinely discriminating fixture;
do not repeat equivalent OFF/ON probes. W12 has a separate report/gates. Next W13.

Same TubeKit PID23776/HWND8064638/exact executable; no GUI launch/close or
Save/Export/product/helper/approved changes. Native capture priorUNVERIFIED;
guarded Pillow used. Qt capability unchanged. Full survey PARTIAL.
