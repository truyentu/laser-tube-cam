# Graphic Process — master plan khảo sát toàn bộ behavior R01

## Execution milestone R150 — C6/W35 bounded handoff, 23-Nov

R148 matched deselected Check lead color control narrows invalid-red residual to modal-time/nonmodal error rendering. R149 independently measured Long+CornerOFF/ON at the same planar(40,100,-25), so avoidance construction stays OPEN. R150 asymmetric placement Reverse maps flat(-5,107,-40)→(5,93,-40), corner(40,100,-25)→(-40,100,-25), distance47.9479mm retained; GP-07-PART180 closes bounded. All four R150 producers individually undone; Move0/0 reopened, no restoration sentinel needed.

Register444:304 RECORDED_BOUNDED/91 inherited/22 OPEN/8 BLOCKED/6 N/A/13 DEFERRED; all115 R02 baseline IDs retained. Full GP survey PARTIAL;18/36 W packages DONE_BOUNDED, including W35 bounded handoff with open gates; Qt UNCHANGED. [Actual report](../native-evidence/GP-MASTER-CONTINUOUS-R150-20261123.md), [all30 residual gates](../behavior-survey/handoff/R150-RESIDUAL-HANDOFF.md), [checkpoint](../../ui-inspire/CHECKPOINT-GP-MASTER-CONTINUOUS-R150-20261123.md).

- [x] C6: retained every115 baseline ID, updated13 cards/matrix/register/counts and current pointers; no OPEN behavior silently deferred.
- [x] W35 bounded handoff/owned rollback/final inventory recorded WITH_OPEN_GATES, as allowed by master section3.
- [ ] Full behavior survey complete:22 OPEN and8 BLOCKED_EVIDENCE remain. W04/W22–28/W30/W34 retain their unresolved parts;18 done packages is not a completion percentage.

R150/049: source C gp06-corner-manual-r0-20261119 active/nativeR3/80×80/t2/L200/two holes/two ends/no selection/modal/pick/ownprocess; C1/1, Square2/6, Arc4/4, source/Result checksOFF. Only original Results402/600 remain locked/unchecked/Count1/two placements/remnant0/198. Existing unsaved TubeKit18940/main16779300 retained to preserve workspace and allow next survey; no new process/launch/kill/Save/Export/Delete. GuardedPillow1364×726/window[23,-12,1387,714]; nativecapture/client/DPI/monitorUNVERIFIED. MainAX44 falsely retained CcheckON; actual PNG governs. Lower Rcorner/failedBridge/failedConner/DrawAngle/negative-width/import history DO_NOT_UNDO. Earlier Line+arc/outLine/ProfileON obligations outstanding.

C6/W35 bounded handoff delivered WITH_OPEN_GATES, master remains EXECUTING/PARTIAL. Next genuinely new discriminator: GP-01-BATCH-ACCURACY, qualify asymmetric candidates with measured lengths and known precedence before comparing accuracy; then qualified actual R-corner candidate or asymmetric Flycut/Bridge fixture. Generated-process metrology requires a supported endpoint/property route. Do not repeat equivalent Long/Near, post-Cancel color, nominalMax40, subset or Surface fixtures. GP11 repeatX requires a fresh exact prepared target and applicable action-time confirmation; prior replies consumed.



Ngày lập: 2026-11-20, Asia/Bangkok. Task ID: **GP-SURVEY-CLOSEOUT-R01**.
Historical22-Nov2026 (superseded by current R150 milestone above): **EXECUTING / BODY_SCOPE_AND_LEADOUT_RECORDED_R91**. 16/36 DONE_BOUNDED/full survey PARTIAL/Qt unchanged. [Queue](../behavior-survey/MASTER-QUEUE.md) / [R91](../native-evidence/GP-MASTER-CONTINUOUS-R91-20261122.md). Next GP-01 Overcut/Gap zero/negative normalization/commit/owned history; R86–R91 scope/validation probes must not be replayed.

> Khi thực hiện: dùng skill `executing-plans`, `inspire` và các quy tắc Computer Use hiện hành. Thực hiện inline, tuần tự trên cùng app; không spawn/delegate agents. Dùng một queue chung và checkpoint để tiếp tục qua nhiều session.

**Goal:** hoàn thành bộ tài liệu manual/native behavior của GP-01 đến GP-13 đủ rõ để làm đầu vào nghiên cứu phương án tái hiện trong LaserTubeCam sau này.

**Cách tổ chức:** kế thừa evidence có sẵn, khảo sát theo fixture và nhóm câu hỏi; mỗi ca trả lời một câu hỏi phân biệt. Tất cả controls/branches trong scope phải có disposition và nguồn chứng minh. Không dừng công việc sau mỗi GP để yêu cầu người dùng chọn ca tiếp.

