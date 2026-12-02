# Settings/Layers V1 — source và UI review brief

## Current R02 checkpoint — 2026-11-11

R02 **APPROVED** by user “ok,duyệt R02”: all17states/4contracts SL-01…SL-04. [Decision](approval-decisions/2026-11-11-settings-layers-v1-r02.json), [selected baseline](approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json), [approved viewer](approved-view/TK-LAYERS-008.html), [comparison](approved/TK-LAYERS-008/SL-R02-P1/FIDELITY.html), [handoff](HANDOFF-SETTINGS-LAYERS-V1-R02.md). R01 below and its pending checkboxes are historical/requires revision; do not use its layout as authority. Exact prepared/frozen bytes and original source contracts retain historical labels; registry/decision establish approval. Task4 concrete model/stage/I/O/Qt tracing is next. Existing Qt project has not yet been changed for this delta.

**2026-11-10 fidelity incident:** SL-R01-P1 shell bị lệch selected B07; NOT_REVIEWED và **REQUIRES_REVISION**, không dùng làm chuẩn Qt. [Audit/so sánh](reviews/ui-fidelity/2026-11-10-R01/AUDIT.md), [mandatory gate](ui-inspire/UI-FIDELITY.md). Next R02 kế thừa B07 shell, chỉ thêm editor/Assign/catalogue8; kiểm unchanged regions trước full behavior suite/prepare. Checkboxes Task3 dưới đây ghi authoring/behavior QA đã thực hiện, không chứng minh fidelity hoặc approval.

2026-11-10. **SOURCE_INTAKE_COMPLETE_WITH_OPEN_GAPS / HTML_REVIEW_READY / UI_FUNCTIONS_NOT_REVIEWED**. Track UI Inspire, English en-US1366×768. [Roadmap](ROADMAP-tubekit-cam-delivery.md) R1 chọn scope này trước phần Qt/model/I/O phụ thuộc. User đã đồng ý trình tự và bắt đầu authoring; exact fields/layout/behaviors là đề xuất trong [SL-R01-P1](drafts/tubekit/settings-layers-v1/review/SL-R01-P1/REVIEW.html?variant=SL-editor), chưa là native fact hoặc design approval.

## Goal và inputs

Làm rõ cách CAM quản lý layer intent/assignment và các suggested preview params tối thiểu, phân biệt project data với view preferences. Đầu ra là source dossier, HTML và function/data contracts có thể duyệt; giữ nguyên chín approved baselines. Các planning IDs SL-01…SL-04 không phải registry screen IDs và không tự tạo batch B08.

Read order: [START-HERE](ui-inspire/START-HERE.md) → [registry](APPROVALS.md) → [CURRENT](ui-inspire/CURRENT.md) → [WORKFLOW](ui-inspire/WORKFLOW.md) → [desktop guide](../tools/TUBEKIT_DESKTOP.md) → roadmap/brief này. Đọc visual workflow/approval guidance của Inspire trước authoring/prepare.

Authoritative target inputs: ADR-002/003 [DECISIONS](DECISIONS.md); selected B07 view-only layer contract, B03 staged Craft và B02 import options; [engineering spec](spec-qt-cam-workflow-integration.md) chỉ là engineering proposal. Historical manual study trỏ physical55–56 cho layer/process meaning, physical5 cho workspace; đây là **source candidates** cần đọc text và mở ảnh lại trong scope này. [System-config research](research-tubekit-system-config.md) là lịch sử/inference, không chứng minh UI build hiện tại hay target layer count.

## V1 target scope

| ID | Target proposal | Committed effect / condition |
| --- | --- | --- |
| SL-01 | Layer list/editor: stable ID, name/color, Cut/Engrave intent, visible default | Name/color/intent là project content. Không dùng palette index/ordinal làm ID. Fixed set trong V1; dynamic add/delete deferred. Exact palette/cardinality phải review |
| SL-02 | Assign layer action: current-part selected contours hoặc all với applicable filter, preview count | Explicit Apply duy nhất; click swatch vẫn view-only theo B07. Result context không ngầm sửa source parts. Empty/no-target/unknown layer/Cancel giữ nguyên project |
| SL-03 | Optional suggested feedrate mm/min, power W, pierce time ms cho CAM preview | Unit/range/fallback/precedence phải hiển thị rõ. Không gán dữ liệu thành actual machine recipe; unavailable capability không tạo kết quả giả |
| SL-04 | Settings entry/ownership và fixed units/language summary | Phân biệt project process settings với camera/overlays/active swatch; V1 mm/deg/en-US. Kerf/lead vẫn qua approved Craft forms, không duplicate unsynchronized editor |

Global unit conversion, editable language, tolerance tuning, material/gas/machine recipe libraries, hardware/axis controls và topology-changing tools ngoài scope này. Các số OEM/defaults không được tự chuyển thành validation ranges target.

## Task 1 — source intake

