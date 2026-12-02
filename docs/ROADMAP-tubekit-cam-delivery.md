# TubeKit-inspired CAM — roadmap giao sản phẩm

## Latest delivery — 2026-11-12

[R09 supported UI/workflow review](reviews/qt-sl-r09-ui-workflow/REVIEW.html)
delivered:54desktopPNGs/45receipts/6nativeinputs,14pairs reopened;11dialog regions
and Library/Results hierarchy checked. Fonts ignored and similar meaningful icons
accepted. No new source/build in this QA pass;processes closed and final inventory0.
Plan18 verification/report for supported slice delivered. Fullworkspace context,
3missingstates and DEP-01…05/fullV1/engine remain OPEN. Next scoped foundation/
import bridge priority DEP-01/02;Reports and advancedCraft keep the sequence below.
The following R07 coordination checkpoint is historical;CURRENT/status select current.

## Cập nhật điều phối — 2026-11-12

**SETTINGS_LAYERS_CLOSURE_ACTIVE / VISUAL_FAIL / V1_ACCEPTANCE_OPEN**.
User đồng ý dùng bộ khung hiện có để lập một active plan cho milestone dài.
[Plan18](plans/qt-cam/18-settings-layers-v1-closure.md) điều phối sửa trực tiếp Qt,
đối chiếu ảnh và QA trên binary cuối; R07 M1–M3 có changes/tests/captures; M4 đã có GDI Assign QA, matrix còn partial; M5 report đã kiểm integrity/links. Không agents.
[CURRENT](ui-inspire/CURRENT.md) và latest [status](PROJECT_STATUS.md) là con trỏ resume.

[Registry](APPROVALS.md) hiện chọn **10 baselines**: Settings/Layers
`TK-LAYERS-008-SL-R02-P1` đã được duyệt SL-01…SL-04 / 17 states, gồm catalogue cố định
8 layer. Source study và HTML review R1 đã diễn ra; không khởi động lại chúng từ
phần lịch sử bên dưới. Layer model/revision/editor/Assign và shell Qt đã có code,
candidate [R07](reviews/qt-sl-closure-r07/FINDINGS.md), hashc2f1062e…:68/68CTests,18app-owned captures; [GDI follow-up](reviews/qt-sl-r07-gdi01/REVIEW.html)37PNGs/36receipts, supported Assign verified, matrix partial. Fine
dialog/control/context/shell/scene differences vẫn giữ strict visual FAIL.

[Coverage ledger](plans/qt-cam/settings-layers-v1-coverage.md) tách 17 state và
A01…A24 đã có evidence với dependency còn mở. Full multipart geometry/Create/import
mapping, snapshot/dirty destination, persistence, assigned-layer preview và real
Nest/export/playback chưa được layer slice chứng minh đầy đủ; chúng được route về
[master D/S/I/Q](plans/2026-11-10-qt-cam-workflow.md), không tự nhập vào task fidelity.
Hoàn tất plan18 là giao candidate có kết luận rõ, không tự đóng toàn bộ V1 nếu còn gap.

Thứ tự sản phẩm giữ nguyên: khép supported Settings/Layers scope → tiếp tục foundation
và các dependency theo master → Reports khi model/result arithmetic ổn định →
production gates và luồng cơ bản được kiểm chứng → chọn advanced authoring/Craft.
G0 disk extension và normal/arc/engine gates vẫn riêng; chưa mở batch Reports/Craft mới.

Phần còn lại là **snapshot roadmap ngày 2026-11-10**, giữ để đọc quyết định/trade-off
ban đầu. Các câu IMPLEMENTATION_NOT_STARTED, 9 baselines, Settings/Layers PROPOSED,
"next source intake" và code evidence bên dưới chỉ có giá trị lịch sử tại ngày đó.
Rules hiện hành của Settings/Layers lấy từ exact frozen R02, không từ proposal cũ.

## Roadmap gốc — lịch sử 2026-11-10

Updated: **2026-11-10 21:25, Asia/Bangkok**.

**SEQUENCE_ACCEPTED / PLANNING_COMPLETE / IMPLEMENTATION_NOT_STARTED**. User đồng ý trình tự bằng “ok,đồng ý” sau đề xuất: lập roadmap tổng, xác định Settings/Layers cần cho phiên bản đầu, làm UI Inspire trước khi code module liên quan. [Decision](decisions/2026-11-10-cam-delivery-sequence.md) ghi đúng phạm vi đồng ý. Các field/hành vi Settings/Layers dưới đây là **PROPOSED**, chưa có HTML review hay design approval mới.

