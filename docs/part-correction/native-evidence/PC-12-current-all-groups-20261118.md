# PC-12-G06 — Current versus All section groups

Ngày: 2026-11-18, Asia/Bangkok. **RECORDED BOUNDED**; PC-12 vẫn
`E1_NATIVE_PARTIAL`. Khảo sát native behavior, chưa chọn thuật toán hoặc
thực hiện producer LaserTubeCam.

## Kết quả quan sát

| Ca | A đang hiển thị, group90×50/R5 | B khác group100×50/R5 |
|---|---|---|
| Before, manual distortion đã Confirm/reopen | Interference | Interference |
| Current, head/Follow1/allowance1/Deviation20 | Vector được sửa; fresh **No interference** (52) | Giữ distortion; fresh **Interference** (61) |
| Undo Current | Fresh **Interference** (67) | Collision đã được kiểm61; chưa có mutation mới trên B |
| All, cùng head1/1/20 | Vector được sửa; fresh **No interference** (78) | Vector được sửa; fresh **No interference** (87) |
| Một Undo All | Fresh **Interference** (93) | Fresh **Interference** (99) |

`OBSERVED`: với cả hai scratch groups được check, A đang hiển thị và near end
được chọn, **Current giới hạn tác động vào group A; All tới cả A và B**.
Đây là khác biệt vector/detection, không chỉ log Complete. Undo của All phục hồi
collision state của cả hai trong một bước. Vector sau Undo có sampling thưa
hơn baseline; **không chứng minh byte-identical/exact sampling restoration**. All bắt đầu với A sau UndoCurrent (sparse, fresh Interference67) và B còn distortion (61); không phải paired baseline có exact vector sampling giống hệt.

![Current / All native detection comparison](../../../debug_output/pc12-g06-scope-20261118/123-current-all-comparison.png)

Ảnh ghép là derived crops từ52/61/78/87 đã mở; không phải HTML hay ảnh mô phỏng.
Raw full PNG và hash ở [OBSERVATIONS](../../../debug_output/pc12-g06-scope-20261118/OBSERVATIONS.json).

## Manual và giới hạn diễn giải

`MANUAL`: TubeKit.pdf physical/printed60, §2.5.3.1, nói phạm vi “current section
group” / “all section groups”; Auto sửa contour vectors của selected graphics.
Đã đọc [text](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.txt)
và mở [full PNG](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.png).
PDF SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Edition/native build match chưa recheck. Manual không cung cấp correction formula.

`OPEN`: All với eligible groups **không check**; current/checked/graphic selection
được ưu tiên thế nào ở mọi context; nhiều part cùng group, hidden/locked/nest,
mixed failure/atomicity, exact vectors/head envelope/clearance/sweep/solver,
metadata/CAM và Save/Open. Original groups đều bỏ check nhưng không có collision
control/readback cho từng original; **không khẳng định tất cả originals không
bị chạm trong memory**. G05 natural R-corner/Deviation effect vẫn OPEN.

## Fixture, selection và parameters

- Native Add standard part, A Rectangle90×50/R5/t2/L200, B100×50/R5/t2/L200;
  cả hai ends Z0°. Library hiển thị hai section-group headers khác nhau.
- Mỗi near-end vector được plain node drag để tạo inward distortion, detection
  xác nhận Interference, Manual Confirm, reopen xác nhận giữ trong session.
- A/B check ON; original library/result checks OFF. Current và All đều submit
  khi A thực sự đang hiển thị và near end A được chọn. Double click39 chỉ focus
  A, header vẫn B40; action41 mới activate A. Không coi focus đồng nghĩa current.
- Cutting head **BC.BM03E.1002**; Follow **1 mm**, allowance **1 mm**,
  Deviation **20 mm** ở cả48/72. Không sửa head config.
- Native image drags A(420,234)→(380,270), B(422,245)→(382,281) chỉ là lịch sử
  image picks; không phải model coordinates hoặc recipe replay.

## Chuỗi bằng chứng và reversal

