# E1 — remaining gaps after PC-11 R0/R5

## Execution update — PC-10-G01 recorded, 2026-11-18

[Native report](../native-evidence/PC-10-length-centerline-20261118.md): one selected
H-wide Replace0.201, native10 mm line at original short-edge midpoints, reference
unchanged, four-corner Undo readback. MEASURED_NATIVE / RECORDED_BOUNDED on this
fixture at displayed precision. Snap vertices node/new-line start endpoint;
not Endpoint-only mode. General geometry/metadata remain OPEN.
Current queue: [matrix](FUNCTION-MATRIX.md) / [CURRENT](../../ui-inspire/CURRENT.md).
Next proposed only: prepare finite PC-12 unchecked-All protocol, not started.
**The review/NOT_RUN selection/protocol below records the earlier planning state;
it is historical, not the current execution status.**


Updated: 2026-11-18, Asia/Bangkok. **DOCS_ONLY / REVIEW RECORDED**.
Selected next: **PC-10-G01 — Replace as line: length / centerline**, `NOT_RUN`.

User steering: rà các gap E1 còn lại để chọn câu hỏi khảo sát tiếp. Review này
chọn một behavior slice và protocol hữu hạn; chưa chạy native survey mới.
[Matrix](FUNCTION-MATRIX.md), [previous review](E1-REMAINING-GAPS-POST-G06-20261118.md),
[checkpoint](../../ui-inspire/CHECKPOINT-PC-R01-E1-POST-PC11-REVIEW-20261118.md).

## 1. Kết quả đã có và giới hạn

13 behavior cards đã có manual/native evidence cho các slice được ghi trong
matrix. Điều đó không có nghĩa cả 13 function đã hoàn tất toàn bộ behavior.
Các nhánh chưa thử, geometry precision, metadata và persistence vẫn được giữ
OPEN; không yêu cầu sinh algorithm để đóng một lượt khảo sát behavior.

- **PC-11-G01 RECORDED BOUNDED:** fresh imported80×80/R0/t2/L200 selected end
  tạo four sublabels/grouped selection; exact Undo đã quan sát. Native80×80/R5/
  t2/L200/bothZ0 selected end chạy một lần cho Command+Cancel, không special
  labels/visible delta/warning; không agent Cancel/Escape và không Undo.
  [R0 report](../native-evidence/PC-11-R0-control-R5-ready-20261118.md),
  [R5 report](../native-evidence/PC-11-R5-eligibility-20261118.md).
  Imported R0 có side features còn native R5 khác construction; chưa chứng minh
  radius là nguyên nhân duy nhất hoặc mọi R>0 đều không qualify. Không radius sweep.
- **PC-09 finite core PARKED:** G01 validation/G02 positive boundary và các ca
  scope/process/C-edge đã có bounded record. Không mở lại toàn bộ permutations.
- **PC-04 Disrupt grouping và PC-12-G06 Current/All RECORDED BOUNDED**;
  actual Bridge construction và unchecked eligible groups là câu hỏi khác.

Qt-G07/missing producers/approval không thay đổi. Part correction target vẫn
`NOT_REVIEWED` theo [registry](../../APPROVALS.md); review E1 không nâng engine
acceptance, không mở algorithm/OCCT/TDD/code phase.

## 2. Rà đủ 13 function

