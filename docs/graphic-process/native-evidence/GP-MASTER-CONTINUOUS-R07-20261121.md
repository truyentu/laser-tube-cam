# Continuous R07 — Flycut validation, repeat and Clear history

2026-11-21. **GP-SURVEY-CLOSEOUT-R01 / EXECUTING; full survey PARTIAL; Qt UNCHANGED.** Continuation of [R05–R06](GP-MASTER-CONTINUOUS-R05-R06-20261121.md), without per-GP approval stops.

## Context/provenance

User TubeKit PID24212/main HWND48369402, exact executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`. Fresh native inventory and scoped Pillow capture001 verify workspace/no modal. Bounds[-8,-8,1374,736], PNG1382×744; separate client/DPI/monitor unverified. Prior nativecapture remains UNVERIFIED; native AX/set_value and scoped helper worked. No app launch/close/kill, export, product/helper/algorithm/approved/security changes or product tests in R07. C:4.16GB free at checked boundary.

Raw `debug_output/gp-master-continuous-r07-20261121/`. Every successful PNG001–058 individually emitted/viewed in this continuation. Image hashes/sidecars are independently checked in the raw QA index; that check alone does not prove viewing.

Existing Arc and Square sources: rectangular80×80/R0/t2/L200, eight circles or eight12×20 rectangles; sourceA demand4/checkON/two scratch Results retained. Other sources unchecked. Views are zoomed; lower holes/ends may be outside frame. Select all hole is the qualified selection route, not a claim that every hole is simultaneously visible.

Manual physical/printed44 text/full PNG reopened during R07 (`behavior-survey/manual/TK-MANUAL-pdf-044.*`): Arc for regular circular holes on rectangular/round tubes; illustrated older form lacks the current Fitting accuracy and Surface fields. Edition/build correspondence remains UNKNOWN. Native validation is observed separately from manual intent.

## W25 — Arc field behavior and Cancel

007 current Arc form: accuracy0.001mm, Max200mm, X, SegmentOFF/stored60mm, SurfaceON.

-008–010: Fitting circle accuracy is **editable**, input0.02 survives actual focus change as0.02mm. Earlier card word “fixed” described an old observation and does not establish read-only behavior.
-011–012: input0 normalizes0.001mm after leaving edit.
-013–014: Max interval−5 survives blur as−5mm.
-015 Cancel;019 reopen restores accuracy0.001/Max200, not the edited−5.
-017 Select all hole;020–021 Apply Max−5 on that selection: **Arc fly-cut requirements not met + Cancel**, separate circle contours retained, no warning modal.
-023 reopen retains−5 after Confirm/no-match (distinct from Cancel memory rollback).024 restore200;025 positive Apply creates cyan grouped route2.

No fitting-error discriminator or exact recognition tolerance was measured. The positive uses0.001 rather than the0.02 control probe. Do not turn editable-field evidence into an accuracy-algorithm claim.

## W26/W27 — Arc repeat/Clear

025 positive group remains selected (dotted cyan route).026–028 Apply same0.001/200/X/SegmentOFF/SurfaceON to the selected group: requirements-not-met+Cancel; group remains.030 Clear arc flycut returns separate circles and renumbers them along the route;032 immediate second Clear logs Cancel.033 UndoClear restores group;034 UndoArc restores original separate circles/ordinals and nextUndo **Auto nest — DO NOT RUN**. Exactly two retained positive history units; negative Apply, repeat Apply and repeat Clear added no intervening retained unit in this bounded recipe.

## W25 — Square fields and Cancel

036 active Square source verified by header.038 Select all hole.040 form0.1mm/X/SegmentOFF60/SurfaceON.

-041 input Deviation−1;042 leaving edit while enabling Segment yields **0.01mm**.
-043 Segment length0;044 actual focus change leaves **0mm**. This is a **control-only** probe, not Applied; zero-segment execution behavior remains OPEN.
-045 Cancel;047 reopen restores0.1mm/X/SegmentOFF/stored60/SurfaceON.

## W26/W27 — Square repeat/Clear

048 positive Apply creates group2 with cyan links/yellow sublabels.049 explicit group pick produces dotted cyan selection.050–052 Apply same0.1/X/SegmentOFF60/SurfaceON: **Square hole fly-cutting requirements not satisfied + Cancel**; group retained.054 Clear square hole flycut returns separate rectangles;056 immediate second Clear logs Cancel.057 first Undo restores group;058 second Undo restores original/nextUndoAutoNest. Native log labels **both Undo steps “Square hole flycut”**, while images discriminate Clear restoration versus initial Flycut rollback; preserve this UI/log discrepancy. Repeat Apply and Clear add no extra retained unit in this bounded case.

## Intermediate boundary058

SourceA original with all holes selected, no modal/Measure. No own geometry edits active. NextUndo **Auto nest — DO NOT RUN**. Arc memory0.001/200/X/SegmentOFF60/SurfaceON; Square0.1/X/SegmentOFF60/SurfaceON. These are session values, not factory defaults/disk persistence. Two scratch Results/demand4/checkON retained.

Continue independently into supported eligibility/context inventory and remaining W25–W29 families. W29 exported file exists but reopen remains OPEN; no repeat of the timed-out WM_SETTEXT path without a distinct supported route. Arc recognition effect, exact threshold/Surface/segment anchor, Square threshold/chamfer and earlier metrology/Bridge gates remain OPEN; these new results do not close the full Flycut package.

## W29 route inventory and W30 curved-wall eligibility —059–099

Open061 is visible to the scoped helper but absent from fresh native `list_windows` (only main returned). No native typing through an invented Open window, and no repeated filename WM_SETTEXT. Existing STEP is directly selectable in the file list, a distinct supported route.062 selects `gp12-round-hole-oblique45-20261120.step`;063 explicitZ,064 Open,065 settled main verifies **Circle D80/thickness4/length200**, contours1/2/3 and native Complete. Source fixture hash `0D4AB1DD6A9E809B7A9BDE1D9C71A2FF17A0034DC2391405C52ADE6EBDE50BA9`; [definition](../fixtures/GP-12-round-hole-oblique45.md) qualifies input, not native axes or output measurement.

067 Front view is end-on. Menu Bottom view069 logs **Top view**; keep actual menu/log difference. Hole2 is the single curved-wall hole, ends1/3 are unselected controls. Results and sourceA checks/demand remain intact.

| Recipe | OBSERVED output/history | Frames |
|---|---|---|
| Move X10/Y0, selectedhole2 | Green contour shifts left with white original reference; Undo returns contour position. Arrow placement differs from original pre-Move view; no exact direction/start restoration or10mm metric claim |070–074|
| Ordinary Compensation2/Auto/90/extendedOFF/holeON/cutoffOFF | Complete; green inset versus white original; own Undo |076–079|
| ExtendedON/Max0 with same target/flags | Enabled, Complete and own Undo. No robust shape discrimination in this view; not a recovered Max geometry rule |080–085|
| ExtendedON/Min0 | Enabled, Complete and own Undo; exact Min/Max geometry difference OPEN |086–089|
| Batch Count4/width2/autoStartOFF/Selected/Allsize/SurfaceON/PseudoON/CutoffOFF | Four visible gaps after Esc and native scroll zoom; own Undo closes them. No actual width/perimeter measurement |090–095|
| Direct Reverse onhole2 | Top arrow reverses; closed contour/white lower marker retained; own Undo returns arrow |096–098|

075 clicked Compensation but after-title was wrongly requested as Compensate; aftercapture failed. Fresh inventory identified **Cutting seam compensation**,076 capture/AX read the actual dialog without replaying click. This was a title-recovery event, not an app rejection. Native scroll094 is an additional input outside the fallback receipt count; uses the actual returned main window.

All six curved-wall process probes and their one scratch import were individually Undone.099 Undo ownImport returns original Square source; nextUndo **Auto nest — DO NOT RUN**. Final no selection/modal/Measure. No own geometry edit/import active. Total positive units in R07: Arc+Clear2, Square+Clear2, roundImport+sixprocesses7 =11; all11 undone. This is not session-byte equality: form memory, view and the round arrow-placement residual are distinct.

Successful PNG001–074/076–099 (98total) individually opened during R07;075 missing due aftercapture failure. No EEDF reimport in R07. Native Open invisibility limits typing, while direct file-list navigation remains available. Next supported hypothesis for W29: navigate existing folder hierarchy via observed clicks to the saved EEDF, avoiding WM_SETTEXT; otherwise continue context inventory. Full survey and W25–W30 remain PARTIAL, not whole-package complete.
