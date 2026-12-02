# PC-07 fixture — three connected end-contour fragments

## Current extension — nominal5 mm collinear gap, 2026-11-17

[Return-pass](../native-evidence/PC-07-merge-gap-max-distance-20261117.md) uses a new source STEP:
`debug_output/tubekit-b02/fixtures/pc07-gap5-slots-z.step`,62009 bytes,
SHA256 `41CB6562B478E51A0BD614D3D9673F7A4B8878E865D6FA7195F85192D9CEFEE1`. Generator:
`debug_output/part-correction-pc07-gap-r01/create-gap5.tcl` (installed headless DRAW).
Shell80×80/t2/L200 along Z; top-wall narrow slots X±0.025, Z60…80 and85…105,
nominal length20/width0.05/gap5 mm. Select import Z for native rectangular
recognition; Auto misclassifies Flat steel. Select all hole→Replace as line0.201
creates two collinear lines; native endpoint coordinates remain unmeasured.
Current-Part all-graphic/checked:4.9 no-op;5/5.1 merge, visible gap filled,
whole-chain selection and Undo/Redo observed. Cancel0.1 reopens last confirmed5.1.
Merge settings restored0.1/selected/checked; merges, conversion and import undone.
Fixture bytes retained; no Save/Export. The older fixture below is historical.

Date: 2026-11-16, Asia/Bangkok  
Purpose: native workflow/layer display survey; not a numerical golden fixture.

## Source and preparation

- Reuse [PC-03 fixture](PC-03-rotate-rerotate-fixture.md), source STEP
  `debug_output/tubekit-b02/fixtures/pc03-pentagonal-irregular.step`, SHA256
  `32A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187`.
- In-memory Part retains PC-03 rotation; current irregular section displays
  `77.274 × 53.302 × 200 mm`, thickness `1.273 mm`. Row unchecked.
- No reimport/file change. Starting contours have ordinals 1/2.
- Enter PC-06; split near end at historical image `(660,505)` then
  `(650,475)`; Escape. Three near fragments have starts 1/2/3; far end 4.
- These are intended connected split fragments. Exact model-space endpoints,
  metric/tolerance and camera/frame were not measured or exported. Pixels
  refer to inspected `1364×726` captures and must not be replayed on resume.

## Cases

| Case | Preparation and operation | Evidence |
|---|---|---|
| Empty selection | Clean Part, selected scope, Confirm | `00` = `05` |
| Cancel | Three-fragment Part; open form; Cancel after distance-control probe/recovery | `10` = `17` |
| Same layer | All green; all scope; `0.1 mm`; path-only checked | `21`–`24` |
| Mixed layer | Undo merge; select only middle fragment at `(658,490)`, click yellow palette, deselect | `27`–`29`; log Set layer |
| Preserve layer | Mixed fixture; all scope; path-only checked | `31`–`34` |
| Unchecked merge | Undo; same mixed fixture/all scope; uncheck path-only | `36`–`39` |
| Selected subset | Undo; select only middle yellow fragment; selected scope; checked | `40`–`46` |

The pick `(655,490)` in `25` selected the entire Part (blue faces/all start
labels highlighted), so no layer was applied then. Background `26` cleared
it; `27` confirms the corrected middle-fragment-only selection before Set
layer. Preserve this distinction when reading the historical filenames.

## Cleanup and remaining fixtures

All three successful merges were individually undone (`24`, `34`, `39`).
The yellow Set layer operation was undone (`47`), followed by the two PC-06
splits (`48`, `49`). Final `50-final-clean.png` shows original green end
contours/ordinals 1/2, no selection/modal/active mode. Dialog settings were
restored to selected scope + checked + `0.1 mm` via the last no-match Confirm.
Session Undo/Redo history and log changed; no Save/export or disk round-trip.

Need measured fixtures for nonzero gaps on both sides of the threshold,
reversed segments, open chains, arcs/splines, branch/crossing ambiguity,
mixed intersecting-hole processes and read-back of actual layer/process IDs.

Evidence: [native matrix](../native-evidence/PC-07-merge-connecting-line-20261116.md).