| Function | Slice native đã có | Gap behavior tiếp / xử lý hiện hành |
|---|---|---|
| [PC-01 R corner](PC-01-r-corner-adjust.md) | R0/R5, effective radius, ±3/±4 integer/cumulative, Cancel/Undo/Redo | P2 fractional/negative/feasibility; exact arcs và nominal/effective storage OPEN |
| [PC-02 Mirror](PC-02-mirror.md) | Asymmetric YOZ mutation, double mirror, unchecked current Part | P2 single Undo/Redo hoặc native plane-coordinate readback; double mirror không chứng minh Undo |
| [PC-03 Rotate/Re-rotate](PC-03-rotate-rerotate.md) | Rectangle rejection, irregular success, CW/CCW/staged angle, direct Re-rotate | P2 repeat Re-rotate/stored-angle behavior; exact transform/frame OPEN |
| [PC-04 Draw text](PC-04-draw-text.md) | Placement/Rotate90/miss/Cancel/Undo; Disrupt OFF grouped versus ON independent contours | G04 recorded bounded. Actual Bridge command chưa khảo sát; glyph/surface geometry OPEN |
| [PC-05 Wrapping line](PC-05-wrapping-line.md) | Same/cross-face lines, per-pair commit/Undo, exit retains completed lines | Shift direction OPEN; handler delivery/routing UNVERIFIED. Không xem các key calls trước là successful toggle |
| [PC-06 Curve segment](PC-06-curve-segment.md) | End/open-line splits, repeated/duplicate picks, independent selection, per-split Undo | Ctrl reverse OPEN/TOOL_GATED trong route đã kiểm; exact endpoints/seam/process OPEN |
| [PC-07 Merge](PC-07-merge-connecting-line.md) | Same/mixed-layer display; nominal5 gap at4.9/5/5.1; chain selection/Undo/Redo/Cancel | P2 non-collinear gap hoặc actual process readback; distance metric/epsilon/internal bridge OPEN |
| [PC-08 Break](PC-08-break-curve.md) | Recognized L→2/U→3/H→4 independent paths, selection/Undo/no-match | P2 rounded/oblique junction hoặc multi-selection; không tìm lại H success đã có |
| [PC-09 Split long hole](PC-09-split-long-hole.md) | Count/tolerance/C-edge/process-reset/scopes/propagation/Lock/overlap/G01/G02 | PARK finite core; P2 Save/Open/extra geometry/scope chỉ khi có câu hỏi cụ thể |
| [PC-10 Replace as line](PC-10-replace-as-line.md) | Single/mixed width, line-like output, wider control retained, threshold/no-match/Cancel | **NEXT PC-10-G01 length/centerline NOT_RUN**; numeric native endpoints chưa có |
| [PC-11 Quick special](PC-11-special-toolpath.md) | R0 four sublabels/grouped pick/Undo; finite R5 no-op comparison; earlier empty/repeat/Free-shaped no-op | G01 recorded bounded; construction confounds, exact extension/length/order/eligibility OPEN; không tiếp radius sweep |
| [PC-12 Auto anti-collision](PC-12-auto-anti-collision.md) | Controlled repair/detection/Undo/Redo, allowance50 warning, G05 bounded no-delta, G06 two checked groups | G05 natural Deviation FIXTURE_GATED; unchecked All/general selection/mixed failure/numeric P2 OPEN |
| [PC-13 Manual vector](PC-13-manual-contour-vector.md) | Plain drag/pinch, interference detection, Restore, Confirm/Cancel/settings | Shift add/delete OPEN/TOOL_GATED; PC-12 success không chứng minh PC-13 modifier |

Metadata/provenance/Result-CAM invalidation/internal topology/Save-Open vẫn OPEN
trên các card tương ứng. Chúng không bị gộp thành yêu cầu khảo sát vô hạn trước
khi nghiên cứu thuật toán. Mỗi lượt return-pass cần một câu hỏi và điều kiện dừng.

## 3. Vì sao chọn PC-10-G01

**Câu hỏi:** line do Replace as line tạo ra có giữ longitudinal extent của lỗ,
và hai endpoints có nằm tại midpoint của hai cạnh ngắn ban đầu hay không?

Manual physical/printed58 §7 nói narrow hole→single line cho single-cut path;
không quy định exact endpoints, length hoặc centerline. Native PC-10 đã có
line-like output nhưng chưa có numeric geometry readback. Đây là gap trực tiếp
trong ý nghĩa đầu ra của function, có thể khảo sát trên fixture đã có.

[PC-09 C-edge](../native-evidence/PC-09-split-long-hole-cedge-20261117.md) từng
dùng native **2D Measure + Endpoint snap** cho coordinate readback. Điều này
chỉ cung cấp một route để thử: **chưa chứng minh 2D hiển thị/đo được PC-10 output**.
Nếu gate này không đạt, kết quả là measurement blocker, không suy từ raster.

