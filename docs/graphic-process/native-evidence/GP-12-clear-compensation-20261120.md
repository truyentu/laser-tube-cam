# GP-12 — Clear compensation / Microjoint coexistence

2026-11-20. **CLEAR_COMPENSATION_PRESERVES_MICROJOINT_UNDO_RECORDED_BOUNDED**. Full GP-12/GP-03/GP-05 **PARTIAL**.
**Clear compensation gỡ đường bù, giữ Microjoint trên contour gốc; một Undo
khôi phục đường bù cùng gap.** Kết luận trong ca planar rectangle đã thử.

[Card](../behavior-survey/functions/GP-12-clear-process.md) ·
[Index](../behavior-survey/GP-12-CLEAR-COMPENSATION-OBSERVATIONS-20261120.json) · [Checkpoint](../../ui-inspire/CHECKPOINT-GP12-CLEAR-COMPENSATION-20261120.md).
Index SHA256 `c90c836d7b5d70e90b26645d6e37db80e92f28e652c4f4139fb66937b961cf50`.

## Nguồn và context

MANUAL §2.3.3 trang37–38 mô tả compensation/đường gốc trắng và đường bù xanh;
§2.3.5 trang40 mô tả Microjoint; §2.3.12 trang48 mô tả gỡ process chỉ định của
graphic/part được chọn. Đã đọc text và mở cả4 full-page PNG. Manual không mô tả
quy tắc remap/Undo của tổ hợp này; kết quả bên dưới là OBSERVED. Manual/exe/fixture
hashes được kiểm trong index; revision/build compatibility UNKNOWN.

Tái sử dụng user TubeKitPID23776/HWND8064638/exactEXE
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, rect[20,0,1384,726]/PNG1364×726;
DPI chưa đo lại. Rectangular80×80/R0/t2/L200,8 lỗ12×20/2ends; không import mới.
Part/library checksOFF, Results empty, RenderingOFF. R51PID22856 không thao tác.

Ảnh01 là entry sớm hơn. Fresh02/04 đã có gap trên contour4 và dòng
`(11/20 04:29:46) Redo: Manual microjoint`, khác checkpoint trước.
Không xác định ai tạo Redo đó; giữ nguyên như trạng thái có sẵn, dùng contour5
đang kín cho thử nghiệm. Không Undo quá các edit do lượt này tạo.

## Thao tác và kết quả

| Bước | OBSERVED | Ảnh |
|---|---|---|
| Chuẩn bị | Chỉ5 selected; Compensation2mm/Selected/Auto/90°/extendedOFF, cutoff/holeON; Confirm tạo đường xanh inset/đường trắng gốc |05,10,11|
| Thêm process thứ hai | ManualMicrojoint2mm/auto-startOFF, một pick cạnh đáy đường bù; Esc. Trước Clear chỉ5 selected |13–17|
| Clear compensation một lần | Menu label Clear compensation; log `Command: Delete compensation`; contour trở về biên dạng gốc, gap còn trên cạnh đáy; không warning/dialog |18–20|
| Một actual Undo | `Undo: Delete compensation`; đường bù inset và gap trở lại |21|
| Control | Contour4 không selected; gap có sẵn giữ nguyên qua setup/Clear/Undo/cleanup |04,11,16,20,21,23,29|
| Cleanup | Undo22 gỡ ownMicrojoint;23 gỡ ownCompensation. Form restore0/All/Auto/90°/extendedON/Max được Confirm28 rồi Undo29; reopen30 xác minh bằng entry07 |22–30|
| Sau gián đoạn | Fresh36 xác nhận workspace/no modal/4gap/5closed; một scroll+240 khôi phục zoom37, không lặp ca thử |36,37|

