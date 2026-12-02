# GP-05 — Clear microjoint giữ Lead-in trên cùng lỗ

2026-11-20, Asia/Bangkok.
**CLEAR_MICROJOINT_PRESERVES_LINE_LEAD_RECORDED_BOUNDED**.
Đã kiểm trực tiếp TubeKit: Clear microjoint bỏ gap và giữ lead-in dạng Line
trên cùng lỗ. Undo Clear khôi phục gap, Lead vẫn giữ. Full GP-05/GP-12/GP-02
vẫn **PARTIAL**; chưa suy rộng sang mọi process.

[Card](../behavior-survey/functions/GP-05-microjoint.md) ·
[Index](../behavior-survey/GP-05-CLEAR-LEAD-OBSERVATIONS-20261120.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP05-CLEAR-LEAD-20261120.md).
Index SHA256 `38576d400d851eddb612cae0b8a79ff94c64cbec407e77d71944348e83570f25`.

## Nguồn và ca kiểm soát

MANUAL §2.3.5 trang physical/printed40: Clear microjoint gỡ microjoints trên
graphic/part được chọn; §2.3.12 trang48: Clear gỡ specified process. Đã đọc text
và mở cả hai ảnh toàn trang trong lượt này. Kết luận giữ Lead dưới đây là
**OBSERVED**, không chỉ suy từ câu manual. Hash manual/app/STEP được kiểm lại
và ghim trong index; build2.0.0.53437 kế thừa, không mở lại About.

Tái sử dụng userTubeKit PID23776, mainHWND8064638/EmpowerTubekit,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`; rect[20,0,1384,726], PNG1364×726;
DPI chưa đo lại. Fixture có sẵn `gp08-square-array-r0-20261119`, rectangular
80×80/R0/t2/L200, tám lỗ phẳng12×20mm và hai ends; không import mới.
ChecksOFF, Results empty; cùng view/face, chỉ chọn lỗ2 cho Set lead/Clear.
Lỗ3 là control không được chọn.

Form Lead đầu ca05: in/out đềuLine90°/3mm, All graphic, cutoffOFF/holeON,
hai position flagsOFF. Đổi thành Selected, inLine90°/6mm, outN/A → Confirm11.
Esc12 cho thấy lead-in thẳng từ cạnh phải vào trong lỗ. **6mm là thông số đã
nhập; không có lượt đo endpoints mới.** Manual Microjoint14 xác nhận2mm và
auto-startOFF, không đổi giá trị; đặt một lần ở cạnh đáy xa junction Lead,
Esc17 thoát placing mode. Trước Clear, cả Lead và gap cùng hiện rõ.

## Kết quả trực tiếp

| Trạng thái | Gap cạnh đáy | Lead-in | Ảnh |
|---|---|---|---|
| Trước Clear, solid | Có | Có |[17](../../../debug_output/gp05-clear-lead-20261120/17-before-clear-solid.png)|
| Chọn chỉ lỗ2, Clear microjoint, Esc bỏ selection | Đã nối kín | Giữ nguyên hiển thị |[21](../../../debug_output/gp05-clear-lead-20261120/21-cleared-solid.png)|
| Undo Clear | Khôi phục | Vẫn giữ |[22](../../../debug_output/gp05-clear-lead-20261120/22-undo-clear.png)|
| Cleanup Undo manual placement | Không còn | Vẫn giữ |23|
| Cleanup Undo Set lead | Không còn | Trở lại baseline |24|

Clear được gọi sau khi thoát placing mode, không có dialog bổ sung. Lỗ3 giữ
contour/start hiển thị. Lead không bị mất khi thêm Microjoint, Clear microjoint,
UndoClear hoặc Undo manual placement trong ca này. Không kiểm Lead-out,
Line+arc hay Compensation/process khác; không khẳng định mọi loại process
độc lập đều được giữ.

## Kiểm chứng và giới hạn raster

Bốn so sánh green-mask vùng Lead giữa12/17/21/22/23 đều0 changed pixels
(75green pixels; ROI[869,231,920,237]). Contour lỗ2 sauClear21 khớp
Lead-only12; baseline03 khớp cleanup24/32 trong ROI[814,146,924,323].
Control lỗ3 trước/sauClear và cleanup cũng khớp. Chín so sánh này có
zero changed pixels; predicate G>160/R<80/B<80, ghi đầy đủ trong index.

Không claim toàn ảnh bằng nhau: target17 vsUndo22 có6 green-mask differences
ở[869..871,318..319], nơi ảnh17 có red pick marker phủ lên cạnh, ảnh22 trở
lại green. Whole viewport01 vs36 có58 differences trong bbox[863,230,880,259]
quanh cursor/hover lỗ2. Giữ nguyên hai kết quả này trong artifact; không mask
để tạo full-image PASS. Kiểm raster hỗ trợ hình hiển thị, không chứng minh
hidden geometry/process metadata/cache/NC/disk equivalence hay đo3D mới.

## Khôi phục và vận chuyển input

Cleanup22–24 Undo ba thay đổi thử. Reopen25 vẫn nhớ6mm/N/A/Selected.
Khôi phục toàn bộ thông số Lead đầu ca30 rồi Confirm31: All thực sự thêm
Lead cho các lỗ khác, nên đã **Undo riêng lần áp dụng khôi phục32**. Reopen33
xác nhận lạiLine90°/3mm cho cả in/out, All, cutoffOFF/holeON, flagsOFF;
Cancel34 đóng form. Tổng4 thay đổi geometry đãUndo, history khác; tooltip
Undo tiếp theo là Add from file, không chạy. Manual2/OFF không đổi, Batch
không mở lại. Framing36 trở về whole part, no selection/modal, checksOFF,
Results empty. End10 start-marker discrepancy từ ca cũ vẫnOPEN, không xử lý ở đây.

35actual app PNGs đã mở, không có PNG13. Có28 fallback receipts:
27thành công/27after-images, một click đã gửi2/2 nhưng aftercapture lỗi do
expected title ghi `Microjoint`; fresh inventory thấy `Set microjoint size`,
capture14 khôi phục mà không replay click. Tổng20click/5popup/3Escape,
native4scroll/2set_value. Không còn input result không rõ sau recovery.
Native captureUNVERIFIED kế thừa, zero new attempts/reset; helper/security
không đổi. Fresh AX entry là prefix của final,9 dòng mới khớp Set lead,
Microjoint/Cancel/Clear,4Undos và lần restoreSetLead. Log timestamps giữ
nguyên như TubeKit trả về; ngày survey dùng client Asia/Bangkok2026-11-20.

Final inventory xác nhận userTubeKit23776 còn mở để khảo sát tiếp, R51PID22856
có trước không bị đụng; không tạo/đóng process. Không Save/Export/import,
xóa file, sửa product/helper/SDK/OCCT/algorithm hay approval. No input sau36.
Production build/tests **NOT_RUN**; chỉ kiểm evidence/document.
[Evidence analysis](../../../debug_output/gp05-clear-lead-20261120/EVIDENCE-ANALYSIS.json).

## Câu hỏi còn lại

Ca giữ Line lead-in này đã ghi **RECORDED_BOUNDED**. OPEN: lead-out/arc/process
khác, no-process/repeated/empty Clear, Batch/end/pseudo, part/multiselect/
checked/nest/source-sharing, metadata/cache/NC/SaveOpen và prior first-slot/
end-start gaps. PROPOSED kế tiếp: Clear trên lỗ không có microjoint và Clear
lặp lại, kiểm Lead/log/Undo có đổi không; **chưa chạy**. Không mở phase thuật toán.
