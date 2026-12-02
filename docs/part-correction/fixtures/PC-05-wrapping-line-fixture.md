# PC-05 fixture — wrapping lines on the current irregular tube

Date: 2026-11-16, Asia/Bangkok  
Purpose: controlled native behavior evidence; no production/CAM acceptance.

## Source and current state

- Reuse [PC-03 fixture definition](PC-03-rotate-rerotate-fixture.md).
- STEP: `debug_output/tubekit-b02/fixtures/pc03-pentagonal-irregular.step`.
- SHA256: `32A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187`.
- Current in-memory state includes the earlier PC-03 rotation; this is not an
  unmodified reimport of the source STEP. Name `pc03-pentagonal-irregular`,
  current section `Free-shaped tube5`; displayed `77.274 × 53.302 × 200 mm`,
  thickness `1.273 mm`.
- Current part is displayed; its row checkbox is unchecked. Camera and native
  surface coordinate frame are not serialized by this fixture note.

## Controlled picks

Coordinates are native **image pixels** in `1364×726` captures with outer
window bounds `[6,0,1370,726]`. They must not be replayed after resume; fresh
capture/view and geometry picking are required. They do not define model mm.

| Branch | Start | End | Visible outcome |
|---|---|---|---|
| A, same light face | `(800,400)` | `(950,320)` | visible straight line, ordinal 3 |
| B, dark upper to adjacent light face | `(850,290)` | `(950,380)` | path bends at common edge |
| C, light face after B | `(750,440)` | `(850,350)` | second result, ordinal 4; separated visible pieces toward face boundaries |
| Pending third pair | `(900,415)` | unset | preview only; Escape removes preview |
| Background miss | `(700,350)` before start | `(1050,450)` in separate endpoint test | picker does not advance/commit |

Branch C is not proof of a broken/disconnected path: hidden faces and route
direction were not inspected. Exact route, Shift toggle, seam/winding,
round-tube, same-point and on-edge behavior need additional fixtures.

## Cleanup and reproducibility boundary

- Pair A survived context Cancel and was removed by one Undo (`17`).
- Pairs B/C survived Escape after a pending third start. Undo removed C (`26`),
  then B (`27`). Final `28-final-clean.png` has no PC-05 line or modal.
- Source STEP was not changed; no Save/Open/export was performed.
- Native geometry endpoints, layer/process and stable IDs were not exported.
  This fixture reproduces UI experiments only, not numerical geometry goldens.

Evidence: [PC-05 native matrix](../native-evidence/PC-05-wrapping-line-20261116.md).