**Nguồn và công cụ:** TubeKit manual, app TubeKit thật, Computer Use và exact-app helper đã được phép; native Measure/2D snap; PNG/JSON/action receipts; các fixture CAD chẩn đoán hiện có. Không sửa LaserTubeCam, helper, SDK, approved packages hay phát triển thuật toán trong task này.

## 1. Điểm xuất phát và nguồn thẩm quyền

- [Matrix](../behavior-survey/FUNCTION-MATRIX.md): 13 cards, 12 mục có native core behavior bounded; GP-11 còn MANUAL_ONLY/CONTEXT_NOT_RUN. Full Graphic Process vẫn PARTIAL.
- [Status](../STATUS.md), [CURRENT](../../ui-inspire/CURRENT.md), [project status](../../PROJECT_STATUS.md), [Qt capability](../../QT_CAPABILITY_STATUS.md): đọc phần latest; không lấy next-step lịch sử làm queue hiện hành.
- Native slice cuối: [GP-13-G08](../native-evidence/GP-13-angle45-out-20261120.md), [checkpoint](../../ui-inspire/CHECKPOINT-GP13-ANGLE45-OUT-20261120.md). Line-out45° đã chạy; G09 chưa chạy.
- Manual: `docs/raytools/TubeKit.pdf`, SHA256 `25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8`; physical/printed34–48,49 context. Edition/build correspondence UNKNOWN.
- [Approval registry](../../APPROVALS.md) chỉ quyết định approved target; không chứng minh khảo sát native hoàn tất.
- [Runbook](../../ui-inspire/WORKFLOW.md), [desktop guide](../../../tools/TUBEKIT_DESKTOP.md), [behavior template](../behavior-survey/FUNCTION-BEHAVIOR-TEMPLATE.md).
- Native state cuối là lịch sử, chưa được reobserve trong lượt lập plan. **Không Undo tiếp từ G08: next Undo thuộc Manual microjoint có trước task — DO NOT RUN.**

## 2. Phạm vi và cách chọn phương án

Ba cách tổ chức đã xét:

| Cách | Lợi ích | Hạn chế |
|---|---|---|
| **Queue chung, gom theo fixture/behavior — chọn** | Tái sử dụng app/fixture/evidence, thấy tiến độ toàn nhóm, có đường kết thúc | Cần register để không bỏ sót controls khi chuyển nhóm |
| Hoàn tất tuyệt đối từng GP rồi mới sang GP khác | Dễ kể tiến độ theo card | Một ca khó có thể giữ cả task; dễ kéo dài angle/radius sweeps |
| Thử mọi tổ hợp parameters/profile/process | Bao phủ rất rộng | Không hữu hạn với tham số liên tục; không phù hợp mục tiêu hiểu behavior |

Scope chính gồm toàn bộ controls/branches đã xác định của GP-01…13, 11 visible Clear commands, các observable effects liên quan selection, process, history và persistence.

Các giới hạn cần ghi rõ khi chốt:

- `Inner contour`, `2D editing`, Intersect/Weld/splicing có mapping/cross-reference riêng. Trong task này chỉ khảo sát dependency cần để kiểm GP; không gọi toàn Special Process hoặc toàn ribbon là đã xong.
- AX-only candidates được rà availability/context một lần trong W31. Không coi AX label là function native đã thấy; không đổi settings/security để ép hiện chúng. Nếu xác minh được candidate thực sự thuộc scope GP hiện hành, thêm vào register với lý do và kiểm behavior trước khi chốt.
- Không nghiên cứu nội bộ proprietary algorithm, OCCT mapping, PoC/TDD/producer, G-code hoặc máy thật. Những câu hỏi đó sang phase nghiên cứu sau; không được dùng làm lý do kéo dài khảo sát behavior.
- Không tự mở rộng thành mọi giá trị góc/bán kính hoặc mọi cặp process. Chọn đại diện có khả năng phân biệt policy; chỉ thêm ca khi có mâu thuẫn, transition hoặc branch mới.

## 3. Thế nào là hoàn thành

Mỗi branch có các mục kiểm áp dụng được; N/A phải có lý do từ control/context/manual/native, không suy từ việc thử thất bại:

1. **Intent/eligibility:** làm gì, input nào phù hợp, vị trí command, điều kiện enabled/disabled.
2. **Workflow:** chọn → nhập → commit/finish; Cancel/Escape/no-match và commit boundary.
3. **Parameters:** type/unit, session default khác factory default, tác động từng control, giới hạn quan trọng có thể quan sát.
4. **Output:** geometry/grouping/direction/start/end/process nào đổi; target không chọn có giữ không. Đại lượng quyết định cách tái hiện phải được đo hoặc ghi rõ chưa đo được.
5. **Scope:** selected/all/checked/part/nest/source-sharing khi app hỗ trợ; không suy scope của function này sang function khác.
6. **History/process:** Undo/Redo của operation và Clear, no-op có history không, process cùng tồn tại được giữ hay đổi.
7. **Session/disk:** tách form memory khỏi data persistence; nếu Save/Open được kiểm phải có file thực/hash/native log và kết quả reopen.
8. **Traceability:** manual text + ảnh trang đã mở; native before/action/after đã xem; nguồn, fixture, units/frame, exact context và giới hạn.

