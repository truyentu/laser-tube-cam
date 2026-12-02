# E1 — rà gap sau PC-12-G07 và chọn ca kế tiếp

Ngày:2026-11-18, Asia/Bangkok. **DOCS_ONLY / REVIEW_RECORDED**.
Task được chọn: **PC-12-G08 — Current section group với hai Part cùng group**,
**PROPOSED / NOT_RUN**. Lượt này rà tài liệu và lập protocol; không chạy native
survey mới. [Matrix](FUNCTION-MATRIX.md) / [CURRENT](../../ui-inspire/CURRENT.md).

## 1. Căn cứ lựa chọn

[G06](../native-evidence/PC-12-current-all-groups-20261118.md): A/B thuộc hai group
khác nhau, mỗi group một Part, cả hai checked. Current sửa A đang hiển thị; All
sửa cả A/B. [G07](../native-evidence/PC-12-unchecked-all-20261118.md): All vẫn sửa
eligible B thuộc group khác khi group/Part B unchecked. Fresh detector và một
Undo đã xác minh cả hai ca; sampling sau Undo thưa, không exact memory equality.

Hai ca này **chưa phân biệt Current section group với current Part** vì mỗi
group chỉ có một Part. G08 thêm hai Part riêng trong cùng một group, giữ cả hai
checked để không thêm checkbox permutation. Đây là câu hỏi scope trực tiếp,
không đòi công thức collision hay kernel precision.

