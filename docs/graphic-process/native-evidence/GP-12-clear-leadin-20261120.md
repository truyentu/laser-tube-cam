# GP-12 — Clear leadin giữ Microjoint; một Undo

2026-11-20, Asia/Bangkok. **CLEAR_LEADIN_PRESERVES_MICROJOINT_UNDO_RECORDED_BOUNDED**.
Clear leadin gỡ Lead-in trên contour được chọn, giữ gap Microjoint; một Undo
khôi phục Lead-in cùng gap. Đây là kết quả **OBSERVED** trên một lỗ phẳng,
không phải kết luận cho toàn GP-12/GP-02/GP-05; các card vẫn **PARTIAL**.

[Card](../behavior-survey/functions/GP-12-clear-process.md) ·
[Index](../behavior-survey/GP-12-CLEAR-LEADIN-OBSERVATIONS-20261120.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP12-CLEAR-LEADIN-20261120.md).
Index SHA256 `8fba12bb4974589535f9777812b6cba2572a906bc0efbc2432a51daee1f8d1ef`.

## Nguồn và điều kiện

MANUAL §2.3.12 trang physical/printed48: Clear gỡ specified process trên
graphic/part được chọn; menu minh họa có mục riêng cho lead-in và lead-out.
§2.3.2 trang35–36 mô tả Lead type/angle/length; §2.3.5 trang40 mô tả Microjoint.
Đã đọc text và mở cả bốn ảnh toàn trang. Manual không xác nhận riêng việc
giữ Microjoint khi Clear leadin; kết luận này đến từ app thật.
Hash PDF/executable/fixture được kiểm lại trong index. Build2.0.0.53437 kế thừa,
không mở About. Không kiểm thuật toán nội bộ hay LaserTubeCam ở ca này.

Tái sử dụng userTubeKit PID23776/HWND8064638/EmpowerTubekit,
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726]/PNG1364×726.
DPI chưa đo lại. Fixture `gp08-square-array-r0-20261119`: rectangular
80×80/R0/t2/L200, tám lỗ12×20mm/hai ends, RenderingOFF, Results empty,
part/library checksOFF. Không import. Lỗ4 đã có gap từ trước, giữ làm control;
chỉ chọn lỗ5 sạch cho Set lead và Clear. Hai lượt zoom trước thử, đảo ngược cuối ca.

Form Lead đầu ca05: cả in/out Line90°/3mm, All, cutoffOFF/holeON,
hai position flagsOFF. Đổi Selected, inLine90°/6mm, outN/A → Confirm11.
Esc12 cho thấy đoạn thẳng vào trong từ cạnh phải. ManualMicrojoint13 xác nhận
2mm/auto-startOFF; Confirm14, pick một lần cạnh đáy15, Esc16.
**6mm/2mm là thông số nhập, không có đo endpoints mới trong lượt này.**

## Kết quả trên app

| Trạng thái | Lead-in | Microjoint gap | Bằng chứng |
|---|---|---|---|
| Trước Clear, solid16 | Có | Có ở cạnh đáy |[16](../../../debug_output/gp12-clear-leadin-20261120/16-before-clear-solid.png)|
| Chọn riêng5 → Clear leadin19 → Esc20 | Không còn | Giữ |[20](../../../debug_output/gp12-clear-leadin-20261120/20-cleared-solid.png)|
| Một Undo21 → Undo: Delete lead | Khôi phục | Vẫn giữ |[21](../../../debug_output/gp12-clear-leadin-20261120/21-undo-clear.png)|
| Cleanup Undo manual placement22 | Giữ | Không còn |22|
| Cleanup Undo Set lead23 | Về baseline | Không còn |23|

Menu18 có **Clear leadin**, ngay trên **Clear lead**; ca này chỉ chạy mục đầu.
Log gọi thao tác này `Command: Delete lead`, Undo gọi `Undo: Delete lead`.
Không có cảnh báo/dialog thêm. Lỗ4 không selected và giữ nguyên gap qua setup,
Clear, Undo và cleanup. Chưa kiểm mục Clear lead có thực sự chỉ gỡ lead-out.

