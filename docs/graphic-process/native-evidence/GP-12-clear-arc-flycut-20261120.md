# GP-12 — Clear arc flycut; contour/grouping và một Undo

2026-11-20. **CLEAR_ARC_FLYCUT_UNGROUPS_EIGHT_SINGLE_UNDO_RECORDED_BOUNDED / GP-12_PARTIAL**.
Scratch8circles/explicitZ; Arc0.001/50/X/segmentOFF200/surfaceON14 tạo group2/end3.
Pick16/Clear18→Esc19: bỏ U-connectors, giữ8 vòng tròn/marker đầu trên/end10.
Serial sau Clear theo route: trái9,8,7,6/phải2,3,4,5 (trên→dưới), khác trước Arc.
Một Undo20 khôi phục group2/U-route/end3; viewportRGB15=20 (0pixel khác).
CleanupUndoArc21/UndoImport25; own3editsUndone. Params không đổi/reopen23=13,
Cancel24. Final26 về square-array gốc/gap4 giữ, checksOFF/Results empty,
no selection/menu/modal; viewportRGB01=26. Không Undo preexisting gap4.
25appPNGs/4manual pages text+fullPNG/comparison đã mở;24receipts:
23aftercaptures success/1failure source05 sent2/2, recover07 không replay.
8fresh loglines/entry-prefix preserved. Nativecapture inheritedUNVERIFIED;
native activation/AX dùng được; không native geometry input hay helper/security change.
14zero raster comparisons; cyan756→0→756. Raw962pixel serial differences
beforeArc→Clear giữ nguyên; không mask hoặc claim physical geometry/internal IDs.
UserTubeKit23776 giữ cho survey, preexistingR51PID22856 untouched; no process
created/closed, Save/Export/product/OCCT/algorithm change. Qt unchanged.
Seven/11 visible Clear branches recorded bounded; fourothersOPEN.
FullGP-12/08PARTIAL. Next proposed: GP-12 — Clear square hole flycut: tạo Square group trên fixture lỗ chữ nhật, kiểm contour/serial/grouping sau Clear và một Undo. Chưa chạy.
Index SHA256 `45f713f8f30e3d040b046aa4581413f119eda9b880d8ab7468b2556b1455a4f0`.


## Nguồn và phạm vi

MANUAL [TubeKit.pdf](../../raytools/TubeKit.pdf) §2.3.8 physical/printed44–46
và §2.3.12 physical/printed48: đọc text và mở lại cả bốn full-page PNG.
Manual nói Clear gỡ process trên graphic/part được chọn, liệt kê Arc flycut;
không mô tả thứ tự contour sau Clear hoặc chi tiết Undo.
[Fixture đã qualify](../fixtures/GP-08-arc-array-r0.md), SHA256
`5e921f889526867dff40afb9d89164c99f1b644a7ad0a2d012af3b057f02898b`.
TubeKit2.0.0.53437 inherited; exe hash
`608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`.
Reused PID23776/HWND8064638, rect[20,0,1384,726], PNG1364×726.
Client/DPI/monitor chưa đo riêng. Manual edition/build match UNKNOWN.

## Workflow và behavior OBSERVED

| Frames | Kết quả thực tế |
|---|---|
|01–05,07|Entry square-array/gap4 cũ. Import scratch Arc array: Auto preview Flat steel Width200; chọn Z nhận80×80/R0. Open source05 sent2/2, aftercapture lỗi; fresh07/log xác nhận import Complete. Không bấm lại.|
|08–11|View menu Top entry thực tế log Bottom view;8lỗ tròn/2ends. Select all hole chọn8, loại2ends; part checksOFF.|
|12–15|Arc form entry0.001mm/max50mm/X/segmentOFF200/surfaceON; không sửa params. Confirm14 một lần→một cyan U-group2, lower end10→3. Esc15 không đổi raster.|
|16–19|Chọn cạnh vòng tròn trên-phải→serial2 magenta. Clear menu→Clear arc flycut18. Không modal/confirm; log Command: Clear arc flycut. Esc19→8green circles không connector, lower end10.|
|20|Một Undo thực tế→Undo: Clear arc flycut; khôi phục U-group2/end3. ViewportRGB khớp15 hoàn toàn trong vùng đã khai báo.|
|21–26|CleanupUndoArc21→serial gốc. Reopen23 full form cùng hash13/Cancel24. UndoImport25→square gốc; Esc26/no modal, gap4 cũ giữ. Không input sau26.|

