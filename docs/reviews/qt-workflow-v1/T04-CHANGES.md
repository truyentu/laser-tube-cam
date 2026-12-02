# T04 — shell/navigation change sheet

Authority: B07 TK-F05/F06/F08/F09/F10 and SL-R02 inherited shell; registry
unchanged. Fonts/icons remain accepted cosmetics. No geometric engine change.

## F04-01 — Source context retains an old current-result highlight

Observed in `workflow-t04-r32-source-a01/client.png`: Current context says
`Part context · no result selected` but the previous D100 result stays selected.
Compare selected B07 `screens/part-context.png`, where no Results row is current.
`MainWindow::refreshLayerBindings` passes an empty result ID correctly;
`NestingResultsWidget::refreshLayerState` treats empty as 'preserve old row'.

Patch boundary: split no-argument refresh (preserve stable current ID for local
refresh) from explicit current-ID refresh (empty means clear current). Preserve
checked result IDs, locks, result records and source bindings. Do not emit user
selection/lock commands while refreshing.

Named regression: `LayerUi.ExplicitSourceContextClearsCurrentResultButKeepsChecks`.
RED: old implementation retains current row on explicit empty. GREEN: explicit
empty/missing ID clears selection; local refresh retains stable ID after reorder;
checks/locks remain unchanged and no selection command is emitted.

## F04-02 — Display/View destinations differ from selected B07

Source audit: ribbon Display is a native popup with Rendering/Origin/Serial;
approved centered Display has Serial number, Path starting, Coordinate axes.
View only offers Fit all while B07 has seven presets (Front/Rear/Left/Right/
Top/Bottom/Full). These are missing control/workflow findings, not font issues.
Owner: T04. Actual R33/final menu evidence is still required; do not mark T04
closed after fixing F04-01 alone. Path-start overlay capability and OCCT preset
mapping must be verified, never mapped to an unrelated rendering toggle.

Implementation direction within approved B07: keep QMenu action ownership and
one-action dismissal, add the reviewed title/Close and250px centered surface;
shared serial/axes QAction states remain view-only. Add the missing seven view
presets using OCCT's documented Z-up aliases (`V3d_TypeOfOrientation.hxx` and
`V3d_View::SetProj(orientation, false)`). OEM camera parity remains separate.
Path-start overlay must anchor to real boundary traversal start, not a fixed
demo point or a Craft start intent. Menu regressions:
`ViewMenuOffersEveryApprovedPresetAndDispatchesOnlyChosenAction` and
`DisplayChoicesAreIndependentAndMenuCloseDoesNotToggleThem`.

## F04-03 ? Live opening click dismisses centered QMenu

R33 hash655d6eab... desktopPID13184 after source creation: clicking Display sent
input, but after-capture refused occlusion. Fresh list/capture08 shows the menu
already gone; input was not replayed. Normalized programmatic popup capture alone
missed this failure. Likely boundary: InstantPopup starts on mouse press while
centered relocation places release outside the popup. Reproduce with app-owned
press/release events before fixing; keep one-action QMenu dispatch and keyboard.
Candidate R33 is not accepted. Preserve its bytes, use next unused R34.

## F04-04 ? Serial number has no source-boundary labels

Live06/08 and normalized source show actual boundary start markers but no numeric
serial labels. Current labels are created only by legacy toolpath/result scene.
Add source labels from actual boundary vertices, clear/rebuild with scene changes;
result labels must still use result-owned ordinal values, without duplicates.
No authored start-intent/toolpath claim. Verify actual toggle OFF/ON after fix.

### F04-03 correction after reproduction

The opening press/release regression PASSES on the existing R33 menu code.
Therefore menu auto-dismissal is not established as a product defect. The GDI
helper activates the requested capture target (main), and its center hit guard
rejects the QMenu covering the parent. Subsequent parent activation can dismiss
that popup. Do not replace working QMenu dispatch based on this transport effect.
Add distinct native menu titles Display/View so existing exact-title capture can
target the real popup directly without weakening executable/occlusion guards.
The source-label defect F04-04 remains valid. New source labels use actual first
boundary vertex; result labels replace those with result-owned ordinals.

R33 own QA PID13184 closed normally via native Alt+F4 after refreshing the native
window state (GDI inputs are reported as user input to sky). Delayed process query
confirmed absent. First failed native activation and stale immediate inventory
are retained; no forced termination, no user app close or data mutation.

## F04-05 ? Deferred authoring entry has no approved notice destination

Selected B07 TK-F12/notice.png requires Other authoring tools to explain scope
and preserve context. R33 desktop02 Add shows that row disabled; source code
explicitly disabled it. Enable this entry and show the approved430x228 notice
with title/heading/body/OK/Cancel/Close. No controller/model/file calls in notice;
add bounded shell-notice capture. Font/icon/footer wording follows truthful
view-only context. Must inspect new screenshot and real menu-to-notice roundtrip.