Thứ tự backlog sau lựa chọn này:

1. PC-10-G01 với visibility/snap gate, tối đa một Replace submission.
2. PC-12 unchecked-All nếu chuẩn bị được hai eligible controlled collisions và
   giới hạn batch rõ; cần positive control để phân biệt no-op với ineligible input.
3. PC-01/02/03/07/08 P2 theo một câu hỏi cụ thể trong bảng, chưa có protocol mới.

PC-05/06/13 modifier và PC-12-G05 vẫn OPEN, không bị hạ thành PASS. Modifier
route trước không có verified held-modifier+mouse; phải kiểm lại capability
thực khi resume, không sửa helper/security hay dùng raw input để vượt gate.
G05 chỉ resume khi có unedited natural-interference fixture phân biệt được.

## 4. PC-10-G01 protocol — PROPOSED / NOT_RUN

### Sources và fixture

- Manual [TXT](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-058.txt)
  + [full PNG](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-058.png),
  physical/printed58 §7; PDF SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Edition/native-build match UNKNOWN.
- [PC-10 fresh mixed evidence](../native-evidence/PC-10-replace-as-line-20261116-followup.md)
  và [fixture notes](../fixtures/PC-10-narrow-hole-fixture.md).
- Unchanged original [STEP](../../../debug_output/tubekit-b02/fixtures/pc10-narrow-wide.step),
  SHA256 `AB7D4B02D44840E47D48FE0B80AFF9ABCC804FC1E181C1E1ECFB9BFCED18F1E8`.
  Fresh import dùng **tube extension X**, không Auto; phải verify native header
  Rectangular80×80/R0/t2/L200 và cả hai holes còn closed.
- [Generator](../../../debug_output/part-correction-behavior-pc10-20261116/make_pc10_fixture.tcl)
  được đọc, không chạy: nominal source H-wide X120…130/Y−0.1…0.1/topZ40;
  H-narrow X90…100/Y−0.025…0.025. Đây là **source nominal**, không phải native
  measured coordinates. Native local2D frame chưa được xác minh cho fixture này.

Chọn riêng **H-wide nominal10×0.20**, Maximum width **0.201 mm**. H-narrow
không chọn làm visible control; không dùng Select all hole. Tất cả library/result
checks OFF; current Part và actual contour selection phải xác nhận riêng bằng ảnh.
Không dùng hai retained PC-11 scratch Parts làm fresh classifier input.

### Measurement và mutation

| Bước | Action / điều kiện | Bằng chứng cần lấy |
|---|---|---|
| M0 Identity/baseline | Fresh inventory/capture/view, import một pristine copy; verify recognized header/context | Exact process/window, timestamp/hash, checks/current/selection/history; không reuse tọa độ cũ |
| M1 BEFORE gate | Mở native2D, xác nhận đúng H-wide closed và H-narrow control; Measure với Endpoint snap | Bốn corners của H-wide qua ba connected pairs: cạnh ngắn đầu, cạnh dài, cạnh ngắn cuối. Thêm một reference pair trên unchanged tube boundary để giữ local frame. Ghi start/end/length/ΔX/ΔY và snap indication |
| M2 Return/select | Đóng measurement-only editor bằng Close/Cancel, verify không geometry commit; chọn riêng actual H-wide trong current3D | Selected contour/source context rõ. Nếu selection không phân biệt được, stop trước Replace |
| M3 Convert | Curve tool→Replace as line, captured bare numeric0.201→Confirm **đúng một lần** | After/log, line-like result, H-narrow/end controls. No-op/warning là outcome được ghi, không tăng threshold/sweep |
| M4 AFTER gate | Mở lại2D, xác nhận actual converted path; re-enter Measure cho mỗi pair | Hai snapped line endpoints + length/ΔX/ΔY; cùng reference pair như BEFORE. Nếu2D còn source rectangle hoặc không expose output, mark measurement blocker |
| M5 Compare/reverse | So endpoints/extent/centerline trong cùng verified local frame; đóng editor; Undo đúng Replace nếu có identified mutation | Undo log và closed-hole restoration; tối đa hai baseline dimension pairs sau Undo nếu route còn đọc được. Sau đó reverse đúng fresh Add khi history cho phép; stop trước older user history |

