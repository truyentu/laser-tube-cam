# GP-12 — Clear cutoff trên Grid; một Undo

2026-11-20. **CLEAR_CUTOFF_GRID_TWO_LINES_SINGLE_UNDO_RECORDED_BOUNDED / GP-12_PARTIAL**.
Selected planarhole5, Coincide0mm/X1/Y1: Grid08 tạo hai đường cyan.
Clear cutoff12 → solid13 gỡ cả hai, giữ contour; marker/nhãn từ trái về phải.
Một Undo14 khôi phục đồng thời hai đường và marker/nhãn trái; log xác nhận.
Cleanup UndoGrid15; own2editsUndone. Entry params kiểm lại17, Cancel18.
Final21wholepart/no selection/modal, checksOFF/Results empty, zoom restored;
gap cũ lỗ4 giữ nguyên, lỗ5 kín. Ribbon Cutoff→Grid còn giữ; history khác baseline.
20appPNGs/2manual pages text+fullPNG/ảnh ghép đã mở.15input receipts:
14aftercaptures thành công,1Grid-popup aftercapture refused occlusion sau sent2/2;
fresh inventory/activation/capture07 khôi phục, không replay. Native4scroll.
4fresh loglines/entry-prefix giữ nguyên; nativecapture inheritedUNVERIFIED.
Raster15zero comparisons; raw cyan259→1→259 (1pixel có sẵn baseline),
entry/final166green diff quanh cursor/hover được giữ; không claim whole-image,
physical geometry/grouping IDs/metadata/cache/NC/disk equality.
UserTubeKit23776 giữ cho survey; preexistingR51PID22856 untouched; không tạo/đóng
process, import/Save/Export/product/helper/OCCT/algorithm change. Qt unchanged.
Six/11 visible Clear branches recorded bounded; fiveothersOPEN.
FullGP-12/06PARTIAL. Next proposed: GP-12 — Clear arc flycut trên fixture có Arc flycut group; kiểm contour/grouping và một Undo. Chưa chạy.
Index SHA256 `fa91eba6053d2f92717bf146a124df0dac43f2ce9bcffdf15cf1d600cfe32da7`.


[Card](../behavior-survey/functions/GP-12-clear-process.md) ·
[Index](../behavior-survey/GP-12-CLEAR-CUTOFF-OBSERVATIONS-20261120.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP12-CLEAR-CUTOFF-20261120.md).

## Nguồn và điều kiện

MANUAL §2.3.6 physical/printed43: Grid dùng cho lỗ phẳng; đường cắt vụn màu
blue được xử lý trước contour lỗ; Clear gỡ toàn bộ cutoff lines của graphic/part
được chọn. §2.3.12 trang48 mô tả Clear specified process. Đã đọc text và mở
hai ảnh toàn trang. Thứ tự gia công chỉ là MANUAL, không chạy simulation/NC.

Đọc lại [Grid core](GP-06-grid-20261119.md). Ca mới dùng lỗ phẳng12×20mm của
fixture đang mở `gp08-square-array-r0-20261119`, không phải lỗ dài H120 của ca
cũ. Rectangular80×80/R0/t2/L200; tám holes/two ends; chỉ chọn lỗ5 sạch.
Lỗ4 có Microjoint cũ giữ làm control. Không import/sửa STEP.
Fresh identity: TubeKit PID23776/HWND8064638, executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726]/PNG1364×726;
visible/notminimized. Build2.0.0.53437 kế thừa, About không mở; DPI chưa đo mới.
RenderingOFF, checksOFF, Results empty. Hash PDF/EXE/fixture kiểm lại trong index.

## Thao tác và kết quả

| Frame | Thao tác | Quan sát |
|---|---|---|
|03/04|Chọn riêng cạnh lỗ5|Lỗ5 dotted, lỗ4 solid/gap giữ|
|05/07|Cutoff → Grid|Mở modal ngay; Coincide hole/offset0/X1/Y1|
|08/09|Confirm một lần → Esc|Một đường đứng và một ngang cyan; một nhãn5, marker chuyển sang cạnh trái|
|10|Pick cạnh ngoài lỗ5|Contour và hai Grid lines cùng chuyển dotted; chỉ chứng minh association hiển thị|
|11/12/13|Clear → Clear cutoff → Esc|Cả hai Grid lines mất, contour kín giữ; nhãn/marker trở về cạnh phải|
|14|Một actual Undo|Hai đường cùng khôi phục; nhãn/marker lại ở cạnh trái|
|15|Cleanup Undo Grid|Contour/nhãn trở về baseline; không Undo gap cũ4|
|16/17/18/19|Reopen Grid → verify → Cancel → Esc|Coincide0/X1/Y1 giữ nguyên; không Apply thêm|
|20/21|Restore zoom|Wholepart, no selection/modal, checksOFF/Results empty|

