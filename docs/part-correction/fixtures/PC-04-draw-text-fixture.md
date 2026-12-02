# PC-04 fixture — free-shaped face for Draw text

Date: 2026-11-16; updated 2026-11-18, Asia/Bangkok  
Purpose: controlled TubeKit behavior survey only; not a production fixture.

## Source and identity

This run reuses the accepted irregular section from [PC-03](PC-03-rotate-rerotate-fixture.md):

- STEP: `debug_output/tubekit-b02/fixtures/pc03-pentagonal-irregular.step`
- SHA256: `32A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187`
- TubeKit current state at the start of the run: `pc03-pentagonal-irregular`,
  `Free-shaped tube5`, displayed `Width77.274 × Height53.302 × Thickness1.273 × Length200 mm`.
- The part was already recognized by TubeKit with **Profile** enabled and
  explicit **X** extension. No source file was created or overwritten.

## Why this fixture is bounded

The large visible planar face accepts a placement click and makes the text
orientation visible in the 3-D viewport. The16-Nov text `truyentu` did not
isolate the Disrupt effect. The earlier suggestion that an existing hole/bridge
on the tube was required was an untested hypothesis, not an OEM requirement.

## 18-Nov matched grouping fixture

Fresh import **Profile ON / X** recognized **Free-shaped tube10,
Width80 × Height45 × Thickness1.273 × Length200 mm**. This is not the rotated
tube5 state above. Use **Arial Black / BO8 /20mm /layer1 /Rotate90 OFF**;
BO8 has eight visible outline/counter contours (B:3, O:2, glyph8:3).
Same camera and face pick for OFF/ON; Undo text between branches.

[Native return-pass](../native-evidence/PC-04-disrupt-text-20261118.md):
OFF groups all contours; ON permits selecting B outer and O inner separately.
The plain face is sufficient for this observable grouping comparison.
Actual Bridge geometry/execution was not tested, and no automatic bridge/gap
is claimed. STEP bytes/hash are unchanged. Both text results and import undone.

## Native run

Evidence is in `debug_output/part-correction-behavior-pc04-20261116/` and
the native matrix
`docs/part-correction/native-evidence/PC-04-draw-text-20261116.md`.
