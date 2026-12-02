# GP master R31–R32 — selected Hole/Cutoff role intersection

2026-11-22 Asia/Bangkok. RECORDED_BOUNDED; full survey PARTIAL; Qt UNCHANGED.

R31 raw work was ahead of the R28 documentation cursor. R29/R30 is preserved in
[Square locality report](GP-MASTER-CONTINUOUS-R29-R30-20261122.md): in-session
Square Clear is local to placement/source in a four-placement Result; imported
G nesting raised a separate exception. No causal explanation is claimed.

## Source and context

Manual physical/printed37–38 text reread and both full PNGs reopened in R32;
TubeKit.pdf SHA25625C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8.
Manual37 describes Selected/All plus Hole/Cutoff filters;38 describes automatic
hole shrink/end expansion. Neither describes internal selection algorithms.
Edition/build match UNKNOWN.

Exact executable C:/RayToolSoftWare/TubeKit/TubeKit.exe, responsive user PID30412,
main17238856, visible/not minimized, rect[-8,-8,1374,736], PNG1382×744.
Dialog HWND changes on reopen; R32 initially23069596, final observed6622264.
Pillow/guarded input and nativeAX/value usable; native capture remains previously
UNVERIFIED and was not retried in R32. Independent client/DPI/monitor unverified.
Free C: approximately3.85GB at resume. No launch/close/kill/restart.
User's historical permission to terminate24212 was already usedR09, not transferred.

Current sourceA gp-master-lead-r06-20261121: rectangular80×80/R0/t2/L200,
eight12×20holes/twoends, prior orange Lead on unselected physicalhole7.
Only other sourceArcF checked; Results empty. R31 Shift-click adds physicalhole2
to selected end1 (Ctrl did not establish the required union). Native selection
dots/labels establish both targets. No pixel-to-mm conversion performed.

## Lead — inherited R31, key images re-inspected in R32

Fixed Line+arc in90°/6/r3; Line out90°/3; Selected; change-start flagsOFF.
These are form inputs, not newly measured output lengths.

|Role flags|Observed output|R31 frames|
|---|---|---|
|HoleON/CutoffOFF|Lead added to selectedhole2; selectedend1 stays without added Lead|005–007|
|BothON|Added Lead at both selectedend1 andhole2|008–011|
|CutoffON/HoleOFF|Added Lead at selectedend1;hole2 has no added Lead|012–015|
|BothOFF|Cancel; no added Lead despite mixed selection|016–018|

Prior unselected Lead7 and other hole/end outlines remain visible. Three positive
Lead units individually Undone. Restore-submit021 and Undo022 restore original
session roles(HoleON/CutoffOFF)/recipe, not a factory default. R31/018 AX retained.

## Ordinary Compensation — inherited union plus R32 remaining branches

Fixed2mm/Auto/90°/Selected/extendedOFF. Same mixed selection end1+hole2.

|Role flags|Observed output|Evidence|
|---|---|---|
|BothON|Selectedhole2 inset and end compensation; displayed length200→202|R31/035–037|
|HoleON/CutoffOFF|Selectedhole2 inset; displayed length200; end reference unchanged|R32/001–004|
|CutoffON/HoleOFF|End compensation; displayed length202;hole2 retains full size|R32/005–009|
|BothOFF|`Select graphics to compensate first`, then Cancel|R32/010–012|

End compensation shifts other displayed geometry in this view, consistent with
the prior coordinate-rebase observation; do not claim unselected world coordinates
are unchanged. No new metrology, exact topology, metadata, checked-source change
or universal role classification inferred. Unselected Lead7 stays visible.

R32 Hole-only/Cutoff-only successes each individually Undone004/009. Restore
form0/Selected/HoleON/CutoffOFF/Auto90°/extendedON/Max017, commit018, Undo019.
AX020 and visible tooltip expose nextUndo Add from file — DO NOT RUN. This also
provides a positive-history sentinel after the bothOFF Cancel; no extra retained
Cancel unit observed. Original R31 form024 was reopened for exact restoration.

One stale-dialog AX read after reopen failed `foreground window did not report
a process id`; no input was sent by that read. Fresh inventory6622264 and
capture014 recovered. Exactly one native set_value0, readback015, blur016.

## Boundary and limits

R32/020: original sourceA, no canvas selection/modal/Measure, Results empty;
12sources/demands4/4/1/1/1/2/4/4/4/4/1/1, onlyArcFchecked. Own operation edits0;
retained imports and baseline Lead7 untouched. No Save/Export/new CAD files,
product/helper/algorithm/approved/security changes or product builds/tests.

Raw R31 debug_output/gp-master-continuous-r31-20261122 is inherited evidence;
R32 reopened001/005/006/010/014/018/024/036 (eight key PNGs), not all R31 frames.
R32 debug_output/gp-master-continuous-r32-20261122 has020 PNGs, all individually
opened; native AX020 saved. Sidecar hashes/receipts are preserved.

Conclusion: Selected intersects enabled Hole/Cutoff roles in these two tested
families/context. Scope is bounded, not all function/geometry/whole-part cases.
16/36 master packages DONE_BOUNDED remains unchanged. Continue eligible W22–W30
without a per-GP pause; next Move no-selection and selected-end eligibility.