Phân loại kết quả:

| Status | Ý nghĩa và điều kiện |
|---|---|
| `NOT_RUN` / `IN_PROGRESS` | Chưa có kết quả đủ để đóng câu hỏi |
| `CLOSED_BY_EXISTING_EVIDENCE` | Evidence cũ trả lời đúng câu hỏi, đúng context; trỏ locator, không tính là run mới |
| `RECORDED_BOUNDED` | Có kết quả native phân biệt và giới hạn rõ cho ca được khai báo |
| `NATIVE_UNSUPPORTED_OBSERVED` | Native từ chối/disable với context được qualified; không phải helper/capture lỗi |
| `NOT_APPLICABLE_JUSTIFIED` | Nhánh không áp dụng, có nguồn/lý do; không blanket N/A |
| `BLOCKED_EVIDENCE` | Chưa xác minh được vì fixture/tool/context/quyền; vẫn là gap, có điều kiện unblock |
| `DEFERRED_ENGINEERING` | Chỉ câu hỏi thuật toán/API/nội bộ; không dùng cho observable behavior chưa rõ |

**BEHAVIOR_SURVEY_COMPLETE** chỉ khi mọi nhánh bắt buộc đã được chứng minh hoặc N/A/unsupported hợp lệ và không còn blocker behavior quan trọng. Nếu còn blocker, bàn giao **SURVEY_RECORDED_WITH_OPEN_GATES**, liệt kê chính xác phần chưa biết; không báo “hiểu toàn bộ”. Không đánh dấu complete chỉ vì đã đi hết queue hoặc đã dùng nhiều thời gian.

## 4. Tài liệu điều phối và evidence

| File | Vai trò |
|---|---|
| Plan này | Scope, phương pháp, work packages và exit gates |
| [MASTER-QUEUE](../behavior-survey/MASTER-QUEUE.md) | Queue duy nhất cho task; trạng thái, active/next, blockers và links |
| `docs/graphic-process/behavior-survey/COVERAGE-REGISTER.md` | Tạo ở W00: một dòng cho mỗi control/branch/question; GP/Wxx.subcase, tier, fixture, nguồn, status, evidence, điều kiện đóng |
| `docs/graphic-process/behavior-survey/functions/GP-*.md` | Giữ 13 cards hiện có, tổng hợp kết quả theo function; không tạo bộ card song song |
| `docs/graphic-process/native-evidence/GP-MASTER-Wxx-<topic>-<run-date>.md` | Report theo work package/batch; ngày là ngày thực chạy, revision mới khi resume |
| `docs/graphic-process/behavior-survey/evidence/E-GP-MASTER-Wxx-<topic>.md` | Evidence locator liên kết report, manual, observation index |
| `debug_output/gp-master-wxx-<topic>-<run-date>-rN/` | Raw PNG/sidecar/action receipts, log, measurements/comparisons và index; không overwrite run trước |
| `docs/graphic-process/behavior-survey/CLOSEOUT-R01.md` | Tạo ở W33–35: kết quả 13 mục, gates, unknowns và handoff cho nghiên cứu sau |

Register chia rõ: **CORE** = control/branch/eligibility/output chính; **CONTRACT** = scope, validation, history, process và persistence; **ENGINEERING** = algorithm/internal API. CORE/CONTRACT còn BLOCKED thì không được full-close.

Mỗi evidence record phải ghi actual context và measured precision. Pixel differences dùng kiểm thay đổi/khôi phục trong cùng view; không chuyển pixels sang mm. Input 6mm không tự chứng minh output 6mm. Fixture STEP/source axes không tự bằng native2D/3D axes. Ghi menu label và actual view log nếu chúng khác nhau.

## 5. Fixture bank và chuẩn bị dùng chung

Ưu tiên file có sẵn, verify hash trước dùng và qualify lại import/current context. Không chạy lại one-shot `update_docs.py` hay script mutation cũ.

