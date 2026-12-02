# GP-05 — Clear khi không có microjoint / Clear lặp lại

2026-11-20, Asia/Bangkok. **NO_MICROJOINT_REPEATED_CLEAR_NO_HISTORY_RECORDED_BOUNDED**.
Đã kiểm trực tiếp TubeKit: hai lần Clear liên tiếp trên cùng lỗ không có
microjoint đều Cancel, giữ contour và Lead, không thêm bước vào Undo history.
Full GP-05/GP-12/GP-02 vẫn **PARTIAL**.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-CLEAR-NOOP-OBSERVATIONS-20261120.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-CLEAR-NOOP-20261120.md).
Index SHA256 `b6a7c85deebc6f5bcc6a8c80d8197f86712434a8cb5588ff8265de7e240bf3fd`.

## Nguồn và điều kiện

MANUAL §2.3.5 physical/printed40 nói Clear microjoint gỡ microjoints của
graphic/part được chọn; §2.3.12 trang48 nói Clear gỡ specified process.
Đã đọc text và mở cả hai ảnh toàn trang. Manual không quy định no-match log
hay Undo; các kết quả dưới đây là **OBSERVED**. Hash manual/app/STEP ghim
trong index và kiểm lại. Build2.0.0.53437 kế thừa, About không mở lại.

Tái sử dụng userTubeKit PID23776/mainHWND8064638/EmpowerTubekit,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726], PNG1364×726;
DPI không đo lại. Fixture có sẵn rectangular80×80/R0/t2/L200, tám lỗ phẳng
12×20mm và hai ends. Không import mới, checksOFF/Results empty. Prior own
microjoints đãUndo; run này không tạo Microjoint nào. Chỉ thêm Lead Selected
Line-in90°/6mm/outN/A trên lỗ2; 6mm là input, không có đo endpoints mới.
Lỗ2 kín và Lead hiện ở12; lỗ3 không được chọn làm control.

## Kết quả

| Ca | OBSERVED | Evidence |
|---|---|---|
| Chọn riêng lỗ2, không có microjoint | Contour kín, có Lead | [15](../../../debug_output/gp05-clear-noop-20261120/15-only-hole2-selected.png) |
| Clear lần1 | Log Command: Clear microjoint → Cancel; không dialog/warning; Lead giữ | [17](../../../debug_output/gp05-clear-noop-20261120/17-first-clear.png) |
| Clear lần2, cùng selection | Cùng Command → Cancel; hiển thị giữ nguyên | [19](../../../debug_output/gp05-clear-noop-20261120/19-repeat-clear.png) |
| Esc bỏ selection | Contour vẫn kín, Lead giữ | [20](../../../debug_output/gp05-clear-noop-20261120/20-after-two-clears-solid.png) |
| Một Undo sau hai Clear | Log Undo: Set lead; Lead biến mất, baseline khôi phục | [22](../../../debug_output/gp05-clear-noop-20261120/22-undo-history-probe.png) |

Actual Undo và log chứng minh hai Clear không thêm intervening undoable entry
trong ca này. Không suy ra từ AX label: BEFORE-CLEAR AX11 vẫn báo
`UndoAdd from file(Ctrl+Z)` sau Set lead, nên label đó stale. Đây là
**selected target không có microjoint**; chưa kiểm empty selection, mọi scope
hay repeat ngay sau một Clear có hiệu lực trong cùng chuỗi.

## Kiểm chứng ảnh và log

Entry log là prefix của final; delta8 dòng khớp Set lead, hai lần Clear/Cancel,
Undo Set lead, lần Set lead khôi phục form và Undo riêng lần đó. Giữ nguyên
timestamps TubeKit, không suy timezone host từ log.

Tám green-mask comparisons có0 changed pixels: selected15→17→19, solid12→20,
Lead12→20, baseline03→22/33, control15→19 và03→33. Lead20→Undo22 có75 green
pixels mất, corroborates Undo Set lead. Predicate G>160/R<80/B<80 và ROI lưu
trong index. Whole viewport01→37 có58 differences tại bbox[863,230,880,259]
quanh cursor/hover, không claim toàn ảnh bằng nhau. Pixel agreement không
chứng minh hidden geometry/process metadata/cache/NC/disk equality.

## Cleanup và giới hạn transport

Undo22 gỡ own Lead. Khôi phục form in/outLine90°/3mm, All/cutoffOFF/holeON/
position flagsOFF rồi Confirm32: thực sự thêm Lead ở các lỗ; Undo riêng
Set lead33. Reopen34 xác nhận values ban đầu, Cancel35. Tổng2 own geometry
edits đãUndo; history khác, không Undo Add from file. Manual/Batch Microjoint
không mở lại/đổi. Hai scrolls khôi phục whole-part framing37, no selection/
modal, checksOFF/Results empty. Không input sau37.

36actual app PNGs đã mở (không có23).28fallback receipts:27after-images
thành công,1click đã gửi2/2 nhưng aftercapture sai title. Click22 ở[624,73]
mở Compensation thay vì Lead; fresh inventory/capture24, Cancel25, không
Confirm hay replay. Selection detour13 chọn cả part; fresh AX/Esc14 reset,
không Clear ở state13. Native4scroll/2set_value; captureUNVERIFIED kế thừa,
zero new attempts/reset. Helper/security không đổi. Không còn unknown input
sau recovery; snapshot sources không lặp.

Final inventory xác nhận userTubeKit23776 giữ cho khảo sát tiếp, preexisting
LaserTubeCamR51PID22856 untouched; không tạo/đóng process. Không Save/Export/
import/xóa file/sửa product/helper/SDK/OCCT/algorithm/approval. Production
build/tests **NOT_RUN**, chỉ evidence/document QA.
[Analysis](../../../debug_output/gp05-clear-noop-20261120/EVIDENCE-ANALYSIS.json).

## Câu hỏi còn lại

No-microjoint/repeated Clear đã **RECORDED_BOUNDED** cho selected planarhole2
có Line lead-in. OPEN: empty selection, no-lead control, repeat sau successful
Clear trong một chuỗi, broader scopes, process khác, Batch/end/pseudo,
first-slot/end-start discrepancy, metadata/cache/NC/SaveOpen. PROPOSED tiếp:
Clear microjoint khi không chọn graphic; so log/Undo với ca hiện tại, **chưa chạy**.
Không mở phase thuật toán/implementation.
