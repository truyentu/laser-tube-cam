# GP continuous R147 — Arc start markers and Max interval

23-Nov-2026. **RECORDED_BOUNDED; exact interval contract OPEN; full survey PARTIAL; Qt UNCHANGED.**

## Scope and sources

Continues the authorized GP master survey after R146. The final-placement deletion reply was already consumed by R145/014 and reconciled in R146; no second deletion was performed here.

Raw evidence: [R147](../../../debug_output/gp-master-continuous-r147-20261123/). Frames001–024 and the hypothesis were inherited ahead of the R146 documentation cursor. This continuation starts at025, not at a repeated import or producer.

MANUAL: physical/printed44–45 text read; full45 PNG reopened here. Earlier continuation records opening both full pages. Manual45 says the distance between circle starting points must be smaller than Max interval and recommends setting Max slightly larger. This does not identify which native points/tolerance the command actually uses. PDF SHA256 remains `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`; edition/build correspondence UNKNOWN.

Existing original `gp08-arc-array-r0-20261119`: native rectangular80×80/R0/t2/L200, eight circular holes, two ends. [Fixture definition](../fixtures/GP-08-arc-array-r0.md). No new fixture/import/Save/Export. Same responsive TubeKit PID18940/main16779300/exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`; main rect[23,-12,1387,714], Pillow1364×726. Temporary2D editor040–043 belongs to that process; closed normally044. Client/DPI/monitor and native screenshot capture remain UNVERIFIED. Main AX history is stale; actual PNG logs and owned-edit accounting are used.

## Original start-marker metrology

Native2D Measure, not screen-pixel conversion:

| Frames | Native values in the displayed unfolded2D frame, mm | Evidence limit |
|---|---|---|
|010–011|First marker(99.9429,34.0003), adjacent axial marker(99.9429,74.0003); Length40, ΔX0, ΔY40|First pick visibly labeled `endpoint`; final measurement log records the second point. Both are original white path markers.|
|013–014|Same first marker(99.9429,34.0003), other marker(139.9429,34.0003); Length40, ΔX40, ΔY0|First pick visibly labeled `endpoint`. Displayed precision does not establish hidden kernel precision.|

Frames015–018 return to main and select only original holes2/3, the lower transverse pair corresponding to the second measurement. Remaining six circles and ends are controls.025 fresh resume matches024 SHA256 and verifies that no Flycut remains from the inherited first trial.

## Pair-only interval trials

All trials use Fitting accuracy0.001, X direction, SegmentOFF/remembered60, SurfaceOFF. Max is the only changed numeric input. Each successful result joins precisely that pair into cyan group2, leaving six separate circles, with far-end serial10→9. Each Undo restores eight separate circles/end10 and logs `Undo: Arc flycut`.

| Max, mm | Input/result frames | Undo | Outcome |
|---|---|---|---|
|39.999|022/023, inherited|024, inherited|Pair grouped; reopened here as inherited control.|
|40|028/029|030|Pair grouped;032 independently reopens Max40.|
|40.001|033/034|035|Pair grouped;037 independently reopens Max40.001.|
|39.9|038/039|045|Pair grouped;047 independently reopens Max39.9.|

**OBSERVED:** these Max values all join the measured40mm original-marker pair in this context. Original-marker distance and the threshold used internally cannot simply be treated as the same exact metric. These successes do not distinguish `<` from `<=`, determine an effective threshold, or establish a universal tolerance. W10's prior Max1/30 no-match and39.9/39.999 all-hole membership brackets remain separate contexts, not repeated or promoted to a pair-specific comparator here.

## Generated connection metrology — qualified limit

039's live group opens in native2D040. Measure041 and apparent connection picks042/043 report(100.2115,45.8414)→(139.6564,45.8414), Length39.4449, ΔY0. Neither pick exposes an `endpoint` snap label. Therefore **39.4449 is a free/curve-point sample, not a certified connection length or the command's effective interval**. No threshold sweep is based on that number. Close2D044 retains the Flycut; one ownedUndo045 removes it. No geometry edits were committed by Measure.

Exact remaining question for `GP-08-ARC-INTERVAL`: identify the actual command reference points or a supported generated-process property/snap route, then bracket that metric and test equality. Original start-marker measurement is now available; repeating nominal40 sweeps or arbitrary generated-line picks cannot close this gate. Internal algorithm recovery remains outside this survey.

## Restoration, history and final state

Original020 recipe is Max200, accuracy0.001, X, SegmentOFF60, SurfaceON. Restoration048/049 sets precisely that recipe; Confirm050 creates one positive pair sentinel, ownedUndo051 removes only that sentinel. Reopened053 verifies200/0.001/X/OFF60/SurfaceON; Cancel054. Blank-canvas055 deselects the pair.

Five R147 Flycut producer units total: inherited023, new029/034/039, restoration050. Independently undone024/030/035/045/051. **All counted R147 process units0.** No Undo crosses the R146 boundary. Protected lower Rcorner/failedBridge/R136failedConner/DrawAngle/R130negative/import history remains DO_NOT_UNDO. Earlier Line+arc/outLine/ProfileON memories remain outstanding; they were not changed or newly verified in this slice.

Final055: originalArc active, eight separate circles/two ends, no selection/modal/Measure/Flycut; sourceArc4/4/unchecked. SourceSquare2/6/unchecked. Older Results402/600 remain locked/unchecked/Count1/two placements, with prior remnant0/198. Final inventory returns only main TubeKit window for this executable. No process launched/killed/closed; main kept for ongoing authorized survey with its retained unsaved workspace. Temporary2D window was closed normally.

## Coverage and verification

No register row or whole package is closed by these trials. Counts stay444 total:302 RECORDED_BOUNDED,91 CLOSED_BY_EXISTING_EVIDENCE,24 OPEN,8 BLOCKED_EVIDENCE,6 NOT_APPLICABLE_JUSTIFIED,13 DEFERRED_ENGINEERING.17/36 packages DONE_BOUNDED;115 baseline residual IDs retained.

All new PNGs025–055 individually opened. Inherited010/011/013/014/018/020/021/023/024 reopened here; other inherited image viewing belongs to the preceding continuation. Sidecar/action/hash checks and document reconciliation are recorded in [evidence QA](../../../debug_output/gp-master-continuous-r147-20261123/DOC-EVIDENCE-QA.json). These are research/evidence checks; no product/helper code, algorithms, approved snapshots, security settings, builds or product tests changed/run.

Next in the same master queue: an actually discriminating Arc/Square Surface or Segment fixture with native-qualified membership references; independent Bridge/Clear/Batch-accuracy/placement-transform gates remain available. Do not repeat the two prior inconclusive Surface fixtures. GP11 repeated-X/nextNest-after-positiveDelete still need a newly prepared exact target/action-time authorization; the consumed final-placement reply is not a repeat-delete authorization.
