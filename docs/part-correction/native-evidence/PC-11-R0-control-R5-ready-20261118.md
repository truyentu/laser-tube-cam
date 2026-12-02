# PC-11 — fresh R0 control recorded; R5 fixture ready

Date:2026-11-18, Asia/Bangkok. **R0_CONTROL_RECORDED / R5_READY_NOT_RUN**.
User authorized: selected-end R0 command once → result/grouping/Undo → prepare R5.
This slice is recorded; the R5 command comparison remains the next survey task.
Supersedes the live-state boundary of the [interrupted run](PC-11-R0-control-R5-prep-20261118.md), whose evidence stays historical.

## Source and observation boundary

- Manual physical/printed59 §8: text and full page PNG reopened in this continuation.
  R0 rectangular four-cut use case is **MANUAL**; universal R>0 exclusion is not stated.
  PDF `docs/raytools/TubeKit.pdf`, SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Fresh imported R0 source: `debug_output/tubekit-b02/fixtures/pc10-narrow-wide.step`, SHA256
  `AB7D4B02D44840E47D48FE0B80AFF9ABCC804FC1E181C1E1ECFB9BFCED18F1E8`.
- Raw evidence: [run directory](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/).
  New app PNGs **12–32**, all21 actually opened. Earlier PNGs02/03/07/08/09 belong
  to exited processes and are not used as current-state evidence.
