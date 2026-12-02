# T09 — approved Manual Sort and result review corrections

Resume finding: `t11-green-shortcut-red-tests.log` reproduces End changing seek
to100 during busy Manual Sort despite disabled controls. The four seek shortcuts
called the slider/controller directly and bypassed widget disabled semantics.
Minimal patch checks the effective seek-enabled state in Left/Right/Home/End;
Space already uses the disabled button's click guard. Existing RED regression
is `ManualOrderIgnoresSeekShortcutsWhileControlsAreDisabled`. Final GREEN/build
and desktop verification follow; Dirty Open regression in the same run is GREEN.

Continuation: behavioral RED five tests observed, then WorkflowUi9/9 GREEN,
followed by integrated candidate coverage12/12. Candidate screenshots opened:
workflow-r40-candidate-manual/review-selected/save/dirty-a01. They exposed native
OCCT labels leaking above the optional schematic, a3px manual-band offset, and
busy ribbon/Library/Results still looking editable. Fixed presentation-only
schematic overlay isolation (actual OCCT remains separately required), band to
height-157, and effective busy widget disabling. During staging, contour labels
retain their committed ordinal as B05 shows; picked ordinals in the band stay
unique. The F-C schematic now uses stable placement-contour identities rather
than changing geometry position with a reordered list. Recapture/final QA pending.
The old change-sheet height-154 measurement below is superseded by the opened
candidate/reference comparison. Fonts/icons remain ACCEPTED_COSMETIC.

2026-11-13. Scope/design already authorized by plan22 and selected B05
TK-S03/S04/S05; no new product choice. Fonts/equivalent icons accepted.

## Reproduction and cause

R39C desktop T08 images16/32/34: fresh real result, complete result-owned order,
but Simulate disabled/Preview unavailable. Controller prepareResultPlayback is
independent of toolpaths and its tests pass. MainWindow refresh/configure wrongly
uses layerPreviewBlocked, which gates geometric preview producers, for ordinal
review. Also its early-return path can leave existing playback controls disabled.

R39C T09 image02 vs exact B05 screens/sort-manual.png: product opens a500×420
list dialog. Approved target shows an inline viewport band with Finish order/
Cancel and unique contour picks. Viewer collapses every result contour hit into
placement click, so current UI cannot implement that approved workflow.

Existing speed menu0.5/1/2/5/10 and timer independent of speed differ from B05
review1/2/4; selected-result contours have no owner. These belong to the same
approved ordinal review correction, not a geometric simulation producer.

## Minimal surfaces and contract

- MainWindow: inline manual band at viewer x100/y(height-154), width-120/h49;
  display picked ordinals, Finish order and Cancel; bind exact current result,
  generation/content token and original order. Unique picks stage; Finish commits
  picks followed by untouched original order; no-op/Cancel/Escape preserve data.
- TubeViewerWidget: retain mapping feature-index→stable result contour ID,
  expose contour-pick signal/mode and result ordinal highlighting. Keep ordinary
  body/Pn placement behavior outside contour-pick mode. No invented picked points.
- Result review: use controller prepareResultPlayback guard, independent of
  geometric layer producer. Keep selected IDs separate from source selection;
  selected subset follows committed result order; reset progress on scope/result
  changes. Play/Pause/Stop,1/2/4speed, seek and100% restart act only on ordinal
  review. Controls visibly state review mode; no trajectory/time claim.
- Block project mutations while manual staging/running; validate captured token
  before Finish, reject changed context atomically. No lexical/geometric auto Sort.
- Keep Y/face entries with explicit capability reason; geometric solver OPEN.

## Regression and verification

Add actual MainWindow/widget regressions to existing UI test target (link existing
viewer dependencies). Real controller Create→Nest fixture; verify playback enabled
without toolpaths, manual inline pick staging/Cancel/Finish/no-op, selection/speed/
seek/Stop and stale/context behavior. Observe RED before product patch. Do not
create test-only product APIs or fabricate geometry results. Build next exact R40
candidate only after checking paths/processes; helper selector isolation RED/GREEN.
Capture normalized B05 states and compare exact approved images; final desktop
chain must be rerun on the final hash, old R39C evidence remains historical.
