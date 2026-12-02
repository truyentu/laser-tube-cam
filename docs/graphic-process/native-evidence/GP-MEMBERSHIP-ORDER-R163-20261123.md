# GP R163 — native face membership and multi-group order

23-Nov-2026, Asia/Bangkok. **ASSESSED_WITH_RESIDUALS; research only; Qt unchanged.** User requested native selection by face on existing fixtures, followed by Surface ON/OFF comparison of order across multiple Flycut groups. No geometry fixture was generated. No new coverage row is closed.

## Sources and observation boundary

- R162 [source synthesis](../source-research/SURFACE-R162/synthesis/SURFACE-DEFINITION.md) and [manual evidence](../source-research/SURFACE-R162/evidence/E-SURFACE-001.md): physical/printed72, text and full-page image reopened in this continuation. Manual describes Sort by face; the historical release connects by-face Flycut with sorting. This is context, not a current-build algorithm contract.
- Existing [two-face fixture](../fixtures/GP-08-two-faces-and-square-r0.md), `gp08-arc-two-faces-r0-20261119.step`, reused through a temporary task import. Native header: rectangular80×80/R0/t2/L200,16 holes/two ends. Input IDs below belong to this import, not persistent global identifiers.
- Raw evidence: [R163 folder](../../../debug_output/gp-membership-order-r163-20261123/). Predicted alternatives were recorded before Confirm in [HYPOTHESES](../../../debug_output/gp-membership-order-r163-20261123/HYPOTHESES.md): changed group order, changed partition, or successful null. Full GP remains PARTIAL;444 questions/25 exact residuals unchanged.
- Current continuation resumes after045. All40 newly captured PNGs046–086, excluding absent053, were opened. Five earlier R163 PNGs029/031/035/037/041 were reopened. Other inherited images are hash-audited, not claimed freshly visually reviewed.

## OBSERVED — selector membership

The earlier R163 selector actions and the reopened images qualify these native predicates on the existing two-face source. Bottom and Right were cleared between probes; Up/Left did not add a visible selection.

|Native selector|Input contour IDs|Evidence|
|---|---|---|
|Up|none|[029](../../../debug_output/gp-membership-order-r163-20261123/029-twoface-up-membership.png)|
|Bottom|4,5,6,7,12,13,14,15|[031](../../../debug_output/gp-membership-order-r163-20261123/031-twoface-bottom-membership.png)|
|Left|none|[035](../../../debug_output/gp-membership-order-r163-20261123/035-twoface-left-membership.png)|
|Right|2,3,8,9,10,11,16,17|[037](../../../debug_output/gp-membership-order-r163-20261123/037-twoface-right-membership.png)|

[Unfold041](../../../debug_output/gp-membership-order-r163-20261123/041-twoface-unfold-qualified.png) maps Right to columns near unfolded U20/60 and Bottom to U100/140; rows lie near Y40/80/120/160. These are ruler-region readings, not new exact coordinate metrology. A native selector predicate is now observed; equivalence to the internal Flycut classifier and an actual FaceId property remain OPEN.

## OBSERVED — controlled Arc contrast

Fixed settings: fitting accuracy0.001mm, Max interval200mm, Y direction, Segment ON60mm. All16 holes selected, end contours excluded. Surface ON [051](../../../debug_output/gp-membership-order-r163-20261123/051-arc-Y-segment60-ON.png) then Confirm052; its own unit Undo057. Selection was explicitly reset and holes reselected066 before Surface OFF [069](../../../debug_output/gp-membership-order-r163-20261123/069-Y60-SurfaceOFF.png), Confirm070; its own unit Undo074.

Both commands succeeded:16 holes became four groups of four; two end contours remained, giving six displayed objects. Native2D views were inspected through ordinary editor entry and exited with Complete→Cancel, without saving editor changes.

|Displayed group serial / order|Native face predicate|Original input IDs, ON and OFF|Axial ruler regions|
|---|---|---|---|
|2|Bottom|4,5,6,7|rows near40/80|
|3|Bottom|12,13,14,15|rows near120/160|
|4|Right|2,3,8,9|rows near40/80|
|5|Right|10,11,16,17|rows near120/160|

