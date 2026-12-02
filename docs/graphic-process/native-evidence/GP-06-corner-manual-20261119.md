# GP-06 — Conner cutoff and Manual cutoff

2026-11-19, Asia/Bangkok. **CORNER_MANUAL_CORES_RECORDED_BOUNDED / GP-06_PARTIAL**.
User requested corner-crossing fixture/Conner, then Manual. This is a behavior
survey for later engineering; no LaserTubeCam implementation or producer PoC.

## Source and transport

- Manual §2.3.6 physical/printed43: [text](../behavior-survey/manual/TK-MANUAL-pdf-043.txt)
  read and [full image](../behavior-survey/manual/TK-MANUAL-pdf-043.png) opened.
  PDF SHA256 `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`.
  MANUAL: Grid flat holes; Corner corner holes; Manual specified paths; blue
  lines cut before the hole. No parameter formula in manual. Order not simulated.
- Existing user TubeKit EXE `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, version
  2.0.0.53437, SHA256 `608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`;
  PID22932/main528096, visible/not minimized, rect[6,0,1370,726], image1364×726.
  Each modal is selected from fresh inventory. Edition/build match UNKNOWN;
  client/monitor/DPI not separately measured, no target visual-fidelity claim.
- Sky list/AX/set_value works. Native screenshot failures initial/retry/reset
  were exhausted earlier in this same survey session, **UNVERIFIED**, no repeat
  loop here. Authorized exact-app Pillow/guarded input works.
- [58 opened actual PNGs +51 fallback receipts +4 native inputs](../behavior-survey/GP-06-CORNER-MANUAL-OBSERVATIONS-20261119.json).
  No output12 exists: menu action11 sent once, then main-window after-capture
  refused occlusion because Conner form opened. Fresh inventory found exact
  Conner form;13 captures it. Input not replayed.50 other receipts have after
  images, all opened. Native numeric edits5/0 each followed by fresh AX and a
  separate Tab, then actual PNG (22–23/32–33). No generic helper extension.
- Native Open modal was absent from Sky list; one selection returned undefined
  and main AX had no accessibility. No input from those failed observations.
  Existing guarded double-left on the inspected file row completed import.

## Qualified scratch fixture

[Definition/provenance](../fixtures/GP-06-corner-manual-r0.md):
80×80/R0/t2/L200 along source Z; C60 wraps a sharp corner (15 mm leg on each
outer face, axial60); independent F40 flat20×40. ExplicitZ import recognized
correct rectangular tube. C60/start2 and F40/start3 distinguish eligibility and
selection; all library checksOFF, Results empty. Fixture generation uses OCCT
only to create diagnostic input, not to reproduce Cutoff behavior.

## OBSERVED — Conner form and workflow

Select C60 → Cutoff dropdown **Conner cutoff** (OEM spelling) → modal. Button
label becomes Conner even after Cancel. Initial/session settings, not factory
defaults: Coincide hole; Offset hole0 mm; Single; distance0 mm.

| Actual control | Meaning supported by UI/result | Boundary |
|---|---|---|
| Start of cutoff line: Coincide hole / Offset hole, mm | Start relative to hole; schematic | Offset branch not executed here |
| Cross-surface hole cutting | Group for corner-hole paths | R0 qualifies; rounded R corners OPEN |
| Chamfer cutoff lines count: Single / Double | Single0 at corner; Double5 inward on two faces | Single with nonzero distance OPEN |
| Distance between cutoff line and chamfer, mm |5 accepted; cyan location retreats from projected corner | Exact metric/comparator/reference at rounded corner OPEN |
| Confirm / Cancel | Commit or dismiss form | No Apply loop/scope control visible |

| Case | Actual result | Images (raw filename prefixes) |
|---|---|---|
| Cancel | No cyan paths or native Conner command log; selected contour retained |13–14|
| Coincide / Single /0 | Cyan path at projected corner x≈905; start2 moves to lower edge; F40 unchanged visually |15–17|
| Undo Single | Cyan disappears, original start2 returns; log Undo: Conner cutoff |18|
| Coincide / Double /5 | Cyan inset at x≈895 on first face, y≈531 on adjacent face (corner≈905 /554); paths run axial direction through hole |20–27|
| Undo Double | Inset cyan removed; original start2 restored on adjacent face |28|
| Settings memory | Reopen after Undo still Double/5; set Single/0 and Confirm then Undo to restore initial settings |30–35|

Three Confirms/three identified Undos; two unique configurations, third restores
settings and also observes Single0 from adjacent face. Raster offsets are
consistent with entered5 mm in this known fixture; not native endpoint metrology.
Two orthographic views support separate face paths; do not claim arbitrary
corner routing, exact internal representation or a proprietary formula.
Cancelled setting edits were not tested; initial Cancel did not edit values.

## OBSERVED — Manual picking and transaction boundary

Cutoff dropdown → **Manual cutoff**. No numeric dialog. Entering clears prior
selection and prompts **Specify the first point of contour cutoff line**.
One boundary pick shows red anchor and **Specify the second point...**.
The successful reentry had no preselected contour/library check.

| Case | Actual result | Images |
|---|---|---|
| Esc after first point | Anchor/prompt disappear; no cyan path, log Cancel manual cutoff; no Undo consumed |40–42|
| Complete diagonal | Left boundary(768,350) then right(811,385) of F40; cyan straight line immediately after second pick; prompt resets to first |43–45|
| Esc after completed pair | Exits mode, keeps committed line; start3 shown at new endpoint |46|
| Undo diagonal | One Undo removes line and restores start3; log Undo: Manual cutoff |47|
| Two lines in same mode | Pairs(768,343)→(811,343), then(768,392)→(811,392); two horizontal cyan lines, no reentry between |48–53|
| Undo granularity | First Undo removes lower/last line only, upper remains; second removes upper |54–55|

Coordinates above are image pixels of the inspected view, not OEM mm endpoints.
This confirms **commit per completed pair**, repeat-first prompt, and Undo per
line in tested same-hole context. Esc cancels incomplete pair/exits input; it
does not roll back earlier committed lines. Three entries/three Esc exits;
three completed pairs/three Manual Undos. No right-click/Enter finishing tested.
F40 outer green boundary remains visually present; metadata/topology not exported.

## Final restoration and lifecycle

Grid chosen with no selection restores split-button label without form/new
command (56–57). All own Conner3 + Manual3 mutations undone, then own import
undone once (58). Original two parts/currentR5 return. Next Undo is older
original Add standard part: **DO NOT UNDO**. No Save/Export/Clear/delete/Redo/
simulation. Grid settings untouched; Conner Single/Coincide/0+0 restored via
Confirm33–34 before geometry Undo35; post-Undo form readback not repeated.

Final [59](../../../debug_output/gp06-corner-manual-20261119/59-final.png) at 2026-11-19T01:29:37.898620+07:00,
SHA256 `078a94929f83714085f1227fe478b2eed6e3345321d38436e3b15d47e744a27f`:
R0/R5/currentR5, checksOFF/no selection/menu/modal/editor/picking mode, Results
empty, SerialON/pathOFF, Grid label. No input after58;59 capture only.
[Final AX](../../../debug_output/gp06-corner-manual-20261119/AX-final.txt) /
[process inventory](../../../debug_output/gp06-corner-manual-20261119/process-final.json).
User TubeKit22932 and LaserTubeCam R51 PID22856 retained for ongoing survey/user
unsaved data; R51 untouched. No TubeKit/Qt GUI launched/closed. Fixture console
DRAWEXE completed; final process inventory has no DRAWEXE. No leftover agent app.

## Remaining gaps and next survey

- Conner Offset start, Single/nonzero, rounded/chamfered corners, invalid/large
  distances, multiple corners/unsupported hole eligibility, scope and repeat.
- Manual point off boundary/outside/same point/different holes, clipping,
  snapping tolerance, cross-face paths, overlapping/duplicate lines, mode Undo.
- Shared GP-06: exact metric/frame, selection/checked/All/nest/source sharing,
  Clear under separate applicable action-time policy, process order/simulation,
  provenance/cache/disk persistence. Do not turn these into algorithm work.

Grid + Conner + Manual **three branch cores recorded with bounded evidence**;
full GP-06 still PARTIAL. Proposed next **GP-07 Reverse**, direct + Batch CW/CCW,
per roadmap. Preserve residual questions for targeted return-pass.
No Qt/production/helper/SDK/build/test/producer PoC/approval change.
