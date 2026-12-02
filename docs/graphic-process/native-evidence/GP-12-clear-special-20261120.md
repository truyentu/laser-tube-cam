# GP-12 — Clear intersecting hole, then Clear weldseam compensation

2026-11-20, Asia/Bangkok. **CLEAR_INTERSECT_AND_WELD_SINGLE_UNDO_RECORDED_BOUNDED / GP-12_PARTIAL**.

Hai nhánh được khảo sát đúng thứ tự user yêu cầu, trên process đã áp dụng thật.
**11/11 visible Clear branches hiện có core evidence bounded**, tính cùng chín nhánh trước.
Đây chưa phải full behavior/algorithm/geometry/persistence acceptance.

## Nguồn và điều kiện

MANUAL [TubeKit.pdf](../../raytools/TubeKit.pdf), SHA256 `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`.
Đọc text và mở full-page PNG physical/printed48–50: §2.3.12 Clear,
§2.4.1 Intersecting hole, §2.4.3 Weldseam compensation; §2.4.2/2.4.4 adjacent context.
Manual nói Clear gỡ specified process của selected graphic/part; trang50 chỉ rõ
Clear weldseam compensation trên selected part. Manual mô tả ý định cắt vuông góc
lỗ mặt cong và bù đường cắt cho thành/tiết diện xiên. Chưa chạy máy.

[Fixture](../fixtures/GP-12-round-hole-oblique45.md): round OD80/t4/L200,
one curved-wall Ø20 branch hole và lower end45°. STEP hash
`0d4ab1dd6a9e809b7a9bde1d9c71a2ff17a0034dc2391405c52ade6ebde50ba9`.
Native Auto nhận Circle D80; explicitZ/import xác nhận t4/L200/three contours.

Reused user TubeKit PID23776/HWND8064638, executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, SHA256
`608f2b4715f66ebf32e421b5d97ae7ede1f3c5090c48df2ca1247e525021a0ba`.
Build2.0.0.53437 inherited; About không mở lại. Rect[20,0,1384,726], PNG1364×726;
client/DPI/monitor chưa đo riêng. Manual edition/build match UNKNOWN.

## OBSERVED — Clear intersecting hole

| Frames | Thao tác và kết quả |
|---|---|
|01–09|Entry square-array/gap4 cũ; import scratch STEP, Auto CircleD80, explicitZ; checksOFF/Results empty.|
|10–12|Normal vector ON, chọn đúng hole2 (chỉ ordinal2 magenta).|
|13–14|Intersect hole → Common, một lần; log `Command: Common`; dải vector hole2 đổi, hai end giữ hiển thị. Menu còn Vertical/Horizontal, chưa Apply hai nhánh đó.|
|15–16|Clear → Clear intersecting hole, không modal/Confirm; log đúng tên. Trả dải vector về trước Common; giữ hole2 và hai end/ordinals.|
|17|Một actual Undo: log `Undo: Clear intersecting hole`, khôi phục dải vector Common.|
|18–19|Cleanup UndoCommon, rồi Esc; về baseline Normal vector ON/no selection. Không Undo import lúc này để dùng tiếp cho Weld.|

Viewport RGB[305,134,1338,599]:12=16,14=17,12=18,11=19 đều **0 pixel khác**.
12→14 khác631pixel trong bbox[845,397,898,437], phân biệt process output với no-op.
Đây là screenshot/display evidence, không phải native vector-coordinate equality.

## OBSERVED — Clear weldseam compensation

| Frames | Thao tác và kết quả |
|---|---|
|20–21|No selection/checksOFF → Weldseam menu → `Compensate all section`: log Command rồi Cancel; viewport19=21. Không Undo no-op này.|
|22–24|Click trong projected part region chọn cả part (ordinals1/2/3 magenta; filename22 nói end3 nhưng thực tế whole-part selection). Cùng command một lần → header/sidebar Length200→196mm, dải vector/đường đổi; không Cancel.|
|25,28–30|Clear menu25; attempt hướng tới26 bị REFUSED_OR_FAILED trước receipt, không có26PNG. Capture27 bị `Target appears occluded; screen capture refused`. Fresh native inventory/activation/AX, fresh28: Length196/selected part/no Clear log; mở menu29 rồi Clear weldseam compensation30. Không replay input cũ. Length196→200, contour/vector về trước Weld.|
|31|Một actual Undo: `Undo: Clear weldseam compensation`; Length200→196, khôi phục đường/vector đã bù.|
|32–36|Cleanup UndoCompensateAll32→200; Normal vector OFF34; UndoImport35; Esc36. Về part gốc/gap4. Tooltip35 cho biết next Undo là preexisting Manual microjoint: **DO NOT RUN**.|

