# PC-12-G07 — All section group và nhóm unchecked

Ngày: 2026-11-18, Asia/Bangkok. **RECORDED_BOUNDED**; toàn PC-12 vẫn
`E1_NATIVE_PARTIAL`. Khảo sát behavior native theo protocol hữu hạn, không chọn
thuật toán hay triển khai producer LaserTubeCam.

## Kết quả

| Mốc | A current, checked: 90×50/R5 | B khác group, unchecked: 100×50/R5 |
|---|---|---|
| Manual distortion đã Confirm/reopen | Vector méo, fresh **Interference** (15/43) | Vector méo, fresh **Interference** (30/34) |
| All chạy một lần, head/1/1/20 | Vector được sửa, fresh **No interference** (51) | Vector được sửa, fresh **No interference** (58) |
| Một Undo batch (60) | Vector méo trở lại, fresh **Interference** (65) | Vector méo trở lại, fresh **Interference** (71) |

**OBSERVED:** trong setup này, All section group xử lý được một eligible group
khác dù checkbox group và Part của B đều OFF. Khi submit, A thực sự current,
checkbox A ON và chỉ near-end contour A có dotted selection. B không cần được
checked hoặc có contour selection để vector của B được sửa trong ca này.
Không cần optional Current-on-B control vì B đã được All sửa thành công.

Một Undo batch phục hồi collision state của cả A/B. Log gọi Undo là
**Contour vector edit**, dù command submit là Auto anti-collision. Vector sau
Undo có sampling thưa; không chứng minh exact sampling, byte equality hoặc
mọi vector của mọi Part trong memory được phục hồi giống hệt.

- [Scope trước submit44](../../../debug_output/pc12-g07-unchecked-all-20261118/44-a-readback-cancel.png): header A, A checked/B unchecked, original checks OFF.
- [Parameters46](../../../debug_output/pc12-g07-unchecked-all-20261118/46-all-parameters.png): All selected, headBC.BM03E.1002, Follow1/allowance1/Deviation20 mm.
- After: [A51](../../../debug_output/pc12-g07-unchecked-all-20261118/51-after-a-detection.png), [B58](../../../debug_output/pc12-g07-unchecked-all-20261118/58-after-b-detection.png).
- Undo: [A65](../../../debug_output/pc12-g07-unchecked-all-20261118/65-undo-a-detection.png), [B71](../../../debug_output/pc12-g07-unchecked-all-20261118/71-undo-b-detection.png).

## Manual và nguồn

