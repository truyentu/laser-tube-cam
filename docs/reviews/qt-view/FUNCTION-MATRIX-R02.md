# Select / Display / View / Measure — command audit

## Current R49 — approved producer/consumer scope verified; authoring UI OPEN

2026-11-15. [R49 review/evidence](R49-REVIEW.md) supersedes the pre-producer R48
rows below for current implementation. Final binary SHA256
`81BB685EF485E0D629DA849C99C1C98D65BBA47DD3CE478567330538F239ADBA`.
CTest714/714, repeat100/100, helpers60/60,14selected baselines,29opened normalized
states and14opened desktop PNGs. No Part correction transition.

| Command/dependency | Current behavior and evidence |
| --- | --- |
| Select pseudo-cutting line | Actual QAction selects validated Result internal refs; live all6→Pseudo2; unmerged third occurrence excluded. Valid no-match clears Part selection. |
| Advanced Pseudo | Enabled target Type OR; Cutoff/Pseudo disjoint, All includes both; layers/size/Keep/Clear/Cancel/stale tested. Live Pseudo+All size Matched2; Confirm2, staged zero-match Cancel retains2. |
| Merge producer / IO | Real two/three-member atomic producer, actual straight-end eligibility, stamps, grouped structural-edit rejection, Undo/Redo generation/revision/filename guards, disk Save/Open/required capability and grouped-export rejection tested. |
| Adapt / Full fit | Actual entry markers above placement/playback on final Result PNGs; new RED→GREEN regression and source Fit regression PASS. |
| Other Select/Display/View/Measure | Historical per-command mapping below retained; final714CTest and29state sweep reverify the supported implementation on R49. Cosmetic font/icon exceptions apply. |
| Manual Merge authoring UI | **OPEN / not bound.** Existing written handoff is not an exact prepared package. Normal user creation of a new group through Qt controls is not verified or claimed. |

The missing authoring surface is an explicit separate UI gate in approved MP-01…06,
not native parity and not a reason to start Part correction. Diagnostic Merge fixture
creation proves the producer/consumer path only. Full end-to-end authoring UI remains open.

## MP-01…06 implementation addendum — 2026-11-15

The original R48 rows below record the pre-producer audit. The approved MP-01…06
producer is now implemented and verified: real contiguous manual Merge membership,
source stamps, strict save/open compatibility, undo/redo, Select Pseudo, Advanced
Pseudo and grouped-Result export rejection. `ViewContour::pseudo` is Result-owned and
never inferred from color, layer or adjacency. Focused View/Pseudo tests pass 11/11;
core tests pass 335/335; serial CTest passes 705/705. The separate Manual Merge
authoring UI still requires its own exact source-to-target package review.

## Historical R48 audit
2026-11-15. **Historical pre-MP-01…06 state: Pseudo was a real producer gap.**
R48 audit separates supported target behavior from OEM parity. Final test,
image, executable and process results are in [R48 evidence](R48-EVIDENCE.json)
and [review](R48-REVIEW.md). R48 final supported gates are recorded there; Pseudo remains OPEN. R47
historical reports remain unchanged.

Authority: frozen VW-R01-P1 / 14 states / six contracts. Manual physical/printed
9?10 text and full PNGs reopened; [additional native/manual source](../../ui-reference/tubekit/VIEW-COMPLETE-R01-source/SOURCE-STUDY.md)
includes Similar, Section, Travel, Advanced Confirm and live Auto merge help.
Each function below was checked individually; a disabled placeholder is OPEN.

Test abbreviations refer to `tests/test_view_tools_ui.cpp`: **Menus** =
MenusReplaceReverseClearAndResultSelectionIsQualifiedAndViewOnly; **Faces** =
EveryFaceAndTypeActionUsesAcceptedRectangularGeometryIncludingRotatedResult;
**LayersCamera** = AllEightLayerActionsAndCameraActionsKeepDocumentAndSelectionContracts;
**RolesFlags** = RealLeadAndJointRolesStaySeparateInResultAndAllDisplayFlagsAreViewOnly;
**OpenDXF** = OpenAcceptedDxfHasRealUnclosedHighlightAndAdvancedEscapeCancels.
Full names for other tests are identifiable by their descriptive prefix.

