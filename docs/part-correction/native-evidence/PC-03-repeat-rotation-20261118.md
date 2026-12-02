# PC-03 — repeated Re-rotate and Undo/Redo

2026-11-18. **RECORDED_BOUNDED**. Same pentagonal STEP as the earlier card;
SHA25632A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187.
Manual52 text/full image reopened; native dialog tips inspected.

Profile ON / explicit X45 accepted Free-shaped80×45; native46 adds thickness
1.273 / length200. Current Part, no checks/selected contour. Fresh dialog48
Angle0 / Total0. Set Angle30 at49, Clockwise50 stages Total30; no edge pick.

| Native action | Current section / displayed Width×Height mm | Evidence |
|---|---|---|
| Import | tube1 /80×45 |46|
| Confirm Total30 | tube3 /70.05×57.971 |51|
| Re-rotate once | tube5 /57.971×70.05 |53|
| Re-rotate again | tube7 /45×80 |55|
| Reopen Rotate | tube7 selected, Angle0 / Total0; current outline retained |57|
| Cancel | tube7 retained |58|
| One Undo | tube5 /57.971×70.05 |59|
| One Redo | tube7 /45×80 |60|
| Cleanup Undo | tube5 → tube3 → tube1 |61–63|
| Undo import | two originals R0/R5; R5 current |64|

**OBSERVED:** Re-rotate is a repeatable immediate document mutation, not just
reopening a form or a one-time toggle. Each invocation logs Rotate section;
one Undo/Redo reverses/reapplies its visible state. Length200/thickness1.273
remain displayed. Fresh dialog fields reset0; they are not cumulative history.

**INFERRED:** the sequence is consistent with repeating the committed30°
increment (30→60→90). Exact sign/frame/rotation origin and state-storage policy
are not measured. This test does not distinguish total-angle reuse from
additional-angle reuse because both were30 at commit. Arbitrary edge correction
plus additional angle, Cancel changing stored increment and disk persistence
remain OPEN. No recovered proprietary algorithm or producer claim.

All images42–64 in [raw sequence](../../../debug_output/pc-sequential-closure-20261118/)
opened; no missing/unknown input in this PC-03 slice. Each mutation/reversal is
identified in log. No Undo beyond import. No Save/Export/source/build/test/Qt
QA/hardware or GUI launch/close. User-owned TubeKit retained. Native capture
UNVERIFIED; existing guarded fallback/native numeric entry used.