Roadmap này chọn thứ tự giao việc; [master Qt/CAM plan](plans/2026-11-10-qt-cam-workflow.md) và bốn subplans giữ nhiệm vụ kỹ thuật chi tiết. [APPROVALS](APPROVALS.md) tiếp tục là authority cho chín selected baselines B01–B07. [Engineering spec](spec-qt-cam-workflow-integration.md) còn DESIGN_PROPOSED: hai `kind`, version2.0 và embedded assets chưa được câu đồng ý về trình tự tự động phê duyệt.

## 1. Mục tiêu phiên bản đầu và cách chia công việc

Giao một luồng có thể kiểm chứng từ Create/Import → Parts → Craft → Nest → Sort/Simulation → Export, với thao tác do user chủ động, CAM/Machine riêng và identity/dirty/stale đúng. Scope engine đầu tiên là Circle thẳng Z0 và STEP đã nhận dạng trong capability thực có. Mỗi profile/operation chỉ được bật khi có engine tests tương ứng; approved schematic HTML không thay chứng cứ hình học.

Phân biệt ba mốc:

- **Foundation:** multi-part model, explicit commands, transaction/Cancel, dirty/stale và Qt bindings đúng; capability chưa đủ được báo rõ.
- **Luồng CAM sử dụng được trong scope đã chọn:** các operation cần cho fixture có geometry/path tests, kết quả Nest/Sort và simulation khớp contract; các dữ liệu còn thiếu không được điền giả.
- **Production exchange:** chỉ bật `.ltcp` job chính thức sau gate normal/arc/path theo ADR-002, validator/round-trip và acceptance của scope export. Foundation hoặc codec fixture PASS chưa đạt mốc này.

Đã cân nhắc ba cách tổ chức:

| Cách | Trade-off | Kết luận |
| --- | --- | --- |
| Model design → UI có dependency sớm → triển khai từng lát → mở rộng | Giải quyết layer ownership trước schema/bindings; sớm có kết quả chạy được | Chọn theo trình tự user đã đồng ý |
| Hoàn tất toàn bộ catalogue/UI nâng cao trước | Có breadth, nhưng chậm phản hồi từ engine thật và phát sinh nhiều UI chưa có capability | Không dùng làm đường găng |
| Code toàn bộ Qt/CAM rồi bổ sung Settings/Layers | Sớm có widget, nhưng dễ đổi lại model, invalidation và file contract | Không dùng cho module có dependency chưa chốt |

## 2. Thứ tự và điều kiện qua mốc

Các mốc là dependency, không phải lịch ngày đã cam kết. Cập nhật ước lượng sau source study Settings/Layers và checkpoint model đầu tiên; chưa có số đo đủ để đưa ngày hoàn tất đáng tin cậy.

| Mốc | Việc cụ thể | Điều kiện hoàn tất / bước tiếp |
| --- | --- | --- |
| R0 — roadmap và scope | Roadmap này, quyết định trình tự, [brief Settings/Layers V1](plan-tubekit-settings-layers-v1.md), liên kết plan hiện có | Hoàn tất planning trong session này; source/HTML mới chưa bắt đầu |
| R1 — model design và UI Settings/Layers | Dùng ownership draft hiện có để khảo sát đúng field; manual text + ảnh + app thật → HTML English1366×768 → exact review | Layer identity/assignment/default/units/dirty-stale rõ, package được user review; chỉ freeze phần được duyệt. Phần còn thiếu dependency tiếp tục OPEN |
| R2 — foundation M1/M2 | Headless model/state rồi bounded engine operations theo subplans01/02; bổ sung tasks Settings/Layers sau R1 | Stable IDs, append/Cancel, atomic locked-demand guards, không auto chain, dirty khác stale; tests theo named scenarios. Review layer contract là prerequisite của phần model/process phụ thuộc |
| R3 — persistence và Qt lát đầu M3/M4 | Project Save/Open kỹ thuật sau G0; bind các approved workflow và layer contract đã duyệt; thực thi tuần tự | Failure không thay file/document cũ; Qt actions theo ID, actual rendering1366×768 được đối chiếu. Production job vẫn chịu gate normal/arc |
| R4 — UI Inspire Reports | Bắt đầu khi fields/count arithmetic của Parts/Nest/Results đã ổn định qua R2; có thể làm trước khi production LTCP mở gate | Manual/app → preview HTML → scoped approval → report DTO/Qt plan riêng. Không cần chờ mọi profile/normal/arc để review report số lượng/vật liệu |
| R5 — production job và luồng cơ bản | Đóng engine gaps bắt buộc của scope đầu, normal/arc/path contracts, job codec/round-trip/scope và end-to-end acceptance | Chứng minh path/layer/placement/order/repeats đúng; không lẫn internal G-code preview với output chính |
| R6 — advanced authoring/Craft | Sau một luồng cơ bản được kiểm chứng; chọn nhóm đầu theo nhu cầu thật và dependency | Mỗi nhóm có source study/spec/HTML approval + engine plan/tests riêng; không tự gộp tất cả vào phiên bản đầu |

