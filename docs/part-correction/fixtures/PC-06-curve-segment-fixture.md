# PC-06 fixture — end contour and temporary open line

Date: 2026-11-16, Asia/Bangkok  
Purpose: native behavior survey only; not numerical geometry goldens.

## Source and current state

- Reuse [PC-03 fixture](PC-03-rotate-rerotate-fixture.md), STEP
  `debug_output/tubekit-b02/fixtures/pc03-pentagonal-irregular.step`.
- SHA256 `32A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187`.
- In-memory state includes PC-03 rotation; current part
  `pc03-pentagonal-irregular`, `Free-shaped tube5`, displayed dimensions
  `77.274 × 53.302 × 200 mm`, thickness `1.273`.
- Original end-contour ordinals 1/2. Row checkbox unchecked; current displayed
  part used. No reimport or source-file change in PC-06.
- Exact model frame/camera/pick parameters are unmeasured. Historical pixels
  below refer to `1364×726` PNGs, not mm, and must not be replayed on resume.

## Branch definitions

| Branch | Native actions | Evidence |
|---|---|---|
| Two end-contour splits | Curve segment: click `(660,505)`, then `(650,475)` | `04`, `07`, `08` |
| Misses | background `(700,300)` and face interior `(850,400)` | `03`, `06` |
| Duplicate pixel | restore, split `(660,505)`, background, repeat `(660,505)` | `13`=`15` |
| End-contour fragment selection | exit, ordinary click `(674,540)` | `18` |
| Temporary open line | PC-05 picks `(800,400)`→`(950,320)`, Escape | `22`–`25` |
| Open-line split | PC-06 pick `(875,360)`, Escape | `28`, `29` |
| Independent portions | ordinary click `(838,380)`, deselect; click `(912,340)` | `30`, `32` |

Two contour splits, one repeated-run split, and one open-line split were
accepted. The duplicate-pixel action did not produce an additional visible
split. This does not define a numerical duplicate tolerance.

## Cleanup

- First two splits removed with two Undo actions (`09`, `10`).
- Repeated-run split removed with one Undo after independent selection (`20`).
- Open-line split removed by Undo Curve segment (`34`); the line remained.
- Temporary line removed by Undo Drawing wrapping line (`35`).
- Final `36-final-clean.png`: original ordinals 1/2, no added line, selected
  fragment, modal or active segmentation mode. No Save/export.

Need additional measured fixtures for endpoints, closed-contour start/seam,
corners, circular arc/spline/cross-face paths, Ctrl reverse and mixed process
ownership. Source/fragment IDs and native geometry were not exported.

Evidence: [PC-06 native matrix](../native-evidence/PC-06-curve-segment-20261116.md).