Trong region chứa contour/vector[560,160,1100,520],22=30 và22=32 có0pixel khác.
24→31 sau Undo có **148 RGB pixels khác**, chỉ R/B sáng hơn dọc contour1,
G channel không khác. [Detail](../../../debug_output/gp12-clear-special-20261120/weld-undo-detail.png) đã mở.
OBSERVED: Length và dạng đường/vector khôi phục. INFERRED: có thể liên quan overlay/rendering;
nguyên nhân nội bộ **OPEN**, không claim exact RGB/geometry parity.
Không suy từ chênh Length4mm thành quy tắc tổng quát theo thickness.

## Evidence QA và giới hạn

[Structured index](../behavior-survey/GP-12-CLEAR-SPECIAL-OBSERVATIONS-20261120.json), SHA256
`0eec0c392ebfe386296d67338de63c684f6cd4301809e7a82a0de08814571878`.
[Raw run](../../../debug_output/gp12-clear-special-20261120/01-entry.png) /
[offline analyzer](../../../debug_output/gp12-clear-special-20261120/analyze_evidence.py) /
[analysis](../../../debug_output/gp12-clear-special-20261120/EVIDENCE-ANALYSIS.json).
34actual app PNGs mở riêng (01–25,28–36; không26/27), ba full manual PNG,
ba derived comparisons đã mở: [Intersect](../../../debug_output/gp12-clear-special-20261120/intersect-comparison.png),
[Weld](../../../debug_output/gp12-clear-special-20261120/weld-comparison.png), detail148pixel.
32successful fallback receipts:20click/8popup-click/3Escape/1filename.
Refusal từ25 không tạo receipt; diagnostic riêng của input refusal không được giữ do output filter,
nên không khẳng định nguyên nhân input refusal. Occlusion diagnostic của capture27 đã thấy;
fresh28/AX/log xác nhận process còn applied, rồi dùng menu mới. Có gián đoạn thời gian
giữa25 và28; không dùng lại snapshot25. Helper/exact-app guards/security không sửa.
Native capture inheritedUNVERIFIED; native inventory/AX/activation dùng được.

17raster comparisons,9zero; giữ toàn bộ raw differences. Box[560,160,1100,530]
có64pixel pointer/glow tại mép dưới khi so22/30 và22/32;24/31 có212pixel
(64boundary+148contour). Raw viewport24/31 khác7726pixel, entry01/final36 khác7732pixel
gồm pointer/glow và overlay; không mask, không tăng tolerance, không claim full viewport equality.
Region eight-hole array[738,210,912,520] và riêng preexistinggap4[763,297,800,347]
entry/final đều0pixel khác. New log15lines/entry-prefix giữ nguyên.

## Cleanup, remaining và next

Năm own history edits đã Undo: ClearIntersect17/Common18/ClearWeld31/Weld32/Import35.
Normal vector về OFF; final36 no selection/menu/modal, part checksOFF, Results empty,
gốc square-array/thickness2/L200/8holes/2ends/gap4 retained. No input after36.
History/log/redo stack khác entry; không native Save/Export/file-byte invariance claim.
TubeKit23776 giữ cho survey tiếp; preexisting R51PID22856 untouched. Một existing DRAW
console chạy offline tạo fixture rồi thoát; không TubeKit/Qt GUI mới, không GUI bị đóng;
entry/final process inventory khớp. Không product/helper/approved/global changes,
không algorithm/OCCT producer implementation hay production build/tests.

11visible Clear cores bounded: bridge, microjoint, compensation, leadin, lead,
cutoff, Arc flycut, Square flycut, Move, Intersecting hole, Weldseam compensation.
FullGP-12 vẫn **PARTIAL**. Hai ca mới còn OPEN: Vertical/Horizontal Clear,
exact native coordinates/vector/topology và Weld thickness/offset rule;
same-contour mixed process retention/order, subset-vs-whole-part/multiple checked/empty/repeated
Clear, nest/source sharing, Redo, cache/revision/persistence. Full Special Process
chưa survey xong chỉ từ hai dependency probes này.

**Kế tiếp đề xuất:** GP-13 — xác minh visible control/tooltip/identity của AX-listed
`Outer/Inner cut`; read-only trước khi chọn behavior probe. Chưa chạy. GP-11 Delete
vẫn MANUAL_ONLY, tách placement context và action-time confirmation theo policy.