```mermaid
flowchart TD
  R0[Roadmap + core ownership draft] --> R1[Settings/Layers source + HTML review]
  R1 --> M1[M1 model + M2 explicit operations]
  M1 --> M34[M3 persistence + M4 Qt slice]
  M1 --> RP[Reports source + HTML review]
  M34 --> G[Engine + normal/arc + production job gates]
  RP --> RI[Report implementation after approval]
  G --> AD[Select advanced scope + review + implementation]
```

Sơ đồ chỉ biểu thị dependency. Công việc trong session thực thi inline; không phân công agents. R4 không tự chen giữa các task đang chạy; mở checkpoint rõ trước khi chuyển track.

## 3. Settings/Layers nào cần cho V1

| Planning scope | Disposition | Lý do / ranh giới |
| --- | --- | --- |
| SL-01 — Layer definitions | INCLUDE trong đợt review kế tiếp | Stable LayerId, tên/màu/intent Cut hoặc Engrave, default/fallback rõ; per-project data. Số swatch/layer cụ thể sẽ được review, không suy từ Qt10 hay tài liệu lịch sử7/8 |
| SL-02 — Assign process layer | INCLUDE trong đợt review kế tiếp | Command riêng gán cho contour của current part theo selected/all + filter phù hợp; không biến click swatch view-only B07 thành mutation ngầm |
| SL-03 — Suggested preview parameters | INCLUDE có capability guard | Chỉ field mà engine preview thực tiêu thụ: feedrate mm/min, power W, pierce time ms. Giá trị optional; không có giá trị thì dùng fallback đã công bố, không coi đó là machine recipe. Exact units/ranges/precedence phải được review trước code |
| SL-04 — Settings ownership/entry | INCLUDE tối thiểu | Phân biệt project process data và view preferences; hiển thị mm/deg và English cố định của V1. Tái sử dụng Craft forms đã duyệt cho kerf/lead; không tạo editor thứ hai sửa cùng dữ liệu mà không có ownership |
| Global editable units/language, tolerance tuning, default propagation hàng loạt | DEFER | Cần conversion/invalidation/migration riêng; không cần cho scope V1 mm/en-US. Không tự lấy tolerances OEM làm defaults |
| Material/thickness machine recipes, gas/height/axis/laser controls | EXCLUDE khỏi đợt CAM UI này | Machine-owned theo ADR-002/003. Suggested CAM metadata không cấu hình hoặc vận hành máy |
| Dynamic layer add/delete, arbitrary process types | DEFER | Chưa cần để giải quyết stable intent/assignment ban đầu; in-use references phải hợp lệ trước khi mở rộng |

INCLUDE ở đây nghĩa là **được chọn để source study và review**, chưa phải UI/functions APPROVED hay engine đã implement. [Brief](plan-tubekit-settings-layers-v1.md) có state/action matrix, quyết định cần đóng và handoff cho subplans.

## 4. Reports khi nào và ở mức nào

R4 bắt đầu ngay sau khi model/result fields và arithmetic tests R2 ổn định, trước khi code report module. V1 đề xuất một read-only Nest/Material summary: part identity/name/profile, demand, placed count có nhân repeats, unplaced, stock count/length, used span, gap, reserved tail, remnant và utilization với công thức ghi rõ. Current/checked/all là ba scope riêng như B06/B07.

Các nhánh phải review: empty/no-current/no-checked, current khác checked, repeats>1, locked result và stale data. Preview stale phải gắn trạng thái rõ; chính sách xuất báo cáo stale được quyết định trong package Reports. Không lấy `estimatedTime` hiện có làm số liệu sản xuất nếu producer/provenance chưa kiểm chứng; khi thiếu dữ liệu hiển thị unavailable, không ghi0. Báo giá/currency, editable templates, PDF/print/export report là các scope mở rộng cần chọn riêng.