- User opened existing desktop shortcut: fresh native inventory and fallback pin
  `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, **PID22932/main528096**, title
  `EmpowerTubekit`, visible/not minimized, bounds[-8,-8,1374,736], PNG1382×744.
  No launch/close in this continuation. Native screenshot remains UNVERIFIED;
  app-scoped foreground Pillow capture and guarded fallback inputs worked.
  These negative-edge screen bounds are this run's context, not other-DPI coverage;
  client size/DPR not independently measured. No native visual-parity claim.

## Actual action sequence — OBSERVED

Each fallback row below has a distinct source snapshot/action receipt/after-frame.
All app images12–32 were opened before subsequent input. New continuation totals:
**15 guarded fallback inputs +4 native inputs** (two set_value, two Tab),
one PC-11 submission, one identified command Undo, no Redo/repeated submission.

| Evidence | Action and inspected outcome |
|---|---|
| 12 | Workspace empty, no parts/results; recovered user instance is usable. Old scene not restored. |
| 12→13 | Add from file opens `Open`. Dialog extends below screen; lower filename/Open controls not visually available. |
| 13→14 | Select visible pc10-narrow-wide.step; Auto preview says Flat steel Width200. |
| 14→15 | Choose Tube extension **X**; preview says Rectangular tube Width80 X Height80 X R0. |
| 15→16 | One guarded double-left on the visible selected STEP row accepts import. Header verifies80×80/R0/t2/L200 mm; one Part, all checks OFF, no results. |
| 16→17 | Near-end right-edge click selects the full dotted end, purple parent1. Selection is established in this new instance. |
| 17→18 | Curve tool menu opens; end remains selected. |
| 18→19 | **Quick set special toolpath once**. No parameter dialog. End gains yellow1_1…1_4 and white corner markers; log names command without Cancel. |
| 19→20 | Background click deselects; four sublabels/markers remain. |
| 20→21 | Click one right-side span; all four end sides become dotted/selected together. |
| 21→22 | Undo once removes sublabels/markers, returns selected parent1. Log explicitly `Undo: Quick set special toolpath`. Import still present. Tooltip says Add from file and is not the command authority. |
| 22→23→24→25 | Add menu → Add standard part → Rectangle. Initial remembered fields90/50/R5. |
| 25→26→27 | Native set_value long side80, then separate Tab. PNG27 verifies committed80 mm and short editor focused. Immediate AX after Tab lagged; fresh AX subsequently agrees with image. |
| 27→28→29 | Native set_value short side80, then separate Tab. PNG29 verifies80/80/R5. |
| 29→30 | Next accepted; tube length200 mm, thickness2 mm, left/right **Z0°**. No validation warning. |
| 30→31 | Final Next adds a new R5 Part; current header80×80/R5/t2/L200. Log Add standard part + Complete. |
| 32 | Read-only final capture confirms same scene/hash as31. R0 and R5 both retained, all checks OFF; R5 current, green unselected near end1/far2, no special sublabels, result table empty, no dialog/menu/picking mode. No input after31. |

Native `list_windows` did not expose the Open dialog; attempting get_window_state
with the absent binding returned argument validation failure **before input**.
Fresh main AX had no dialog tree. Continued with the already-authorized exact-app
fallback and inspected15, using visible-row double-click; no invented native HWND,
offscreen click or replay. Wizard was later returned by native list and edited normally.

## Behavior conclusions and limits

**OBSERVED:** a fresh, recognized R0 Part succeeds with unchecked library rows
and one viewport-selected near end. Four sublabels correspond visually to right,
bottom, left, top in this camera. Picking one side selects the whole end. One Undo
removes the special labels; log identifies the exact mutation reversed. The far
end4 and two side strokes show no visible change across16–22. Raster readback
does not prove unchanged hidden metadata, execution order or exact geometry.

**INFERRED:** output remains attached to a selectable parent end, consistent with
earlier PC-11 grouping evidence. Parent/subordinal display labels are not stable IDs.
No STEP/BRep rewrite, internal representation, endpoint extension or cutting-order
claim follows from these images.

**OPEN:** R5 eligibility and any radius threshold. New R5 fixture is prepared,
**0 R5 command submissions**. Paired G01 remains incomplete; do not report R>0
rejection, parity or a radius-only comparison. R0 is imported STEP with side
features; R5 is native standard geometry without those features. Both have nominal
80×80/t2/L200 and straight ends, but construction/representation/orientation are
potential confounds. R0 end angle is visually straight, not numeric wizard readback.
No exact geometry/coordinate measurement or implementation algorithm in this slice.

## Final session, settings and process lifetime

Final32 at **2026-11-18 14:57:51.998+07:00**, SHA256
`DBAFF4CF3006F645DA7442AF83B66C2D49BFCFE7494BCB14845BC854B3CC6183`.
[Final native AX/log](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/final-accessibility-r02.json)
records command14:53:29, Undo14:54:23, R5 Add14:57:21/Complete.
The R0 import and R5 Add remain **unsaved session scratch** for the next survey;
special path is undone. No Save/Export/reopen/persistence test. R5 Add after Undo
disables Redo, so PC-11 Redo history is not preserved. Last Undo tooltip is stale;
do not cleanup by blindly clicking it or use exited-process undo history.

Wizard dimensions deliberately left **80/80/R5**, length200/t2/bothZ0, for next
step; initial90/50/R5 was changed, not restored. Import X selected; preference
persistence not re-opened/tested. No Auto settings inspected/changed.

User TubeKit22932 kept open for R5 comparison; untouched user LaserTubeCam R51
PID22856 remains open. Old19852/recovery8912 absent. No agent-created app in this
continuation and none left to close. No source code/build/unit tests/LaserTubeCam
QA or hardware action. PC-11 **E1_NATIVE_PARTIAL**, Qt-G07 UI/producer capability
unchanged, Part correction design **NOT_REVIEWED** per registry.

## Next bounded survey

Fresh inventory/capture/view of live R5 → verify header/checks and selected near
end → invoke PC-11 once → record success/no-op/warning, near/far/grouping → Undo
only if an identified mutation exists. Keep R0 result as positive-control evidence;
record construction/side-feature confounds, no radius/profile sweep. If session is
lost, requalify fixtures rather than using old handles/history. Source/protected
hashes, image/receipt integrity, active links and final process inventory are checked
by [DOC-QA-r02](../../../debug_output/pc11-g01-r0-control-r5-prep-20261118/DOC-QA-r02.json),
which is documentation/evidence QA, not a Qt/CAM test.
