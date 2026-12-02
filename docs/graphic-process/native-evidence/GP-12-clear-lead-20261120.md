# GP-12 — Clear lead gỡ Lead-out; giữ Lead-in và Microjoint

2026-11-20. **CLEAR_LEAD_REMOVES_OUT_PRESERVES_IN_MICROJOINT_UNDO_RECORDED_BOUNDED / GP-12_PARTIAL**.
Selected hole5: inLine90°/6mm + outLine45°/4mm → ManualMicrojoint2mm/auto-startOFF.
Clear lead20 (immediately below Clear leadin) logs Delete lead-out; solid21
loses diagonal Lead-out, keeps horizontal Lead-in and gap. One Undo22 restores
Lead-out; unselected preexisting4gap retained. Own4editsUndone22/23/24/32,
including form-restore application31; entry form verified33. Final36wholepart,
no selection/modal; checksOFF/Results empty, zoom restored,4gap kept/5closed.
36appPNGs/fourmanual pages text+fullPNG/derived comparison inspected;
24successful guarded receipts(18click/3popup/3Escape), native4scroll/6set_value.
Nine fresh log lines/entry-prefix preserved; no new capture refusal, input replay
or aftercapture failure. Nativecapture inheritedUNVERIFIED; helper/security unchanged.
Red pick-marker3pixels and final cursor97pixels retained; no full-image/physical
geometry/metadata/cache/NC/disk equality. UserTubeKit23776 retained for survey;
preexistingR51PID22856 untouched; no process created/closed or Save/Export/import.
Five/11 visible Clear branches recorded bounded; sixothersOPEN.
FullGP-12/02/05PARTIAL; Qt capability unchanged; no product/OCCT/algorithm change.
Next proposed: GP-12 — Clear cutoff trên fixture có Grid cutoff: xác minh contour/grouping bị gỡ hoặc khôi phục và một Undo. Chưa chạy.
Index SHA256 `6d3848839feb9b0b837428e55de5e0f0de6ee3a01f259897975bd2061bc7f7a8`.


[Card](../behavior-survey/functions/GP-12-clear-process.md) ·
[Index](../behavior-survey/GP-12-CLEAR-LEAD-OBSERVATIONS-20261120.json) ·
[Checkpoint](../../ui-inspire/CHECKPOINT-GP12-CLEAR-LEAD-20261120.md).

## Nguồn và điều kiện

MANUAL §2.3.12, physical/printed48: Clear gỡ specified process trên graphic/part
được chọn; hình menu có mục riêng lead-in và lead-out. §2.3.2 trang35–36 mô tả
Lead type/angle/length; §2.3.5 trang40 mô tả Microjoint. Đã đọc text và mở bốn
ảnh full-page trong ca này trước compaction. Manual không chứng minh việc giữ
process khác khi Clear; kết luận bên dưới lấy từ app thật. Hash PDF/EXE/STEP
đã kiểm lại; build2.0.0.53437 kế thừa, About không mở. Không kiểm thuật toán nội bộ.