Clear trả về8 contour rời **nhưng giữ thứ tự theo route Flycut** trong ca này:

| Vị trí trên→dưới | Trước Arc09 | Sau Clear19 |
|---|---|---|
|Cột trái|3,4,7,8|9,8,7,6|
|Cột phải|2,5,6,9|2,3,4,5|

Marker sau Clear trở lại phía trên mỗi vòng tròn, như trước Arc; marker group
trước Clear/Undo nằm bên phải vòng trên-phải. Đây là hiển thị contour/start/order,
không chứng minh internal group IDs, exact 3D topology hay NC semantics.
Clear không tương đương UndoArc: chỉ cleanup UndoArc21 mới trả lại serial ban đầu.

## Evidence/QA và transport

[Structured index](../behavior-survey/GP-12-CLEAR-ARC-FLYCUT-OBSERVATIONS-20261120.json),
[comparison đã mở](../../../debug_output/gp12-clear-arc-flycut-20261120/comparison.png),
[offline analysis](../../../debug_output/gp12-clear-arc-flycut-20261120/EVIDENCE-ANALYSIS.json).
25actual app PNGs được mở riêng;24guarded receipts=15click/6popup/3Escape,
23aftercaptures thành công/1failure. Source05 receipt rõ inserted2/2; final error
“no input sent” không phủ định receipt/log/ảnh07. Đã fresh inventory/activation/AX,
không replay. Commentary ban đầu đọc sai boundary và đã đính chính.
Native capture inheritedUNVERIFIED; không retry/reset mới. Native inventory/AX
và2activations hoạt động; geometry interaction dùng exact-app authorized fallback.
Không đổi helper/security, không raw transport. Doctor xác nhận Python/Pillow/PDF;
model inspection dựa vào actual PNG đã mở, không dựa vào doctor.

14zero raster comparisons, gồm8circle green masks, whole viewportRGB15/20,
cleanup09/24 và entry01/final26, full-form13/23. Cyan tạiROI:756→0→756;
beforeArc→Clear có962RGB differences quanh serial labels, giữ nguyên raw files.
Không full-app-image/session/disk equality. Eight fresh native loglines corroborate
import/Arc/Clear/3Undos; entry log prefix giữ nguyên.

## Cleanup và remaining

3own edits đã Undo (Clear20, Arc21, import25), original square-array/gap4 giữ.
Final26 square-array80×80/R0/t2/L200/eight12×20holes/two ends; no selection,
checksOFF/no Results/modal/mode. Next Undo là Manual microjoint cũ: **không chạy**.
UserTubeKit23776 giữ cho survey tiếp; preexistingR51PID22856 untouched.
Không tạo/đóng GUI process, Save/Export/NC, product/helper/algorithm/OCCT changes.
Qt capabilities không thay đổi; production build/tests không chạy vì chỉ survey/docs.

Seven/11visible branches có bounded evidence: bridge, microjoint, compensation,
leadin, lead, cutoff, arc flycut. Intersecting hole/weldseam compensation/Square
flycut/Move còn OPEN. Riêng ArcClear: multiple groups/subset, mixed processes,
other settings/profile/nest/source sharing, empty/repeat/Redo/persistence OPEN.
Không suy rộng one-group result sang mọi scope. FullGP-12/GP-08 vẫn PARTIAL.

**Kế tiếp đề xuất:** GP-12 — Clear square hole flycut: tạo Square group trên fixture lỗ chữ nhật, kiểm contour/serial/grouping sau Clear và một Undo. Chưa chạy.
