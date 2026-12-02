# GP-01 — Manual Starting point and Overcut / Gap / Seal

2026-11-19, Asia/Bangkok. **MANUAL_START_AND_CLOSURE_CORES_RECORDED_BOUNDED / GP-01_PARTIAL**.
[Card](../behavior-survey/functions/GP-01-starting-point.md) · [73-image/action index](../behavior-survey/GP-01-START-OBSERVATIONS-20261119.json) · [comparison](../../../debug_output/gp01-starting-point-20261119/DERIVED-start-closure-comparison.png) · [QA](../../../debug_output/gp01-starting-point-20261119/START-QA.json).

## Sources and qualifying context

MANUAL §2.3.1 physical/printed34 text/full image opened this run; [M034](../behavior-survey/evidence/E-GP-M034.md), [manifest](../behavior-survey/SOURCE_MANIFEST.md). White point is start; Seal start=end, Gap cuts less, Overcut cuts more. Manual says command-toggle/Esc/right-click exits; only Esc exercised. Batch near/far relative Y=0 remains historical, no new batch trial.

TubeKit2.0.0.53437, exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, SHA256 `608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`. No TubeKit before launch; agent23676/main4589954, correct working directory; closed at end. Pre-existing LaserTubeCam R51 PID22856 untouched. Handles here are historical; fresh inventory required on resume.

Reused [STEP](../../../debug_output/tubekit-b02/fixtures/gp08-square-array-r0-20261119.step), SHA256 `f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`. Auto preview Flat steel Width200→explicit extensionZ→Rectangular80×80/R0/t2/L200. Eight sharp12×20holes/two ends. ProfileON/lead-in/out3mm/nested-holeOFF/outer-wallOFF import fields unchanged; visible lead on target not established. Path starting/SerialON entry, RenderingON→OFF for paths. Top view menu logs **Bottom view**. Picked hole2, part checksOFF, Results empty; no nest/source-sharing probe.

## Manual Starting point — measured relocation

Measurement-only2D before: white marker **(94,40)mm**, native log/endpoint tooltip17, [AX](../../../debug_output/gp01-starting-point-20261119/START-BEFORE-AX.json). Close2D byX, no Complete/Save. Selected2→Starting point19 clears selection→single click opposite edge20 immediately moves marker→Esc21 logs Cancel starting point and **retains edit**. No Confirm form.

Reopened2D22, Measure24: **(106,40)mm**, native log/endpoint tooltip, [AX](../../../debug_output/gp01-starting-point-20261119/START-AFTER-AX.json). Displacement **+12mm in native developed2D X, ΔY0**. The start moves; the rectangle/other7holes/twoends retain visible positions/labels. No exact topology/metadata comparison. Arrow location changes with start; no independently established direction reversal.

Undo26 logs Manual set starting and restores old marker; Redo27 restores chosen marker. Rollbacks screenshot-level, not remeasured coordinates. Picking mode remains until Esc; repeated picks/right-click/toggle/invalid picks untested.

## Closure workflows on that relocated start

Select2→compact closure dropdown under Starting point. Overcut, Gap, Seal entries. No Current/All scope form in these branches.

| Probe | Observed result | Evidence |
|---|---|---|
| Overcut entry | `Overcut size set`,291×303 outer image; one mm field, Confirm/Cancel; entry2mm |31/initialAX|
| Edit5→Cancel | No Overcut log or mutation; reopen2mm |32–34|
| Overcut5 Confirm | Form closes, Overcut logged; white start retained/red marker beyond start |35–36|
| Overcut2 restoration | Red point visibly closer than5; Confirm thenUndo returns Seal |60–63|
| Gap entry | `Gap size`,301×311; one mm field, Confirm/Cancel; entry2mm |45/initialAX|
| Gap5 after Overcut5 | Replaces closure state: red marker gone, approach-side green segment missing |46–48|
| Seal after Gap5 | Immediate menu commit, no numeric form; gap closes/start retained |53–55|
| UndoSeal / RedoSeal | Gap appearance / Seal appearance restored |56–57|