[Trước Clear](../../../debug_output/gp12-clear-compensation-20261120/16-comp-micro-solid.png) ·
[Sau Clear](../../../debug_output/gp12-clear-compensation-20261120/20-clear-comp-solid.png) ·
[Undo](../../../debug_output/gp12-clear-compensation-20261120/21-undo-clear-comp.png) ·
[Ảnh so sánh crop](../../../debug_output/gp12-clear-compensation-20261120/COMPARISON-16-20-21.png) ·
[Final](../../../debug_output/gp12-clear-compensation-20261120/37-final.png).

## Giới hạn geometry và QA

2mm là input form; không có lượt Endpoint snap/native coordinate mới.
Trên raster20 gap thiếu green ở x864–872/y386; Undo21 thiếu cùng x864–872/y378.
Vì vậy ca này cho thấy gap đi theo cạnh trở về, không chứng minh công thức
projection, arclength/fraction hay chiều rộng vật lý sau remap.
16→21 khác3green pixels tại[873,378,876,379]: trước là red pick marker, sau green.
Giữ khác biệt trong analysis; không claim hai whole images bằng nhau.

7control comparisons +3target cleanup comparisons +whole zoomed viewport04→29
đều zero green-mask difference. Sau resume, control29→36 zero; target khác63pixels
tại[850,301,882,303], vị trí top edge bị cursor/halo che trong29. Entry02→final37
khác97pixels tại[853,300,880,318], vùng cursor/halo. Không mask hoặc đổi threshold
để tạo PASS. Form30 byte-identical07. Hashes/30appPNG/23receipts/source/inventory
QA PASS; không chứng minh hidden geometry/metadata/cache/NC/disk equality.

11 dòng log được chép từ actual PNGs, lưu trong index; AX history stale nên
không dùng làm fresh-log/prefix proof. Không có geometry input sau29.

## Transport, khôi phục và process

23fallback packets đều requested2/inserted2:20click/2Escape/1popup.
20receipts có afterPNG;3receipts ghi REFUSED_OR_FAILED do after-capture:
05 sai tên modal đích,11 modal che main,30 foreground. Đây là input đã gửi,
không phải3input bị từ chối; không replay. Fresh07/13 xác nhận hai modal;
inventory sau30 chỉ main, và fresh36 sau user resume xác nhận Cancel đã đóng.
Standalone fallback capture có lỗi foreground/occlusion trước gián đoạn.
Native capture3timeouts/1reset→UNVERIFIED; nativeAX/2set_value/2scroll hoạt động.
Không đổi helper/guards/security. Resume chỉ inventory/capture/scroll và offline QA/docs.

Own4edits đãUndo21/22/23/29. Manual2/OFF giữ nguyên; compensation entry form khôi phục.
Final37wholepart/no selection/modal/checksOFF/Results empty/framing restored.
History khác entry; next Undo thuộc preexisting Manual microjoint, không chạy.
PIDs23776/22856 vẫn thấy trước/sau gián đoạn; không suy ra đã reboot OS hoặc
Save/Open persistence. Giữ userTubeKit cho khảo sát tiếp, R51untouched;
không process tạo/đóng, Save/Export/import/xóa file/sửa product/helper/SDK/OCCT/approval.
Production build/tests **NOT_RUN**; [evidence QA](../../../debug_output/gp12-clear-compensation-20261120/EVIDENCE-ANALYSIS.json).

## Remaining và bước kế tiếp

Clear compensation + Microjoint trên một selected planar hole, application order
Compensation→Microjoint và một Undo đã **RECORDED_BOUNDED**.
Exact coordinates/physical width/remap rule, reverse application order, other
compensation modes/corners/surfaces, empty/no-process/repeat/multiselect/checked/
All/nest/source-sharing/cache/NC/SaveOpen vẫn OPEN.
GP-12 đã có bounded evidence cho Bridge, Microjoint, Compensation;8visible Clear
branches khác chưa được đóng. Không mở phase algorithm/implementation.

PROPOSED next: GP-12 — Clear leadin trên contour có Lead-in + Microjoint; kiểm phần được giữ lại và một Undo. Chưa chạy.
