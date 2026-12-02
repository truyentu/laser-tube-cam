# TubeKit — tiếp tục khảo sát behavior trước PoC/implementation

Ngày:2026-11-19, Asia/Bangkok. **SURVEY_FIRST / SIZE_RANGE_EQUALITY_RECORDED_BOUNDED**.

Latest19-Nov: [GP-05 Size range](../graphic-process/native-evidence/GP-05-size-range-20261119.md).
12trials/8applied/4no-op/8Undos,80actual PNGs/56receipts; Smaller/Larger/both
Between boundaries admit nominal64 equality, [64,64] applies. Exact epsilon/
tolerance and first-slot actual geometryOPEN. Parameters/framing restored77/80.
FullGP-05PARTIAL. **Next proposed: GP-05 Batch Type selection — Surface hole/
Cutoff line OFF/ON**; not run, Pseudo fixture needed. No implicit PoC/code.
Evidence/document QA:`debug_output/gp05-size-range-20261119/SIZE-RANGE-QA.json`;
production tests NOT_RUN. Index SHA256 `d337d791747a73837e91b812f99eec7c50d674d90f5244e292bbb429553047a6`.

## Historical progression

Ngày:2026-11-19, Asia/Bangkok. **SURVEY_FIRST / INTERVAL_OFF_ON_WIDTH2_RECORDED_BOUNDED**.

Historical Interval19-Nov: [GP-05 Interval width2](../graphic-process/native-evidence/GP-05-interval-width2-20261119.md).
Four trials/four Undos: Interval10 OFF/ON5/5 visible gaps,pitch≈12mm;
Interval16 OFF/ON3/3,pitch≈18mm. ONshifts gaps/marker≈2mm. First-slot actual
geometryOPEN.45actual PNGs/34receipts, parameters/reopen41/final45 restored.
FullGP-05PARTIAL. **Next proposed: GP-05 Batch Size range — Smaller/Larger/
Between and min/max equality around64mm trajectory length**, not run.
Keep all GP/PC residuals; no implicit PoC/code. Prior CountOFF/ON and width
results: [report](../graphic-process/native-evidence/GP-05-start-slot-20261119.md).
Evidence/document QA:`debug_output/gp05-interval-width2-20261119/INTERVAL-WIDTH2-QA.json`;
production tests NOT_RUN. Index SHA256 `8ad6028b1438d6b4556f71eb7720782c3a484a5f7b4d74968402288e9673bd01`.

Ngày: 2026-11-19, Asia/Bangkok. **SURVEY_FIRST / COUNT_DISTRIBUTION_AND_INTERVAL_SPACING_RECORDED_BOUNDED**.

Historical Batch19-Nov: [GP-05 Batch Count / Interval](../graphic-process/native-evidence/GP-05-batch-20261119.md).
Contour64mm, width1/auto-startON: Count4/5 có pitch≈16/12.8mm và3/4 gap
hở nhìn thấy; Count1 không có gap hở nơi khác. Interval16/10/13/15 có
pitch≈17/11/14/16mm và3/5/4/3 gap hở. Native Measure xác nhận đoạn cắt10mm.
Start marker dịch≈1mm nhưng cạnh xanh tại start vẫn liền; actual first-slot
uncut geometry **OPEN**.7selected trials/7Undos, parameters/framing restored;
104actual images +1derived,84receipts. FullGP-05PARTIAL. Next proposed
**GP-05 start-slot behavior — matched auto-startOFF/ON + width**, kiểm native
start/closure hoặc2D representation. Không bắt đầu PoC/code.

Final evidence/document verification: **949 checks PASS / 0 failures**.
Wrap-up checked stored evidence/links and exact process inventory only; no new
app input or production test. TubeKit23776 retained for the next survey;
R51PID22856 untouched. QA: `debug_output/gp05-batch-20261119/BATCH-QA.json`.

Historical19-Nov: [GP-05 Microjoint](../graphic-process/native-evidence/GP-05-microjoint-20261119.md)
manual no-preselection/repeat/picked2→native2mm,4→native4mm, first auto-start
marker move, Esc/right-menuCancel retains, per-pickUndo/Redo/session/restoration.
FullGP-05PARTIAL;47actual images/manual39–43. Next proposed **GP-05 Batch Count
measured count/distribution**, then Interval; inherit T01. GP-03 cores and all
earlier GP/PC residuals retained; no PoC/code phase.

