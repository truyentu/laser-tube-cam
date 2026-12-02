# GP master W17/W18 — Cutoff return-pass

2026-11-21. **W17_RECORDED_BOUNDED / W18_BLOCKED_EVIDENCE / NEXT_W19**.
R0 controls are recorded; exact Conner metrology, R-corner and independent
same-contour process retention remain explicit gates. Full GP06/12 PARTIAL.

## Sources and runtime

Manual physical/printed43 text read and full PNG opened this run. It states
Grid for planar holes, Corner for corner holes, Manual for picked paths;
blue paths precede the hole cut. Processing order remains MANUAL, not simulated.
Existing user TubeKit PID24212/HWND48369402, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`; fresh Sky inventory/AX and scoped Pillow
working. Prior native screenshot UNVERIFIED remains, no retry loop. Activation
changed main bounds to[2,42,1366,768], PNG1364×726; client/monitor/DPI unverified.
No new GUI process. FreeC approximately4.26GB before intake.

Raw folder: `debug_output/gp-master-w17-20261121/`.
Images001–114 individually opened across the continuous run/resume. Six native
set_value calls and five native scroll calls; all followed by captured/viewed PNG.
CONNER-BASELINE-AX and CONNER-HISTORY-AX preserve native logs/context.

## Qualified fixture and own-edit boundary

F04 existing `gp06-corner-manual-r0-20261119.step`, SHA256
`621ea9e536a9db197dd252d7fe5cade4b73cea37c4201689e017468fcb7053e2`.
ExplicitZ import006: rectangular80×80/R0/t2/L200. C60 corner-crossing hole2,
flat20×40 hole3. ChecksOFF, Results empty. Prior W15/W16 sources retained.
Current own import retained. Do not Undo this import or older imports for cleanup.

## OBSERVED — Conner

- Single/Coincide/distance5 accepted013; Esc014 removes selection. Full016 and
  detail019 show one cyan axial path offset from the sharp corner on one face.
- Native Measure021–022 sampled(40,70,-34.8814)→(40,129.9307,-35),
  chord59.9308. These are curve-picked references, not certified endpoints,
  exact60mm length or exact5mm offset. Source sharp cornerZ−40 is fixture data.
- Undo023 removes path/restores original marker. Reopen025 retains Single5.
- Double/Coincide/distance5 accepted027; visible028 differs from Single.
  Symmetric-face projection can overlap paths in Full view; no exact line-count
  inference from one projection. OwnUndo029 restores source.
- Double/Offset hole3/distance5 accepted034; visible035 shows shortened start
  side compared to028, far end visually retained. Exact3mm output OPEN.
- F40 remains visually unchanged in these selected C60 trials.

## OBSERVED — Clear Conner and history (W18 slice)

SelectedC60 → Clear cutoff038 removes cyan paths/returns original marker,
keeps outer contour and unselectedF40. Undo039 restores paths/edited marker;
Redo040 removes again; Undo041 restores; UndoConner042 removes original recipe.
Native logs explicitly distinguish Clear cutoff from Conner cutoff.
All three Conner mutations and the Clear edit are now undone. No Save/Export.

## OBSERVED — Grid native references (043–067)

F40 selected; Coincide X3/Y1 produces three axial cyan lines and one transverse.
Source F40 spans X[-25,-5], native axial Y[80,120], Z−40. Native Measure053–057
samples X−20/−15/−10 at Y91.3647 and transverse Y100. First paired measurement
is exactly displayed5mm, ΔX5/ΔY0/ΔZ0. This supports equal interior spacing for
this rectangle; no universal clipping/frame formula inferred.
Undo058; reopen060 retains X3/Y1. Offset hole3 gives063/064 retreat at one end
of each path.066/067 native samples(-20,83,-40),(-8,100,-40) correspond to
source boundaries Y80/X−5 plus entered3. Snap/precision limitations remain;
unselected C60 unchanged. This Grid recipe retained during Manual controls.

## OBSERVED — Manual and Clear Manual (068–088)

Blank first073 keeps first prompt/no anchor. Valid first074 creates anchor and
second prompt; blank second075 keeps preview/prompt without commit. Second076
on other-face C60 boundary commits a cyan path bent through the sharp corner.
Same-face pair077–078 commits a straight path. Each second pick resets first
prompt. Third first079 then Esc080 cancels the incomplete pair and keeps both
completed paths. Exact endpoint/bend coordinates and snap tolerance not measured.

Selected C60 Clear083 removes both completed paths together, preserving outline
and unselected F40 Grid. Undo084/Redo085/Undo086 restores/removes/restores both.
Separate Undo087 removes last straight path only; Undo088 removes bent path.
All Manual/Clear edits undone; each completed pair has its own Undo unit.

## OBSERVED — Clear Grid / process discriminator / Cancel (089–114)

Lead form090: Line-in90°20mm/outN/A, Selected/holeON/cutoffOFF. Set length6
and Confirm092 logs Set lead. No distinct Lead is discernible in Full/Top even
with Highlight leadON verified093 and deselection. Log/form acceptance does
not prove geometric coexistence or retention. W18 same-contour retention stays
BLOCKED_EVIDENCE and links to W22: require a visibly qualified independent
process on cutoff contour before concluding retention.

Selected F40 Clear100 removes all Grid cyan lines, preserves hole outline,
returns marker to right; C60 unchanged. Fresh101 confirms boundary after resume.
Undo102 restores all Grid; Redo103 removes; Undo104 restores. UndoSetLead105
and UndoGrid106 independently remove own edits. Tooltip then says Undo Add
from file; do not cross this import boundary.

Conner reopen110 confirms Double/Offset3/distance5. Edit distance7 (111),
Cancel112 creates no path/history log. Reopen113 shows5 again, not7; Cancel114.
This closes edited-Cancel/session readback for tested field, not all controls.

## Boundary and accounting

Last inspected114: original F04 in Top menu/log Bottom projection, C60 selected,
no modal/Measure/pick mode. ChecksOFF/Results empty; original outlines/markers.
All three Conner, two Grid, two Manual, Set lead and three Clear edits undone
at their own documented boundaries. F04 import retained; nextUndo ownF04Import
DO_NOT_RUN. Last confirmed forms Conner Double/distance5/Offset3; Grid X3/Y1/
Offset3; Lead Line-in90°6/outN/A. Form memory is not geometry or disk evidence.

W17 bounded controls/Cancel/picks recorded; residual exact Conner endpoints/
offset metrics and routing tolerance go to W34, R-corner eligibility to W30.
W18 Conner/Manual/Grid clear/history recorded; same-contour process retention
not discriminated. No Save/Export/product/helper/security/approved/algorithm
changes or product tests. Qt unchanged. User TubeKit24212 retained for W19;
no GUI launch/close/kill. Source disk unchanged. Native capture remains prior
UNVERIFIED; scoped Pillow and native AX/value/scroll worked. No claim for other
monitor/DPI/minimized/occluded states. Master task continues automatically W19.