| Mốc | Native observation |
|---|---|
|09–18|A native creation, plain drag15, fresh settled detection17 Interference, Confirm18|
|21–35|B long100 via native numeric edit22, create24, drag28, detection30 Interference, Confirm31, persisted34, Cancel35|
|36–46|Both scratch groups checked; A activate41, persisted collision45, Cancel46|
|48–62|Current params48, submit49; A vector51/fresh detector52; B vector60/fresh detector61; readback Cancels|
|63–69|Undo Current63; sparse A66/fresh Interference67; Cancel68; A current69|
|72–88|All params72, submit73; busy73/74 then Complete75; A77/78, B86/87; Cancels79/88|
|89–100|One Undo All89; A92/93 and B98/99 both fresh Interference; Cancels94/100|
|101–104|Undo manual B101, Add B102, manual A103, Add A104; original Circle Result returns|
|107–112|Auto reopens All/head1/1/20; select Current108, X109, reopen111 still All; X112, no Auto on originals|
|115–122|Wizard long100 readback; native set_value90 at116, Next117 confirms L200/t2/Z0, Cancel118; reopen121 verifies90/50/R5, Cancel122|

Current/All mỗi lần có Command và Complete. All có busy/disabled intermediate
state; đã đợi và capture lại, không submit lặp. Detection after-frames16/29
chưa settled;17/30 mới là feedback dùng để kết luận.

## Tool, recovery và process

Native Computer Use capture vẫn **UNVERIFIED** sau bounded recovery ở lượt trước
trong cùng conversation; không retry loop. Native list/AX/set_value/plain drag
hoạt động. Fallback exact-app đã được user cho phép, dùng guarded
`tools/tubekit_desktop.py`, fresh capture→mở ảnh→một action→mở after-image.
Không sửa helper/security, không raw SendInput tùy ý.

**118 raw PNG/sidecar pairs**, một derived comparison đã mở; **104 fallback
receipts /101 immediate after-images**. Missing expected33/44/59 là after-capture
chưa tìm thấy editor; input đã sent, recovery fresh inventory/capture34/45/60,
không replay. Expected81 không tồn tại vì guard từ chối source80 stale **trước
input**; fresh82 rồi deliberate action83. Không đếm bốn ảnh thiếu là đã xem.
[Native actions](../../../debug_output/pc12-g06-scope-20261118/NATIVE-ACTIONS.json):
hai launch attempts, hai plain drags và hai numeric set_value; không native keys.
Launch attempts dùng returned app identifier rồi explicit executable đều reuse
PID19852; không có instance/process mới, bounds đã restore ở06.

Exact TubeKit `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852, main HWND134390,
title EmpowerTubekit, bounds[6,0,1370,726], screen PNG1364×726. Sidecars pin
identity/bounds/hash; exact client/monitor/DPI không đo mới, không suy ra từ PNG.
User LaserTubeCam R51 PID22856 không bị thao tác. Hai app user-owned được giữ cho
survey tiếp; không agent-created app cần đóng. [Final inventory](../../../debug_output/pc12-g06-scope-20261118/FINAL-PROCESSES.json)
và [native windows](../../../debug_output/pc12-g06-scope-20261118/FINAL-NATIVE-READBACK.json).

## Trạng thái cuối và handoff

Final122 tại **2026-11-18T11:17:10.316562+07:00**, original `Circle D100 Thickness2_Nest_Nest1`,
D100/L302/X1; ba results, second active, first locked, checks OFF, A/B absent,
không modal/menu/picking mode. SHA256 **`1C534573542ACDD4CFF243133AFA414926251F8D0DB61CC83DB15612BFD8F8B8`**.
Không input sau122. Library expansion/scroll/focus và contour selection khác
baseline; không claim exact UI/memory restoration. Next Undo là older
`Contour vector edit`: **không Undo tiếp**.

Wizard90/50/R5 đã restore/reopen121; L200/t2/Z0 xác nhận117. Auto còn nhớ
**All section group**, head1/1/20: chọn Current rồi X không commit, reopen111
vẫn All. Ghi remaining setting này, không submit Auto trên original chỉ để đổi
preference. Không Save/Export; disk retention và native memory equality OPEN.

Registry/approved/prepared bytes phải giữ nguyên; xem [DOC-QA](../../../debug_output/pc12-g06-scope-20261118/DOC-QA-r02.json).
Không production source/build/test/LaserTubeCam QA, capability/producer/approval
upgrade. G06 recorded bounded khác overall PC-12 acceptance; target vẫn
NOT_REVIEWED. **Next proposed:** focused E1 remaining-gap review (docs-only),
chưa chọn task native hoặc algorithm phase kế tiếp.
