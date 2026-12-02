# GP-12 — Clear square hole flycut; contour/grouping và một Undo

2026-11-20. **CLEAR_SQUARE_FLYCUT_UNGROUPS_EIGHT_SINGLE_UNDO_RECORDED_BOUNDED / GP-12_PARTIAL**.
Scratch8sharp rectangles12×20mm/explicitZ; Square1mm/Y/segmentOFF200/surfaceOFF14
tạo group2/32sublabels/end3. Pick16/Clear18→Esc19 bỏ cyan route/sublabels,
trả8closed rectangles/end10; green masks khớp08. Serial sau Clear trái2,3,4,5/
phải6,7,8,9, khác baseline trái3,4,7,8/phải2,5,6,9 (trên→dưới).
Một Undo20→group2/end3/route/sublabels; Esc21 viewportRGB=15 (0pixel khác).
Log Undo ghi Square hole flycut, không có Clear; group label về white, không
giữ magenta selection16 (129pixel khác). CleanupUndoSquare22/UndoImport26;
own3editsUndone. Params24=13/Cancel25. Final27 original square-array/gap4 giữ,
checksOFF/Results empty/no selection/menu/modal; viewportRGB01=27.
27appPNGs/3manual pages text+fullPNG/comparison đã mở;24successful receipts,
15click/6popup/3Escape; no failure/replay.8fresh loglines/entry-prefix retained.
13zero raster comparisons; cyan2900→0→2900. Raw1169serial pixel changes và
154pixel Mark overlay08/25 được giữ, không mask hoặc claim physical geometry.
Nativecapture inheritedUNVERIFIED; native inventory/AX và exact-app fallback
được dùng; không helper/security change. TubeKit23776 giữ cho survey;
preexistingR51PID22856 untouched; no GUI process created/closed, Save/Export,
product/OCCT/algorithm change. Qt unchanged. Eight/11visible Clear branches
bounded; intersecting hole/weldseam compensation/move OPEN. FullGP-12/08PARTIAL.
Next proposed: GP-12 — Clear move trên một contour đã Move: kiểm vị trí/contour sau Clear và một Undo. Chưa chạy.
Index SHA256 `0d5cd298a02e5ec3161c9706fdb9369e8c4e34311eb5580a924af6b5ac986d8c`.


## Nguồn và phạm vi

MANUAL [TubeKit.pdf](../../raytools/TubeKit.pdf) §2.3.8 physical/printed45–46,
§2.3.12 physical/printed48: text và cả3full-page PNG đã mở trong ca này.
Manual nói Square flycut cho rectangular arrays, chamfered rectangles không hỗ trợ;
Clear gỡ process được chỉ định trên selected graphic/part. Không mô tả serial
order sau Clear hoặc Undo. Manual edition/build match UNKNOWN.
TubeKit2.0.0.53437 inherited; About không mở lại. Exact exe hash
`608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`;
PID23776/HWND8064638, rect[20,0,1384,726], PNG1364×726.
Client/DPI/monitor chưa đo riêng; nativecapture inheritedUNVERIFIED.

Fixture là **bản sao nguyên bytes** của Square array đã qualify:
`debug_output/tubekit-b02/fixtures/gp12-clear-square-r0-20261120.step`, SHA256
`f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`.
80×80/R0/t2/L200,8sharp12×20mm holes,2×4/pitch40. Import thành part riêng
để giữ original gap4; không thay geometry STEP. Auto preview Flat steel Width200;
explicitZ nhận đúng80×80/R0. Import ProfileON/Lead-in3/Lead-out3mm, nested và
only-outerOFF không sửa. Không khảo sát process coexistence trên scratch.

## Workflow OBSERVED