- [x] Check runtime/desktop/image capabilities thực có; đọc current computer-use integration skill trước native access. Giữ authorized exact-app helper và guards hiện có; không install hoặc đổi security/provider.
- [x] Tạo source dossier mới dưới `docs/ui-reference/tubekit/settings-layers-v1-source/`; raw captures dùng unique run dưới `debug_output/`. Kiểm tra path chưa tồn tại trước khi tạo; không overwrite prepared/pinned artifacts.
- [x] Verify original manual hash theo runbook; đọc relevant text/index, render/open full physical55–56 và5; bổ sung13/54/60/66. Ghi physical/printed label và text/image viewed riêng trong observations.
- [x] Fresh list → capture → open PNG. Đã khảo sát User para config, Layer config, Manage process labels; part/result palette và Cancel.26native PNGs viewed,24helper input attempts; không Apply/Confirm/Save.
- [x] Không thay flags/bounds để vượt guard. Hai modal-opening input đã gửi nhưng main after-capture occluded; fresh list/capture đúng modal, không replay. Assignment có mutation và config persistence giữ OPEN.
- [x] Ghi OBSERVED / MANUAL / PROPOSED / OPEN riêng; không dùng config XML/fixture làm bằng chứng chạy. About chưa recheck, build/edition match UNKNOWN.

Task1 bounded survey complete: [SOURCE-STUDY](ui-reference/tubekit/settings-layers-v1-source/SOURCE-STUDY.md), [OBSERVATIONS](ui-reference/tubekit/settings-layers-v1-source/OBSERVATIONS.json), [inventory99artifacts](ui-reference/tubekit/settings-layers-v1-source/EVIDENCE-INVENTORY.json). Settings là preferences/accuracy; Layer config là feature→layer mapping; Manage process labels là geometric differentiation. Chưa thấy recipe editor trong các state này. Dropdown Mark cóL1/2/3/4/6/7/8 nhưng không xác lập source cardinality. Native selected-contour assignment, changed-value rollback, validation/persistence còn OPEN. Whole-contour explicit Assign và optional preview suggestions vẫn là target adaptation.

Source action matrix tối thiểu cần xác minh:

| Question | Source evidence / exit condition |
| --- | --- |
| Layer click, double-click và settings entry thực làm gì? | Before/after PNG đúng current context; click swatch view/assign phải tách. Không lặp input bị từ chối |
| Dialog quản lý intent hay actual machine parameters? | Labels/tabs/units và manual; không copy machine fields vào CAM target chỉ vì source có |
| Current part/contour/result scope? | Selection/checks/context trước và sau; unresolved semantics giữ OPEN |
| Cancel có giữ state, staging hay default không? | Fresh before/after, không bấm Apply để tìm hiểu nếu có thể làm đổi cấu hình source |
| Có default/fallback/import mapping nào? | Evidence riêng từ source; target adaptation có contract độc lập nếu native còn thiếu |

## Task 2 — chốt contract trước HTML

- [x] Viết `SOURCE-STUDY.md` và `OBSERVATIONS.json` trong dossier mới; log source paths/hashes/state/action, viewed status và safe final app state. Existing fixture/B06 Documents file được giữ nguyên; native persistence chưa kiểm chứng.
- [x] Resolve các decision rows dưới đây thành rule có thể trình review trong [contract V1](spec-tubekit-settings-layers-v1.md) và [structured contracts](contracts/tubekit-settings-layers-v1.json):4functions SL-01…SL-04,24acceptance scenarios PLANNED_NOT_RUN. User chọn “8 layer cố định (đề xuất)”; các rules mới khác vẫn PROPOSED, không có exact UI/function approval mới.

Working choices đã cụ thể:8stable IDs với protected Default Cut L1/Mark-Engrave L8; name/color metadata; explicit selected/all-current-part Assign + kind filter/counts; assigned-layer-only optional suggestions, unset→preview unavailable, no legacy defaults; aggregate per-part Craft revision bảo thủ cho assignment/intent/suggestions, giữ stale rows/locks/order; snapshot round-trip và future I/O gates riêng. Contract nêu deliberate10→8palette delta với B07 và whole-contour simplification so với manual. Source dossier và approved/prepared bytes giữ nguyên. [Contract verification](reviews/settings-layers-v1-contract/VERIFICATION.json).