| Command | Manual / native evidence | R48 implementation and per-command verification |
| --- | --- | --- |
| Select all | Manual9; native03 selects2 | Current qualified set; Menus and Faces; Result selection remains placement-qualified |
| Reverse | Manual9/menu | Current complement; Menus and Faces; no library checkbox or project edit |
| Deselect | Manual9/native05 | Empty selection; Faces and RolesFlags; Result selection cleared independently |
| Graphic up | Manual9 planar face | Whole-contour +Y; Faces actual imported hole, rotated Result90; round cutoff yields no match |
| Graphic bottom | Manual9 planar face | Whole-contour ?Y; Faces positive actual geometry |
| Graphic left | Manual9 planar face | Whole-contour ?Z; Faces positive actual geometry |
| Graphic right | Manual9 planar face | Whole-contour +Z; Faces positive actual geometry |
| All cutting line | Manual9/menu | Cutoff category; RawPathStarting positive Circle2, Faces no-cutoff empty case |
| Pseudo cutting | Manual9/menu; native Auto merge06 explicitly defines internal cutoffs after Merge | **OPEN / disabled.** No merged membership/classification producer in Qt. Layer/color or ordinary adjacent placements are insufficient |
| All hole | Manual9/menu | Hole category; Faces selects4 planar holes; OpenDXF selects hole and excludes open Mark |
| Select layer | Manual9; native10 layers | Approved target8LayerIds; all8 success/no-match actions verified by LayersCamera, no Assign/revision |
| Similar | Native disabled0/2, enabled1; translated congruent end loops select2 | Exactly1seed; SimilarRequiresOneSeed plus shape/type/layer/size/closure/translation/reversal tests; declared target rule, OEM algorithm OPEN |
| Advanced | Native form/Cancel/Confirm; empty-Type discrepancy observed | Supported Type/layer OR, groups AND, approved empty=any; actual3D length; four ranges/boundaries, finite errors, replace/union, counts, Cancel/Escape, late context tested. **PARTIAL: Pseudo Type disabled** |
| Rendering | Manual10 CPU/memory; default checked | Surface visibility, paths retained; RolesFlags and actual desktop toggle; shares existing View preference |
| Serial number | Manual9 default checked | Actual source/Result ordinals and selection; RolesFlags plus CamViewerUi visibility/occlusion tests |
| Path starting | Manual9 default checked | Real raw entries including2-point open mark; committed source/placed entries. RawPathStarting, OpenDXF and placed Result tests; toggle never moves entry |
| Normal vector | Manual10 cutting-head direction | Current cache node normals; source and placed world normals transformed once. RolesFlags/ViewPathScene; missing/stale cache disables |
| Processing path | Manual9/menu | Direction arrows on actual committed Cut/Engrave segments, source and Result; RolesFlags and placed path test |
| Travel path | Native13?14 dashed directed link | Display-only directed links between actual ordered previous exit/next entry; source1 / Result3; TravelUsesCurrentCommittedEntries and ViewPathScene. No clearance/rapid/export claim; unavailable before current cache |
| Section | Native10?12 yellow profile before near end | Actual supported profile loop, display standoff only; Circle/roundedRect dimensions, toggle/New/invariance tested; no correction/clipping |
| Origin axes | Manual9/menu | Normalized +X axes; RolesFlags. Coordinate-decoration picking is excluded from Measure by regression |
| Unclosed graphic | Manual9/menu | Actual boundary closure; OpenDXF positive2-point mark and toggle back; no authoring change |
| Highlight lead | Manual9/menu | Actual LeadIn/Out widths2?5?2; RolesFlags source-derived placed roles; does not turn gaps/reference into cuts |
| Layout part information | Newer native menu; absent older manual screenshot | Actual Result summary; only available in Result, session-only; RolesFlags and actual Result screenshot |
| Adapt to window | Manual10/right-click View all | Fit retaining orientation; all7camera actions tested through LayersCamera; no source/CAM/selection edits |
| Modify theme | Manual10 Light/Dark | Two session themes, actual contrast and exact Light-style/layout restoration; DarkThemeKeepsLibrarySummaryReadable |
| Select language | Native menu | English target active. Other translations are an explicitly approved exclusion; no claim of full multilingual implementation |
| Front | Manual10/menu; native tube-end view | Target looks+X; QAction run plus numeric FrontCamera/Gestures tests |
| Rear | Manual10/menu | Target looks?X; QAction run plus signed numeric camera direction |
| Left | Manual10/menu | Target looks+Y; QAction run plus signed numeric camera direction |
| Right | Manual10/menu | Target looks?Y; QAction run plus signed numeric camera direction |
| Top | Manual10/menu | Target looks?Z; QAction run plus signed numeric camera direction |
| Bottom | Manual10/menu | Target looks+Z; QAction run plus signed numeric camera direction |
| Full | Native restored Full | Isometric+fit; QAction run; fit versus preset and invariance checked |
| Measure | Native tooltip/log two actual points80.0021mm; manual View text has no detailed Measure spec | Actual OCCT model picking/mm/3D norm/signed end?start; miss/first/end/restart/Escape/right-click/toggle/context/New, nonfinite/overflow and tooltip stacking tested. R47 live200mm remains historical; R48 workflow is separately recorded |

All13Select /14Display /7View /1Measure top-level entries are inventoried.
Subcommands include8layers,2themes, English, Advanced3types/8layers/4ranges/
min-max/Keep-Clear/Confirm-Cancel-?-Escape, right-click Zoom/View all and
MMB orbit/Ctrl pan/Shift axial rotation. Measure blocks navigation while picking.

The source native gesture is along Y; target tube axis is normalized+X by the
approved contract. Advanced native empty Type selects none, while the approved
target uses empty group=any. The target metric is actual3D sampled contour length;
exact OEM metric/Similar algorithm and arbitrary CAD parity remain unverified.
Fonts/equivalent icons are ACCEPTED_COSMETIC; clipping or missing controls are not.

**Required next dependency stays in this View task:** real Merge membership and
internal-cutoff producer ? qualified Pseudo classification ? Select/Advanced
positive/no-match/stale/cancel tests ? actual Qt QA. Ordinary neighboring Result
placements do not provide Merge semantics. Part correction remains prepared and
unreviewed; no transition to that implementation track is implied.
