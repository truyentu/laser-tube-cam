# UI Inspire checkpoint — Part correction E1 / PC-06 Curve segment

Updated: 2026-11-16, Asia/Bangkok  
Scope/track: `TK-PART-CORRECTION-013` · `PC-R01-P1` · `E1/PC-06`  
Phase: **bounded native behavior card ready; numerical/producer gates OPEN**

## User request and result

User requested PC-06 as the next ordered survey. Manual physical/printed page
55 text and full PNG were inspected. Reused user TubeKit through the existing
authorized exact-app fallback; 37 PNGs were opened after 35 guarded inputs.

- Curve segment enters direct contour picking, no dialog; one valid click
  creates a retained split. Same mode accepts further subdivisions.
- Both end-contour and temporary open-line branches succeeded; fragments can
  be selected independently after exit.
- Background/face-interior picks do not split. Same tested image-pixel repeat
  produces an identical after-frame and no extra visible split.
- Escape/context Cancel exit while retaining splits; right-click first opens
  a menu. Undo removes one successful split per action.
- All four successful PC-06 splits and the temporary PC-05 line were removed
  by verified Undo; no user file was saved/exported.

Artifacts: [native matrix](../part-correction/native-evidence/PC-06-curve-segment-20261116.md),
[behavior card](../part-correction/behavior-survey/PC-06-curve-segment.md),
[fixture](../part-correction/fixtures/PC-06-curve-segment-fixture.md).

## Boundaries and open gates

Ctrl instruction `hold down the ctrl key to reverse it` is OBSERVED, but not
exercised: fallback has no held-Ctrl/general modifier action. Meaning remains
OPEN; do not label it direction reversal, merge or split removal yet.

Exact split coordinate/parameter, tolerance, endpoint/corner/closed-seam and
arc/spline rules, IDs/provenance, process inheritance, Result/CAM, Redo and
Save/Open remain OPEN. Immediate per-click mutation/Undo and exit retention
need reconciliation with any target whole-session staged contract before code.

No Qt/source code, build, automated producer test, registry decision,
approved/prepared package or hardware state changed. Fresh TubeKit app survey
only; no fresh LaserTubeCam app/test run or Qt capability upgrade. Native CUA
screenshot remains UNVERIFIED, no fresh retry; exact-app Pillow/GDI inspected.

Fresh [integrity report](../../debug_output/part-correction-behavior-pc06-20261116/PC06-DOCS-EVIDENCE-VALIDATION.json):
37 PNG hashes/identities, 35 receipts, two source hashes and 30 selected local
links checked with zero errors; duplicate-pick PNG hashes match. This is not a
numerical geometry or producer test.

## Final app and process boundary

Final capture `debug_output/part-correction-behavior-pc06-20261116/36-final-clean.png`,
SHA256 `DA2A457A4433CD10214BB0F20D123234167A75E294432DED4E7DB50EDFE97845`,
timestamp `2026-11-16 15:00:02` Asia/Bangkok. Title `EmpowerTubekit`, PID
`19852`, HWND `134390`, exe `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, bounds
`[6,0,1370,726]`, PNG `1364×726`. Exact client viewport/DPI unmeasured.

Current `pc03-pentagonal-irregular` / `Free-shaped tube5`; original ordinals
1/2, no split/line/fragment selection/modal/active picking. No input after this
capture. User TubeKit retained for next survey; user R51 PID `22856` retained
untouched. No process launched/closed.

## Resume

1. Read current status; take fresh exact-app inventory/capture/view before input.
2. Next ordered function **PC-07 — Merge connecting line**, not started here.
   Inspect manual pages 55–56 and prepare connected curves plus same/mixed
   layer/process cases; measure maximum-distance and path-only behavior.
3. Keep PC-06 Ctrl, numerical geometry and metadata gaps in E1 backlog before
   producer contract/algorithm selection.
4. Do not replay historical coordinates/receipts or edit immutable packages.
