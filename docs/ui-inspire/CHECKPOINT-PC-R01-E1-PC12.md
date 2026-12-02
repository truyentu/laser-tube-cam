# UI Inspire checkpoint — Part correction E1 / PC-12

Updated: 2026-11-16, Asia/Bangkok.
Scope: TK-PART-CORRECTION-013 / E1 / Auto anti-collision.
Phase: bounded UI/configuration/no-visible-delta survey recorded; correction OPEN.

## Current steering and results

User: “Kế tiếp: PC-12 — Auto anti-collision.” Continue surveying behavior from
manual + native app before algorithms/producers. PC-09 stays OPEN.
**Next: PC-13 — Manual modify contour vector.**

- Manual physical/printed page60 text/full PNG opened: head-dependent contour
  vector modification, follow height1 mm, deviation-distance early swing near
  R corners, current/all section groups. Allowance semantics not described.
- Fresh form: head BC.BM03E.1002, Follow1 mm, allowance1 mm, deviation20 mm,
  Current scope, Auto correct button; no separate Confirm/Cancel button.
- Two current-group submissions (empty selection and selected R0 near end,
  unchecked library) close form and log Command + Complete. No visible vector
  correction established; no new identified mutation to Undo.
- Normal vector enabled before selected-end run, disabled again at closeout.
- Calculator Escape changes20→0 while remaining open; 0 was never submitted.
  X closes form; reopen restores20. Form Escape leaves it open.
- All section group radio selects exclusively; All was not executed.
- Native config route and nine-row head size table observed read-only.
  Warning explicitly excludes associated simulation 3D model from interference
  detection. Head and parent config cancelled without edits.
- Successful collision correction, vector coordinates/sweep, exact selected/all
  scope, numeric validation, metadata/Result/CAM, Undo/Redo/persistence OPEN.

Artifacts: [behavior card](../part-correction/behavior-survey/PC-12-auto-anti-collision.md),
[native sequence](../part-correction/native-evidence/PC-12-auto-anti-collision-20261116.md),
[fixture/head context](../part-correction/fixtures/PC-12-auto-anti-collision-fixture.md).
No source/build/test or fresh LaserTubeCam QA; no capability/approval/package change.

## App, transport, recovery and side effects

Raw `debug_output/part-correction-pc12-20261116/`:30 PNGs opened,29 fallback
receipts/29 sent inputs. Three after-capture failures: Escape left modal open;
two dialogs had different titles than expected. Fresh inventory/capture19/22/24
verified actual states without action replay. First baseline capture refused
occlusion; subsequent fresh capture worked. No input from failed baseline.

Native inventory/AX works; initial screenshot, retry and reset+fresh attempt
time out. Native screenshot UNVERIFIED. Native AX Raise failed geometry;
no native click/key input. Authorized exact-app fallback supplied actual
captures/inputs. No installed skill/provider/security/Windows setting changed.

Final `29-final.png`, 2026-11-16 21:10:59 Asia/Bangkok, SHA256
`8c702f308e026b463e89184abf0945ed7449dc41c82b8362b9344cb27f4193ec`.
TubeKit PID19852/main HWND134390, EmpowerTubekit, original purple PC-10 current,
three-member R0 group, unchecked library, no contour/modal/menu/mode, Normal
vector off. Visible geometry retained; no exact memory/disk no-op claimed.
Logs/library focus changed; no import/save/export/delete. No input after final
image; CUA completion summary recorded immediately afterwards.

TubeKit `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, main outer bounds[6,0,1370,726],
PNG1364×726, visible/not minimized. Build/client-only geometry/monitor/DPI not
remeasured. Modal identities/bounds in individual sidecars. Untouched user R51
PID22856 and TubeKit reconfirmed near final capture; no GUI process launched/
closed, no running job. Retained for next survey; do not discard user data.

Manual PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`;
source E-PC-060. [Verification report](../../debug_output/part-correction-pc12-20261116/VERIFICATION.json)
checks 10 sections, links/cursors, PNG/receipt/source hashes. It is evidence QA,
not geometry, visual parity, Qt capability or engine acceptance.

## Resume

1. Read CURRENT/latest PROJECT_STATUS/QT_CAPABILITY_STATUS; registry remains authority.
2. PC-13: read manual61 text/full PNG; reuse its historical evidence as context.
3. Fresh inventory/image and exact modal binding before any input; never replay
   saved handles/coordinates. Native screenshot remains UNVERIFIED until retested.
4. Survey manual vector edit/detection/default/Confirm/Cancel behavior boundedly;
   do not treat an unrelated Complete/no-interference label as solver proof.
5. Keep PC-09, PC-12 qualifying correction and all precision/persistence gaps
   in return-pass backlog; no algorithm/producer until ordered surveys recorded.
