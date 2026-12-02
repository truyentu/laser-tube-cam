# PC-09 — Split long hole fixture

Updated:2026-11-17. Scratch reference geometry only; no LaserTubeCam producer.

Current behavior/gap assessment: [PC-09 summary](../behavior-survey/PC-09-BEHAVIOR-SUMMARY.md).
Fixture source dimensions/hashes below are retained; older OPEN statements are
run-local history, superseded where the later card/evidence supplies a result.
No new fixture or app run was created by this documentation consolidation.

## Current recognized successful fixture

- STEP: `debug_output/tubekit-b02/fixtures/pc09-rect-tube-z-long-v2-returnpass.step`
- SHA256: `C046000D4B862D1F03A4768287822271448F97F7A9DF9A430A1D71CBE2085F80`.
- Existing generator:
  `debug_output/part-correction-returnpass-20261116/pc09-fixture-z/create-v2.tcl`.
- Outer box X/Y[-40,40], Z[0,200]; inner X/Y[-38,38], Z[0,200].
  Nominal shell80×80×200 mm, wall2 mm, R0.
- H120: box X[-5,5], Y[37,43], Z[40,160].
- H125: box X[15,25], Y[37,43], Z[40,165].
  Both cut through the side at Y40, transverse width10 mm.

**OBSERVED import requirement for this file:** Tube extension Auto previews
Flat steel Width200. Select **Z**; preview becomes Rectangular tube Width80 X
Height80 X R0. After import, native header shows thickness2 and length200 mm.
Keep source Z and OEM Y distinct; exact frame transform was not read back.

The [precision run](../native-evidence/PC-09-split-long-hole-precision-20261117.md)
successfully split H120 at Equal60/0.1 and H125 in Equal/Max60 with tolerance
4.9/5.0/5.1. Fragment count/selection and Undo/Redo are observed. Exact native
endpoint lengths, C-edge topology and process remap remain OPEN. Scratch import
and all splits were undone; STEP bytes were preserved.

The Equal40 follow-up ([evidence](../native-evidence/PC-09-split-long-hole-equal40-20261117.md))
confirmed a visible, reversible mutation on the selected H125 branch at
Equal40/tolerance5.1. Additional start-label topology was visible, but the
raster does not prove the exact fragment count or lengths. One Undo removed the
split and a second removed the scratch import; the original Circle Result was
restored. The Equal formula remains OPEN.

The Equal-ratio probe ([evidence](../native-evidence/PC-09-split-long-hole-equal-ratio-20261117.md))
used a separate STEP with H135 and H145 axial spans. Equal40/tolerance0.10
produced four independently selectable H135 fragments and a matching four-label
H145 pattern. H135's non-integral ratio (`3.375`) rules out floor and nearest
for this tested branch and is compatible with ceil; this is not a general OEM
formula. Exact lengths, C-edge ownership and coordinates remain OPEN.

## Historical probes and corrected interpretation

The earlier X-long helper
`debug_output/part-correction-behavior-pc09-20261116/fixture-tool/long_holes.cpp`
made80×80×200/wall2 with H120 X[30,150], H125 X[30,155], transverse width10.
Its imported v4 copy `debug_output/tubekit-b02/fixtures/pc09-long-holes-v4.step`
has SHA256 `ECEB6159156FA99CCBD4CCCAE2458FE4524546B0E00CC0A0AF06A86EF7F256B1`.
It appeared as Flat steel Width200 × Thickness80 × Length80 and no-oped in
those tests. Classification was an observation, not proof of the no-op cause.

The narrow DRAWEXE probe
`debug_output/pc09-long-matrix-20261116/pc09-long-narrow.step`, SHA256
`C706A71CF267D0DDC4E1666F4891DCC173C6B4E71E89DD03AE3DAF90DEF824C6`,
used120/125 mm axial spans and0.20 mm width; it also imported Flat steel and
no-oped. A recognized PC-10-derived tube's short10 mm contour no-oped at5/0.1.
Neither establishes the whole eligibility rule.

The later v2 Flat-steel return-pass did produce splits at5/9.8 mm, so the old
claim that Flat steel alone explains every no-op is withdrawn. Its9.9/9.8 pair
is not an axial120/125 mm remainder proof. The current Z-selected run supersedes
that interpretation with a recognized supported case and controlled mode matrix.
