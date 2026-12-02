# R151 — high-value residual survey: asymmetric Flycut Segment

23-Nov-2026. **COMPLETED_BOUNDED_WITH_RESIDUALS; full GP PARTIAL; Qt UNCHANGED.** Continues the [high-value plan](../plans/2026-11-23-gp-high-value-survey-r01.md) under masterR02 after the original focus finished. This is native behavior research, not LaserTubeCam implementation or a recovered Flycut algorithm.

R151 đo độc lập fixture Arc/Square có bốn hàng cách nhau40/50/55mm. SegmentOFF→một nhóm8;65→4+4;54.5→4+2+2;55→4+4, với membership theo từng hàng và Undo riêng. Kết quả phân biệt reset từ hàng còn lại với fixed bins/adjacent-gap và full-shape envelope đã dự đoán. Điểm đại diện hình học chính xác vẫn OPEN vì mỗi family dùng các lỗ cùng kích thước. H1 native capture vẫn timeout sau hai lần thử và một reset/fresh retry; không tạo lại invalid Lead. H2 đã đóng bounded, không replay.

Register444:304 RECORDED_BOUNDED/91 inherited/22 OPEN/8 BLOCKED/6 N/A/13 DEFERRED; all115 R02 baseline IDs retained. No whole-row closure in R151. Full GP PARTIAL; master EXECUTING;18/36 W packages DONE_BOUNDED; Qt UNCHANGED.

## Source and runtime

MANUAL physical/printed37/45/46 text and full PNGs were read/opened in this run: Check lead invalid-red, Flycut Segment purpose, and Move X/Y. PDF [TubeKit.pdf](../../raytools/TubeKit.pdf), SHA25625c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8. Edition/build correspondence UNKNOWN. Manual45 says Segment limits long axial travel; it does not specify an anchor formula. No new manual claims were inferred from command names.

Exact existing app: C:/RayToolSoftWare/TubeKit/TubeKit.exe, PID18940, main16779300; no new TubeKit instance. Authorized guarded Pillow, native AX/set_value/keys and fresh exact-window inventory were used. Native capture remained UNVERIFIED. Raw [run](../../../debug_output/gp-high-value-residual-r151-20261123/), [predictions](../../../debug_output/gp-high-value-residual-r151-20261123/HYPOTHESES.md), [Arc results](../../../debug_output/gp-high-value-residual-r151-20261123/ARC-RESULT.json), [Square results](../../../debug_output/gp-high-value-residual-r151-20261123/SQUARE-RESULT.json), [owned ledger](../../../debug_output/gp-high-value-residual-r151-20261123/OWN-EDITS.json), [QA](../../../debug_output/gp-high-value-residual-r151-20261123/DOC-EVIDENCE-QA.json).

## Prerequisite correction: Move does not supply the tested base geometry

On original Arc source, owned Move X0/Y10 shifted row3 and X0/Y30 shifted row4; native2D measured markerY124.0003→184.0003, distance60mm (019/020). A no-selection Flycut call failed requirements and was cancelled without blind Undo. With all8 holes selected, SegmentOFF/Max200/.001/X/SurfaceOFF succeeded032, but output positions visually reverted to the original equal-pitch arrangement. Output coordinates were not remeasured. Thus this case cannot qualify an asymmetric source for Segment; it is not a general Move/Flycut composition rule. UndoFlycut033→UndoMoveRow4 034→UndoMoveRow3 035 restored the protected boundary.

Before creating/importing new fixtures, HYPOTHESES.md recorded a finite master-scope adaptation. Existing qualified DRAW Tcl primitives created new STEP files, changing only axial centers to40/80/130/185mm. These are diagnostic input solids, not a CAM producer. Source [Tcl](../../../debug_output/gp-high-value-residual-r151-20261123/create-fixtures.tcl) and [log](../../../debug_output/gp-high-value-residual-r151-20261123/fixture-log.txt). Both WriteStep operations completed; startup logged the inherited tcl_findLibrary warning. The foreach loop suppressed checkshape/vprops text, so the log does not establish explicit checkshape PASS. Native qualification is below.

## Independent native qualification

Both fixtures: hollow rectangular80×80/R0/t2/L200mm, two columns at sourceX±20, four rows at sourceZ40/80/130/185. Arc holesØ12; Square sharp12×20. Native source headers confirmed dimensions/eight holes/two ends. Explicit import orientationZ was selected; source STEP axes are not assumed equal to native unfolded axes.

|Family|Native unfolded reference coordinates, mm|Actual endpoint-snap evidence|
|---|---|---|
|Arc|X99.9429; Y34.0003/74.0003/124.0003/179.0003|050/051 first→third90;058/059 last→second105; first picks Endpoint|
|Square|X134; Y40/80/130/185|104/105 first→third90;107/108 last→second105; first picks Endpoint|

Bottom view rows1→4 increase upward. Original hole labels identify pairs2/3,4/5,6/7,8/9; these labels are not stable identities after producer renumbering. All-hole selection excludes both end contours. Header text obscures some upper sublabels; only visible connections, group IDs and end serials support grouping. No pixel-to-mm conversion or generated-connector metrology is used.

New fixture paths: [Arc STEP](../../../debug_output/tubekit-b02/fixtures/gp08-arc-asymmetric-r151-20261123.step), [Square STEP](../../../debug_output/tubekit-b02/fixtures/gp08-square-asymmetric-r151-20261123.step). ImportArc045 had inputSENT but failed after-capture; fresh047 verified the actual source without replay. A filename WM_SETTEXT timeout was resolved through observed native file-list navigation, not replayed typing.

## Predictions recorded before trials