**MANUAL:** TubeKit.pdf physical/printed60 §2.5.3.1 nói current/all section groups,
và Auto sửa contour vectors của selected graphics. Trang này không định nghĩa
library checkbox hoặc hai Part trong cùng group. Đã đọc lại [TXT](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.txt)
và mở lại [full PNG](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-060.png)
trong lượt review. PDF SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`;
edition/native-build match UNKNOWN. Kết quả G08 không được suy từ tên scope.

## 2. Rà đủ 13 function theo matrix hiện hành

Bảng này rà coverage trong matrix/card routing và các review trước, không phải
13 native retests hoặc đọc lại toàn bộ manual. Các bounded records không đồng
nghĩa function hoàn tất mọi behavior hay producer đã được nghiệm thu.

| Function | Slice đã có | Gap còn lại / xử lý sau review |
|---|---|---|
| [PC-01 R corner](PC-01-r-corner-adjust.md) | Effective radius, integer/cumulative limits, Cancel/Undo/Redo | P2 fractional/negative/feasibility; exact arcs/nominal storage/process/CAM/disk OPEN |
| [PC-02 Mirror](PC-02-mirror.md) | Asymmetric YOZ mutation, double mirror, unchecked current Part | P2 single Undo/Redo hoặc measured frame; double mirror không thay Undo; ownership OPEN |
| [PC-03 Rotate/Re-rotate](PC-03-rotate-rerotate.md) | Rectangle rejection, irregular success, staged angle/CW/CCW/direct Re-rotate | P2 repeated Re-rotate/stored-angle; exact transform/frame OPEN |
| [PC-04 Draw text](PC-04-draw-text.md) | Placement/Rotate90/Cancel/Undo; Disrupt OFF grouped versus ON independent contours | Grouping RECORDED_BOUNDED; actual Bridge workflow chưa khảo sát; glyph/surface/process OPEN |
| [PC-05 Wrapping line](PC-05-wrapping-line.md) | Same/cross-face, per-pair mutation/Undo, retained exit/pending cancellation | Shift/routing OPEN/UNVERIFIED; cần handler-delivery evidence, không lặp key-return làm proof |
| [PC-06 Curve segment](PC-06-curve-segment.md) | Open/end split, repeated picks, independent portions/per-split Undo | Ctrl reverse TOOL_GATED trong route đã kiểm; endpoints/seam/process OPEN |
| [PC-07 Merge](PC-07-merge-connecting-line.md) | Collinear nominal5 gap4.9/5/5.1, chain selection/Undo/Redo/Cancel | P2 non-collinear gap hoặc process readback; metric/epsilon/internal bridge OPEN |
| [PC-08 Break](PC-08-break-curve.md) | L→2/U→3/H→4 independent outputs, selection/Undo/no-match | P2 rounded/oblique junction hoặc multi-selection; H success không còn thiếu |
| [PC-09 Split long hole](PC-09-split-long-hole.md) | Finite count/tolerance/C-edge/process/scopes/propagation/Lock/overlap/G01/G02 core | PARK core; extra geometry/Save-Open/scope chỉ theo câu hỏi riêng; global formula/IDs/CAM OPEN |
| [PC-10 Replace as line](PC-10-replace-as-line.md) | G01 native line10 mm tại centerline, cùng reference, four-corner Undo | G01 MEASURED_NATIVE/RECORDED_BOUNDED; orientation/shape/tolerance/direction/process/persistence OPEN |
| [PC-11 Quick special](PC-11-special-toolpath.md) | Fresh R0 success/grouped pick/Undo, native R5 no-op pair | G01 RECORDED_BOUNDED; construction/side-feature confounds; không causal radius rule hoặc radius sweep |
| [PC-12 Auto anti-collision](PC-12-auto-anti-collision.md) | Controlled repair/detector/Undo/Redo, allowance50 warning, G05 no-delta, G06/G07 scope | **NEXT G08 same-group two Parts NOT_RUN**; natural Deviation, selection/mixed failure/numeric/metadata OPEN |
| [PC-13 Manual vector](PC-13-manual-contour-vector.md) | Plain drag/pinch, detector/default, Confirm/Cancel/session settings | Shift add/delete TOOL_GATED; exact vectors/head solver/metadata/disk OPEN |

PC-14 là application transaction boundary, không phải native geometry function.
Qt-G07/missing producers/approval unchanged; Part correction target NOT_REVIEWED.
Algorithm/OCCT/TDD/code và typed producer acceptance là phase riêng.

## 3. Ưu tiên các gap PC-12

| Gap | Giá trị / gate | Quyết định |
|---|---|---|
| G05 natural R-corner / Deviation early swing | Quan trọng cho vector behavior nhưng pristine R5/R2 đã thử đều No interference; thiếu discriminating unedited path | FIXTURE_GATED/OPEN; không tiếp tục dimension/radius sweep. Resume khi có qualified natural collision hoặc measured early-swing path |
| Current/All, hai checked groups (G06) | Fresh detector/Undo đã phân biệt scope giữa groups | RECORDED_BOUNDED; không lặp basic comparison |
| All với eligible unchecked group (G07) | B unchecked vẫn sửa được, one-step Undo trả collision cả hai | RECORDED_BOUNDED; không xem unchecked-All là chưa chạy |
| **Current, hai Part cùng group (G08)** | Chưa có; grouping/checkbox/current/selection có thể tách bằng native Add, plain drag và detector đã dùng | **SELECTED NEXT / PROPOSED / NOT_RUN** |
| Empty/partial contour selection hoặc current-unchecked | R0 Complete-only chưa chứng minh repair scope trên qualified collision | Backlog sau G08, không trộn thêm permutations vào lượt này |
| Mixed success/failure và Undo atomicity | Single allowance50 failure đã có; mixed batch cần một member chắc chắn fail và một member chắc chắn repair cùng parameters | OPEN; phải qualify hai controls, không suy từ single warning |
| Hidden/locked/nest | Cần Result/placement/lock context và collision controls riêng | OPEN; tạm không kéo thêm Nest workflow vào G08 |
| Numeric range, Follow/allowance/head changes | Defaults và extreme allowance50 warning đã có, chưa có bounded range protocol | P2; không numeric sweep hoặc sửa head config trong G08 |
| Exact geometry/head envelope/sweep/interpolation/metadata/CAM/disk | Cần measurement/dependency research riêng, không được suy từ detector text | OPEN, tách khỏi tiêu chí hoàn tất ca scope |

PC-01/02/03/07/08 là các P2 có thể chọn sau; tiếp tục PC-12 giúp khép nghĩa
current section group từ G06/G07 với ít prerequisite mới. P1 modifier/natural
Deviation vẫn OPEN, không hạ thành PASS vì đã chọn ca khác. Kết thúc G08 sẽ ghi
kết quả hoặc blocker rồi rà lại, không tự chạy toàn bộ bảng trên.

## 4. PC-12-G08 — protocol hữu hạn, chưa thực thi

**Câu hỏi:** với hai Part riêng cùng section group và cùng checked, Current có
sửa Part B không hiển thị/không chọn contour, hay chỉ sửa A trong current/selected
context? Không mặc định Current=group-wide hoặc Current=current Part.

**Fixture dự kiến:** native Add standard part tạo độc lập A90×50/R5/t2/L200 và
B90×50/R5/t2/L240, both ends Z0°. Khác length để phân biệt hai library cards và
tránh identical duplicate bị gộp quantity. Không dùng clone/same-source alias.
Length khác là khác biệt đã khai báo; nếu B không được sửa cần repairability
control trước diễn giải negative scope. Không có guarantee app sẽ group chúng.

**Gate trước Auto:**

1. Fresh inventory/capture/view trong phiên native thực tế; giữ older R0/R5 và
   history. Verify một section-group header chứa **hai Part riêng**, lengths200/
   240, không phải count2 của một Part. Nếu TubeKit tách group/gộp quantity hoặc
   không định danh được, stop fixture-gated; không chạy Auto hoặc đổi thêm profiles.
2. Trên từng near end, plain manual node drag tạo collision; explicit detector
   Interference, Confirm/reopen vẫn Interference. HeadBC.BM03E.1002, Follow1,
   allowance1 mm. Không Restore default hoặc sửa head config. Gate fail→stop.
3. Deselect contour B và kiểm fresh image trước activate A. A/B library checks
   đều ON, cùng group; originals/results OFF. Activate A phải verify Length200
   header, không chỉ library focus. Chọn riêng near end A; chỉ checkbox/group
   selection không đủ. Capture grouping/two cards/checks/current/contour state.

| Probe | Action | Readback / outcome |
|---|---|---|
| P01 primary | Current section group, head/Follow1/allowance1/Deviation20; Auto correct **một lần** | Đợi settled, reopen A/B, explicit detector; record vector/count/log và Cancel từng readback. Không retry nếu sent/unknown |
| P02 optional positive control | Chỉ nếu A repaired còn B vẫn collision: deselect A, activate B Length240, select near end B, giữ cả hai checked; Current cùng parameters **một lần** | B sửa được→negative P01 có repairability control. B vẫn collision/failure→không kết luận B bị loại chỉ vì scope |

**Diễn giải:**

- A/B đều No interference sau P01: Current đã tới Part khác cùng group, cả hai
  checked và chỉ A current/selected trong setup này. Không nâng thành mọi scope.
- A repaired/B collision, P02 sửa B: cùng group/checked tự nó chưa đủ để B được
  xử lý ở P01; current/graphic-selection context ảnh hưởng. Ca này **chưa tách
  current-Part filtering khỏi selected-graphics filtering**.
- A không repaired, batch warning/unknown hoặc B control fail: ghi kết quả/gate
  thực tế; không suy scope từ Complete-only hoặc no-op chưa qualify.

**Undo/cleanup:** tối đa **hai Auto submissions**; không optional All batch,
parameter sweep, alternate checkbox/selection/nest cases. Nếu P02 tạo identified
mutation, Undo nó trước rồi Undo P01 nếu P01 có mutation. Mỗi Undo kiểm log/scene,
fresh detector A/B; collision return là reversal bound, không exact sampling.
Không Undo command không xác định đã commit. Sau readback Cancel, Undo đúng
manual B/Add B/manual A/Add A theo history thực tế; không vượt older boundary.
Nếu warning/unknown làm history không nhận diện được, stop và ghi handoff thay
vì lặp Undo mù. Không Save/Export hoặc discard older work.

Khôi phục wizard theo **fresh pre-run values**, expected inherited80/80/R5/L200/
t2/Z0 phải verify; set/commit/Cancel/reopen để kiểm. Auto trước G08 theo G07 là
All/head1/1/20, nhưng **Current submission có thể đổi remembered scope**. Capture
read-only reopen/X để ghi giá trị thực còn lại; không submit thêm trên originals
chỉ để ép restore All. Không gọi Cancel/X là commit scope. Giữ các preferences
khác và ghi rõ remaining change nếu không restore được trong protocol.

**Deliverable khi chạy sau này:** baseline/grouping/selected controls, persisted
collisions, one Current result trên A/B, optional repairability control nếu cần,
Undo/final inventory, evidence PNG/sidecars/receipts, native report/card/matrix.
Có bounded outcome hoặc fixture/tool blocker cụ thể là đủ đóng slice; không cần
sinh algorithm. Protocol này chưa có native submissions hoặc success claim.

## 5. Boundary của lượt review

Lượt này **không app inventory/input/capture/launch/close**, Save/Export, source
code/build/test/LaserTubeCam QA hoặc hardware. Chỉ mở lại manual60 full PNG;
không tạo native screenshot hoặc đổi fixture. G07 raw evidence/reports giữ nguyên.
Last actual app observation **kế thừa**, không fresh scene QA: G07 final88 lúc
18-Nov17:46:17.208+07:00, hash
`8489B0317903D68C5506833727B52C1E4B02B586B60733867A7416D5757661D4`.
User TubeKit22932/main528096 R5 current/two older unsaved R0/R5/checks OFF/no
results/modal; user R51 PID22856 untouched theo lượt trước. Không claim hai
process vẫn chạy dựa vào review này. Không agent GUI được tạo/cần đóng ở đây.
Next inherited Undo older Add standard part — **không Undo tiếp**.

Native screenshots inherited UNVERIFIED, fallback/AX/numeric/drag đã dùng trước;
phải preflight capability và fresh-observe khi thực thi G08. Không thay helper/
security/raw input để vượt gate. [DOC-QA](../../../debug_output/pc-e1-post-g07-review-20261118/DOC-QA.json)
kiểm13-function index, links/cursors/source/protected hashes, không native retest.
Đã chọn G08, không tự khởi chạy survey hoặc chuyển algorithm/implementation.