Historical progression: manual/app inventory đã ghi nhận trong [Graphic Process matrix](../graphic-process/behavior-survey/FUNCTION-MATRIX.md),
13 cards/template; [checkpoint mới](../ui-inspire/CHECKPOINT-GP06-CORNER-MANUAL-20261119.md).
16 trang text+image34–49 và16 fresh app PNG/11 dropdowns; behavior vẫn PARTIAL.
GP-06 Grid core now recorded: qualified flat-hole fixture,1/1,2/0,Offset5,
Cancel/no-selection/Undo/settings memory. [Report](../graphic-process/native-evidence/GP-06-grid-20261119.md).
Conner/Manual core now recorded: [58-image report](../graphic-process/native-evidence/GP-06-corner-manual-20261119.md). GP-07 Direct/Batch cores now recorded: [45-image report](../graphic-process/native-evidence/GP-07-reverse-20261119.md). GP-08 Arc X/Y core now recorded: [39-image report](../graphic-process/native-evidence/GP-08-arc-20261119.md). GP-08 spacing around40/segment100 now recorded bounded; [new report](../graphic-process/native-evidence/GP-08-branches-20261119.md). Next clean surfaceOFF/ON then Square core after integrity handoff; equality/anchor OPEN. GP-07 residuals OPEN. Full GP-06 OPEN; residual branches remain in card.
Phần inventory-next bên dưới giữ bối cảnh lập plan; roadmap chi tiết hiện hành
là [Graphic Process roadmap](../graphic-process/ROADMAP.md).

## Hướng đã sửa theo user

User làm rõ: đánh giá khả thi sơ bộ OCCT là điểm kiểm tra hướng kỹ thuật;
sau đó tiếp tục khảo sát các function ở những mục TubeKit còn lại. Đề xuất
PC-10 PoC làm task ngay kế tiếp đã đi sớm hơn mục tiêu này và được rút khỏi
active queue. PC-10 đã có native evidence; không khảo sát lại để bắt đầu PoC.

Trình tự hiện hành:

**Manual/app behavior → đánh giá khả thi sơ bộ khi cần → nhóm function kế tiếp
→ tổng hợp dependency/ưu tiên → thiết kế thuật toán/PoC/TDD/code ở phase sau.**

OCCT7.9 hiện có đủ cơ sở để tiếp tục khảo sát sản phẩm. Đây chưa phải kết luận
mọi function có thể tái hiện đầy đủ. Chỉ mở lại feasibility cho một rủi ro cụ thể;
không yêu cầu mỗi function phải có runtime PoC trước khi khảo sát mục khác.

## Trạng thái kế thừa

- Part correction:13/13 cards,14 commands có bounded manual/native evidence;
  PC-06 Ctrl reverse và PC-12 Deviation vẫn OPEN. Hai câu hỏi không ngăn việc
  chuyển sang mục khác; giữ evidence/gap thay vì kéo dài các probe tương đương.
- [OCCT report](../part-correction/research/OCCT-PRELIMINARY-FEASIBILITY-20261118.md):
  documentation/source review đã làm; các F01/F02/F03 là đề xuất chưa chạy,
  hiện **DEFERRED**, không nằm trong active task kế tiếp.
- B03 Craft cơ bản, Nest/Sort/Files, Settings/Layers, Reports và các selected
  UI baselines giữ approval theo [registry](../APPROVALS.md). UI approval,
  source behavior coverage và engine capability là ba thông tin khác nhau.
- Không ghi các mục cũ là chưa khảo sát chỉ vì chưa có card cùng template PC.
  Rà source dossier, reviews và capability hiện hành trước khi quyết định test mới.

## Thứ tự khảo sát đề xuất

