# Final QA findings — plan22

## Final disposition — R40 a05

F12-01 through F12-07 are resolved in their stated bounded scope on
`e90c55ea2f2c93a28a136dd2d911992dfc26cfee3e6b15c312bcba55ca599948`.
The OPEN labels below are preserved historical findings, not the current verdict.
See [final findings](FINDINGS.md), [evidence](EVIDENCE.json) and
[continuous desktop](FINAL-DESKTOP.md). Final6 CTest289/289, helper51/51,
10baselines; a05 93 normalized images inspected and final desktop73 images.
Final6 logs were PowerShell UTF-16; the report reader now detects the BOM without
rewriting those logs or changing the executable. Process19684 closed normally
and both process/window inventories confirmed exit; user TubeKit19852 preserved.

## F12-07 — Playback test assumes one timer tick in a wall-clock wait

`final5-ctest.log` reports288/289; the timer test expected8 after200ms, but received
16. Production timer advances8 per160ms at4×. A repaint/event-loop stall can delay
the200ms singleShot until a second tick has run. The desktop already observed
normal38%→100% playback on the previous hash; this failure does not demonstrate
incorrect speed. Replace the arbitrary sleep with a bounded first-progress event,
assert that exact first delta is8, capture Pause position and check retention, then
wait for actual completion100 with a5s failure deadline. Preserve the failure log;
rerun the affected test repeatedly and the full suite. Product binary is unchanged
by this test-only correction.

## F12-06 — Clean session project is labelled Legacy document

Observed on final hash569bf102 in `final-desktop-a04/055-saved.png`,
`072-restored-original.png` and `078-restored-current-save.png`. Save/Open correctly
preserve library/Craft/result data and clear dirty, but the status calls the real
library project `Legacy document · offline preview`. `MainWindow::updateStatus`
falls through to `doc.importedGeom.hasGeometry()`, which is also populated by a
library source. The clean-library branch is missing. Add that branch before the
legacy fallback, with `Project clean · session only`; retain dirty, review fixture,
legacy-only and empty semantics. This is a bounded copy/state-label correction,
not a transaction/model change. Existing workflow suites cover Save/Open; inspect
the final binary's clean status after Save/Open, dirty and empty states. No new
paint/string-mirror test is needed for this reversible label change.

Prior hash continuous desktop chain succeeded (Create/Assign/Craft/shared Nest/
move/Manual mouse/picks/Finish/Cancel/ordinal review/Export/Save/demand-stale/
dirty New Cancel/Dirty Open Save pinned destination/New/Open). PID9328 closed
normally by Alt+F4 and verified absent. The old hash evidence remains historical
after this correction; final-hash validation must be refreshed.

## F12-05 — Manual sort menu paints an unreachable mouse target (confirmed RED)

Final desktop hash95d96f65 PID2604: `final-desktop/039-sort-fresh.png` → guarded
Manual click → `040-manual-retry.png` closes the menu without staging. A real
QMouseEvent regression `WorkflowUi.ManualMenuMouseClickStartsInlineStaging`
reproduces this (t12-menu-mouse-tests.log). Trace3 shows sizeHint250×181 against
fixed250×159: Y and Face hit correctly, but Manual actionGeometry1,110,248,39
has a null actionAt(center). The top31 stylesheet padding makes Qt reserve an
oversized scrolling interior; the absolute heading is not a registered menu row.
Prior tests directly triggered QAction and therefore bypassed this defect.

Fix plan: register the31px heading as QWidgetAction, remove vertical stylesheet
padding, preserve250×159, action labels/order/capability and Close. This uses the
same header pattern as the working WorkspaceMenu. Test all three action hit
regions and actual mouse dispatch→busy/inline bar→Cancel, then final rebuild,
new hash/captures/tests and a fresh continuous desktop chain. Old final hash
receipts remain historical; do not claim closure from them.

## F12-01 — Compensation selected-state layout mismatch (OPEN)

Actual R40 hash4a31510231fb02cba67277c9702e47f24c9eb6b0820354848ebe501dcc914a37,
`workflow-r40-final-matrix-craft-comp-a01/basicCraftDialog.png` opened beside
selected B07 FLOW `screens/compensation.png`. B03 basic form460×482 is implemented;
B07 integrated Compensation later explicitly approves620×444, title Cutting seam
compensation, rows Compensation/Style/Applied to and vertically stacked cutoff/
hole filters. Current groups/order differ. This is layout, not accepted typography.
B07 SPEC preserves *other* B03 forms as separate references. Keep model/settings/
tokens/Apply/Cancel and objectNames, replace only Compensation presentation with
the B07 region. Default distance remains real source data, not hardcoded fixture.
Existing behavioral Craft regressions cover the unchanged semantics; no paint-
constant mirror test is added. Rebuild and recapture affected/final-hash states.

## F12-02 — Lead capture context mismatch (OPEN)

T03 pins `lead-arc.png` but first final capture used craft-lead-line. The pair
therefore crops the wrong height/state. Capture craft-lead-arc for that row;
verify straight and None as separate supplemental states. Do not change approved
image or call this a product missing-radius defect.

## Evidence boundary

F12-03: actual workflow-sort-menu-a01 opened against exact B05 sort-menu.png.
Actual compact popup sits beside Current context; approved250×159 centered sheet
has Sort heading and Close. Restore these dimensions/header/placement while
retaining QMenu action dispatch and disabled Y capability. Existing three action
identities/ordering and behavior remain unchanged. Final recapture required.

F12-04: Export preview T03 pin selected B06's older488px height, while actual524px
matches the later selected B07 integrated preview (both exact PNGs opened).
Final map must select B07 export-preview, including Craft provenance, rather than
force the earlier B06 geometry. No product layout change for this finding.

The first final candidate passes build, workflow14/14, full CTest288/288 and helper
51/51. Those are real receipts for the pinned hash, not acceptance of the next
layout rebuild. Existing `*-a01` captures are retained. Fonts/equivalent icons
ACCEPTED_COSMETIC. Full fixture/renderer mismatch remains separate from region UI.
