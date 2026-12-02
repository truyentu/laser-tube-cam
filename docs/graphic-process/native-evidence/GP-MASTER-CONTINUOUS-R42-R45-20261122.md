# GP master R42–R45 — locality and Reverse contexts

2026-11-22 Asia/Bangkok. **RECORDED_BOUNDED; full survey PARTIAL; Qt unchanged.**
R42/R43 are reconciled existing trials, not repeated runs. R44/R45 are new
native trials in this continuation. R41 is [reported separately](GP-MASTER-CONTINUOUS-R41-20261122.md).

## Sources and runtime

MANUAL: TubeKit.pdf §2.3.7 physical/printed43–44; text and both full-page PNGs
reopened in R44. [43](../behavior-survey/manual/TK-MANUAL-pdf-043.png) /
[44](../behavior-survey/manual/TK-MANUAL-pdf-044.png). Manual distinguishes
contour direction from floating part end-for-end180 and Result-context commands.
Manual SHA256 remains25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8;
edition/build match UNKNOWN.

OBSERVED: reused user TubeKit PID30412, main HWND17238856, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, visible/not minimized,
rect[-8,-8,1374,736], Pillow PNG1382×744. Native inventory/AX/scroll/key calls
worked. Native screenshot recovery was already exhausted in the inherited
runtime; native capture remains UNVERIFIED. No new capture recovery loop or
launch/close occurred. Client/DPI/monitor independently unverified.

SourceA is existing `gp-master-lead-r06-20261121`, rectangular80×80/R0/t2/L200,
eight12×20holes, two ends, baseline orange Lead on hole7, demand4. R42–R45 nests
each use onlyA checked, stock6000, interval2/tail0. Actual Result row is
Count1 / Part number4 / total6000 / remnant5194 / utilization13.433%; viewport
occupiedL806 X1. This is one Result containing four placements, not four Results.

## R42 — Batch Microjoint and Clear locality

Raw: [R42](../../../debug_output/gp-master-continuous-r42-20261122/).

| Trial | Bounded visible result | Frames |
|---|---|---|
| Placement1 hole2 Batch | Selected/Allsize/Count4/width2/autoStartOFF, Surface+PseudoON/CutoffOFF; gaps appear on2, sibling12 remains intact |009–024; form013|
| Original source control | SourceA hole2 intact after placement Batch |024|
| Source hole5 Batch | Same settings; source5 gets visible gaps; existing Result hole5 remains closed in030; placement1hole2 gap retained |025–030; form027|
| Source history | Undo/Redo sourceBatch independently |031–032|
| Clear placement1 hole2 | Removes contour2's microjoint gaps; sourceA hole5 gaps retained, Lead7 retained |034–039|
| Rollback | Undo Clear, Undo sourceBatch, Undo placementBatch separately; own nest retained forR43 |040–042|

Contour label2 belongs to placement1, not placement number2. Selected dotted outlines alone are not evidence of microjoint gaps;
030 is the unselected source-propagation control. No exact gap metrology claimed.

## R43 — Move and Clear locality

Raw: [R43](../../../debug_output/gp-master-continuous-r43-20261122/).

| Trial | Bounded visible result | Frames |
|---|---|---|
| Placement1 hole7 Move X0/Y10 | Green route moves from white original reference; sibling17 and original source7 retain original visible geometry |001–009|
| Source7 Move X0/Y20 | Source route visibly displaced; existing Result keeps its distinct placement7Y10 state and sibling17original state |010–017|
| Placement7 Clear move | Placement route returns to reference; source7Y20 remains displaced |018–022|
| Rollback | Undo Clear, sourceMove, placementMove and ownAutoNest, individually |023–026|

InputY10/Y20 is not measured displacement. New Move dialogs003/011 reopenX0Y0;
do not call Y session-persistent. R43/027 unchecksA; ArcF restoration was pending
at prior handoff and is completed R44/004, then restored again R45/029.

## R44 — Direct contour Reverse source/placement locality

Raw: [R44](../../../debug_output/gp-master-continuous-r44-20261122/).
Hypothesis written before trials. Actual target after zoom is **placement2
hole17**, superseding the planned placement1hole7 target.

