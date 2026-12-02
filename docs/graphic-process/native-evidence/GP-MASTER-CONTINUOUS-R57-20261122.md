# GP master continuous R57 — Near start on corner-crossing hole

22-Nov-2026. **RECORDED_BOUNDED / avoidance construction still OPEN.**
Raw: `debug_output/gp-master-continuous-r57-20261122/`. PID30412 reused;
main HWND17238856. Scoped Pillow/guarded inputs, native AX value entry;
native capture inherited UNVERIFIED. Manual34 text/full image read/openedR56.

SourceC/F04 `gp06-corner-manual-r0-20261119`, 80×80/R0/t2/L200. Full view003,
supporting native R corner adjust3 committed007; hole2 alone selected008.
This hole crosses the tube corner; flat hole3 and ends are visible controls.
Question/hypothesis recorded before input in HYPOTHESIS.md.

010 reopened Batch form confirms R56 baseline memory. Selected/accuracy0.1,
cutoffOFF/holeON, Near criterionON/othersOFF. Avoid verticesOFF011 and
Corner avoidanceOFF012. Confirm013 relocates start2. Native Measure015 at its
white marker reads **(25,70,-40), U-axis−180°**, on the planar face. Escape016.
Reselect only hole2 in017; reopen019; toggle only Corner avoidanceON020;
Confirm021 leaves its apparent marker at the same planar vertex. This ON
outcome is a visual no-displacement observation; it was not independently
re-measured. Do not call the selected point a point on the tube R-corner.
Flat hole3/end markers remain visibly unchanged.

Undo022 restores original hole2 start; actual PNG log says Undo Batch, next
hover tooltip says R corner adjust. Thus two Near submissions retained only
one Batch unit; no second retained unit was observed for the ON no-displacement
submission. Undo023 removes supporting R3; header R0, original marker restored.
Restore Avoid verticesON026, Confirm027 with no selected contour preserves
visible original geometry. Batch memory otherwise matches010. No modal,
Results empty, own geometry/process edits0; older import protected DO_NOT_RUN.

**Transport limitation:** fresh AX incorrectly reported Undo Add from file while
R3 and the Batch edit were still active. Therefore AX Undo captions cannot
establish own-depth0 here; the actual owned Undo sequence, fresh PNG logs,
hover tooltip and restored R0 geometry establish the boundary. This also
qualifies the AX-caption-only observation in R56 as supporting, not decisive.

This is a different eligibility probe from R56 (hole instead of end, active
Near criterion instead of no criteria). It still does not isolate the Corner
avoidance construction: OFF already chooses a flat point. Keep the general
behavior gap OPEN; no equivalent probe is queued without a new discriminator.

All027 app PNGs individually viewed in this continuation. No Save/Export/newCAD/
product/helper/algorithm/approved/security changes or product builds/tests.
TubeKit30412 retained for next independent queue case. Comp0/extendedON restored;
Nest402+600/count1 memory pending6000/count999 before final exit. Next finite
question W21: qualify TubeKit-authored D with two straight parallel strokes,
measure exact native references, compare perpendicular/oblique Bridge gesture;
do not infer distance from screen pixels or sweep the old curved O threshold.
