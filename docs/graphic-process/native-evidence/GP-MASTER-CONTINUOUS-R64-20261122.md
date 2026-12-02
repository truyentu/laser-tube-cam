# GP master continuous R64 — Grid count and Offset bounds

22-Nov-2026. **RECORDED_BOUNDED / W25/W26/W27.** Full survey PARTIAL;
Qt UNCHANGED. Raw `debug_output/gp-master-continuous-r64-20261122/`.
PNG001–034 each opened/inspected. No Save/Export/newprocess/product/helper/
algorithm/approved/security changes or product builds/tests.

## Fixture and view qualification

Same responsive TubeKit PID18940/main16779300 and imported R59 80×80/R0/t2/
L200 tube as R60–R63. One own import active, process/text0 at entry. Original
flat20×40 hole3, corner hole2, imported bridgedD4, end controls; Results empty,
checksOFF. Manual43 intent inherited from text/full-page reopening in R63.

001 Right view has flat3 edge-on. View menu002/one pick003 gives a face-on flat
rectangle3 distinct from corner2. Navigation discrepancy recorded: intended
menu row visually labeled Top view, but resulting native log says Bottom view.
Use the actual face-on geometry/axes in003 as context; no inferred view-name
or coordinate transform contract from this discrepancy. Select only flat3 in004.
Entry Grid006 Offset hole3mm/X1/Y0, session memory rather than factory defaults.

## Native bounds and output

| Probe | Result / frames |
|---|---|
| Positive X1/Y0/Offset3 |Confirm007 creates one cyan axial projected line, marker3 moves to lower boundary. Undo008 removes line/restores right-mid marker. |
| X count−1 |010 editable−1.; Tab011 readback0. |
| Y count−1 |012 editable−1.; Tab013 readback0; both fields visibly0 before Confirm. |
| Both0 Confirm |014 creates one cyan line in same orientation as X1/Y0 control, changes marker; no warning/Cancel. Reopen015 shows **X1/Y0**, not0/0. Cancel016, Undo017 removes line and restores marker. |
| X0/Y1 discriminator |019 setsX0,020 setsY1. Confirm021 creates one transverse projected line. Reopen022 retains0/1, proving X can remain0 when Y1 in this tested context. |
| Offset−1 on existing X0/Y1 recipe |023 editable−1.; Tab024 clamps0mm, counts0/1 retained. Confirm025 keeps one transverse line; its exact length is unmeasured. |
| Changed-offset history |Undo026 returns previous Grid state (next Undo still Grid); Undo027 removes original X0/Y1 line/restores clean flat3. Actual logs distinguish two retained Grid units, not an accumulated second visible line. |
| Restore entry settings |028 reopensOffset0/X0/Y1 after both geometry Undos. Restore Offset3/X1/Y0 in029–031, Confirm032, Undo033; Esc034 unselects. Form memory restored through Confirm, geometry restore unit undone. |

OBSERVED: tested negative counts and Offset clamp0 on blur. Both-counts-zero
can be displayed, but Confirm normalizes the observed operation/readback to
X1/Y0 and creates one line with its own Undo unit. X0/Y1 remains0/1 and makes
the other line orientation. This distinguishes joint-zero handling from a
universal minimumX1. Do not extrapolate a general numeric range, fractional
rounding or all-context validation rule. No extreme count sweep.

Offset0 reapply is accepted and has a separate Undo unit. One visible line is
retained, then previous recipe and clean geometry are reached by two Undos.
Exact endpoints/offset length/metadata replace-versus-rebuild internals remain
OPEN. These checks do not use pixels as native millimeter measurements.

## Boundary

034: face-on flat3/corner2/end controls visible, D4 edge-on in this view;
Results empty/no modal/no selection/no cyan. Ownimport1/process0/text0;
next Undo:Add from file known and deliberately retained. Bridge10/1 restoredR62;
ConnerDouble/Offset3/distance5 restoredR63; GridOffset3/X1/Y0 restored here.
Final fresh native inventory has only main TubeKit window; exact PID18940 is
Responding=true. No launch/close in R63/R64. Agent-created process kept for
continuous master survey. Nativecapture inheritedUNVERIFIED; scopedPillow/
guarded inputs/nativeAX usable; client/DPI/monitor unverified. FreeC≈2.88GB.

Next reconcile R63/R64 plus inherited R55 R-corner eligibility and R11/R53
Cutoff process controls. Then choose missing qualified family-specific scope/
history case, preserving full survey PARTIAL and broad gates in the register.