Report tests dùng fixture B04/B07: một result có2 placements L100, gap2, stock6000 ⇒ used span202, remnant5798, utilization3.3667% trước rounding; repeats3 ⇒6 placed parts và3 stocks, không hiển thị demand như số placement. Reserved tail thuộc remnant nhưng vùng cho placement phải trừ tail. UI approval cho báo cáo không xác nhận solver hoặc thời gian cắt.

## 5. Advanced authoring/Craft và engine gaps

Sau R5, chọn một nhóm đầu phục vụ job thực tế: Draw Part/holes/arrays khi cần tự thiết kế part; hoặc một công nghệ Craft nâng cao có giá trị trực tiếp. Wrapping/Railing/Stair, Flycut/Bridge/Chop, common-line, bevel/anti-collision vẫn OPEN/DEFERRED, không đặt ngày hoặc scope mặc định khi chưa biết nhu cầu.

**B03 basic Craft đã được duyệt.** Nếu Starting Point/Lead/Compensation/Microjoint bắt buộc cho luồng đầu mà engine chưa đáp ứng, đó là engine gap của scope cơ bản cần đóng ở R2/R5; không đẩy sang “advanced” chỉ vì khó implement. Tương tự, Ellipse/Stadium hoặc geometric sort chưa có producer phải ghi capability gap, không giả thành hoàn thành.

Advanced tạo/sửa topology cần kiểm chứng topology epoch, giữ/unbind Craft đúng, stale propagation và Save/Open trước khi bật. Mỗi nhóm có spec/implementation plan riêng, dùng lại library/identity/transaction đã có.

## 6. Code evidence và các gate còn hiệu lực

Đã đọc lại trong session này:

| Evidence | Finding / ảnh hưởng |
| --- | --- |
| [TubeDocument](../src/core/tube_document.h) | Một profile/workset, feature overrides theo local int; chưa có persisted layer/stock library ở class này |
| [DocumentController](../src/ui/DocumentController.cpp) | Import thay geometry trong doc; worker nhận live doc pointer; successful pipeline `setDirty(false)` — cần migration theo master plan |
| [MainWindow](../src/ui/MainWindow.cpp), [header](../src/ui/MainWindow.h) | Import callback còn auto Generate, default true; không có binding LayerPanel signals trong scoped source search |
| [LayerPanelWidget](../src/ui/LayerPanelWidget.cpp), [header](../src/ui/LayerPanelWidget.h) |10swatches và local active index; emits layerSelected/settingsRequested. layerDoubleClicked được khai báo, scoped cpp search chưa thấy emit/handler; không chứng minh editor hoạt động |
| [RibbonToolbar](../src/ui/RibbonToolbar.cpp) | Có labels Nesting/Cutting time/Material usage; chưa thấy domain report implementation trong scoped src/ui/core/pipeline search. LayoutDiagnostics report là công cụ đo UI, không phải báo cáo sản xuất |
| [ProcessParams](../src/core/process_params.h), [toolpath](../src/core/toolpath.h) | Có CuttingParams nhưng chưa có layer mapping; CLPoint.power comment “W or %” cần làm rõ trước SL-03. Không thấy normal/arc fields trong CLPoint |

Gate UI R1 áp dụng trước code layer semantics và bindings mới. Gate G0 áp dụng trước technical disk-format extension. Gate G4 áp dụng trước production job writer/reader/export. Gate G5 là actual Qt visual/interaction acceptance. Những gate này độc lập với B01–B07 design approval.

## 7. Bước tiếp theo và phạm vi session

Next authorized work: thực hiện phần source intake của [Settings/Layers V1 brief](plan-tubekit-settings-layers-v1.md), bắt đầu bằng manual/text/image và fresh TubeKit observation. Không cần hỏi lại chọn hướng; chỉ hỏi quyết định sản phẩm thật sự thiếu sau khi đọc nguồn. Chưa có UI batch number hay prepared snapshot mới.

Session này giao roadmap/scope/dependency updates và checkpoint. Không sửa product source, chưa build/run product tests, chưa thao tác TubeKit hoặc xem ảnh nguồn mới. [Planning validation](plans/qt-cam/PLAN-VALIDATION.md) ghi checks thực tế; không diễn giải document checks thành implementation acceptance.
