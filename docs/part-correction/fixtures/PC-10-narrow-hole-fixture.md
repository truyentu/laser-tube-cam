# PC-10 scratch fixture definition

Status: **IMPORTED / basic behavior + G01 native measurement recorded bounded**  
Owner: Part correction E1  
Purpose: isolate the native successful branch for **Curve → Replace as line**.

2026-11-18 [G01 length/centerline report](../native-evidence/PC-10-length-centerline-20261118.md):
fresh X import recognized80×80/R0/t2/L200. Native2D H-wide corners
(280.1,120)/(279.9,120)/(279.9,130)/(280.1,130), measured10×0.20 mm.
One selected-only Replace at0.201 → line(280,120)→(280,130), length10 mm,
midway between long sides. Native reference unchanged. Object-snap vertices
show node, new-line start endpoint; not Endpoint-only mode. One Undo recovers
closed rectangle/all four corners; one further Undo removes only fresh import.
Two older Parts retained. No Save/Export. Generalization/internal precision OPEN.

2026-11-16 follow-up: use a **fresh original STEP import with tube extension X**.
Auto preview labels this same file Flat steel Width200; X previews the expected
Rectangular tube Width80 X Height80 X R0. Do not reuse already-converted
copies as classifier input. See [fresh evidence](../native-evidence/PC-10-replace-as-line-20261116-followup.md).

## Geometry

- One rectangular tube, nominal `80 × 80 × 200 mm`, wall/thickness recorded by
  the import path.
- Two closed rectangular holes on the same supported face and layer:
  - `H-narrow`: width `0.05 mm` (below the default `0.10 mm` threshold), long
    axis parallel to tube longitudinal `+X`.
  - `H-wide`: width `0.20 mm` (above the default threshold), same face and
    orientation.
- Keep a third selected non-hole contour if the import path can preserve one;
  it must remain unchanged after replacement.

The deterministic STEP realization is
`debug_output/part-correction-behavior-pc10-20261116/pc10-narrow-wide.step`
and the helper-approved imported copy is
`debug_output/tubekit-b02/fixtures/pc10-narrow-wide.step` (SHA256
`AB7D4B02D44840E47D48FE0B80AFF9ABCC804FC1E181C1E1ECFB9BFCED18F1E8`).
TubeKit accepted the file through **Add from file** and displayed the expected
80 × 80 × 200 mm part. Two in-memory copies were used for the controlled runs;
no export or save was performed.

## Required observations

1. Baseline: feature IDs, endpoints/corners, face, layer/process, source/result
   state and displayed selection.
2. **Observed:** selecting only the part row and confirming default `0.10 mm`
   is a no-op; the native log appends `Cancel`.
3. **Observed:** H-wide is a no-op at `0.199 mm` and matches at exact
   `0.200 mm`; H-narrow matches at `0.199/0.200 mm`. This supports an inclusive
   boundary for the tested fixture, pending dimensional tolerance verification.
4. **Observed in fresh follow-up:** Select all hole at 0.1 mm converts H-narrow
   while H-wide retains its selected contour. At 0.201 mm both positions have
   line-like results/start markers. All library checkboxes were unchecked.
   Actual layer/process preservation remains OPEN.
5. Cancel and no-match: verify geometry, source IDs, revisions and visible
   results remain unchanged.

## Acceptance record

The native evidence files include before/after images and command-log
observations for successful/no-op threshold runs. G01 adds measured centerline
endpoints/length on this fixture. General orientation/shape/tolerance, source
provenance, CAM invalidation and persistence remain **OPEN**.
Mixed qualifying/nonqualifying behavior is now observed at the visible-contour
level. One Undo per Replace was logged; G01 restores the four measured original
corners/closed rectangle. Internal topology/metadata restoration remains OPEN.
Both follow-up changes and its one fresh import were undone; no save/export.
