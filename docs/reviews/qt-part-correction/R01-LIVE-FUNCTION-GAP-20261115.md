# Part correction R01 — live function gap review

Date: 2026-11-15, Asia/Bangkok  
Scope: `TK-PART-CORRECTION-013` / `PC-R01-P1`  
Status: **OBSERVED comparison; no approval or implementation authorization**

## Evidence used

- Qt R51: `laser-tube-cam-ui-r51.exe`, PID `22856`, HWND `43519580`, outer
  rect `(-8,-8)-(1374,736)`, executable SHA256
  `C07C9F45B4C61289CFA91C4C0ABDD097DC7F047DA86586A4C61049113B169947`.
  Current capture:
  `debug_output/part-correction-r01-live-20261115/laser-r51-current.png`
  (1382×744, SHA256
  `AFF391C1AE80B114D9018B259ECCC9646CF4B7BC9514A3FFA9A3E39BA672E810`).
- TubeKit: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, HWND
  `134390`, outer rect `(6,0)-(1370,726)`.
  Current capture:
  `debug_output/part-correction-r01-live-20261115/tubekit-current.png`
  (1364×726, SHA256
  `8DD7C543E985DE6A2ECE90D1BFA451F8F4AC0B1B34667F175778942D6A816864`).
- Fresh live menu captures, all opened after capture:
  - Section: `tubekit-section-menu.png`, four entries, SHA256
    `AACB01D6014D4D305F72CDBDB0095277D253DE81F90429D8A3BC72F5CC83A641`.
  - Curve: `tubekit-curve-menu.png`, eight entries, SHA256
    `198B3F0987121197EEA442C2D5E11F585A159C2A454A4EB5B8C8017A023C62F0`.
  - Collision: `tubekit-collision-menu.png`, two entries, SHA256
    `54481AF8E957B83F4B09DB4E3AF1EDE25A0E4CD8EBED48EDF2AAEC4AA1088317`.
- Native CUA capture timed out on retry and after one runtime reset. These
  frames use the already authorized exact-executable Pillow/GDI fallback;
  native CUA remains `UNVERIFIED`.
- Manual pages 51–62 were read and the corresponding PNGs opened:
  `docs/ui-reference/tubekit/PART-CORRECTION-R01-source/manual/`.

## What matches in the Qt shell

LaserTubeCam has the same Part correction group and the same three top-level
controls, in the same order and with recognizable equivalent icons:

1. Section correction
2. Curve tools
3. Toolpath anti-collision

This is a shell/layout match. The current Qt fixture is a source-part context
with no Result selected (`0 selected`, `CAM scene unavailable until Apply`), so
the three actions are visibly disabled. TubeKit's current fixture has a
selected part/result and therefore exposes active dropdowns. That context
difference prevents an enablement or full-workflow parity claim.

## What is missing from LaserTubeCam

### Menu and destination UI

TubeKit currently exposes 4 + 8 + 2 = **14 live menu entries**:

| Group | TubeKit live entries | Qt R51 status |
|---|---|---|
| Section correction | R corner adjust.; Mirror; Rotate section; Re-rotate | Top-level button only; no menu entries or destination dialogs |
| Curve tools | Quick set special toolpath; Draw text; Drawing wrapping line; Curve segment; Merge connecting line; Break up the curve; Split long hole; Replace as line | Top-level button only; no menu entries or destination dialogs |
| Toolpath anti-collision | Auto anti-collision; Manual modify contour vector | Top-level button only; no menu entries or destination dialogs |

`src/ui/RibbonToolbar.cpp:266-276` creates the three actions with
`supported=false`, sets a generic unavailable tooltip, and adds no `QMenu`
items or Part correction signal/binding. Search of `src/` found no separate
`tool-section`, `tool-curve`, or `tool-collision` implementation.

### Function/producer behavior

The complete PC-R01 target contains 14 contracts (`PC-01…PC-14`), and none is
implemented/bound in Qt R51:

- **Section (PC-01…PC-03):** effective R-corner adjustment; mirror with
  feature/start/vector remapping; eligible irregular-section rotation and
  re-rotation with section selector, angle, direction, total-angle preview,
  Confirm/Cancel.
- **Curve (PC-04…PC-11):** text form and placement; surface wrapping line;
  curve split; connecting-line merge with path-only layer/process retention;
  profile-specific break-up; long-hole split with scope/equal-vs-max/tolerance
  and process-loss warning; narrow-hole-to-line replacement; zero-radius
  rectangular four-cut special path.
- **Collision (PC-12…PC-13):** cutting-head profile plus follow/allowance/
  deviation and current/all-group auto correction; contour-vector editor with
  drag, Shift-left add, Shift-right remove, detection and Restore default.
- **Transaction (PC-14):** staged Confirm/Finish, Cancel/no-op/error rules,
  generation/context checks, locked-result blocking, dependent CAM cache
  invalidation and stale-result marking, with one atomic commit.

These are producer/engine gaps as well as UI gaps. HTML PC-R01 only stages
local intent and diagrams; it does not supply geometry, surface, topology,
collision or persistence producers.

## Manual-versus-live nuance

Manual page 59 describes **Make curve independent**, but the live TubeKit Curve
menu has only eight entries and does not show that item. It is therefore a
manual/live discrepancy (`OPEN`), not a confirmed Qt-vs-live missing item.
The 14-entry list above follows the live TubeKit app and the prepared PC-R01
scope.

## Current conclusion

LaserTubeCam is currently **shell-present / function-unbound** for this region:
the three ribbon controls exist, but all menus, forms, interactions, producers
and transaction behavior remain missing or explicitly open. No Part correction
approval, Qt edit, build, CTest, geometry/collision acceptance or hardware claim
is made by this review.

Recommended post-approval order remains: bind the three menus and availability
states, implement PC-14 transaction guards, then add the lowest-risk supported
geometry producer before surface/curve/collision producers. Preserve the
current TubeKit and R51 processes for review; both menus were closed after the
comparison.