| Frames | Hành vi thực tế |
|---|---|
|01–06|Entry original/gap4. Add/Open fixture copy, explicitZ, import Complete. Original không sửa.|
|07–10|View menu Top entry thực tế log Bottom view;8rectangles/2ends. Select all hole10 chọn8lỗ, loại2ends; checksOFF.|
|11–15|Square form12, fresh13 sau resume: deviation1mm/Y/segmentOFF200/surfaceOFF. Confirm14 một lần→group2/32nhãn2_1..2_32/cyan route/end3. Esc15 không đổi raster.|
|16–19|Pick cạnh trái lỗ trên-trái→group2 magenta/dotted. Clear menu17→Clear square hole flycut18; không modal/cảnh báo; log xác nhận. Esc19→8green closed contours, không route/sublabels, end10.|
|20–21|Một Undo20 phục hồi group/route/sublabels/end3. Group label white thay magenta16. Esc21: whole viewport RGB trùng15 hoàn toàn.|
|22–27|CleanupUndoSquare22→original serials. Form24=13/Cancel25. UndoImport26→original part. Final27 no selection/menu/modal; original gap4 giữ. Không input sau27.|

| Vị trí trên→dưới | Trước Square08 | Sau Clear19 |
|---|---|---|
|Cột trái|3,4,7,8|2,3,4,5|
|Cột phải|2,5,6,9|6,7,8,9|

Clear khôi phục8contours rời, **không trả lại original serial order**.
Marker sau Clear ở giữa cạnh phải mỗi rectangle, như baseline08. Chỉ cleanup
UndoSquare22 trả lại serial ban đầu. Đây là quan sát display/contour/order;
không suy ra internal group IDs, exact BRep/3D topology, process ownership hoặc NC.

Native log đáng chú ý: tạo Square ghi `Square hole flycut`; Clear ghi
`Command: Clear square hole flycut`; UndoClear20 và cleanupUndoSquare22 đều ghi
`Undo: Square hole flycut`. Vì vậy log label một mình không phân biệt hai bước;
ảnh20/21 và22 mới xác nhận kết quả tương ứng. UndoClear không giữ magenta highlight.

## Evidence và QA

[Structured index](../behavior-survey/GP-12-CLEAR-SQUARE-FLYCUT-OBSERVATIONS-20261120.json),
[comparison đã mở](../../../debug_output/gp12-clear-square-flycut-20261120/comparison.png),
[offline analysis](../../../debug_output/gp12-clear-square-flycut-20261120/EVIDENCE-ANALYSIS.json).
27actual app PNGs mở riêng;24guarded receipts đều có aftercapture thành công,
15click/6popup/3Escape. Native inventory/AX entry/form/final; một activation
đầu ca; native screenshots chưa kiểm lại. Không input replay/helper/security change.

17raster checks/13zero:8rectangle green masks, whole viewport15/21, entry01/final27,
form13/24 và các predicate checks. Cyan2900→0→2900 trong ROI đã khai báo.
Raw1169RGB changes08/19 nằm quanh serials;129changes16/20 ởgroup label
magenta→white;154changes08/25 ởMark overlay[1308,375,1335,386]. Giữ nguyên
ảnh/raw differences; không mask hoặc gọi whole-app/session/disk equality.
8fresh native loglines, toàn bộ entry prefix giữ nguyên.

## Cleanup và remaining

3own edits Undo: Clear20, Square22, import26. Params không đổi/Cancel25.
Final27 original8holes/2ends/gap4/no selection/menu/modal/checksOFF/Results empty.
Next Undo là preexisting Manual microjoint: **không chạy**. History/log/redo
stack khác entry; không Save/Export. Bản sao STEP giữ làm evidence.
UserTubeKit23776 giữ cho survey tiếp; preexistingR51PID22856 untouched;
không tạo/đóng GUI process. Qt/product/helper/OCCT/algorithm unchanged;
không chạy production build/tests vì chỉ native survey và docs.

Eight/11visible Clear branches có bounded evidence: bridge, microjoint,
compensation, leadin, lead, cutoff, arc flycut, square hole flycut.
Intersecting hole/weldseam compensation/move OPEN. Square-specific multiple
groups/subset/other settings/curved/nest/shared-source/empty/repeat/Redo/mixed
processes/persistence và physical geometry/internal IDs/cache vẫn OPEN.
FullGP-12/GP-08 **PARTIAL**; không upgrade approval/engine acceptance.

**Kế tiếp đề xuất:** GP-12 — Clear move trên một contour đã Move: kiểm vị trí/contour sau Clear và một Undo. Chưa chạy.