| ID | Nguồn/tình trạng | Dùng cho |
|---|---|---|
| F01 | `debug_output/tubekit-b02/fixtures/gp12-clear-square-r0-20261120.step`; rectangular80×80/R0/t2/L200/eight12×20holes; G08 đã dùng | GP01/02/03/05/07/09/12/13 và controls không chọn |
| F02 | [Arc array](../fixtures/GP-08-arc-array-r0.md), Ø12/2×4/pitch 40 | Arc interval, route/segment và Clear |
| F03 | [Two faces + Square](../fixtures/GP-08-two-faces-and-square-r0.md) | Surface, Square, per-face membership |
| F04 | [Corner + flat hole](../fixtures/GP-06-corner-manual-r0.md) | Conner/Manual, scope, Clear, seam/corner controls |
| F05 | [Oblique45°/t6](../fixtures/GP-04-oblique45-r0-t6.md) | Extended Max/Min, kerf composition/measurement |
| F06 | TubeKit-authored disrupted O theo [Bridge card](../behavior-survey/functions/GP-10-bridge.md) | Width/gap metric, pick order, repeat, OFF control |
| F07 | **Cần tạo/qualify trong W06:** native Angle/Channel/end/open roles; kế thừa GP02 probe cũ như negative evidence | Outside-plate; không lặp cùng eligibility không rõ |
| F08 | **Cần tạo/qualify trong W03/W24:** scratch source part A có 2 placements/result1, source B làm control, result2 dùng A | Delete placement, part/placement/source-sharing |
| F09 | **Cần tạo khi câu hỏi yêu cầu:** asymmetric start candidates; near-collinear Square offsets; chamfer/R-corner; seam/curved/open/pseudo | Chỉ có geometry tối thiểu tạo kết quả phân biệt, không xây producer |

Fixture mới phải có definition, units, axes, dimensions, validity/hash và native recognition. Có thể dùng native authoring hoặc installed CAD runtime đã kiểm; không install SDK hoặc sửa helper để chuẩn bị fixture. Nếu cần đổi công cụ, ghi dependency để xử lý trong scope riêng.

## 6. Work packages và thứ tự thực hiện

Mỗi Wxx có các subcases Wxx.a/b/c trong register. Một package chỉ đóng khi các subcases đều có disposition; package gồm một ca đã xong và một ca bị chặn vẫn phải ghi mixed status. Expected ở đây là **câu hỏi phải trả lời**, không phải kết quả TubeKit được giả định trước.

Mapping bao phủ 13 function cards; W22–W30 áp dụng bổ sung theo controls/context thực có, W31–W35 đóng toàn bộ hồ sơ:

| Function/card | Các package chính ngoài kiểm tra chung |
|---|---|
| [GP-01 — Starting point/Overcut/Gap/Seal](../behavior-survey/functions/GP-01-starting-point.md) | W04, W13 |
| [GP-02 — Lead/Check lead](../behavior-survey/functions/GP-02-lead.md) | W05, W06, W14 |
| [GP-03 — Compensation](../behavior-survey/functions/GP-03-compensation.md) | W15; composition với W16 |
| [GP-04 — Extended compensation](../behavior-survey/functions/GP-04-compensation-extended-style.md) | W16 |
| [GP-05 — Microjoint](../behavior-survey/functions/GP-05-microjoint.md) | W07, W08, W09 |
| [GP-06 — Cutoff](../behavior-survey/functions/GP-06-chop.md) | W17, W18 |
| [GP-07 — Reverse](../behavior-survey/functions/GP-07-reverse.md) | W19 |
| [GP-08 — Flycut](../behavior-survey/functions/GP-08-flycut.md) | W10, W11, W12 |
| [GP-09 — Move](../behavior-survey/functions/GP-09-move.md) | W20 |
| [GP-10 — Bridge](../behavior-survey/functions/GP-10-bridge.md) | W21 |
| [GP-11 — Delete placement](../behavior-survey/functions/GP-11-delete-placement.md) | W03, W24 |
| [GP-12 — Clear process](../behavior-survey/functions/GP-12-clear-process.md) | W18, W22, W26, W27 |
| [GP-13 — Outer/Inner cut](../behavior-survey/functions/GP-13-outer-inner-cut-candidate.md) | W02, W14 |

### Phase 0 — Chuẩn hóa và preflight

- [x] **W00 — Baseline/coverage audit.** Tạo COVERAGE-REGISTER; trích toàn bộ controls/branches từ matrix, cards, manual 34–48 và visible menus đã có. Gắn evidence cũ trả lời đúng câu hỏi; đánh dấu next-step cũ là historical; giữ locator GP-13-G09/G10 để tra. Output: không còn câu hỏi mồ côi hoặc nhánh đã làm bị đếm lại.
- [x] **W01 — Runtime, app và fixture qualification.** Đọc Computer Use skill/guidance, tool doctor, inventory fresh; ghi exact exe/PID/window/client/DPI/modal, app đang có và dữ liệu chưa lưu. Capture/view baseline, xác minh import axis/header/holes và native snap trên F01; không launch thêm nếu instance phù hợp. Giữ lịch sử G08 là historical, không dùng lại HWND/tọa độ/ảnh. Output: đường điều khiển thực sự dùng được, fixture/control qualified và ledger own-edits bắt đầu từ 0.

### Phase 1 — Đóng các nhánh chức năng còn thiếu/không phân biệt