For Segment65, reset from first remaining row predicts {1,2}/{3,4}=4+4; fixed bins anchored at row1 predicts {1,2}/{3}/{4}=4+2+2; adjacent-gap-only predicts one8. Final-pair center/reference separation55, but complete axial envelope67 for circles and75 for rectangles, both greater than65. These are competing proposed models, not OEM algorithm facts.

After65,54.5 predicts4+2+2 for a55mm reference span; the final55 trial tests displayed equality. The substitution55 for optional55.5 was written before input. Each family has exactly one OFF positive control and three ON discovery trials; a fifth positive sentinel restores recipe memory. Arc result is not substituted for Square evidence.

## Actual results and separate Undo

All eight holes, X sort, SurfaceOFF. ArcMax200/accuracy0.001; SquareDeviation1. Every positive output below was individually undone before the next trial.

|Segment, mm|Arc output / Undo|Square output / Undo|Row membership|
|---|---|---|---|
|OFF|067 /068|122 /123|One group2: rows1–4, eight holes; end3|
|65|073 /074|134 /135|Group2 rows1+2; group3 rows3+4;4+4; end4|
|54.5|078 /079|139 /140|Group2 rows1+2; group3 row3; group4 row4;4+2+2; end5|
|55|083 /084|144 /145|Group2 rows1+2; group3 rows3+4;4+4; end4|

OBSERVED: final short groups are retained at54.5; they are not dropped or forced to merge. At displayed55, the final pair rejoins. INFERRED_BOUNDED: this separates the predefined reset model from fixed anchored bins, adjacent-gap-only and hard complete-contour-envelope models in these fixtures, complementing the earlier selected-subset and translated-array evidence.

OPEN: all holes within each family are the same size. Center/start/min/max references with a constant offset have identical pairwise spans, so these trials cannot identify the exact per-shape representative. They also cannot establish universal float tolerance, every traversal order or internal grouping implementation. Both aggregate register IDs remain OPEN with narrower residuals; grouping/boundary/remainder evidence is retained, not discarded.

## Check lead residual route

H1 manual20→6 correction and valid recheck with control retained are inherited from the original focus. R148 matched deselected before/afterCancel and HighlightOFF already ruled out a persistent distinct invalid-red in that tested state. The remaining discriminator is an image of the invalid viewport while the modal stays open, or a supported nonmodal invalid state.

Before recreating invalidLead, native main capture timed out, timed out once more, then timed out after one node runtime reset/fresh inventory. [Exact record](../../../debug_output/gp-high-value-residual-r151-20261123/NATIVE-CAPTURE.json). Pillow main capture refuses an occluded target; the helper was not modified or weakened. No invalidLead setup/Check/afterCancel replay was performed. H1 stays OPEN with this concrete image-route blocker; manual red is not relabeled observed.

## Rollback, final application and scope

Fifteen known positive units reconcile separately: two Move+one initial ArcFlycut; one diagnosticArc import+four discovery Flycuts+one restore sentinel; one diagnosticSquare import+four discovery Flycuts+one restore sentinel. All UNDONE. Each importUndo is executed only after its owned producers return to0; next olderRcorner is the stop boundary, never undone.

Arc restore090/Undo091/reopen093/Cancel094 then importUndo095. Square restore152/Undo153/reopen155/Cancel156 then importUndo157. Move162 reads X0/Y0; Cancel163, blank-deselect164; no Move sentinel. No Cancel/failed call is automatically counted as an undo unit. Receipts with SENT and failed after-capture are reobserved without replay.

R151/164: original Arc gp08-arc-array-r0-20261119 active/80×80/R0/t2/L200/eight circles/two ends/no selection/modal/pick/owned process; Arc4/4, Square2/6, source checksOFF. Only two original Results402/600 locked/unchecked/Count1/two placements/remnant0/198. All15 owned units individually undone; both diagnostic imports removed by their owned Undo; Arc200/.001/X/OFF60/SurfaceON reopened093; Square.1/X/OFF60/SurfaceON reopened155; Move0/0 reopened162/Cancel163. Preexisting unsavedTubeKit18940/main16779300 retained for data preservation and ongoing survey. Window[23,-12,1387,714], guardedPillow1364×726; native capture/client/DPI/monitorUNVERIFIED. LowerRcorner/failedBridge/failedConner/DrawAngle/negative/import historyDO_NOT_UNDO; inheritedLine+arc/outLine/ProfileON obligations remain. No Save/Export/Delete/launch/kill/product/helper/algorithm/approved/security change or productbuild/test.

## Evidence QA and milestone

All153 actual R151 PNGs were opened during this run:107 before the resumed115 cursor,46 in its continuation. The accidental new preflight in the prior R150 raw directory is preserved and disclosed in HYPOTHESES; no existing PNG was overwritten. Missing after-frame filenames are not counted as images. Research QA checks PNG/sidecar hashes,135 receipts, ledger paths, JSON/local links, register444 and all115 retained baseline IDs. Hash integrity is separate from visual/geometry evidence. No product build/test was run because product/helper code was unchanged.

High-value supplement ends with bounded grouping/boundary/remainder evidence and three exact residuals: Arc representative, Square representative, and Check-lead modal-time color image. Do not repeat these identical-size spacing trials or post-Cancel color controls. New Segment evidence requires differently sized but natively eligible holes whose certified reference predictions diverge; H1 requires a supported modal-time image/nonmodal error route. Other27 behavior gates remain in the master queue; GP01 accuracy is the next independent master fixture question. No product implementation authorized by this research.

Verification result: research QA PASS,153 PNGs/135 receipts/15 owned units undone/115 baseline IDs retained/86 active local links,0 failures. First verifier pass created its own receipt after reporting that receipt path absent; the next pass verified the generated file and passed. No screenshot bytes or closure thresholds were changed.
