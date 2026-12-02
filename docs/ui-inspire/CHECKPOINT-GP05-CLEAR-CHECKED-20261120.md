# Checkpoint — GP-05 checkbox-only Clear / scope and Undo

Updated2026-11-20, Asia/Bangkok. UI Inspire/native behavior survey only.
User request: checkbox part ON, không chọn contour trong viewport → Clear,
kiểm scope và Undo. Live trial đã thực hiện trước handoff; resume chỉ offline QA/docs.

2026-11-20. **CHECKBOX_ONLY_CLEAR_PRESERVES_GAP_NO_HISTORY_RECORDED_BOUNDED / GP-05_PARTIAL**.
Checkbox partON/no viewport selection, manual2mm/OFF gap on hole2.
Clear12→Command: Clear microjoint/Cancel; gap retained14/no warning/dialog.
ActualUndo15→Undo: Manual microjoint removes gap; Clear adds no intervening
undoable entry. Checkbox alone does not substitute for canvas selection here.
Own1editUndone/checksOFF restored16/final18wholepart/no selection/modal.
18app PNGs/manual40+48 text/fullPNG inspected;9successful fallback receipts
(7click/1Escape/1popup), native8scroll; zero recorded input errors/replays.
CaptureUNVERIFIED inherited/no new attempt/reset; helper/security unchanged.
5fresh log lines;9zero raster comparisons. Raw target6 red-marker differences
explicitly retained; entry/final134 = top-end selection76 + cursor58.
No whole-image/metadata/NC/disk equality. UserTubeKit23776 retained for survey,
R51PID22856 untouched; no process created/closed. No Save/Export/import/file
deletion/product/helper/SDK/OCCT/approval change; production build/testsNOT_RUN.
Resume completed offline QA/docs only; no repeated app trial. FullGP-05/12PARTIAL.
Multiselect/mixed scopes/nest/other processes/cache/disk and prior gapsOPEN.
PROPOSED: multiselect subset Clear — gaps on three holes, select only two; inspect both cleared targets, retained third gap and single Undo. Not run.
Index SHA256 `fa5b5c539ea697c46982ad4848742a820e4582bf1472ec5ad1fc6697c02ddf68`.


[Report](../graphic-process/native-evidence/GP-05-clear-checked-20261120.md) /
[Index](../graphic-process/behavior-survey/GP-05-CLEAR-CHECKED-OBSERVATIONS-20261120.json) /
[Roadmap](../graphic-process/ROADMAP.md).

## App cuối và resume

TubeKit executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID23776/HWND8064638,
titleEmpowerTubekit/rect[20,0,1384,726]/PNG1364×726; DPI not freshly measured.
Final18: own placementUndone15, checkboxOFF16, no viewport selection/modal,
Results empty; Manual2/OFF unchanged; Batch/Lead untouched. No input after18.
Entry01 inherited end1 selection was cleared by Esc07; not restored or claimed equal.
History differs; next Undo Add from file — do not execute. UserTubeKit retained
for ongoing survey; R51PID22856 preexisting/untouched; no process created/closed.

Manual40/48 text/fullPNG reopened; source/evidence hashes in index.
Native captureUNVERIFIED inherited/no attempt/reset; original live run native
inventory/AX/scroll plus authorized exact-app Pillow fallback. Doctor recheckedPASS.
Qt UI/intent/producer/geometry/disk capability unchanged; no production build/tests.
QA: `debug_output/gp05-clear-checked-20261120/CLEAR-CHECKED-QA.json`.
analyze_evidence.py/verify_record.py are offline checks; record_result.py is one-shot.

1. Fresh inventory/capture/view/log before any future input; never reuse handles/snapshots.
2. Own gap alreadyUndone; do not Undo Add from file or infer disk equality.
3. Next proposal is multiselect subset Clear; not run. FullGP-05/12PARTIAL.
