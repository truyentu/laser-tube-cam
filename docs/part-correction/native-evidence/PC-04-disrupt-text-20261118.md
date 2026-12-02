# PC-04-G04 — Disrupt text ON/OFF

Ngày: 2026-11-18, Asia/Bangkok. **RECORDED BOUNDED — text contour grouping.**
Khảo sát behavior Part correction, không production code/algorithm/producer.

[Behavior card](../behavior-survey/PC-04-draw-text.md) ·
[Action/image index](../../../debug_output/pc04-disrupt-20261118/OBSERVATIONS.json) ·
[Ảnh so sánh](../../../debug_output/pc04-disrupt-20261118/36-on-off-comparison.png) ·
[DOC-QA](../../../debug_output/pc04-disrupt-20261118/DOC-QA.json).

## 1. Kết luận theo nguồn

| Class | Kết quả |
|---|---|
| MANUAL | Physical/printed54: Draw text → chọn font/text/layer/style → Confirm → mouse placement. Ảnh dialog ghi **打散文字（需要桥接时请打散文字）**: tách rời chữ; khi cần Bridge thì tách rời chữ. Phần text không giải thích cách tạo bridge hoặc topology |
| OBSERVED OFF | Một nhóm text mang số2, các contour con có nhãn2_1…2_8. Click biên ngoài B làm toàn bộ BO8 hiển thị nét chọn; hai end contour của ống không được chọn |
| OBSERVED ON | Tám contour chữ mang số riêng2…9; end sau đổi từ3 thành10. Cùng click biên ngoài B chỉ chọn contour2; click lỗ trong O chỉ chọn contour6, các contour còn lại giữ xanh |
| OBSERVED visible shape | Cùng BO8, font/height/layer/camera/pick: các hình bao ngoài và counters tương ứng vẫn hiện diện. Không thấy khe/cầu nối mới xuất hiện chỉ do bật checkbox; đây là nhận xét raster trong fixture, không phải chứng minh topology hoặc tọa độ bằng nhau |
| INFERRED | Checkbox đổi text từ nhóm chọn chung sang các contour có thể chọn riêng (explode/ungroup), phù hợp chỉ dẫn chuẩn bị cho Bridge. Đây là diễn giải behavior UI, không xác nhận mô hình dữ liệu nội bộ của TubeKit |
| OPEN | Thao tác Bridge thực tế, hình học cầu nối, chiều rộng cầu/khe, execution order/CAM và native persisted topology chưa chạy. Không suy ra checkbox tự sinh stencil gaps hoặc cắt cầu |

**Sửa premise cũ:** fixture không cần có sẵn lỗ hoặc bridge trên phôi để thấy
effect này. Các counters trong glyph BO8 đủ phân biệt selection grouping.
Nhận định cũ trong run16-Nov là giả thuyết, không phải manual requirement.
Giữ nguyên raw report/ảnh lịch sử; card và fixture hiện hành được sửa rõ.

## 2. Source, runtime và fixture

- Manual [TubeKit.pdf](../../raytools/TubeKit.pdf), SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Đã đọc [text54](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-054.txt),
  mở [full PNG54](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-054.png)
  và [dialog crop](../../../debug_output/pc04-disrupt-20261118/37-manual54-dialog-crop.png).
  Edition/build match UNKNOWN; không recheck About.