| Trial | Bounded visible result | Frames |
|---|---|---|
| Direct Reverse placement2hole17 | Target arrow/start side changes; orange Lead remains visible. Sibling7/27 retain original side in inspected viewport |012–015|
| Original source7 control | Source7 retains its original direction/start/Lead |018|
| Direct Reverse source7 | Source7 changes direction/start side; existing Result17 retains its earlier reversed state,7/27 retain original state |019–021|
| Rollback | Undo sourceReverse then placementReverse separately; source/Result originals restored |022–023|

No native coordinates, global CW frame, independent Result sharing or internal
CAM freshness established. UI log/observed controls show local effects only.
R44/008 click opened `Auto nesting para`; expected after-title was wrong and
capture failed AFTER input. Fresh list/capture010 recovered without replay.
Native AX click attempt during preflight refused unavailable cache element;
fresh capture and guarded helper navigation used instead. No uncertain input
was blindly replayed. RenderingON025 preparesR45; own nest depth1 retained.

## R45 — floating part180 and Result menu scope

Raw: [R45](../../../debug_output/gp-master-continuous-r45-20261122/).

| Trial | Bounded visible result | Frames |
|---|---|---|
| Floating bottom-right Reverse | Blank-surface click selects placement2; six-button toolbar. Only placement2's visible label/feature arrangement changes; neighboring inspected placements remain at their old arrangements |001–005|
| Floating history | Ctrl+Z /Ctrl+Y /Ctrl+Z restores/reapplies/restores layout. Log names `Manually arrange Z-direction rotation`; Result counts/remnant stay constant |006–008|
| `Reverse nesting result` | Current highlighted row, checkboxOFF: accepted, visible rearrangement of labels/Lead on inspected placements2/3; one Undo restores them |009–014|
| `Reverse selected nesting result`, checkboxOFF | Highlighted row alone: Cancel, no visible rearrangement |015–016|
| Same command, checkboxON | Accepted/rearranged; independent Undo restores |017–020|
| `Reverse all`, checkboxOFF | Accepted on sole existing Result; independent Undo restores |021–024|
| Source and cleanup | OriginalA remains with Lead7; ownAutoNest undone, Results empty; Aunchecked/ArcFchecked restored |025–029|

Important limits: first placement remains visibly at its earlier arrangement in
the sampled view while placement2/3 rearrange. Do not infer a universal rigid
transform, stock-origin formula, every offscreen placement or cross-Result scope
from this symmetric fixture. Current/Selected/All are separate available commands;
the single-Result positive trials cannot distinguish their scope on multiple
independent Results. Exact180 angle is MANUAL intent, not measured angular QA.

The floating operation has separate local history: main AX still said
UndoAutoNest while Ctrl+Z actually logged UndoManually arrange Z-direction
rotation. After ownAutoNest rollback027, final AX029 also retained the old
UndoAutoNest caption. Trust actual images/log + own ledger, not stale AX captions.
**All own process/local/nest operations are undone; next older Undo is protected,
DO_NOT_RUN.** No extra Undo was used to probe the caption mismatch.

## Evidence inspection and boundary

R44 all24 existing numbered PNGs001–025 except missing009 were opened in this
continuation; R45 all29 numbered PNGs001–029 were opened. R42/R43 critical
comparison images/form/boundary images reopened; other raw images remain
inherited evidence, not new runs or newly claimed full visual coverage. Diagnostic
R42 crop sheet derives from existing native PNGs, with no mm-from-pixel claim.
PNG/sidecar hashes and receipts are indexed in each raw directory.

FinalR45/029: originalA current/unselected/Lead7, wireframe RenderingOFF, Results
empty, onlyArcFchecked, no modal, own edits/nest0. Visible demands4/4/1/1/1/2/4
match retained sources; remaining offscreen sources preserved, not remeasured.
UserTubeKit30412 retained for the continuous survey; no restart needed.
PID24212 permission was usedR09 and is not transferred. No CAD/Save/Export,
LaserTubeCam/helper/algorithm/approved/security changes or product tests here.

Remaining: multiple independent Results for Reverse scope; exact transform and
asymmetric orientation reference; qualified remaining W22–W30 cases. W34 return
only with a new discriminator. Full survey remains PARTIAL,16/36 whole packages
DONE_BOUNDED; no whole-package promotion from these bounded subcases.