2mm entries are **session values, not proven factory defaults**. Confirmed5 retained on reopen60/65 across mode changes; no disk persistence proof. Both2mm values submitted at cleanup then geometry undone. PostUndo form values and next-launch memory untested. Positive2/5 accepted; zero/negative/empty/large/range/equality OPEN. Gap editedCancel untested; OvercutCancel does not prove it.

Main Measure start is **(14,40,−40)mm**, U−180°, after both Overcut and Gap. This frame differs from developed2D(106,40); no global mapping inferred.

- **Gap5:** end(14,45,−40), Interval**5mm**, Δ(0,+5,0),51/[AX](../../../debug_output/gp01-starting-point-20261119/GAP-MEASURE-AX.json). Missing segment on approach side, consistent with manual.
- **Overcut5:** red marker opposite side to Gap end. Cursor probe near red returns(14,34.6516,−40), Interval5.3484mm,41/[AX](../../../debug_output/gp01-starting-point-20261119/OVERCUT-MEASURE-AX.json). **Not verified endpoint-snapped:** neither exact5mm metrology nor evidence of producer error. Precise endpoint/path length OPEN.
- 2D37 displays original closed hole/start without red marker; main38 retains red. Measurement-only2D is not process rollback evidence.
- Seal visibly restores closure. Coincident start/end is manual intent plus visual agreement, no independent numeric coincidence or cut-path export here.

Other contours unchanged at screenshot level; no new group/Result. Lead/layer/microjoint/vector preservation, total cutting length, corner crossing, curved/seam geometry OPEN.

## Capture, recovery and process accounting

Run `debug_output/gp01-starting-point-20261119/`: **73 actual app PNGs +1derived**, all opened; full manual34 opened. **67fallback receipts:**56click/8popup-click/2Escape/1filename;63after-images/4sent-click aftercapture errors. Existing exact-app helper unchanged. No input replay:

1. Source12 opened `2D editing`; expected title `2D edit` was wrong. Fresh native list; capture14 refused occlusion; exact returned2D activated→15. No13/14images.
2. Source29 opened `Overcut size set`; main capture occluded→fresh31 form.
3. Source43 opened `Gap size`; main capture occluded→fresh45 form.
4. Source78Yes inserted2/2; app exited/no79image, fresh windows/process verify exit.

Capture01 found startup not ready/no image/input. Native capture **UNVERIFIED inherited from GP-04's3timeouts/one reset**; zero native capture attempts/resets this run. Native list/AX/5set_value/one2D activation/AltF4 worked. Authorized Pillow/guarded helper retains exact-app/PID/HWND/hash/foreground/hit/freshness/held-key/one-attempt checks. Main1382×744 clipped;2D1188×732; monitor/DPI/DPR/client geometry unmeasured. No native-capture or visual-fidelity parity claim. Capture-only close-modal adapter reuses unchanged helper with exact native-listed identity; historical pins must not be replayed.

Final log: Manual1command/2Undos/1Redo; Overcut2Confirms/2Undos; Gap2Confirms/2Undos; Seal1command/2Undos/1Redo;1ImportUndo. Own edits/import undone→empty73; original start visually restored72. Rendering checked in reopened Display76, matching entry; Path starting/Serial checked. NormalAltF4→78 `Confirm to close?` only→Yes. [Windows after](../../../debug_output/gp01-starting-point-20261119/WINDOWS-AFTER.json)[] and [process inventory](../../../debug_output/gp01-starting-point-20261119/PROCESSES-AFTER.json) confirm23676gone/noTubeKit/DRAW, R51 retained. No Save/Export/file deletion/user-data discard. Earlier unsavedR0/R5 lost in22932crash remain unrestored.

## Boundary and next question

Four requested cores recorded bounded, **full GP-01 PARTIAL**. OPEN: measured batch near/far/priorities/avoidance; repeated/invalid picks/other exits; precise Overcut endpoint/path and Seal coincidence; GapCancel/validation; corner/curved/seam/open/cutoff; multiselect/all/checked/nest/source-sharing; process/Clear/cache/provenance/SaveOpen.

**Next proposed GP-02 — lead geometry/outside-plate/check lead**, per M2. Preserve all GP/PC residuals. No Qt/producer/helper behavior/SDK/build/production tests/OCCTPoC/approval upgrade. Evidence QA verifies files/hashes/links/receipts/log consistency, not geometry or engine acceptance.