- [x] **W02 — GP13 còn lại, một batch.** Chạy G09 Line+arc-in45°/6mm/r3/outN/A; ca đối xứng out45°/6mm/r3/inN/A; rồi mixed inLine45°6/outLine+arc90°4/r2 nếu native nhận bộ tham số. Mỗi ca: 2 commands liên tiếp, không Undo/Set lead xen giữa; đo phía/junction/arc/marker; Undo riêng từng command, Redo một chu kỳ nếu chưa có. Gắn ID G09 và ID mới sau khi W00 kiểm collision. Không mở thêm radius sweeps nếu không có câu hỏi mới.
- [x] **W03 — GP11 Delete placement.** Tạo F08 scratch Result có 2 placements của A. Quan sát floating toolbar X, source/demand/placement counts; trước action destructive kiểm policy Computer Use hiện hành và chỉ xin confirmation nếu thật sự bắt buộc. Xóa đúng 1 scratch placement; kiểm placement còn lại/source/count, một Undo/Redo. Không đụng original user parts/results. Nếu action bị chặn, ghi gate và tiếp W04.
- [ ] **W04 — GP01 Batch start policy.** F01 hoặc asymmetric F09 có candidates rõ; tách near/far/long-side/max-Z, angle và avoidance theo actual controls. Mỗi option chỉ thay một yếu tố từ cùng baseline; ghi start endpoint native/marker và target control. Với priorities, thêm một ca hai tiêu chí xung đột để phân biệt precedence. Không có displacement thì đổi fixture có lý do.
- [x] **W05 — GP02 Lead position controls.** Tách near/far/long-side/vertex và change-position flags theo form thực có. F01/asymmetric F09, giữ Lead type/length cố định; đo junction trước/sau, phân biệt đổi start với đổi phía Lead. Kiểm một end contour và một hole khi eligible.
- [x] **W06 — GP02 Outside-plate.** Dựa manual 35–37, qualify native Angle/Channel và role end/open trên F07; outside-in/out với ordinary Lead làm control. Ghi eligibility và endpoint có ra ngoài material hay không. Hai fixture/context giả thuyết khác nhau không tạo output phân biệt thì ghi BLOCKED_EVIDENCE kèm câu hỏi còn thiếu, không kết luận function hỏng hoặc tự đặt điều kiện Break.
- [ ] **W07 — GP05 first-slot/start/closure.** Dùng evidence Count/Interval OFF/ON đã có để chọn ca đo; Count4/width2 và Interval16/width2 trên contour 64 mm. Đo đoạn đầu/đoạn cuối quanh start, phần thực bị ngắt, marker và tổng gap count. So sánh OFF/ON cùng baseline; chỉ lặp geometry mutation cần để lấy phép đo còn thiếu. Output phải phân biệt gap ẩn tại closure với marker dịch đơn thuần.
- [ ] **W08 — GP05 end-start rollback discrepancy.** Clean F01/end contour, ghi start trước; Apply một Microjoint theo role đã qualified → Undo → Redo → Undo với ledger rõ. So geometry/start/marker riêng; control end không sửa giữ nguyên. Xác định discrepancy tái hiện hay chỉ khác view/selection; không che differences hoặc Undo quá boundary.
- [ ] **W09 — GP05 Pseudo và eligibility.** Tìm nguồn/manual/native để tạo đúng pseudo target; qualify bằng trạng thái native, không dựa màu. Thử Pseudo filter OFF/ON, Surface/Cutoff làm controls; ghi reject/no-op/success. Không tạo được target đúng thì giữ BLOCKED_EVIDENCE, không gọi pseudo đã khảo sát.
- [ ] **W10 — GP08 Arc Max interval.** Đo native start-point distance d của hai lỗ candidate thay vì lấy center pitch 40. Tìm một cặp success/no-match bracket bằng tối đa 4 probes có hypothesis; sau đó thử d−δ/d/d+δ ở độ chính xác form/snap hỗ trợ. Record threshold interval nếu chưa đo equality đủ chính xác; không suy comparator từ ba ca cùng group.
- [ ] **W11 — GP08 Surface discrimination.** F03 hoặc F09 bố trí candidates gần nhau qua hai mặt/seam; OFF/ON cùng baseline/settings, kiểm membership/route từng group và serials ở nhiều view. Nếu vẫn giống, một fixture counterexample khác có lý do rồi ghi gate; không gọi Surface vô hiệu. Kiểm segment anchor bằng một length đặt ranh giới giữa các lỗ đã đo.
- [ ] **W12 — GP08 Square branches.** Bốn subcases: (a) lateral offset biết trước, Deviation dưới/bằng/trên offset; (b) sharp vs chamfered hole eligibility; (c) Segment OFF/ON với ranh giới cắt qua array; (d) Surface OFF/ON hai mặt có candidates phân biệt. Giữ X/Y đã có làm reference; mỗi subcase có Undo và unselected control. Không lấy ca 1 mm core cũ thay cho tolerance test.