Log mới chính xác: `Grid`, `Command: Clear cutoff`, `Undo: Clear cutoff`,
`Undo: Grid`. Không warning/dialog xác nhận thêm cho Clear. Việc Clear gỡ hai
đường trong một lần và một Undo khôi phục cả hai là **OBSERVED**. Không suy
ra internal grouping structure/IDs. Lỗ4 giữ gap xuyên suốt; chưa thử một
process độc lập khác trên chính lỗ5 hoặc unselected contour cũng có cutoff.

[Ảnh ghép crop thật09/13/14](../../../debug_output/gp12-clear-cutoff-20261120/comparison.png)
đã mở; ảnh đầy đủ trước/sau/Undo và sidecar nằm trong index.

## Kiểm raster

Target09/14 ROI[832,299,957,480] có0RGBdiff: ảnh vùng lỗ trước Clear và sau
Undo khớp trong context này. Target03/13 và03/15 có0green diff; năm control4
comparisons và bốn outline comparisons có0green diff. Form body07/17 có0RGBdiff.
Đây là phạm vi raster cụ thể, không phải chứng minh kích thước/topology vật lý.

Cyan predicate R<80/G>100/B>100/abs(G-B)<80 trong ROI[838,307,935,470]
đếm259→1→259,258changed pixels khi Clear; trước/Undo0diff. Giữ nguyên residual:
pixel[862,314] RGB[78,107,136] đã có nguyên giá trị trong baseline03, nằm quanh
cursor/halo, không phải bằng chứng một đoạn Grid còn lại. Không sửa predicate
để ép count về0. Raw entry01/final21 viewport có166green diff/bbox
[765,300,880,579], với cursor/hover ở end10 đầu ca và hole5 cuối ca; không mask
hay claim toàn viewport/whole-image equality. Tất cả nonzero kết quả giữ trong JSON.

## Recovery, cleanup và giới hạn

Click chọn Grid05 đã gửi2/2 và mở modal; helper định chụp main nên báo
`Target appears occluded; screen capture refused`. **Không replay input**.
Fresh native inventory tìm đúng Grid67436962; activate/AX/capture07 đọc và mở
ảnh modal thành công. 06-grid-selected.png không được tạo. Đây là aftercapture
failure có recovery, không phải refusal trước input. Native screenshot kế thừa
UNVERIFIED, không retry/reset ca này; helper/security/transport không đổi.

20appPNGs đã mở;15guarded input receipts gồm14successful aftercaptures,
1failure trên;10click/2popup/3Escape. Mouse packets2/2; native4scroll, không
set_value. Entry log lưu sẵn, final giữ nguyên prefix và bốn dòng mới khớp log ảnh.
Own2edits hoàn tác bằng14/15; parameters giữ, kiểm lại17. Ribbon main label
Cutoff→Grid còn giữ là session UI effect; không gọi full-session restoration.
Next Undo là preexisting Manual microjoint lỗ4: **không chạy**. Không input sau21.
Final inventory userTubeKit23776 giữ cho survey tiếp; preexistingR51PID22856
không đụng. Không process create/close/import/Save/Export/delete/product/OCCT change.
Offline evidence/document QA; production build/testsNOT_RUN, Qt capability unchanged.

## Còn mở và bước đề xuất

**RECORDED_BOUNDED:** selected planarhole, GridCoincide0/X1/Y1 → Clear cutoff
→ mộtUndo. Sáu/11 visible Clear branches có evidence: bridge/microjoint/
compensation/leadin/lead/cutoff; năm còn lại OPEN. FullGP-12/GP-06PARTIAL.
Conner/Manual, counts/offset khác, same-contour process coexistence, line-only
selection, repeat/no-match/empty, multiselect/wholepart/checked/nest/source-sharing,
physical coordinates/grouping IDs/metadata/cache/NC/SaveOpen và thuật toán còn OPEN.

**PROPOSED next:** GP-12 — Clear arc flycut trên fixture có Arc flycut group; kiểm contour/grouping và một Undo. Chưa chạy.