Tái sử dụng TubeKit `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID23776,
HWND8064638/EmpowerTubekit, rect[20,0,1384,726]/PNG1364×726; DPI chưa đo mới.
Fixture `gp08-square-array-r0-20261119`: rectangular80×80/R0/t2/L200, tám lỗ
12×20mm/hai ends. RenderingOFF, checksOFF/Results empty. Không import mới.
Lỗ4 có gap từ trước, giữ làm control. Chỉ chọn lỗ5 sạch để Set lead/Clear.

Entry06: cả in/outLine90°/3mm, All graphic, cutoffOFF/holeON,
hai position flagsOFF. Ca11 đổi Selected/in90°6mm/out45°4mm → Confirm12.
Solid13 thấy hai đoạn phân biệt: ngang vào trong từ cạnh phải và chéo xuống-trái.
Microjoint14 xác nhận2mm/auto-startOFF → Confirm15 → một pick cạnh đáy16 → Esc17.
**Các độ dài/góc là input; không đo endpoints mới và không suy ra công thức.**

## Kết quả native

| Trạng thái | Lead-in ngang | Lead-out chéo | Microjoint | Evidence |
|---|---|---|---|---|
| Trước Clear | Có | Có | Có gap đáy | [17](../../../debug_output/gp12-clear-lead-20261120/17-both-gap-solid.png) |
| Clear lead20 → Esc21 | Giữ | Gỡ | Giữ gap | [21](../../../debug_output/gp12-clear-lead-20261120/21-after-solid.png) |
| Một Undo22 | Giữ | Khôi phục | Giữ gap | [22](../../../debug_output/gp12-clear-lead-20261120/22-undo-clear.png) |

Menu19 xác minh đúng **Clear lead**, ngay dưới **Clear leadin**; không chạy nhầm
mục trên. Log20 `Command: Delete lead-out`, Undo22 `Undo: Delete lead-out`.
Không có dialog/warning thêm. Lỗ4 không selected, gap giữ qua setup/Clear/Undo.
Điều này phân biệt được ý nghĩa nhãn Clear lead ở build/context này: nó gỡ
Lead-out. Không mở rộng kết luận sang mọi type/scope/process khác.

[Ảnh ghép crop thật17/21/22](../../../debug_output/gp12-clear-lead-20261120/comparison.png)
đã mở kiểm; không phải ảnh dựng geometry.

## Raster và giới hạn kết luận

Lead-out ROI[910,392,935,417] có41green pixels trước,0sau,41sauUndo;
before/Undo0diff. Horizontal core[889,388,935,389]0diff trước/sauClear.
ROI Lead-in rộng hơn có2diff tại[935,389,936,391], đúng chỗ đầu đoạn chéo bị gỡ;
giữ kết quả raw này, không tuyên bố toàn ROI Lead-in pixel-identical.
Gap21/22 có0diff; tại y473 đều thiếu green x869..886 inclusive.
Before17→Clear21 và Before17→Undo22 khác3green pixels tại x887..889/y473
vì marker đỏ của pick được vẽ lại green. Ảnh ghép cho thấy marker này; không
đồng nhất marker với Microjoint metadata hay claim target RGB equality.

Tám so sánh control4 có0diff. Riêng application31 tạm thêm Lead trên tất cả
lỗ khi lưu lại form: control4 khác31green pixels; Undo32 đưa control về baseline.
Target04/24 và cleanupviewport24/34 có0green diff. Body form06/33 có0RGB diff.
Entry02/final36 viewport có97green diff quanh cursor/hover lỗ5, bbox
[853,300,880,318]; giữ raw, không mask/tăng tolerance để gọi whole-image PASS.
Các kiểm tra này là raster evidence, không chứng minh kích thước vật lý,
topology, metadata, cache, NC hay disk equality.

## Cleanup, transport và process

Undo22/23/24 lần lượt hoàn tác Delete lead-out, Manual microjoint, Set lead.
Reopen25 còn nhớ trial params;26–30 trả lại entry values, Confirm31 thực sự
thêm Lead trên All holes nên Undo32 riêng application đó. Reopen33 xác nhận
entry params, Cancel34; restore zoom35/36. Own4edits đã Undo, không Undo
preexisting Manual microjoint của lỗ4. Next Undo chính là preexisting edit:
**không chạy**. ManualMicrojoint2/OFF không đổi; Batch không mở.

36actual appPNGs đều mở,24fallback receipts thành công, mouse packets2/2;
native4scroll/6set_value. Một lỗi JS binding khi inventory được khôi phục bằng
supported initialization/fresh inventory; lỗi đó không gửi input. Không có
capture refusal/aftercapture failure/replay mới; native screenshot kế thừa
UNVERIFIED, không retry ở ca này. Hai native activations trong toàn ca gồm
baseline trước compaction và fresh resume. Không đổi helper/security/transport.
Entry log đã lưu, final có nguyên prefix và chín dòng mới khớp visible log.
Không tạo/đóng process: userTubeKit23776 giữ cho survey tiếp; R51PID22856
preexisting không đụng. Không Save/Export/import/file deletion/Qt/OCCT change.

## Còn mở

Ca selected planarhole/Line-in+Line-out→manualMicrojoint đã RECORDED_BOUNDED.
Năm/11 visible Clear branches có bounded evidence: bridge, microjoint,
compensation, leadin, lead. Sáu nhánh còn lại: intersecting hole, weldseam
compensation, cutoff, arc flycut, square hole flycut, move. GP-12/02/05PARTIAL.
Arc/Line+arc, đảo application order, repeat/no-match/empty, multiselect,
whole-part/checked/nest/source-sharing, physical remap/cache/metadata/diskOPEN.

**PROPOSED next:** GP-12 — Clear cutoff trên fixture có Grid cutoff: xác minh contour/grouping bị gỡ hoặc khôi phục và một Undo. Chưa chạy.