### Phase 2 — Đo contract geometry và thao tác còn thiếu

- [ ] **W13 — GP01 Overcut/Seal/Gap.** Đo endpoints/path quanh closure trên contour đơn giản: Overcut2/5, Gap5, Seal sau Gap. Dùng endpoint/curve-length native nếu thực có; phân biệt cùng điểm khác path. Thêm edit Gap → Cancel → reopen. Không lấy khoảng pixel làm length.
- [ ] **W14 — GP02 Lead/correction geometry.** Đo Line-in/out, Line+arc và một crossing Lead trước/sau auto-adjust Check; ghi length/radius/angle/tangency ở mức công cụ đo cho phép. Thêm hai Lead không hợp lệ và một Lead hợp lệ để kiểm current-tube scope, red marking và manual correction/recheck; giữ Undo correction riêng Set lead. Không thể snap endpoint thì ghi exact metrology gap thay vì interval0 cùng junction.
- [ ] **W15 — GP03 Compensation geometry.** F01 sharp hole: Shrink2 đo width/height; circle đo diameter; Round corner đo radius/junction; end đo native endpoints trước/sau. So Auto/Shrink/Expand cùng baseline. Output tách input kerf khỏi actual offset và end-length display.
- [x] **W16 — GP04 Max/Min + kerf (F05 bounded).** F05 đo native inner/outer projection reference và output Max0/Min0/OFF0; lặp 0.5 mm với mọi flag khác giữ nguyên. So kerf thường với extended, ghi sự khác biệt đủ xác định observable composition; không khẳng định recovered Boolean/order nếu nhiều mô hình vẫn phù hợp. Thêm một thickness/oblique angle khác chỉ để kiểm giả thuyết cần phân biệt; R-corner/curved eligibility nối W30.
- [x] **W17 — GP06 Conner/Grid/Manual.** F04: Single offset0 và nonzero, Double/Offset có control tách; R-corner F09 nếu native hỗ trợ. Grid đo spacing/frame/Offset bằng nodes; Manual thử first-only abort, snap trên cùng mặt và cross-face/invalid pick. Ghi mỗi pair commit, Esc/Cancel và history boundary.
- [ ] **W18 — GP06/12 Clear cutoff variants.** Chuẩn bị Conner rồi Clear/Undo/Redo; Manual nhiều đường rồi Clear/Undo/Redo; Grid evidence cũ tái dùng nếu đủ. Kiểm selected target và một target không chọn; một process độc lập cùng contour nếu native cho phép. Xác định Clear gỡ whole recipe hay từng line, không suy từ Grid sang hai mode còn lại.
- [x] **W19 — GP07 open path/direction/process.** Open path qualified: Direct Reverse đo start/end, Lead-in/out trước/sau; thêm Microjoint/Compensation khi coexist eligible. Batch CW repeat và mixed CW/CCW targets; ghi no-op history/từng target. Part180/nest là context riêng, không nhập nhằng với đảo winding contour.
- [x] **W20 — GP09 accumulated Move/Clear/frame.** F01 Move(+3,0) rồi (0,+6) → Clear → UndoClear → từng UndoMove, đo endpoints ở mỗi mốc. Thêm cùng delta trên mặt khác; qualified open/end và seam/corner/curved contexts nối W30. Ghi native2D/global/source frame riêng; giữ Lead/process control.
- [ ] **W21 — GP10 Bridge complete workflow/metric.** F06 đo strip width/connecting edges và native gap metric; bracket Max distance quanh gap đã đo. Thử first-pick-only Cancel, đảo pick order, nhiều candidates/giao nhau, hai pairs thành công cùng invocation, Disrupt OFF control. Mỗi subcase so text outlines/grouping/start và Undo/Clear; không coi gesture length là bridge length.

### Phase 3 — Scope, process, validation, history và lưu lại

