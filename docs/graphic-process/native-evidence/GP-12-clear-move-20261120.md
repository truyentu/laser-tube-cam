# GP-12 — Clear move; vị trí contour và một Undo

2026-11-20. **CLEAR_MOVE_RESTORES_ORIGINAL_POSITION_SINGLE_UNDO_RECORDED_BOUNDED / GP-12_PARTIAL**.
Selectedhole5/MoveX3Y6mm07→solid08 shifted green contour/white original outline.
Clear11/Esc12 returns original target/whole8hole-array RGB=01; serials unchanged,
gap4 retained. One actual Undo13 restores shifted contour/white overlay;
whole viewportRGB08=13 (0pixel khác). CleanupUndoMove14; own2editsUndone.
Post-cleanup Move/no selection sends2/2 but no form; expected-title capture fails.
Fresh16/no replay, select17→form18 X0/Y0 matches03, Cancel19/Esc20.
Final20 original part/array/target/gap4; checksOFF/Results empty/no selection/modal.
19appPNGs (no15)/2manual pages text+fullPNG/two derived comparisons đã mở.
15fallback receipts=11click/1popup/3Escape;14aftercapture success/1failure,
plus native2set_value/1Tab.4fresh loglines/entry-prefix retained.
12raster checks/9zero; two raw310pixel differences at[856,134,923,139] are
ribbon hover spill at viewport top, preserved; no full entry/final viewport match.
Target bboxes are screen pixels only; no new native mm/physical topology measurement.
Nativecapture inheritedUNVERIFIED; exact-app helper/security unchanged.
TubeKit23776 retained for survey; preexistingR51PID22856 untouched; no GUI process
created/closed, import/Save/Export/product/OCCT/algorithm change. Qt unchanged.
Nine/11visible Clear branches bounded; intersecting hole/weldseam compensation OPEN.
FullGP-12/09PARTIAL. Next proposed: GP-12 — Clear intersecting hole: qualify một lỗ có Intersecting hole process, rồi kiểm Clear và một Undo. Chưa chạy.
Index SHA256 `5799b6dc6495a69b9b5b2dd3b6bb3da18aaee0b791ca25b004b38b28306a3f00`.


## Nguồn và phạm vi

MANUAL [TubeKit.pdf](../../raytools/TubeKit.pdf) §2.3.9 physical/printed46
và §2.3.12 physical/printed48: text và cả2full-page PNG đã mở lại.
Manual nói Move tịnh tiến selected graphic theo X/Y; ví dụX3/Y6 không là default.
Clear gỡ specified process trên graphic/part được chọn, menu có Clear move.
Manual không mô tả Undo/selection highlight/process composition.
Edition/build match UNKNOWN. Exact exe SHA256
`608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`;
TubeKit2.0.0.53437 inherited/About không mở lại; PID23776/HWND8064638,
rect[20,0,1384,726], PNG1364×726. Client/DPI/monitor chưa đo riêng.

Part đang mở là `gp08-square-array-r0-20261119`,80×80/R0/t2/L200,
8sharp12×20holes/2ends,2×4/pitch40. STEP SHA256
`f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3`.
Không import/tạo fixture mới. Lỗ4 có preexisting Microjoint gap ở cạnh dưới;
chỉ chọn lỗ5 kín (cột phải, hàng thứ2), checksOFF/Results empty.
Bottom view/serial/start markers kế thừa và không đổi.

## Workflow OBSERVED

| Frames | Kết quả trực tiếp |
|---|---|
|01–03|Entry8lỗ/2ends/gap4; chỉ chọn5, mở Move với X0/Y0mm.|
|04–06|Native set_value X3, Y6; Tab để commit/focus exit. FreshAX và PNG06 xác nhận3mm/6mm.|
|07–08|Confirm07 một lần, log Command: Move; Esc08→green contour5 dời xuống-trái trên Bottom view, white original-position outline ở vị trí cũ. Serial5 giữ.|
|09–12|Pick cạnh moved5→magenta5; Clear menu→Clear move11 một lần. Không warning/modal; log Command: Clear move. Esc12→contour5 về vị trí gốc, overlay trắng mất; array RGB khớp01.|
|13|Một Undo thực tế→Undo: Clear move; contour đã Move và white source outline xuất hiện lại. Whole viewport RGB08=13.|
|14|CleanupUndoMove→Undo: Move; baseline array/target trở lại; tooltip next Undo=Manual microjoint cũ, không chạy tiếp.|
|16–20|Sau click Move từ14/no selection không có form; receipt sent2/2, aftercapture title Move không tồn tại (không có15PNG). Fresh16 xác nhận main/no dialog. Select17→Move18 mở0/0, Cancel19/Esc20. Không replay click bất định.|

