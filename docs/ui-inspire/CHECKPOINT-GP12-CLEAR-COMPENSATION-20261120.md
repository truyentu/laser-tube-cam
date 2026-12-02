# Checkpoint — GP-12 Clear compensation / Microjoint / Undo

Updated 2026-11-20T11:20:34.221756+07:00, Asia/Bangkok.
Scope: Inspire/native behavior survey; user yêu cầu Clear compensation giữ Microjoint và Undo.

2026-11-20. **CLEAR_COMPENSATION_PRESERVES_MICROJOINT_UNDO_RECORDED_BOUNDED / GP-12_PARTIAL**.
Selected hole5: Compensation2mm/Auto/90°/extendedOFF → ManualMicrojoint2mm/OFF.
Clear19 logs Delete compensation; solid20 returns to original contour and keeps gap.
One Undo21 restores compensated contour plus gap. Unselected preexisting4gap retained.
Own4editsUndone21/22/23/29 incl zero parameter-restore application28; form30 equals07.
30 app PNGs + derived comparison inspected; manual37/38/40/48 text/fullPNG inspected.
23 fallback packets sent2/2 each;20 after-captures successful/3 failed then recovered;
zero replays. Native2scroll/2set_value; captureUNVERIFIED after3timeouts/1reset.
AX history stale;11 visible-log lines transcribed. Helper/security unchanged.
Final37 after user resume: whole part/no selection/modal/checksOFF/Results empty,
zoom restored;4gap retained/5closed. UserTubeKit23776 retained; R51PID22856 untouched.
No process created/closed; no Save/Export/import/file deletion/product/OCCT changes.
Evidence QA PASS; production build/tests NOT_RUN. Exact physical remap/cache/disk,
other scopes/application order/processes and8other visible Clear branches remainOPEN.
Next proposed: GP-12 — Clear leadin trên contour có Lead-in + Microjoint; kiểm phần được giữ lại và một Undo. Chưa chạy.
Index SHA256 `c90c836d7b5d70e90b26645d6e37db80e92f28e652c4f4139fb66937b961cf50`.


[Report](../graphic-process/native-evidence/GP-12-clear-compensation-20261120.md) ·
[Index](../graphic-process/behavior-survey/GP-12-CLEAR-COMPENSATION-OBSERVATIONS-20261120.json) ·
[Roadmap](../graphic-process/ROADMAP.md).

## Điểm resume

Latest inspected app:37-final.png, sidecar timestamp trong index; exact executable/
PID23776/HWND8064638/rect[20,0,1384,726],1364×726. Wholepart/no selection/modal/
checksOFF/Results empty; contour4 giữ preexisting gap,5kín; zoom restored.
Không input sau37. Form30khôi phục0/All/Auto/90°/extendedON/Max/cutoffON/holeON,
PNG bằng07; Manual2/OFF unchanged. Own4edits đãUndo; **không Undo thêm preexisting
Manual microjoint**. Không claim history/disk equality.

User báo máy tắt; fresh inventory sau resume vẫn thấy đúng PIDs23776/22856.
Không coi lời báo này là bằng chứng full reboot/SaveOpen. Không chạy lại geometry.
Trước interruption capture lỗi; fresh36/37 đã giải quyết final-observation/framing gap.
Native capture cònUNVERIFIED sau3timeouts/1reset; fallback được ủy quyền và guards
không đổi. AX log stale; xem11visual log lines/index, không replay old input.

1. Fresh list/capture/view trước mọi input mới; không tái dùng handles/coords/snapshot.
2. Giữ gap4 có sẵn. Own edits hoàn tất cleanup; không Undo lịch sử trước lượt này.
3. Next proposed: GP-12 — Clear leadin trên contour có Lead-in + Microjoint; kiểm phần được giữ lại và một Undo. Chưa chạy.
4. FullGP-12/03/05PARTIAL. Exact remap/physical width, other scopes/processes/cache/disk OPEN.

`analyze_evidence.py` và `verify_record.py` là offline QA; `record_result.py` one-shot,
không replay. UserTubeKit giữ cho khảo sát tiếp; R51untouched; không tạo/đóng process.
Qt UI/intent/producer/geometry/disk unchanged; production build/testsNOT_RUN.