- [ ] **W22 — Process coexistence/Clear.** Lập bảng 11 Clear commands: process bị gỡ, process được giữ, ownership/grouping sau Clear/Undo. Tái dùng những cặp Lead/Microjoint/Compensation đã có. Bổ sung Intersect Vertical/Horizontal, Weld, Cutoff variants; cặp Move+Lead, Reverse+Lead, Flycut+Lead/Microjoint và Bridge+Lead khi eligible. Nếu process thứ hai không thể đặt, ghi rejection/eligibility; không invent coexistence. Kiểm thứ tự Apply A→B/B→A chỉ khi outcome có khả năng khác.
- [ ] **W23 — Scope trên source/current part.** Với từng command có scope, kiểm selected1, selected2/unselected1, wholepart canvas, checkbox-only và checkbox+canvas; thêm 2 checked parts khi native hỗ trợ. Với role filters, một hole+end cùng selection, đổi filter để kiểm union. Evidence function-specific; no blanket inference từ Clear microjoint. Chỉ thử controls thực có.
- [ ] **W24 — Placement/source sharing.** F08: operation trên placement1, kiểm placement2 cùng A/result1, result2 dùng A và sourceA/B; tiếp operation trên sourceA kiểm propagation ra hai Results. Đối với mỗi function, xác định command unavailable hay mutation scope thực tế rồi mới chọn ca; không suy theo PC09. GP11 Delete cần kiểm removal chỉ đúng placement. Không thay đổi user nests.
- [ ] **W25 — Validation và boundaries.** Theo register, mỗi field/control nhận value: zero, negative, empty/non-numeric khi UI cho phép, và một boundary có ý nghĩa. Count integer/noninteger; range min>max và equality; kerf gần contour collapse; microjoint width/interval lớn hơn contour; Arc radius/length và angles limits; Move both-zero/outside material. Đọc actual warning/clamp/no-op và data after Cancel, không bắn giá trị hàng loạt vào modal. Existing equality evidence được tái dùng.
- [ ] **W26 — Reapply/idempotency.** Cho từng family, Apply cùng params hai lần và khi đổi params, ghi replace/accumulate/no-op/history: start, closure, Lead, kerf/extended, Microjoint, Cutoff, Reverse, Flycut, Move, Bridge, Outer/Inner. Clear lần hai/no-process trên từng nhánh chưa có coverage. Không khái quát no-op Microjoint sang cả menu Clear.
- [ ] **W27 — Undo/Redo contract.** Rà từng branch còn thiếu: mutateA/mutateB/Clear → Undo từng bước → Redo từng bước. Ghi counts/markers/geometry/parameters độc lập. Chỉ Undo own-edits được ghi từ baseline; nếu boundary không rõ, fresh scratch context thay vì Undo dò. Các cycles đã có được đóng bằng evidence cũ.
- [ ] **W28 — Result/CAM freshness và cache observable.** Với scratch Result đã qualified, ghi trước/sau operation và rebuild/reopen view nếu UI hỗ trợ; đổi counts/grouping/start/dirty/stale indicators. Một function có outcome riêng cần locator riêng. Không thấy revision nội bộ thì ghi UNOBSERVABLE, không suy epoch/cache từ ảnh. Phân biệt result snapshot với live source association.
- [ ] **W29 — Save/Open persistence.** Native task package/part drawing scratch mới, không overwrite. Chuẩn bị các process coexist được; process xung đột dùng file riêng, ghi manifests trước Save. Chỉ dùng route Save/Open hiện có đúng extension/path được phép; helper không hỗ trợ thì không tự mở rộng. Verify actual file/hash/log → reopen → kiểm geometry/process/params riêng. Disk gate còn mở nếu không reimport/reopen được; việc nhập filename hoặc form memory không tính PASS.
- [ ] **W30 — Profile/face/open/seam eligibility.** Rà từng card theo những input classes có ý nghĩa: flat hole/end/open, adjacent face/R-corner, curved wall và seam. Mỗi function có positive/negative context riêng khi áp dụng; ưu tiên câu hỏi làm thay đổi behavior, không full Cartesian product. Ghi unsupported được native chứng minh; source validity không thay native eligibility.

### Phase 4 — Rà inventory, đóng tài liệu và bàn giao

- [ ] **W31 — Context inventory cuối.** Đối chiếu manual 34–48 với app source part/selected/nest contexts; rà AX-only candidates và Inner contour/2D editing/Special cross-references. Mỗi entry có vị trí/context/disposition; branch GP mới xác minh được phải vào register và quay lại phase phù hợp. Không gọi nhóm bên cạnh là đã khảo sát hoàn tất.
- [x] **W32 — Reconcile 13 cards/matrix.** Mỗi card có current summary rõ, behavior contract theo mục 3, locator và residuals chính xác. Bỏ wording active next-step đã lỗi thời ở phần mutable summary; giữ evidence/report lịch sử nguyên bytes và ghi superseded semantics khi cần. SURVEY_STATUS giữ latest actual run riêng orchestration; sync MASTER-QUEUE/ROADMAP/CURRENT/project/Qt status. Không thêm capability Qt khi chỉ survey.
- [x] **W33 — Completeness/traceability QA.** Lập CLOSEOUT-R01 với 13 rows và control-level counts. Kiểm mọi CORE/CONTRACT có status/evidence/N/A rationale; local links/hash/fixture identities/actual opened images; không có input-value-as-measurement hoặc claim metadata từ pixel. Đọc lại manual trang cần thiết và actual screenshots chứng minh findings quan trọng. Không dùng số ảnh/checks thay tỷ lệ behavior đã được làm rõ.
- [ ] **W34 — Resolve contradictions và verification cần thiết.** Chỉ re-run ca có context mismatch, conflict, missing after-state hoặc output chưa phân biệt; fresh fixtures/own-edits. Hai lần trả cùng kết quả không tự giải quyết fixture không phân biệt. Một giả thuyết mới phải ghi trước input; chưa giải được thì giữ BLOCKED và nêu cách unblock. Không repeat toàn app vì kiểm links PASS.
- [x] **W35 — Final handoff/exit (R150, bounded WITH_OPEN_GATES; full survey PARTIAL).** 13 cards + matrix + register + CLOSEOUT thống nhất; nêu COMPLETE hoặc WITH_OPEN_GATES theo mục 3, không hạ tiêu chuẩn âm thầm. Liệt kê native facts/unknowns/questions cho research sau, không chọn OCCT API. Restore own params/geometry khi đã xác minh, inventory process cuối, đóng agent-created app không còn cần; giữ user instance có lý do. Sync checkpoint và báo một kết quả toàn task.