Ghi bốn corners native là a,b tại đầu cạnh ngắn và c,d tại cuối. Midpoints
(a+b)/2 và (c+d)/2 là **reference để so behavior**, không phải giả định thuật toán.
So cặp output endpoints theo cả hai thứ tự; báo riêng length/longitudinal extent
và transverse center offset. So trong display precision đã ghi, không tuyên bố
kernel equality hay dùng fixed epsilon tùy ý. Nếu local frame/reference thay đổi
không giải thích được, không so raw coordinates giữa hai editor sessions.

Native Measure từng kết thúc sau mỗi pair; phải re-enter cho pair tiếp. Không
dùng ruler/pixel, unsnapped coordinates, nominal10 hoặc display ordinals làm
measured geometry/identity. Mỗi endpoint cần snap indication/readback; hai lần
pick không xác nhận được cùng mốc thì dừng measurement slice. Giới hạn sáu
valid measurement pairs BEFORE+AFTER, tối đa hai pairs restoration; không thêm
rotated/rounded/cross-face fixtures, direction/CAM/process/persistence probes.

**Finite exit:** M1 không đạt → không submit Replace. M3 no-op/warning → ghi
kết quả và dừng; không blindly Undo no-op. M4 không đạt → giữ geometry question
OPEN/MEASUREMENT_GATED, reverse identified mutation nếu an toàn; không convert
lần hai. Capture/input outcome mơ hồ → reobserve, không replay. Cleanup chỉ Undo
exact new operations đã nhận diện, không Undo vào PC-11/user history. Không
Save/Export/Complete2D geometry edit. Numeric remembered value phải ghi before/
after; restore qua route đã xác minh hoặc ghi retained, không submit conversion
thêm chỉ để restore preference. Không đóng/discard user-owned unsaved Parts.

Deliverable khi thực sự chạy: before/after native PNG+sidecars+actions, numeric
readbacks/snap qualification, endpoint comparison hoặc blocker rõ, command/Undo
logs và final inventory/settings. Một measured bounded result hoặc blocker cụ
thể kết thúc slice; chưa chọn producer/OCCT API hay sinh implementation tests.

## 5. Evidence và app boundary của lượt review

Text/cards/matrix/fixture/generator và targeted gap/gate sections của đủ13 cards
được rà. Ba historical images thực sự mở để review: manual58 full PNG,
PC-10 `40-fresh-mixed-0p1-after.png`, PC-09 `45-2d-y141p25.png`. PC-10 ảnh cho
line-like result/wider control, không đủ đo centerline. PC-09 ảnh cho native
Measure33.75/ΔX0/ΔY33.75 ở fixture khác, không phải PC-10 result.

Không app input/capture/inventory/launch/close/Save/Export hay source/build/test/
LaserTubeCam QA mới trong review. App boundary **kế thừa**, không phải fresh
observation: R5 final05 ngày18-Nov16:10:55.455+07:00,
SHA256 `C9CD3C6E02E71A9DDEA8E30D9D5D230EDF0783941248FCC89FB35BE6E77E5112`;
TubeKit22932/main528096, R5 current/near end1 selected/far2, hai unsaved scratch
Parts/checks OFF/no results/modal/menu/mode tại thời điểm đó. User LaserTubeCam
R51 PID22856 untouched; old19852/agent8912 absent theo inventory trước. Review
không tái xác minh các PID/window/scene còn tồn tại. Không process mới do review
tạo; không có app mới cần cleanup. Wizard80/80/R5/L200/t2/bothZ0 và importX là
inherited settings, chưa reopen. Fresh runtime/inventory/capture/view trước input.

[DOC-QA](../../../debug_output/pc-e1-post-pc11-review-20261118/DOC-QA.json)
kiểm coverage/cursors/links, source hashes và protected bytes; không phải native
behavior test. Current route chuyển sang **PC-10-G01 NOT_RUN**; các next-PC-11
trong evidence/checkpoints trước giữ vai trò lịch sử.
