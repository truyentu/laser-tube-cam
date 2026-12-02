# GP continuous R141–R142 — periodic seam, Reverse, Grid and measured Move

23-Nov-2026. **RECORDED_BOUNDED; full survey PARTIAL; Qt UNCHANGED.** Research only, no product/helper/algorithm changes, build or product test. Existing retained TubeKit PID18940/main16779300, executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, main bounds[23,-12,1387,714], Pillow1364×726. Client/DPI/monitor remain UNVERIFIED. No launch/close/kill/Save/Export.

## Source and native fixture qualification

Manual physical/printed43,44,46 text and full-page PNGs reopened this continuation.43 describes Grid/Conner/Manual cutoff and direction reversal;44 distinguishes placement180 reversal and describes regular-array Flycut;46 describes Move X/Y. Manual does not establish seam mapping or an implementation algorithm. Pinned PDF SHA256 `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8` is inherited source identity, not newly recomputed here.

R141 raw evidence existed ahead of the R140 file cursor; no R141 report/checkpoint was found at resume. All eight inherited R141 PNGs opened here. On actual CircleD80/Thickness4/Length200 source `gp12-round-hole-oblique45-20261120`, native Measure samples on hole2 report:

|Sample|Native XYZ mm|U-axis degrees|Evidence|
|---|---|---|---|
|A|(-7.8592,136.183,-39.2203)|-168.6688|R141003/R141004 log|
|B|(8.0304,124.0422,-39.1855)|168.4185|R141004|

Native interval19.9971mm is a sampled chord, not hole length/diameter/extrema. Two samples on the same hole straddle the displayed +/-180 angular wrap boundary. This is the bounded **periodic-angle seam** qualification; it does not identify a proprietary CAD seam/topology or certify all periodic surfaces.

## Direct Reverse: inherited mutation, new owned rollback

R141006 explicitly selects hole2 magenta;007 sends DirectReverse once and logs Command:Reverse. The hole2 arrow reverses versus005/006, while ends1/3 keep their prior arrows.008 has no Undo log: its name was not evidence of execution. Fresh R142001/002 still show Reverse active. R142003 sends one Undo via quick-access button: new log Undo:Reverse, hole2 direction restored. Next tooltip R corner adjust identifies protected lower history; it was not invoked. This closes GP-07-ELIGIBILITY's finite periodic-seam discriminator, alongside prior nativeR3/open cases; no rigid180 transform claim.

## Grid and Clear cutoff on the qualified seam hole

R142004 selection ->005 Grid Offset3mm/Xcount1/Ycount0 ->006 Confirm produces a cyan diagonal within hole2, logGrid. Ends1/3 retain visible paths.009 fresh popup ->010 Clear cutoff removes cyan;011 UndoClear restores it;012 UndoGrid removes it. Existing R136 Conner explicit unsupported result concerns the same curved hole now angularly qualified; it is reused, not rerun. Other Grid/Conner/Manual cases remain in their own records; this closes the exact missing periodic-seam input in GP-06-ELIGIBILITY, not every mode/parameter on every profile. Cutoff route endpoints and universal clipping remain unmeasured.

007 regular click to the popup row was refused before input because popup owns hit/foreground.009 fresh capture followed by documented popup-click010 succeeded; no weakened guard.012->2D click was sent, but after-capture targeted occluded main. Fresh inventory identifies actual2D editing, captured014; no click replay.

## Move: certified native 2D endpoint before, after and restored

2D editing is used for read-only native Measure; each visit closed normally without committing a drawing edit. Endpoint snap is visible at the white start marker of hole2; the same marker identifies correspondence. End3 endpoint is the unselected coordinate control. Coordinates below are **TubeKit unwrapped 2D X/Y mm**, not global XYZ or source STEP coordinates.

|State|Hole2 endpoint mm|End3 reference mm|Native chord/delta to reference|Evidence|
|---|---|---|---|---|
|Baseline|(125.5914,120.0003)|(251.3274,200)|149.0285; dX125.736/dY79.9997|016/017|
|Move X+20/Y+6|(145.5914,126.0003)|(251.3274,200)|129.0584; dX105.736/dY73.9997|025/026|
|After UndoClear then UndoMove|(125.5914,120.0003)|(251.3274,200)|149.0285; dX125.736/dY79.9997|035/036|

Move form019 reads0/0. Native AX sets X20 in020, Y6 in021; X blur reads20mm. Confirm022 logs Move and shows moved green hole2 plus white original reference. The endpoint displacement is (+20.0000,+6.0000) to displayed precision0.0001mm. The whole unwrapped outline shifts from spanning the angular boundary to one side visually, without a split/group appearing. This is a bounded native2D displacement on a qualified seam-crossing contour, not a proved universal 3D rigid transform, circumference law, surface normal/collision contract or complete output-topology check.

028 reselect moved hole2 ->029 menu ->030 ClearMove returns to original visible location and removes original/moved overlay.031 UndoClear restores moved pair;032 UndoMove returns baseline. Final035/036 certify baseline endpoint restored and end3 control unchanged. Clear and UndoClear locations are visual/history evidence; only the three table states have native coordinate metrology. This closes GP-09-ELIGIBILITY's stated measured seam/frame question; other frame generalizations remain bounded by actual observations.

## Boundary and remaining work

R142037 round source active, hole2 remains dotted after rollback; no modal/pick/own process. Five known owned process units across R141–R142 (Reverse,Grid,ClearCutoff,Move,ClearMove) individually undone. No lower protected history crossed. Tooltip nextUndo R corner adjust must not be executed. Existing F04 import/Rcorner3, failedBridge0or1/R136failedConner0or1/DrawAngle/R130negative0or1/import/lower history remain protected.

Grid3/1/0 unchanged. Move form resets0/0 on earlier observed openings; final reopen not claimed. Comp2/extendedOFF/bothrolesON and LeadLine90/6,outN/A/Selected/HoleON/CutoffOFF/sectionOFF are inherited R140 restoration, not newly reopened. Earlier Line+arc/outLine/ProfileON/Nest6000-count999 memories remain outstanding. Two locked old Results402/600, each Count1/two placements/unchecked retained; square demand6/remaining2.

Main CUA AX was demonstrably stale: UndoAddFromFile and truncated11/22 history disagree with current visible11/23 log. Do not use it to choose Undo. Native capture timed out once after fresh inventory/activation. Authorized scopedPillow/guardedinput worked; Move modal nativeAX/value worked. No runtime/security/helper modifications.

GP-12-ELIGIBILITY still needs **qualified curved/seam Bridge/Flycut Clear**; Grid/Move positives do not close those. GP08 requires a native qualified regular array/membership discriminator; a single curved-wall hole is insufficient. GP10 requires valid cross-surface picks and positive control; do not repeat inconclusive R137 pair. Native metrology and C6 residual QA continue in the same plan, without a per-GP pause. GP11 destructive scratch cases retain the action-time confirmation gate.

Raw: `debug_output/gp-master-continuous-r141-20261123/` and `debug_output/gp-master-continuous-r142-20261123/`. Exact images/hashes/viewed list and own-unit ledger are in R142 `OBSERVATIONS.json`. This is evidence verification, not a product test or completed whole-function/engine acceptance.