| Decision | Recommended starting rule để review | Acceptance scenario |
| --- | --- | --- |
| ID và layer count | Stable LayerId, bounded palette; count theo target review sau source intake. Không dùng Qt10 hoặc OEM7/8 làm authority | Reorder/rename vẫn giữ assignment; unknown ID bị reject |
| Initial/import mapping | Dùng explicit default Cut nếu không có mapping; giữ supported imported mapping khi có, unsupported mapping báo trước commit | Create/Import Cancel không đổi existing library/mapping |
| Assignment scope | Current-part contour refs theo topology epoch; explicit selected/all/filter + preview count | Same local contour ID của part khác không bị đổi; result selection không lan sang part mutation |
| Dirty/stale | Name/color là metadata dirty, không rebuild geometry. Assignment/intent đi qua committed process/Craft revision, invalidates affected results conservatively theo B07; không auto Nest/Sort | Invalid/Cancel không bump revision; existing locks/rows giữ nguyên và stale reason hiện rõ |
| Suggestions / defaults | Chỉ optional preview suggestions; explicit fallback và units; thay giá trị ảnh hưởng artifact phải có revision stamp, không silently refresh | Save/Open giữ value/units; engine thiếu support không đánh dấu preview fresh |
| View versus process | Active swatch/overlays là WorkspaceState; Assign/editor Apply là document commands riêng | Click swatch không dirty hoặc thay contour data |

Rule dirty/stale mới là **PROPOSED**; không mở rộng B07 approval để tự coi process layer đã được duyệt. Trước code phải có mapping metadata/process revision cụ thể; nếu tách revision tối ưu hơn, record deliberate delta và review nó.

## Task 3 — HTML review và visual QA

- [x] Tạo mutable draft mới dưới `docs/drafts/tubekit/settings-layers-v1/R01/`, không sửa B07. Screen `TK-LAYERS-008`, candidate `TK-LAYERS-008-SL-R01-P1`, giữ function IDs SL-01…SL-04.
- [x] Author 17 states theo matrix; exact SPEC/function map/data contract đầy đủ. Fixture in-tab được ghi rõ, không engine/controller/I/O.

| State group | Branches cần review |
| --- | --- |
| Layer list/editor | Default/selected, mixed assignment indicator nếu cần, valid staged edits, missing name/invalid value, Apply/Cancel, unsupported capability |
| Assignment | Current part selected/all/filter, no selection/filter-empty, current result, success count, Cancel and unchanged prior data |
| Suggestions | Explicit unit/fallback, invalid/nonfinite inputs, unavailable preview, staged Apply/Cancel |
| Cross-screen | Active view swatch unchanged data; assignment → stale result guard; dirty New Cancel; snapshot giữ process data và clears transient checks |

- [x] Actual browser 1366×768: 24 unique scenario groups/318 actions, 13 actual pointer/keyboard checks PASS; 17 selected state PNGs đã mở riêng, 6 existing reference images mở lại + manual text. 48 model tests PASS; không cộng reruns. [QA](drafts/tubekit/settings-layers-v1/R01/FINAL-QA.md).
- [x] Prepare exact [SL-R01-P1](drafts/tubekit/settings-layers-v1/review/SL-R01-P1/REVIEW.html?variant=SL-editor), 111 pinned artifacts + manifest, 17 states/4 functions; [entry](../OPEN-REVIEW.html) đã publish local. Sau prepare: 6 package/entry captures viewed, 28 actions PASS. NOT_REVIEWED. [Final integrity](drafts/tubekit/settings-layers-v1/R01/FINAL-PACKAGE-VERIFICATION.json).
- [ ] Khi được duyệt, freeze exact snapshot và update registry theo workflow; không tự freeze từ việc user đã đồng ý roadmap.

## Task 4 — implementation handoff

- [ ] Trace approved new rules vào [model plan](plans/qt-cam/01-document-model.md): LayerId, contour assignment, metadata/process revision/validation và dirty/stale tests. Update concrete code tasks trước execution; current model table chỉ có layer catalogue, chưa đủ assignment contract.
- [ ] Trace into [stage plan](plans/qt-cam/02-explicit-stages.md): capability-aware intent resolution và suggested preview consumption; no full pipeline trigger.
- [ ] Trace into [I/O plan](plans/qt-cam/03-ltcp-io.md): catalogue + per-contour refs + fallback/units/revision round-trip, dangling-layer rejection và scoped job layer closure; technical G0/G4 vẫn hiệu lực.
- [ ] Trace into [Qt plan](plans/qt-cam/04-qt-bindings.md): separate view selection/Assign/editor, ID-based signals, staging/Cancel/dirty/stale; screenshots đối chiếu baseline mới sau implementation.
- [ ] Checkpoint CURRENT/status, actual app state, new pending/approved IDs, verification and next core milestone. Không hỏi lại scope routine; chỉ dừng phần thiếu dependency/decision thật.

## Definition of done và next action

Task1 source survey hoàn tất với OPEN gaps; Task2 working contract cụ thể; Task3 HTML/QA/prepare hoàn tất, **exact review/approval/freeze còn pending**. Task4 implementation trace chờ exact approval; chưa sửa Qt/src. Original contract status PLANNED_NOT_RUN là lịch sử, actual HTML fixture coverage ở QA mới. **Next: user review SL-R01-P1** theo Project layers/Assign/suggestions/dirty-stale; nếu duyệt thì decision/freeze/registry/verify trước Task4 và nâng cấp chính project Qt hiện có. [Handoff](HANDOFF-SETTINGS-LAYERS-V1-R01.md). Không cần native input để giả chứng minh adaptation.