[Ảnh ghép từ crop thật16/20/21](../../../debug_output/gp12-clear-leadin-20261120/comparison.png)
đã mở kiểm; không phải ảnh dựng geometry.

## Kiểm raster và giới hạn

20 so sánh có0 changed pixels trong phạm vi ghi trong JSON: tám control4,
Lead-only12/22, ba vùng Lead, gap20/21 và các vùng cleanup/form khác.
Vùng Lead[889,386,937,391] có47green pixels trướcClear,0 sauClear,47 sauUndo.
Ở hàng y473, Clear20 vàUndo21 đều thiếu green tại x869..886 inclusive.
Đây là tọa độ raster, không chứng minh chiều rộng vật lý hay metadata equality.

Giữ nguyên tất cả kết quả khác0: target16/21 và gap16/20 khác3pixels tại
x887..889/y473 do marker đỏ/antialias của pick được vẽ lại thành green;
baseline03/cleanup23/31/33 khác64green pixels ở[850,302,882,304] quanh cursor
trên cạnh trên; viewport01/final35 khác97green pixels quanh hover/cursor lỗ5.
Body form05/32 khác4475RGB pixels; ảnh chênh lệch đã mở cho thấy halo/trail
ở header/cạnh phải. In-fields ROI khác35RGB pixels, scope/out/position ROI0.
Giá trị controls được kiểm bằng hình; không gọi cả form byte-identical.
Không đổi predicate/tăng tolerance/mask kết quả để khẳng định full-image PASS.

## Khôi phục, vận chuyển input và process

Undo21/22/23 gỡ ba thay đổi thử. Reopen24 còn nhớ6/N/A/Selected.
25–29 khôi phục field đầu ca; Confirm30 thực sự thêm Lead trên các lỗ,
nên **Undo riêng lần Set lead này31**. Reopen32 xác nhận in/outLine90°/3mm,
All/cutoffOFF/holeON/position flagsOFF; Cancel33. Own4 geometry edits đãUndo;
form parameters khác history, không claim session/disk equality.
ManualMicrojoint2/OFF không đổi; Batch không mở. **Next Undo là preexisting
Manual microjoint: không chạy.** Final35wholepart, không selection/modal,
checksOFF/Results empty, lỗ4giữ gap/lỗ5kín. Không input sau35.

Inspire doctor có Python/Pillow/PDF/browser và tool mở ảnh thực sự dùng được.
Trước baseline01, hai capture từ chối foreground, một từ chối occlusion;
native activation/identity+sample-hit read-only và fresh capture khôi phục.
Không chỉnh contour trước ảnh01. Native recovery screenshot vẫn FrameArrived
timeout một lần; inheritedUNVERIFIED, không reset/lặp/new transport.
35actual appPNGs đều mở;28fallback packets thành công20click/5popup/3Escape,
mỗi mousepacket2/2, không lỗi aftercapture/replay. Native4scroll/2set_value.
Chín dòng finalAX log lưu và khớp visible log; không có saved whole-entry-prefix
assertion. Helper/security không đổi. Bộ kiểm evidence/hash/raster/log PASS;
production build/testsNOT_RUN vì không đổi sản phẩm.

Final inventory: userTubeKit23776 giữ cho survey tiếp, preexistingR51PID22856
không đụng; không tạo/đóng process. Không Save/Export/import/xóa file/sửa
product/helper/SDK/OCCT/algorithm/approval. Qt capability unchanged.
[Evidence QA](../../../debug_output/gp12-clear-leadin-20261120/EVIDENCE-ANALYSIS.json).

## Còn mở và đề xuất tiếp

Ca Clear leadin trên selected planarhole có Line-in+manualMicrojoint đã
**RECORDED_BOUNDED**. Bốn/11 visible Clear branches có bounded evidence;
bảy còn lại OPEN. Lead-out/arc/coexistence/order đảo, repeated/no-match/empty,
multiselect/whole-part/checked/nest/source-sharing riêng Clear leadin,
physical remap/metadata/cache/NC/SaveOpen vẫn OPEN.

**PROPOSED:** GP-12 — Clear lead (mục ngay dưới Clear leadin): trên contour có Lead-in, Lead-out và Microjoint, xác minh process bị gỡ/được giữ và một Undo. Chưa chạy.