- TubeKit user-owned: `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852,
  HWND134390, `EmpowerTubekit`, visible/non-minimized, outer rect
  `[6,0,1370,726]`, PNG1364×726. Fresh native list/AX và fallback list/capture
  xác nhận lại trước input. Modal từng lượt được capture theo exact app/title;
  HWND modal thay đổi, không reuse qua lần reopen.
- Native screenshot vẫn UNVERIFIED sau recovery đã hết ba attempts/one reset
  ở PC-05 cùng session; **không thử capture native thêm trong lượt này**.
  Dùng fallback đã được user cho phép và native AX `set_value` cho đúng Text.
  Doctor: Node26.13.0, Python3.13.9/PyMuPDF1.28.2/Pillow13.0.0; ổ C còn khoảng
  7.45GB lúc preflight. Không cài/chỉnh helper/security/provider.
- Fallback `Pillow.ImageGrab.screen`, guarded click/popup-click/filename/Escape,
  exact executable/PID/bounds/hash/freshness/foreground/hit/held-key checks.
  Mở ảnh sau từng action. DPR/DPI/client/monitor riêng chưa đo; không claim
  capture parity cho minimized/occluded/other-monitor.
- STEP [pc03-pentagonal-irregular.step](../../../debug_output/tubekit-b02/fixtures/pc03-pentagonal-irregular.step),
  SHA256 `32A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187`.
  Import **Profile ON / X**, lần này TubeKit nhận **Free-shaped tube10,
  Width80 × Height45 × Thickness1.273 × Length200 mm**. Không coi rotated
  Free-shaped tube5 của run cũ là baseline lần này.
- Entry dialog08: Arial Black / `truyentu` /20mm /layer1 /
  Rotate90 ON /Disrupt ON. Đây là saved session values, không factory defaults.

## 3. Matched pair và action evidence

Điều kiện cố định: **Arial Black, BO8, height20mm, layer1, Rotate90 OFF**,
cùng imported part/camera, placement `(780,310)` trong PNG main; chọn biên B
`(797,320)`. Tọa độ chỉ là evidence lịch sử, không chỉ dẫn replay.
Between OFF/ON đã Undo text, baseline ống sạch được mở ảnh15/19 xác nhận.
Part/result library checkboxes OFF; current imported part là đối tượng.

| Probe | Before/action/after | Kết quả đã mở ảnh |
|---|---|---|
| Fixture | 01…06: Add → Open → filename → X → Open | Append scratch part, hai end contours; original results giữ nguyên |
| OFF params | 08 entry → native set_value BO8 →09 →10 Rotate OFF →11 Disrupt OFF | Preview BO8; parameters hiển thị đầy đủ |
| OFF placement | 11 Confirm→12 mode; valid face click→13 | BO8 retained; text group2, child2_1…2_8; far end3; log Draw text rồi Cancel draw text |
| OFF selection | 13 click B outer→14 | All BO8 contours dotted, group2 purple; original ends xanh |
| OFF Undo | 14 Undo→15 | Text removed, log Undo: Draw text; next Undo Add from file |
| ON params | 16 menu→17 reopen retains BO8/OFF;18 Disrupt ON | Same other fields, preview shape tương ứng |
| ON placement | 18 Confirm→19; same valid face click→20 | BO8 retained, eight text contour labels2…9; far end10 |
| ON B pick | 20 same B outer pick→21 | Only B outer2 selected; B counters3/4 và O/8 xanh |
| ON O inner pick | 21 click `(861,284)`→22 | Only O inner6 selected; O outer5 và B/8 xanh; prior selection replaced |
| ON Undo | 22 Undo→23 | All text contours removed in one Undo: Draw text; next Undo Add from file |
| Restore settings | 24…27: reopen, set Text truyentu, Rotate90 ON | Font20mm/layer1/Disrupt ON giữ; đúng entry08 |
| Restore verification | 27 Confirm→28 mode; Escape→29; reopen30→31 | No text placed;31 verifies original settings retained.32 Cancel no mutation |
| Import Undo | 32 Undo→33 | Scratch removed, original Circle restored; next Undo **older Contour vector edit** |
| Final observations | 34/35 no input | Tooltip in34 gone in35; no modal/picking mode/scratch/text result |

35 raw app PNGs + sidecars đã mở; 30 fallback receipts/30 immediate after
images; hai native set_value actions, từng action có AX readback và PNG09/26.
Không có input/capture failure trong slice này; một shell preflight quoting
error trước đó không gửi app input và đã được thay bằng file script.
[Derived36](../../../debug_output/pc04-disrupt-20261118/36-on-off-comparison.png)
là crop `[765,225,965,345]`, zoom3× nearest-neighbor, raw PNG không đổi.
Hai ảnh derived36/37 đã mở; không đo pixel equality hoặc geometry equality.

## 4. Behavior contract để nghiên cứu sau

1. Draw text có option điều khiển **grouping/khả năng chọn contour riêng**.
   OFF chọn chung text run; ON cho phép chọn từng outline/counter trong BO8.
2. Checkbox được chọn trong dialog trước Confirm/placement; không quan sát
   một lệnh retroactive tách text đã tồn tại.
3. Một placed text result vẫn là **một Undo** ở cả OFF và ON dù số curve labels
   khác nhau. Label/order thay đổi không chứng minh stable IDs hoặc cut order.
4. Manual yêu cầu tách chữ khi cần Bridge. Actual Bridge operation là bước
   khác chưa chạy; không gán bridge width/topology/process cho PC-04 option.
5. Mapping font/surface/seam, multi-face/round tube, validation/font variants,
   source/provenance/layer/process ownership, CAM invalidation và Save/Open
   vẫn OPEN. Không cần giải chúng để ghi nhận matched ON/OFF behavior này.

## 5. Cleanup và current cursor

Text Undo15/23; import Undo33; restore Confirm chỉ vào mode, Escape29 không
tạo result và không Undo. Dialog31 mở lại xác nhận đúng entry08, Cancel32.
Không Save/Export, launch/close, production code/build/test, LaserTubeCam QA
hay app/machine operation nào khác.

[Final35](../../../debug_output/pc04-disrupt-20261118/35-final-clean.png)
at02:05:53+07:00, SHA256
`1B1BA9085950A15E2D6CFAD8EB59B82BB87EA8D95F42B27893051BC839B3B111`:
original Circle D100 L302/X1; three results, second active, first locked,
all checks OFF; no scratch/modal/picking mode. Pointer/halo still visible.
No app input after33. **Do not Undo further**: next entry is older Contour
vector edit, explicitly seen in33 tooltip.

[Final process inventory](../../../debug_output/pc04-disrupt-20261118/FINAL-PROCESSES.json):
user-owned TubeKit19852 và untouched LaserTubeCam R51 PID22856 retained for
continuing survey; no agent-created app/process to close. Registry/approved/
prepared bytes remain unchanged per DOC-QA; Part correction target NOT_REVIEWED.
PC-04 overall E1_NATIVE_PARTIAL, no Qt/engine/producer acceptance upgrade.

**Next proposed: PC-12-G05 — natural R-corner / Deviation comparison**:
bounded native behavior survey; choose two Deviation values while fixing
follow/allowance/current fixture, compare vectors and detection, Undo mutations.
PC-12-G06 current/all scope remains separate. PC-05 Shift routing, PC-06 Ctrl,
PC-13 held-modifier mouse stay tool-gated; PC-09 core parked, P2/research OPEN.