Compare [ON 2D054](../../../debug_output/gp-membership-order-r163-20261123/054-arc-Y60-ON-unfold-fresh.png) against [OFF 2D071](../../../debug_output/gp-membership-order-r163-20261123/071-Y60-OFF-unfold.png), and [ON main052](../../../debug_output/gp-membership-order-r163-20261123/052-arc-Y60-ON-result.png) against [OFF main070](../../../debug_output/gp-membership-order-r163-20261123/070-Y60-SurfaceOFF-result.png).

**Bounded result:** group membership, group serial order, start markers and displayed within-group route directions are the same. Both show Bottom-low→Bottom-high→Right-low→Right-high, rather than the competing longitudinal interleave Bottom-low→Right-low→Bottom-high→Right-high. This compares order as displayed by TubeKit; simulation timing, exported toolpath order and machine execution were not tested. Screenshots are not claimed byte-identical.

The checkbox did not distinguish these alternatives in this successful case. This does not establish that Surface is ineffective, that the classifier equals the plane selector, or that all profiles have the same rule. Square Surface was not newly run in R163. The optional X/Segment contrast was not run: no additional distinct prediction was qualified after this null.

## Recovery and rollback

- Earlier filename action019 timed out;024 was refused before input for foreground. A matching two-face import was nevertheless observed027 in filename/header/log/history; its exact triggering mechanism remains UNKNOWN. No replay or extra import was inferred. That one established task import was undone085.
- Earlier039 and current052 receipts report after-capture occlusion because the click opened **2D editing** while capture still targeted main. Input was sent. Fresh window inventory selected the returned editor and capture041/054 verified it; the entry click was not replayed. No app/security/helper change was used.
- After Undo057, a repeated Select all hole request059 left white dotted rendering. It was not treated as a fresh proven magenta selection. A viewport probe062 selected the whole part, Deselect064 cleared it, and Select all hole066 visibly selected only16 holes. No producer was invoked during this selection recovery.
- Four established task history units total: temporary import027→Undo085; Arc ON052→Undo057; Arc OFF070→Undo074; recipe-restoration sentinel080→Undo081. Own retained depth0. Protected next history item **R corner adjust** was visible after085 and was not undone; earlier failedBridge/failedConner/DrawAngle/negative/import history remains protected.
- Arc recipe separately restored using sentinel080 and native readback [083](../../../debug_output/gp-membership-order-r163-20261123/083-baseline-restored-readback.png): accuracy0.001/Max200/X/Segment OFF60/Surface ON; Cancel084. Square/Batch/Bridge unchanged; inherited Lead/Profile obligations are not cleared by this run.

## Final state and remaining gates

[Final086](../../../debug_output/gp-membership-order-r163-20261123/086-final-restored-source.png): original `gp08-arc-array-r0-20261119` active,80×80/R0/t2/L200/eight circles/two ends; no contour selection/modal/pick/own process. Source navigation differs from the R162 starting nest; this is not a claim of restoring its exact camera/navigation state. Square2/6, Arc4/4, source checksOFF; original locked Results402/600,Count1/two placements/remnants0/198 preserved.

Pre-existing unsaved user TubeKit PID18940/main16779300, exact `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, retained to preserve workspace and continue survey. Native window inventory/AX worked; native screenshot capture was not retried here and remains inherited UNVERIFIED, as do client/DPI/monitor mapping. Authorized guarded Pillow main1364×726/window[23,-12,1387,714], plus actual2D window1188×732, supplied images. No agent-created app remains. Last app input085;086 is capture only. No Save/Export/Delete/kill/discard, product/helper/algorithm/security/approved/prepared change or product build/test.

**OPEN:** Arc Surface, Square Surface, generic GP08 eligibility.25 exact residual gates remain in [current handoff](../behavior-survey/handoff/R163-RESIDUAL-HANDOFF.md). No successful seam/corner classifier or algorithm was recovered.

**Next qualifying step:** read the existing native Sort configuration and establish whether an independent/default sort can explain the same face-major result in both trials. Before another producer, state a concrete contrasting prediction based on a controlled pre-command order, or find a supported membership/process property. Reuse the qualified selector mapping. Do not replay this two-face Y60 case, X/no-segment arrays, R161 belt/R5 exceptions or normalized Arc-anchor fixtures. No new fixture is yet justified.

[Research QA](../../../debug_output/gp-membership-order-r163-20261123/DOC-EVIDENCE-QA.json) checks artifacts/cursors/IDs/links; it is not geometry or engine acceptance.
