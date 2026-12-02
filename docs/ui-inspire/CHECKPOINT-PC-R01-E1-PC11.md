# UI Inspire checkpoint — Part correction E1 / PC-11

Updated: 2026-11-16 20:48, Asia/Bangkok.
Scope: `TK-PART-CORRECTION-013` / E1 / Quick set special toolpath.
Phase: bounded behavior survey recorded; precision and implementation OPEN.

## Current steering and result

Survey all Part correction functions from manual + native app before algorithm
research/geometry producers. PC-09 stays OPEN. **PC-12 Auto anti-collision is
next**, then PC-13. No producer/OCCT choice made here.

- Manual physical/printed page59 §8 text/full PNG opened. R0 rectangular tube
  four-cut purpose: address ordinary-path corner penetration problems.
- Selected end contour on retained PC-10 R0 tube succeeds without checked
  library rows; four labels1_1…1_4/corner markers appear immediately.
- No command dialog/parameters/Confirm. Picking one resulting side selects
  the entire end, not an independently selectable fragment.
- Empty selection, library-only checking, repeat on processed end and selected
  Free-shaped end are observed no-ops (Command + Cancel).
- One Undo removes labels; Redo restores; final Undo removes again.
  Escape from uninvoked Curve menu has no new command/geometry change.
- Exact geometry/extension/order, eligibility tolerances, metadata/provenance,
  Result/CAM, persistence and exact object Undo/Redo remain OPEN.

Artifacts: [behavior card](../part-correction/behavior-survey/PC-11-special-toolpath.md),
[native sequence](../part-correction/native-evidence/PC-11-special-toolpath-20261116.md),
[fixture/context](../part-correction/fixtures/PC-11-special-toolpath-fixture.md).
Raw run `debug_output/part-correction-pc11-20261116/`:31 PNGs all opened,
30 fallback receipts/30 inputs. No fresh import, no producer/source/build/test
or LaserTubeCam QA; no approval or approved/prepared package change.

## Final app/process state and tool route

Final capture `30-final.png`, 2026-11-16 20:46:35 Asia/Bangkok, SHA256
`feb6549b7dc17c5052a5860f7c95af22d271472edf13d0823c6c6d4767e78d66`.
TubeKit `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID19852/HWND134390,
EmpowerTubekit, visible, outer bounds[6,0,1370,726], PNG1364×726. Client-only
size/monitor/DPI/build not remeasured. Original purple PC-10 current, original
three-member group, no checked rows/selected contour/modal/menu/active tool.
Free-shaped group collapsed. No input after final capture.

All special-path changes undone; visible end restored, not a byte/topology
round-trip claim. History/Redo stack and library focus/scroll changed. One
inline name editor exited without typing. No save/export/delete/overwrite.
Attempted Circle/library activations did not switch until verified in the
viewport; no circular-profile test is claimed.

Native AX inventory/read works. Native screenshot failed initial+retry+
one fresh attempt after reset; transport UNVERIFIED. Authorized exact-app
Pillow/GDI worked; all inputs sent once, no fallback failure/refusal.
CUA completion summary recorded after final image. User TubeKit PID19852 and
untouched R51 PID22856 retained/reconfirmed; no GUI process launched/closed,
no running jobs. Fresh inventory and images required before resumed input.

Repeatable documentation/evidence QA:
`debug_output/part-correction-pc11-20261116/verify-documents.py` checks links,
the 10 card sections, current cursors, capture/receipt hashes and source assets.
See [verification report](../../debug_output/part-correction-pc11-20261116/VERIFICATION.json).
This verifies evidence integrity, not geometry or producer acceptance.

## Resume

1. Read CURRENT, latest PROJECT_STATUS and QT_CAPABILITY_STATUS; preserve
   existing approval registry/packages and user apps.
2. Read PC-12 manual text and full page images, then create its card from the
   shared template. Recheck live head/fixture context before any Auto correct.
3. Survey bounded configuration/selection/Confirm/Cancel/no-match and visible
   correction behavior using controlled offline fixtures, if available.
4. Record missing head/envelope/geometry evidence explicitly; do not invent
   solver rules or extend to hardware. Continue PC-13 after bounded survey.
5. Keep PC-09 and all precision questions in the return-pass backlog.