**MANUAL:** TubeKit.pdf physical/printed60, §2.5.3.1, current/all section groups,
contour-vector correction cho selected graphics; manual không định nghĩa ý nghĩa
checkbox library trong hai scope. Đã đọc [text](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.txt)
và mở [full PNG](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.png).
PDF SHA256: `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Edition/native build match chưa recheck. Không có correction formula trong trang này.

[Protocol trước mutation](../behavior-survey/PC-12-G07-unchecked-all-protocol-20261118.md).
[G06 trước đó](PC-12-current-all-groups-20261118.md) phân biệt Current/All với cả
hai groups checked; G07 bổ sung eligible unchecked group. Không sửa report cũ.
[OBSERVATIONS](../../../debug_output/pc12-g07-unchecked-all-20261118/OBSERVATIONS.json)
ghim raw PNG/hash/identity, native inputs và recovery; sidecars/receipts giữ nguyên.

## Fixture và chuỗi thao tác

Native Add standard part tạo A Rectangle90×50/R5 và B100×50/R5; mỗi Part
thickness2/length200 mm, both ends Z0°. Hai section-group headers khác nhau.
Pristine A/B được plain node drag để tạo collision, detection rồi Confirm/reopen.
Image drags A(420,234)→(380,270), B(422,245)→(382,281) chỉ là lịch sử image picks,
không phải model coordinates hoặc recipe replay. Không Restore default.

| Mốc | Kết quả thực tế |
|---|---|
|02|Hai older R0/R5 Parts, checks OFF, R5 current, không results/modal|
|03–16|Tạo A, native long90/short50, drag14, detector15 Interference, Confirm16|
|17–35|Tạo B, long100 qua fresh native22, drag28, settled30 Interference, Confirm31; reopen34 giữ collision, Cancel35|
|36–44|A checked; activation39 xác minh header90/50/R5; near end40 selected; reopen43 collision, Cancel44; A checked/B unchecked|
|45–48|Form46 All/head1/1/20; **Auto correct đúng một lần47**; busy47 rồi settled48 Command+Complete lúc17:36:28|
|49–59|A vector50/detect51 No interference/Cancel52; B activate54, end55, vector57/detect58 No interference/Cancel59; B vẫn unchecked|
|60–72|Một Undo60 lúc17:39:04; A64/detect65 Interference/Cancel66; B70/detect71 Interference/Cancel72|
|73–76|Undo manual B73, Add B74, manual A75, Add A76; hai older R0/R5 còn lại|
|77–87|Wizard long100/short50 read79; native set80/80 tại80/81; Next82 L200/t2/bothZ0; Cancel83; reopen86 xác minh80/80/R5, Cancel87|
|88|Read-only final capture, không input sau87|

Detection29 là intermediate, dùng settled30 để kết luận. Double thumbnail38 chỉ
focus A nhưng header còn B; name double39 mới chuyển viewport A. Tương tự name
53 chỉ focus B; thumbnail double54 mới header100/50/R5. Luôn kiểm header,
không đồng nhất library focus, current Part, checkbox và contour selection.

## Tool, recovery và giới hạn

Native screenshots vẫn **UNVERIFIED** từ bounded recovery trước, không retry.
Native list/AX/set_value/plain drag hoạt động; fallback exact-app đã được user
ủy quyền, fresh capture→mở ảnh→một action→inspect after. Không sửa helper/security.

**83 raw PNG/sidecar pairs đã mở; 70 fallback receipts**, trong đó67 có immediate
after-image và3 after-capture failures sau input đã sent. Native inputs thành
công:5 numeric set_value +2 plain drags; không native key input. Một numeric
attempt bị lỗi được ghi riêng, không cộng vào7 successful inputs.

- Expected01 không có: capture bị từ chối occluded trước input; fresh inventory/activation rồi02.
- Expected12 không có: click11 đã sent, expected title sai Contour vector edit; actual Edit contour vector được inventory/capture13. Không replay.
- Native numeric20 lỗi “foreground window did not report a process id”; fresh21 vẫn90. Binding state cũ được thay bằng fresh state; deliberate22 mới đặt100. Không xem lỗi là edit thành công.
- Expected33/42 không có: menu click32/41 đã sent, editor chưa có tại after-capture. Fresh inventory/capture34/43 phục hồi, không replay.

Không đếm năm expected images thiếu là evidence. Sidecar model_visual_inspection
NOT_RECORDED là metadata của capture helper; ledger riêng ghi ảnh thực sự đã mở.
Exact executable/PID/window/bounds/hash được pin; client rectangle/monitor/DPI
không đo mới, không suy ra native capture parity từ PNG.

**OPEN:** same-group nhiều Parts, general selection/no-selection/current-unchecked,
hidden/locked/nest, mixed failure/atomicity, invalid parameters và head changes.
G05 natural R-corner/Deviation early-swing vẫn FIXTURE_GATED. Các collision ở đây
được manual drag tạo ra; không phải natural-collision fixture hoặc phép đo
clearance/angle/sweep/solver/vector coordinates. IDs/layer/process/CAM/internal
storage và Save/Open vẫn OPEN. Originals unchecked không có eligible collision
controls/readback từng original, nên không khẳng định chúng chưa bị chạm trong
memory khi All chạy. Một Undo đảo batch theo collision state A/B đã kiểm.

## Trạng thái cuối và handoff

[Final88](../../../debug_output/pc12-g07-unchecked-all-20261118/88-final.png),
**18-Nov17:46:17.208+07:00**, SHA256
`8489B0317903D68C5506833727B52C1E4B02B586B60733867A7416D5757661D4`.
TubeKit user PID22932/main HWND528096, exeC:/RayToolSoftWare/TubeKit/TubeKit.exe,
bounds[2,42,1366,768], PNG1364×726. R5 current, ends1+2, no dotted selection;
hai older unsaved R0/R5 Parts/checks OFF, A/B absent, no results/modal/menu/editor/
pending mode. Chỉ Undo đúng năm mutations của lượt này; **next Undo older Add
standard part — STOP**, không vượt lịch sử cũ.

Wizard80/80/R5 restored/reopened86; L200/t2/Z0 xác minh82. Auto dùng remembered
All/head1/1/20 không sửa numeric settings; không submit trên originals để đổi
preference, không recheck Auto form sau cleanup. UI focus/library expansion
không byte-identical baseline; disk retention không được kiểm.

[Final processes](../../../debug_output/pc12-g07-unchecked-all-20261118/FINAL-PROCESSES.json):
user TubeKit22932 và untouched LaserTubeCam R51 PID22856 giữ mở cho khảo sát/work
chưa lưu. Không agent-created GUI process, launch/close, Save/Export, production
source/build/test/LaserTubeCam QA hoặc hardware action. Qt-G07/missing producers
và approval không nâng; Part correction target vẫn NOT_REVIEWED.

[DOC-QA](../../../debug_output/pc12-g07-unchecked-all-20261118/DOC-QA.json) kiểm evidence,
command counts, links/cursors, manual và2330 protected approved/prepared/registry
files. G07 đóng câu hỏi unchecked-All trong ca này, không đóng toàn PC-12.
**Next PROPOSED:** docs-only rà lại các gap E1 để chọn một câu hỏi hữu hạn;
không tự mở survey mới hoặc chuyển algorithm/OCCT/TDD/code.
