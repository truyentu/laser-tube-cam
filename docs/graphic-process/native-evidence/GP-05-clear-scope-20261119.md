# GP-05 — Clear selected hole preserves unselected microjoint

2026-11-19. **CLEAR_SELECTED_PRESERVES_UNSELECTED_RECORDED_BOUNDED /
GP-05_PARTIAL**. One manual size2mm/auto-startOFF microjoint on each of
two planar holes. Select onlyhole2 → Clear microjoint removes its gap;
unselectedhole3 retains its gap. UndoClear restores only the removed gap.
FullGP-05/GP-12 remain PARTIAL.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-CLEAR-SCOPE-OBSERVATIONS-20261119.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-CLEAR-SCOPE-20261119.md).

## Source and controlled fixture

MANUAL §2.3.5 physical/printed40 text/full PNG read/opened: Clear microjoint
removes all microjoints on selected graphic or part. The unselected control
trial below is OBSERVED, not a rule inferred solely from that wording.
Manual/app/STEP hashes match the prior slice and are pinned in the index.

Existing userTubeKit23776, exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, mainHWND8064638/EmpowerTubekit,
rect[20,0,1384,726], screen PNG1364×726; DPI not freshly measured. Historical
build2.0.0.53437 retained, About not reopened. Reused imported
`gp08-square-array-r0-20261119`, rectangular80×80/R0/t2/L200,
eight12×20mm holes/two ends. No import in this slice. Part checksOFF,
Results empty, wire view/processing pathOFF inherited.

Dialog04 verifies size2mm and auto-startOFF; values unchanged. No preselection
for picks. Place one gap on bottom ofhole2, then one on bottom ofhole3,
Esc to exit;08 shows both. Onlyhole2 selected09;hole3 solid/unselected.

## Before / Clear / Undo / restoration

|Observed state|Hole2 gaps|Hole3 gaps|PNG|
|---|---:|---:|---|
|Baseline, no selection|0|0|03|
|Two manual placements, mode exited|1|1|08|
|Onlyhole2 selected|1|1|09|
|Clear microjoint|0|1|11|
|Solid-contour confirmation after selection reset|0|1|13|
|Undo Clear|1|1|14|
|Cleanup Undo second placement onhole3|1|0|15|
|Cleanup Undo first placement onhole2|0|0|16|

OBSERVED: selected-hole Clear preserves the existing microjoint on the
unselected neighboring hole in this same-part/same-face fixture. No extra
dialog; Clear works after leaving placing mode. UndoClear restores hole2
without changinghole3. Manual placements retain separate history entries.
Three own edits Undone; next Undo tooltip is Add from file, not executed.

Seven same-frame green-contour mask comparisons give zero changed pixels:
control09 vs11/13/14, target baseline03 vsClear13, target preClear08 vsUndo14,
and both baseline03 vs cleanup16. ROI/predicate recorded in index/QA.
This supports the inspected visible contours and gap retention; it does
not prove hidden recipe/metadata/cache/NC equality or exact new3D metrology.
White start markers remain at their baseline raster positions in this OFF trial.

## Selection detour and transport

AfterClear11, one blank-area click intended to deselect instead makes all
visible contours dashed/labels purple in12. The filename
`12-clear-unselected-control.png` describes intent, not the observed selection.
Fresh list_apps/AX confirms main/no new command; one guarded Escape13 clears
selection. **No Clear was run with that all-selected state.** Do not infer
All-selection behavior or a general blank-click rule from this navigation.

18actual app PNGs opened; manual40 full image opened separately.13guarded
fallback receipts/13after-images:10click,1popup-click,2Escape. All11mouse
packet counts match; Escape counts not reported by helper, after-images/log
reviewed. Zero failed/refused/unknown/replayed inputs. Native4scroll actions
adjust/restore framing. Native captureUNVERIFIED inherited/no new attempt/reset;
helper/security unchanged. Fresh AX entry is exact prefix of final;6new log
lines match Microjoint/Cancel/Clear and3Undos. No newRedo needed for this scope
question; prior separate Undo/Redo slice remains valid evidence.

Final18 restores entry whole-part scale/placement with no selected graphic,
checksOFF/Results empty/no modal. Manual2/OFF unchanged; Batch parameters
untouched/inherited, not reopened. History differs; prior end10 start-marker
rollback discrepancy remainsOPEN and was not exercised here. No app input
after18. UserTubeKit23776 retained for next survey; preexisting LaserTubeCamR51
PID22856 untouched; no process created/closed. No Save/Export/import/file
deletion/helper/product/SDK/build/tests/OCCTPoC/approval change.

Evidence/document QA is separate from production tests, which were NOT_RUN.
[CLEAR-SCOPE-QA](../../../debug_output/gp05-clear-scope-20261119/CLEAR-SCOPE-QA.json).
Index SHA256 `cedb1c0fd905fc1fbd7535fb4223a0e1def9e78fbc8290a36b9e66105432200c`.

## Remaining question

PROPOSED next: Clear microjoint on a hole carrying another qualified process,
for example a visible lead, and inspect whether that process survives; then
Undo. Not run. Empty/no-process/repeatedClear, part/multiselect/checked/nest/
source-sharing, Batch/end/pseudo/other targets, first-slot actual geometry,
metadata/cache/disk and earlier GP/PC gaps remainOPEN. No algorithm/PoC phase.
