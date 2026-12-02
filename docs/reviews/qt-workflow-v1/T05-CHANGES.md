# T05 ? Create/Import audit and change sheet

Status: IN PROGRESS. R34 live Import confirms F05-01; R35/R36 layout candidates
are not accepted. T04 supported shell/navigation gate is closed separately.
Authority: registry-selected B02 Import/Profiles, B07 Circle and SL-R02 mapping.

Opened exact Import screens-v2/import-options.png and B07 Circle parameters.png.
Read their frozen SPEC and current ImportDialog/StandardPartDialog code.

## F05-01 ? Import layout does not match approved destination

Expected selected B02: centered1034x708 surface; narrow navigation left;
file list in left middle, preview on right; extension/profile/lead/hole/marking
options below right preview; filename/type/Open/Cancel below left file list.
Current code:900x600 standard native QDialog, splitter above a full-width vertical
options group, footer across whole width. Expected/actual native capture pending.
This is a hierarchy/control placement defect, not font cosmetic.

Patch boundary proposed: retain existing real file selection/preview/atomic
commit handler and unavailable capability reasons, rebuild widget arrangement
inside the selected B02 surface. Do not emulate a functioning proprietary reader
or enable unsupported STEP marking/profile/hole/lead producers. Add bounded
import source selectors and asset/hash records. Verify cancel/failure leaves
existing document/source IDs intact; failed preview must clear old geometry and
report the actual recognition failure rather than imply success.

### Live follow-up and patch boundary

R34 actual `debug_output/qt-workflow-v1-20261113/t05-r34-desktop/42-import-dialog.png`
confirms the hierarchy finding. R35 moved Options right but captured1050x747;
R36 used a host-specific16x39 frame subtraction to obtain1034x708. That frame
subtraction and the static-constant assertions do not establish a portable,
verified widget layout. They are superseded by a real-widget regression suite
and the same frameless31px title surface used by the existing approved dialogs.
R35 PID17060 closed normally, exit verified. R36 PID2600 is clean/empty after
Cancel and R34 PID1244 retains its agent QA Circle/result fixture; inventory
and close them normally once not needed. No user data is involved.

Exact B02 map (dialog-local pixels,1034x708): title31; Look in/Preview top34;
file/navigation column55%, right preview/options45%; navigation98px; file list
Name/Type; footer66px with File name/Open then Files of type/Cancel. Options
remain under the preview,91px. No extra third footer row or inert navigation.
`importLookIn` must show the actual directory; file filters and navigation must
operate on real files. Keep unsupported adapters disabled with a reason.

Behavior finding: `updatePreview` clears the renderer but returns silently on
reader failure, leaving old cached profile/features and no recognition error.
Add actual ImportUi regressions for empty/failed recognition preventing commit,
Cancel preserving external state, preview visibility keeping layout stable and
directory/filter staging without import. The tests link the real ImportDialog
and viewer; use the existing RelocateOcctWindows.cmake for the SDK's exported
third-party paths, instead of a second path workaround. No CAD engine API change.

## F05-02 ? Non-Circle profile destinations

Chooser currently shows all five tiles but enables only Circle. T05 must inspect
exact B02 profile states before deciding destination/field coverage. Disabled
tiles are not proof of destination coverage. Real non-Circle/end geometry remains
a separate producer dependency; do not fabricate geometry to close the UI gate.

Circle retains staged Back and rejects nonzero unsupported end angles explicitly.
The parameter fields and placement broadly follow B07; new candidate captures,
interaction/error/Cancel checks and exact mapping still required.

### Approved destination map and bounded non-Circle fix

Opened selected B02 square/rectangle/ellipse/stadium section PNGs and square ends,
plus B07 parameters in this continuation. B02 TK-P21/P22/P23/P25 require actual
staged destinations; disabling all four tiles does not cover this UI. Implement
their 510x348 surface: title31, heading64, section206, footer47; section sketch
116x126 at29,121, field labels at196 and values at341 with mm; final page keeps
the schematic left and length/wall/two X/Z end groups right. Circle remains the
separate620x410 B07 target. No profile substitute solid or engine adapter is added.
Final Next validates staging, reports geometry unavailable and preserves existing
sources. TK-P24 non-Circle production stays DEPENDENCY_OPEN, not successful Create.
Stage fields retain values through Back; Cancel/close/Escape discard staging.
Test owner: NonCircleProfilesExposeApprovedStagedDestinationsWithoutPretendingGeometry.

Import now has real directory/navigation/filter widgets and a fixed1034x708
frameless surface. The two exact B02 STEP files read section but fail current
cut-feature recognition (No cut features detected); this is a recorded reader
dependency, not approved TubeKit behavior. A separate builder-generated round-hole
STEP tests positive recognition/commit and failure-after-preview without changing
the recognition engine. App-owned nested OCCT composition must be inspected;
earlier r37 *-a gray preview crops and initial hash are superseded candidates.

## F05-03 — Preview OFF exposes the underlying native surface

R37 final desktop `t05-r37-desktop/14-preview-off.png` shows a black OCCT-sized
rectangle and two underlying source markers after toggling Preview OFF. The
normalized QWidget grab did not reveal this: hiding the native WA_PaintOnScreen /
WA_NoSystemBackground viewer exposes an unpainted native parent area. Cancel15
preserves the prior Circle. This is a real desktop rendering defect, not cosmetic.
Patch ImportDialog only: provide an opaque white native blank surface in the
same viewer rectangle while OFF; restore the existing viewer while ON, without
clearing recognition or changing staged options. Verify OFF→ON with GDI on R38.
This is a paint/layout fix; actual desktop capture is the regression evidence.
R37's 262/262 tests and final captures do not close T05 because of this finding.

Reference Import empty crop also shows Name occupying most of the file list and
Type at the far right. R37 desktop10 splits Name/Type approximately equally:
QTreeWidget's default stretch-last-section overrides the intended fixed Type
width. Disable that default and keep Type60px, with remaining width for Name.

## F05-04 — Circle error region is above Back instead of after the form

Original-size R38 comparisons show normal Circle pages retain B07 hierarchy,
but invalid states use bare red text above Back. B07 has a full-width tinted
validation banner after Back and before the footer, expanding the modal42px.
Fix only Circle error presentation in StandardPartDialog, preserving all staged
values/validation/atomic controller calls. Non-Circle disabled angle/radius
fields also need a gray disabled surface (currently styled white). Do not edit
approved PNGs or call the incorrect centered crop of a taller baseline PASS.