## 7. Cơ chế chạy task dài

1. **Một active task, nhiều work packages.** MASTER-QUEUE là queue điều phối; card/evidence là nguồn kết quả. G09 cũ nằm trong W02; không là cớ dừng lại sau đúng một ca.
2. Mỗi lần chạy: đọc active/next → chọn subcase có dependency đã đủ → fresh observe → đúng một input → fresh observe/view → record → rollback own-edits khi appropriate → sang subcase kế.
3. Hoàn thành một Wxx thì tự chuyển Wxx kế chưa đủ evidence. Không hỏi “làm GP nào tiếp” hoặc xin lại quyền routine survey. Yêu cầu mới của user có thể steer queue.
4. Milestone/checkpoint sau mỗi work package và trước context/provider switch. Ghi active subcase, action cuối, last inspected after-image, own Undo depth, dirty/params, app inventory, blockers và next concrete action. CURRENT giữ con trỏ ngắn; không chép toàn report/hashlog vào mọi file.
5. Nếu một ca bị chặn: dừng mutation, ghi blocker và điều kiện unblock; tiếp ca độc lập. Recovery phải theo inspire/desktop-app-recovery, không thử input mù. Mỗi return-pass cần hypothesis/fixture khác; không biến giới hạn 2 fixture/4 probes thành automatic PASS hoặc auto-defer.
6. Đối với câu hỏi có input liên tục: tìm transition/metric và một ca đối chứng, không sweep vô hạn. Thêm ca chỉ khi tăng thông tin hoặc giải mâu thuẫn.
7. Không dừng chỉ vì queue sang GP mới. Chỉ cần user input khi thiếu quyết định/authorization hiện hành, blocker không có ca độc lập, hoặc cần mở scope/tool mới. Phần việc còn lại vẫn tiếp tục được thì tiếp.
8. Kiểm dung lượng trước batch; raw evidence mới cần path mới. Nếu ổ đĩa không đủ thì checkpoint và báo; không tự xóa/move dữ liệu. Không launch GUI thừa hoặc để process QA tích lũy.

## 8. Exit checklist của toàn task

- [ ] 13/13 function cards có purpose/eligibility/workflow/output đúng nguồn; GP11 không còn bị quên vì thiếu context.
- [ ] Tất cả controls/branches trong register được xét; không còn chỉ nhận diện UI nhưng chưa có behavior/disposition.
- [ ] Các điểm khó GP02 outside, GP05 first-slot/end rollback/Pseudo, GP08 threshold/Surface được giải hoặc nêu gate cụ thể; không báo toàn bộ rõ khi chúng chưa rõ.
- [ ] 11/11 Clear core evidence giữ nguyên; variants/process/scope/no-op/history còn thiếu đã xử lý hoặc nằm trong gate.
- [ ] Những đại lượng ảnh hưởng tái hiện có phép đo/native rule và precision; internal algorithm chưa biết vẫn được tách riêng.
- [ ] Selected/All/checked/part/nest/source/disk không bị nhập nhằng; source-to-placement propagation được ghi theo từng function hỗ trợ.
- [ ] MASTER-QUEUE/COVERAGE-REGISTER/cards/matrix/CLOSEOUT/status/checkpoint nhất quán; không còn “next” lịch sử làm active cursor.
- [ ] Không product/helper/algorithm/approved artifacts changes; không nâng Qt capability từ survey.
- [ ] App/process/file inventory cuối và dữ liệu user được bảo toàn; evidence mới không overwrite evidence cũ.

## 9. Lượt lập plan này

Chỉ đọc/rà tài liệu và lập kế hoạch/queue/checkpoint. Không có app launch/input/capture/manual image view mới, không Save/Export/Delete, không build/test sản phẩm. Trạng thái native 12/13 bounded và full PARTIAL giữ nguyên. Chưa work package nào được thực hiện theo master plan này; bước đầu là **W00**, sau đó **W01**, rồi chạy liên tục từ **W02** theo queue.
