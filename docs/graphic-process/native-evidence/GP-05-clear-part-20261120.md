# GP-05 — Clear microjoint với toàn part được chọn

2026-11-20, Asia/Bangkok. **WHOLE_PART_CLEAR_TWO_HOLES_SINGLE_UNDO_RECORDED_BOUNDED**.
**Một Clear xóa microjoint ở cả hai lỗ; một Undo khôi phục cả hai.**
Full **GP-05/GP-12 PARTIAL**.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-CLEAR-PART-OBSERVATIONS-20261120.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-CLEAR-PART-20261120.md).
Index SHA256 `f2576bb87c77551b3686d07391fb229cb6fe3ea3064578111cc1caa79a5abf38`.

## Nguồn và context

MANUAL §2.3.5 physical/printed40 mô tả Clear tất cả microjoint của graphic/part
được chọn; §2.3.12 trang48 mô tả Clear một loại process trên graphic/part.
Đã đọc text và mở lại cả hai full-page PNG. Kết quả scope/Undo dưới đây là
**OBSERVED** trên app; manual không mô tả chi tiết history. Hash manual/app/
fixture kiểm lại và ghim trong index. Edition/build matchUNKNOWN.

TubeKitPID23776/mainHWND8064638/EmpowerTubekit,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726], mainPNG1364×726;
DPI chưa đo lại, build2.0.0.53437 kế thừa, không mở About.
Tái sử dụng rectangular80×80/R0/t2/L200/eight12×20holes/twoends, không import.
Form04 Set microjoint size317×217 xác nhận2mm/auto-startOFF; không đổi giá trị.
Đặt một microjoint cạnh đáy lỗ2, một ở lỗ3; Esc thoát placing, cả hai gap còn08.
2mm là giá trị form, không có đo endpoints mới. Không thêm Lead/đổi Batch.

## Thao tác và kết quả

| Bước | OBSERVED | Evidence |
|---|---|---|
| Hai gap trước Clear | Lỗ2/3 có gap riêng trên cạnh đáy | [08](../../../debug_output/gp05-clear-part-20261120/08-two-gaps-solid.png) |
| Click vùng vật liệu trong viewport | Chọn toàn part: đủ10 contour dashed green, labels1–10 magenta; part checkboxOFF, Results empty | [11](../../../debug_output/gp05-clear-part-20261120/11-whole-part-all-ten-selected.png) |
| Clear → Clear microjoint một lần | Command: Clear microjoint; không Confirm/warning/Cancel | [14](../../../debug_output/gp05-clear-part-20261120/14-clear-whole-part.png) |
| Esc bỏ selection, zoom kiểm hai lỗ | Cả hai contour kín, hai gap đã mất | [17](../../../debug_output/gp05-clear-part-20261120/17-clear-both-holes-closed.png) |
| Một actual Undo | Undo: Clear microjoint; cả hai gap trở lại cùng lượt | [18](../../../debug_output/gp05-clear-part-20261120/18-undo-clear-both-gaps.png) |
| Cleanup Undo từng placement | Undo19 đóng lỗ3/giữ gap lỗ2; Undo20 đóng lỗ2 | [19](../../../debug_output/gp05-clear-part-20261120/19-undo-hole3-placement.png), [20](../../../debug_output/gp05-clear-part-20261120/20-undo-hole2-placement.png) |

Đối chiếu ca trước: chỉ chọn lỗ2 thì gap lỗ3 được giữ; không chọn contour và
checksOFF thì Clear→Cancel/giữ gap. Ca này bổ sung positive whole-part selection.
**Canvas whole-part selection khác checkbox part selection**: checkbox vẫnOFF
trong AX09/14/final. Không suy rộng sang checked part, nest, nhiều part hoặc
process khác. Chỉ hai lỗ trên cùng mặt có microjoint; không chứng minh xử lý
microjoint trên end/curved face. Scope là committed picks sau khi đã Esc mode.

## QA và trạng thái cuối

22actual app PNGs đã mở, gồm form04 riêng;12successful guarded fallback receipts
(9click/2Escape/1popup), native8scroll. Zero app-input errors/refused/unknown/replay.
Ảnh12 được thay bằng fresh13 sau compaction trước khi click; không dùng stale
snapshot. Native captureUNVERIFIED kế thừa, không retry/reset; inventory/AX/scroll
hoạt động. DoctorPASS; helper/security không đổi.

Entry log là prefix final; delta6 dòng: Microjoint, Cancel microjoint, Clear,
UndoClear, UndoManual, UndoManual. Actual action/log/ảnh xác minh history, không
dựa riêng tên nút Undo.10zero green-mask comparisons xác nhận baseline/closed/
cleanup ở cả hai lỗ, gap lỗ2 sau Undo, gap-core lỗ3 và cleanup từng placement.
Hole3 before08→Undo18 có31 green-pixel differences tại[529,318,545,320] cạnh
cursor/red pick marker; gap-core[511,318,523,320] vẫn trống. Viewport01→22 có58
differences tại[863,230,880,259] quanh cursor/hover. Các sai khác được giữ trong
analysis; không claim whole-image/metadata/cache/NC/disk equality. Initial QA
checker đã sửa giả định mọi ảnh là main window để kiểm đúng form04; không replay
app input. [Analysis](../../../debug_output/gp05-clear-part-20261120/EVIDENCE-ANALYSIS.json).

3own geometry edits đãUndo18–20; Manual2/OFF không đổi, Batch/Lead không mở.
Framing22 wholepart/no selection/modal/checksOFF/Results empty; không input sau22.
History khác entry; không Undo Add from file. Final inventory xác nhận userTubeKit
23776 giữ cho khảo sát tiếp và preexistingR51PID22856 untouched; không tạo/đóng
process. Không Save/Export/import/xóa file/sửa product/helper/SDK/OCCT/approval.
Production build/tests **NOT_RUN**; evidence/document QA ở
`debug_output/gp05-clear-part-20261120/CLEAR-PART-QA.json`.

## Remaining / câu hỏi kế tiếp

Whole-part canvas/two-hole Clear/oneUndo đã **RECORDED_BOUNDED**. Checked-part,
multiselect/nest/source-sharing, process khác, immediate repeat sau successful
Clear, Batch/end/pseudo/first-slot/end-start/cache/NC/SaveOpen vẫnOPEN.
PROPOSED tiếp: **Clear lần hai ngay sau một Clear thành công** trên cùng selection,
kiểm log và actual Undo để biết no-op có thêm history không. Chưa chạy.
Không mở phase algorithm/implementation; fullGP-05/12PARTIAL.