Clear **gỡ Move trên contour được chọn và đưa green contour về original position**
trong ca one-Move/one-hole này. Một Undo của Clear phục hồi trạng thái Move trước đó.
Hình chữ nhật vẫn kín,8hole serials/2ends không đổi; không thấy group mới.
Đây là display/path behavior, không chứng minh BRep/internal process ownership.

## Vị trí và contour

| State | Green screen bbox [left,top,right,bottom), pixel |
|---|---|
|Original01|[853,300,880,345]|
|Move08|[846,313,874,357]|
|Clear12|[853,300,880,345]|
|One Undo13|[846,313,874,357]|
|Cleanup20|[853,300,880,345]|

Bbox lấy từ green predicate trên ảnh, có ảnh hưởng raster/marker/linewidth;
không dùng làm phép đo mm hoặc xác định global XYZ. TargetROI RGB01=12=20;
RGB08=13. Entire8hole-array RGB01=12=20; other-hole controls và gap4 giữ.
Marker/serial5 về cùng vị trí gốc sau Clear, về moved position sau Undo.
White pixels trong targetROI còn chứa label/marker, không được diễn giải như
toàn bộ source outline hoặc số cạnh. Không đo lại native2D coordinates lần này.
[GP-09 measured core](GP-09-move-20261119.md) là evidence lịch sử riêng,
không chuyển các tọa độ đó thành measurement của ca hiện tại.

## Evidence và transport QA

[Structured index](../behavior-survey/GP-12-CLEAR-MOVE-OBSERVATIONS-20261120.json),
[comparison đã mở](../../../debug_output/gp12-clear-move-20261120/comparison.png),
[top boundary detail](../../../debug_output/gp12-clear-move-20261120/top-boundary-detail.png),
[offline analysis](../../../debug_output/gp12-clear-move-20261120/EVIDENCE-ANALYSIS.json).
19actualPNGs mở riêng,15fallback receipts=11click/1popup/3Escape;
14successful aftercaptures/1expected-title failure, input actually sent2/2.
Fresh inventory/main16 xác nhận không có Move form; không click lại cùng context.
Native2set_value/1Tab có freshAX+afterPNG; không native geometry input.
Native screenshot inheritedUNVERIFIED; fallback/executable/hash/foreground guards
giữ nguyên, không helper/security change. Không activation mới hoặc runtime reset.

12raster comparisons/9zero: whole viewport08/13; entire hole array01/12 và01/20;
target01/12 và08/13; form03/18; unselected gap4/above/below control regions.
Move target green changes400pixels. Whole viewport01/12 và01/20 có cùng310RGB
differences trong[856,134,923,139], nằm ở ribbon hover glow tràn qua mép trên
viewport (detail đã mở). Giữ rawảnh/differences, không mask/tăngtolerance;
không claim full entry/final viewport/session/disk equality.
4fresh loglines và entry prefix giữ nguyên xác nhận Move/Clear/2Undos.
Lần Move/no selection sau cleanup và edited form Cancel không thêm loglines;
không suy rộng thành mọi empty-selection hoặc history behavior.

## Cleanup và remaining

Own2edits đã Undo: Clear13, Move14. Formreopen18 reset0/0 như03; Cancel19,
final20 no selection/menu/modal/mode, checksOFF/Results empty; gap4 cũ giữ.
No input after20. Next Undo preexisting Manual microjoint — **DO NOT RUN**.
History/log/redo stack khác entry; không Save/Export/persistence acceptance.
UserTubeKit23776 giữ cho survey; preexistingR51PID22856 untouched;
không tạo/đóng GUI process. Qt/product/OCCT/algorithm/helper unchanged;
không production build/tests vì chỉ survey/docs và offline evidence QA.

Nine/11visible Clear branches recorded bounded: bridge, microjoint,
compensation, leadin, lead, cutoff, arc flycut, square hole flycut, move.
Intersecting hole/weldseam compensation còn OPEN. Move Clear repeated accumulated
Move/multiselect/wholepart/checkbox/empty/repeat/Redo/mixed processes/nest/shared
source/other faces/curved/coordinates/physical geometry/cache/disk OPEN.
FullGP-12/GP-09 vẫn **PARTIAL**; không algorithm/implementation gate.

**Kế tiếp đề xuất:** GP-12 — Clear intersecting hole: qualify một lỗ có Intersecting hole process, rồi kiểm Clear và một Undo. Chưa chạy.
