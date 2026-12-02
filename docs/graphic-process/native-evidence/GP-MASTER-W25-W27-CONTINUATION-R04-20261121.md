# W25–W27 — continuous survey R04

2026-11-21, Asia/Bangkok. **EXECUTING; full GP survey PARTIAL; Qt UNCHANGED**.
This is one continuous master task. W25 and the remaining W26/W27 families are
not closed by the bounded slices below. No algorithm/product/helper/approved
package changes, no Save/Export, no product build/test or new GUI process.

## Context and evidence

Reused user TubeKit PID24212/main HWND48369402, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`. Fresh native inventory and exact-app
Pillow capture001 show the workspace, no exception dialog. Bounds[-8,-8,1374,736],
PNG1382×744; separate client/DPI/monitor mapping UNVERIFIED. Prior native capture
failure remains UNVERIFIED; native AX/set_value/scroll and scoped helper work.
C: free approximately4.28GB. User instance retained for this continuous task.

Raw: `debug_output/gp-master-continuous-r04-20261121/`.
Images001–065 individually opened during this continuation. Numeric-control
synthetic AX index64 was refused before input at004; fresh AX then the returned
Win32 child edit13 succeeded005. No failed input was blindly replayed.

Manual physical/printed38 text and full-page PNG reopened/read: white reference,
green offset; Auto hole shrink/end expand; apply before nesting recommended.
Manual SHA256 remains `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`.

## W25 — validation findings and inherited exception

Fixture sourceA `gp08-square-array-r0-20261119`, rectangular80×80/R0/t2/L200,
eight qualified12×20mm holes. Demand4/checkON; two prior scratch Results retained.

- Inherited R03 images049 and052 were reopened: Batch Count4/All size/Selected,
  auto-startOFF, width65mm returns Batch+Cancel. Width0 submitted once produced
  an unhandled `Index was out of range ... Parameter name: index` dialog in
  R03/053-exception.ax.json. R03 action receipt proves the Confirm input was sent;
  after-capture failed because two same-title windows existed. R04/001 verifies
  the dialog is now absent and workspace usable. The dismissal action itself is
  not reconstructed; no repeated zero-width submission.
- R04/003–008: restored width2; Interval65mm on contour64mm returns Batch+Cancel,
  no warning or visible gap. Later own Undo ledger reaches Auto nest after exactly
  the later positive operations, so this Cancel did not add a retained undo unit.
  Zero/negative interval and other width/count limits remain OPEN.
- R04/009–018: Move X0/Y500 accepted without warning, moved selected hole3 beyond
  the tube's visible end. Adapt-to-window014 includes the remote contour while
  displayed tube length remains200. Clear move016 restores it; UndoClear017 moves
  it out again; UndoMove018 restores baseline. This is visible eligibility/history,
  not a native measurement of the actual500mm offset or a machining-validity claim.

## AX history-name pitfall — resolved by actual native history

Before pointer interaction, AX retained `UndoAuto nest` after positive Move and
Clear. Actual Undo017 logs **Undo: Clear move** and restores remote contour;
Undo018 logs **Undo: Move** and restores original position. Tooltip then displays
Auto nest. Thus stale AX button names cannot alone prove current history/no-op.
Use the own-edits ledger plus actual Undo/Redo log and geometry. No Auto nest Undo
was executed. There is no evidence here that the exception broke the history.

## W26 — ordinary Compensation reapply, bounded source context

Target hole7; hole6/8/9 visible controls. ExtendedOFF/Auto/90°, cutoffOFF/holeON.

| Operation | OBSERVED output | Images |
|---|---|---|
| Selected2 from original | Complete; green inset/white original |021–024|
| Same Selected2, then reselect green path and same2 again | Each logs Select graphics to compensate first + Cancel; no visible change |025–030|
| All graphics3 | Complete; updates already-compensated hole7 and previously-original controls |031–034|
| Measure hole7 after All3 | (-23,113,-40)→(-17,127,-40); X6/Y14/Z0; diagonal15.2315mm |035–038;040AX|
| Repeat All3 | Select graphics to compensate first + Cancel; no visible change |039–040|
| Reselect hole7; Selected4 | Complete; hole7 changes, hole6 retains All3 output |041–045|
| Measure hole7 after Selected4 | (-22,114,-40)→(-18,126,-40); X4/Y12/Z0; diagonal12.6491mm |046–048|

This discriminates replacement from adding offsets to the already-offset path,
for the ordinary rectangular-hole recipe tested. Same-parameter Cancel is a
no-change path with misleading generic selection wording; do not interpret it as
blanket rejection of already-compensated graphics. Exact equal-value tolerance,
mode-only changes, Round and extended Max/Min reapply remain OPEN.

## W26/W27 — Clear and history

Selected hole7 Clear compensation051 (log **Delete compensation**) restores its
original contour; unselected hole6/8/9 retain All3 output. Immediate second Clear
053 logs Delete compensation+Cancel, no visible change.

Four positive history units: Selected2(024), All3(034), Selected4(045), Clear(051).
Undo054→057 restores4,3,2,original in that order; the third step also restores
the other holes to their original contours. Redo058→061 restores all four stages.
Undo062→065 restores baseline again. These cycles also establish that the three
same-parameter Cancels and repeated Clear did not add extra retained history units.
Redo states are visually/log verified, not independently remeasured coordinates.

## Boundary065 and continuation

No own geometry edits active. SourceA original, hole7 selected; no modal/Measure.
Next Undo is **Auto nest — DO NOT RUN**; redo contains only this survey's undone
four Compensation units. Demand4/checkON/two prior scratch Results unchanged.
Form memory: Compensation4/Selected/Auto/90°/extendedOFF/holeON/cutoffOFF;
Batch Interval65/width2/All size/autoStartOFF/min65/max63; these are session values,
not defaults or disk persistence. Move form resets its deltas on reopen as before.

Continue the approved master survey without a per-GP approval pause: remaining
W25 fields/families, then W26/W27 remaining families and W28 onward. Earlier
geometry/Surface/Bridge gates stay queued. No full work-package completion claimed.