| Thứ tự | Nhóm | Việc kế tiếp / giới hạn |
|---|---|---|
| 1 — inventory recorded; behavior next | **Graphic Process** | [13 cards/matrix](../graphic-process/behavior-survey/FUNCTION-MATRIX.md),12 manual topics +1 AX candidate; inherit B03/T01. GP-06 Grid/Conner/Manual cores recorded; GP-07 Direct/Batch and GP-08 Arc/Square X/Y cores recorded; clean ArcOFF/ON each2groups/Undo, Surface effect unresolved. GP-09 signed/incremental Move and GP-10 Bridge cores now recorded bounded; GP-04 Max/Min0/0.5/OFF/Cancel/Undo/Redo now recorded on qualified slanted hole; GP-01 manual start12mm/Overcut/Gap/Seal cores now recorded bounded; GP-02 Lead/Check cores now recorded bounded; outside positive success/precise geometry remain OPEN; GP-03 Auto/Shrink/Expand/corner cores now recorded bounded; GP-05 manual and quantitative Batch Count/Interval cores recorded bounded; visible-gap count/start marker separated, actual first-slot geometry OPEN; matched CountOFF/ON/width1/2 now recorded bounded (6trials/6Undos); distribution and marker change, actual first-slot geometryOPEN/2DvisualUNVERIFIED; IntervalOFF/ON+width2 now recorded4trials/4Undos/45images; same visiblecount/pitch, shifts≈2mm; Size range now recorded12trials/8Undos/80images with nominal64 equality admitted; next Batch Type selection Surface hole/Cutoff line OFF/ON. Spacing40/segment100 bounded; equality/anchor/SquareDeviation and remaining branches OPEN. Quantitative/validation/scope/disk gaps remain. [Roadmap](../graphic-process/ROADMAP.md) |
| 2 — proposed | **Special Process** | Inventory Intersection hole, Inner contour cutting, Weld compensation, Male/Female splicing từ manual; kiểm lại tên/eligibility/nhánh trong app trước khi chốt card |
| 3 — proposed | **Authoring / Add Part nâng cao** | Kế thừa Standard/Import đã có; rà Draw/Quick Create/holes/arrays/Wrapping/Railing/Stair và profile còn thiếu. Không đồng nhất Drawing wrapping line PC-05 với Wrapping part authoring |
| 4 — proposed | **Nest / Sort / File và phần còn thiếu** | Rà gaps sau các package đã duyệt, chọn câu hỏi behavior còn thiếu; không chạy lại toàn bộ workflow đã có evidence. Settings/Layers/Reports chỉ mở lại nếu inventory chỉ ra gap liên quan |

Thứ tự từ mục2 trở đi là proposal, có thể điều chỉnh theo kết quả inventory.
Không mở Machine/CNC/motion hoặc hardware scope. Không bắt đầu một chức năng
chỉ vì một backlog lịch sử gắn nhãn “missing”; status/source hiện hành có ưu tiên.

## Task inventory ban đầu — đã ghi nhận ở checkpoint mới

**Graphic Process — inventory/coverage audit**, chưa phải geometry implementation.

1. Đọc lại manual text và ảnh trang tương ứng, kiểm danh sách commands trên
   TubeKit bằng fresh inventory/capture/view theo Inspire/desktop guide.
2. Lập bảng command/subcommand → evidence đã có → behavior còn thiếu → fixture
   cần dùng. Kế thừa B03 và các source/review sau B03; không sửa immutable packages.
3. Chọn function có gap rõ đầu tiên. **Chop là ứng viên**, chưa tuyên bố là
   next native command đã được xác nhận hoặc test đã chạy.
4. Dùng template function card: mục đích, input/unit, eligibility, selection/
   scope, before/after, Apply/Cancel/no-op/error, Undo và OPEN. Không tìm công thức
   nội bộ để gọi một behavior slice là đã ghi nhận.
5. Cập nhật matrix/checkpoint sau từng function. Feasibility notes tách khỏi
   native observations; không chuyển sang PoC/code sau mỗi card theo mặc định.

## Nguồn đã dùng cho lần chỉnh hướng này

- [B03 source study](../ui-reference/tubekit/B03-source/SOURCE-STUDY.md): đã có
  native controls của bốn Craft cơ bản; một số Apply/batch/geometry vẫn OPEN.
- [Manual workflow notes](../research-tubekit-manual-workflow-2026-11-09.md):
  Graphic Process/Special Process khoảng trang34–51; lần này chỉ đọc lại notes,
  chưa mở ảnh manual hoặc thao tác app mới.
- [Coverage index](../TUBEKIT-UI-COVERAGE.md) và
  [delivery roadmap](../ROADMAP-tubekit-cam-delivery.md) dùng làm chỉ mục lịch sử;
  latest status/capability/registry quyết định trạng thái hiện hành.

Lần chỉnh hướng này **DOCS_ONLY**, chưa có manual image/native/Qt/test/PoC mới.
Không thay đổi capability/approval; không tính việc ghi roadmap là survey mới.
