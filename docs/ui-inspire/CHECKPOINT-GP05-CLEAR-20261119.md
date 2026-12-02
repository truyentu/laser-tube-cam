# Checkpoint — GP-05 Clear microjoint / separate Undo and Redo

2026-11-19, Asia/Bangkok. **CLEAR_AND_STEPWISE_UNDO_REDO_RECORDED_BOUNDED /
GP-05_PARTIAL**. User requested Clear microjoint and individual Undo/Redo.
Behavior survey only; no implementation or PoC phase.

[Report](../graphic-process/native-evidence/GP-05-clear-20261119.md) ·
[Card](../graphic-process/behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../graphic-process/behavior-survey/GP-05-CLEAR-OBSERVATIONS-20261119.json).

Two manual2mm/auto-startOFF picks on planarhole2. Esc retains both. Select
onlyhole2 → Clear menu → Clear microjoint directly removes both. UndoClear
restores both; separate Undo2/Undo1 removes each. Redo1/Redo2/RedoClear gives
1/2/0gaps. Deselect22 verifies continuous solid contour. Cleanup UndoClear/
Undo2/Undo1 gives2/1/0; stop before Add from file. Native fresh12-line log
corroborates command/6Undo/3Redo. Clear also works after placing-mode exit.
Same-frame green contour mask06vs25 has0changed pixels in the explicit ROI;
no hidden metadata or NC claim. Framing27 restored to entry whole-part scale.
History differs. Manual parameters2/OFF unchanged; Batch untouched/inherited.
Prior end10 start-marker discrepancy OPEN; no attempt to fix it.

26stored/opened app PNGs (inherited01 +25new), manual40 text/full image
reviewed.18fallback receipts:17success/after-images,1sent-aftercapture failure
at06 due to incorrect expected title; actual dialog recovered08 through fresh
inventory/AX/capture without replay.17mouse packets full; Escape counts not
reported by helper. Native6scroll, captureUNVERIFIED inherited/no new attempts/
reset; helper/security unchanged. Entry AX is exact prefix of final.
Index SHA256 `dc9a6b9d0c447feaa19d51b0a6d13e1d80fc78ebeba97b0ed1503799fbe746e1`.
Evidence QA `debug_output/gp05-clear-20261119/CLEAR-QA.json`.

## Final app state and processes

UserTubeKit23776/exeC:/RayToolSoftWare/TubeKit/TubeKit.exe/mainHWND8064638,
titleEmpowerTubekit, rect[20,0,1384,726], PNG1364×726. DPI not freshly measured.
Current rectangular80×80/R0/t2/L200/eight12×20holes/twoends; no selection,
checksOFF/Results empty/no modal on27. No app input after27. Retain this user
instance/part for next survey. R51PID22856 untouched; no process created/closed.
No Save/Export/import/file deletion/Qt/producer/SDK/build/tests/OCCTPoC or
approval change. Source/manual/fixture hashes pinned in index. Qt capabilities
unchanged; this is new native reference evidence, not a docs-only app run.

## Resume

1. Fresh exact-app inventory/capture/view; do not replay historical handles or inputs.
2. Read report/index; own changes already Undone. Next Undo would affect import.
3. PROPOSED next: two planar holes carrying microjoints; Clear selected one,
   inspect unselected control, then Undo. Not run or accepted implementation.
4. Retain independent-process/no-op/part/nest/Batch/end/pseudo/cache/disk and
   first-slot/end-start discrepancy plus prior GP/PC residuals. FullGP-05/12PARTIAL.
