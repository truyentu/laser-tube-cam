# GP-05 — Clear microjoint khi không chọn contour

2026-11-20, Asia/Bangkok. **EMPTY_SELECTION_CLEAR_PRESERVES_GAP_NO_HISTORY_RECORDED_BOUNDED**.
Không có selection: Clear giữ gap đang tồn tại, log Cancel, không thêm Undo
entry trong ca thử. Full **GP-05/GP-12 PARTIAL**.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-CLEAR-EMPTY-OBSERVATIONS-20261120.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-CLEAR-EMPTY-20261120.md).
Index SHA256 `71ab78872db0a5e393f363749e153b0b24dfdb7d9cac85988978900d7350feeb`.

## Nguồn và ca phân biệt

MANUAL §2.3.5 physical/printed40 mô tả Clear microjoint của graphic/part được
chọn; §2.3.12 trang48 mô tả Clear specified process. Text và hai full-page PNG
đã đọc/mở lại. No-selection log/history bên dưới là **OBSERVED**, không phải
manual quy định. Hash manual/app/fixture ghim trong index, kiểm lại.

UserTubeKitPID23776/mainHWND8064638/EmpowerTubekit,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726], PNG1364×726;
DPI chưa đo lại. Build2.0.0.53437 kế thừa, About không mở lại. Tái sử dụng
fixture rectangular80×80/R0/t2/L200/eight12×20holes/twoends; không import.
Part checksOFF, Results empty, không có contour selected.

Đặt một manual microjoint tạm trên cạnh đáy lỗ2. Form04 hiển thị2mm/
auto-startOFF, giữ nguyên rồi Confirm05, một pick06, Esc07 thoát placing.
Ảnh07 có gap và toàn bộ contour solid green, không dashed selection; part
checkboxOFF. Đây là positive sentinel: có microjoint thật trong part để phân
biệt no-op với implicit whole-part Clear. Lỗ3 giữ làm unselected control.
2mm là thông số form, không có đo endpoints mới. Không thêm Lead hay đổi Batch.

## Kết quả trực tiếp

| Bước | OBSERVED | Ảnh |
|---|---|---|
| Sau Esc, không chọn contour | Gap lỗ2 còn, không selection | [07](../../../debug_output/gp05-clear-empty-20261120/07-gap-no-selection.png) |
| Mở Clear menu | Clear microjoint khả dụng | [08](../../../debug_output/gp05-clear-empty-20261120/08-clear-menu.png) |
| Chạy Clear một lần | Command: Clear microjoint → Cancel; gap giữ; không dialog/warning | [09](../../../debug_output/gp05-clear-empty-20261120/09-empty-clear-result.png) |
| Một Undo | Undo: Manual microjoint; gap mất, baseline khôi phục | [10](../../../debug_output/gp05-clear-empty-20261120/10-undo-history-probe.png) |

Actual Undo/log chứng minh không có intervening undoable Clear entry. Không
dùng tên AX Undo làm bằng chứng history vì đã có stale label ở run trước.
Trong context này, empty selection không tự mở rộng sang whole current part.
Không suy rộng sang checked part, whole-part selection, nest hay mọi Clear command.

## Evidence và cleanup

12actual app PNGs đã mở;7fallback receipts thành công/7after-images
(5click/1popup/1Escape), zero errors/refused/unknown/replayed input. Native4scroll;
captureUNVERIFIED kế thừa, no new attempts/reset. DoctorPASS;
helper/security không đổi. Entry log là prefix final, delta5 dòng khớp
Microjoint/Cancel mode/Clear/Cancel/Undo Manual microjoint. Giữ nguyên log
timestamps; ngày khảo sát dùng client Asia/Bangkok.

Năm zero-difference green-mask comparisons: target07→09, baseline03→cleanup10,
control03→07/07→09/03→10. Gap creation và actualUndo mỗi chiều40 changed
pixels tại bbox[843,318,863,320], gồm gap/red pick marker; không coi là đo2mm.
Whole viewport01→12 có58 differences tại bbox[863,230,880,259] quanh cursor/
hover. Predicate G>160/R<80/B<80 và ROI có trong index.
Không claim whole-image/hidden geometry/process metadata/cache/NC/disk equality.

Một own geometry edit đãUndo10; Manual2/OFF không đổi, Lead/Batch không mở lại.
Hai scroll11/12 khôi phục whole part, no selection/modal/checksOFF/Results empty.
History khác; không Undo Add from file. Không input sau12. Final inventory:
userTubeKit23776 giữ cho khảo sát tiếp, R51PID22856 untouched; không tạo/đóng
process. Không Save/Export/import/xóa file/sửa product/helper/SDK/OCCT/algorithm/
approval. Production build/tests **NOT_RUN**, chỉ evidence/document QA.
[Analysis](../../../debug_output/gp05-clear-empty-20261120/EVIDENCE-ANALYSIS.json).

## Remaining

Empty selection/checksOFF đã **RECORDED_BOUNDED**. Whole-part/multiselect/
checked/nest/source-sharing, immediate repeat sau successful Clear, process khác,
Batch/end/pseudo/first-slot/end-start/cache/NC/SaveOpen vẫnOPEN.
PROPOSED tiếp: chọn toàn part có microjoint trên hai lỗ, Clear rồi kiểm cả hai
và Undo; **chưa chạy**. Không mở phase implementation/algorithm.
