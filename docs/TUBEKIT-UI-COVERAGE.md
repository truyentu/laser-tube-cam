Latest2026-11-13 — Qt R40 supported workflow closure

[Qt capability status](QT_CAPABILITY_STATUS.md) tổng hợp workflow hoạt động,
UI/intent còn giới hạn và missing producers. [R40 final coverage](reviews/qt-workflow-v1/COVERAGE-FINAL.md)
ghi kết luận theo60functions/17SLstates/A01–A24; approval lấy từ
[registry](APPROVALS.md), task hiện tại lấy từ [CURRENT](ui-inspire/CURRENT.md).
Các mục2026-11-10 bên dưới là lịch sử; không dùng SOURCE_NOT_STARTED hoặc
“No Qt/CAM implementation” cũ làm trạng thái hiện hành. Reports/advanced và
production engine/disk/full-workspace vẫn có gaps riêng.

Historical sequence2026-11-10 — Settings/Layers V1 selected for source/review

[Delivery roadmap](ROADMAP-tubekit-cam-delivery.md) theo trình tự user đã đồng ý chọn [Settings/Layers V1 brief](plan-tubekit-settings-layers-v1.md) trước code phụ thuộc: layer definitions/intent, explicit contour assignment, optional preview suggestions và ownership/settings entry. **PLANNED / SOURCE_NOT_STARTED / NOT_REVIEWED**; INCLUDE là scope nghiên cứu/review, chưa phải approval hoặc implementation. Reports khi Parts/Nest/Results data ổn định; advanced sau luồng cơ bản được kiểm chứng. B01–B07 baselines và remaining source/engine gaps giữ nguyên. [CURRENT](ui-inspire/CURRENT.md) trỏ next task; các checkpoint dưới đây là lịch sử.

Previous checkpoint2026-11-10 — B07 APPROVED

**B07 R01-P1 APPROVED** on2026-11-10, user: “ok,duyệt B07”. Exact Main9states/9contracts, Circle6/5 and Workflow9/6:24states/20contracts total. Three baselines B07-R01-P1,165artifacts each including the unchanged reviewed snapshot. [Approved Main](approved-view/TK-MAIN-001.html), [Circle](approved-view/TK-PART-001.html), [Workflow](approved-view/TK-FLOW-007.html), [decision](approval-decisions/2026-11-10-tubekit-b07-workflow-r01.json), [registry](APPROVALS.md). Nine active baselines; prior eight baseline packages and20prepared snapshots preserve their bytes. Main/Circle14functions are now APPROVED within B07 scope. Source/geometry/parser/serializer/disk limitations remain OPEN. No Qt/CAM implementation. Next task: formulate a concrete Qt/CAM implementation plan from selected scopes and [code handoff](handoff-tubekit-cam-implementation.md).

Earlier checkpoints below are historical where superseded.

Current checkpoint2026-11-10 — B07 ready for review

**B07 R01-P1 REVIEW READY / NOT_REVIEWED** (2026-11-10):24 English1366×768 states /20contracts, split Main9/9, Circle6/5, Workflow9/6. [Open review](../OPEN-REVIEW.html), [Main](drafts/tubekit/B07/review/MAIN-B07-R01-P1/REVIEW.html), [Circle](drafts/tubekit/B07/review/PART-B07-R01-P1/REVIEW.html), [Workflow](drafts/tubekit/B07/review/FLOW-B07-R01-P1/REVIEW.html). Three exact prepared packages,164pinned artifacts each.240authoring +148package steps PASS;34+9target PNGs actually opened. Source23native PNGs + manual text/full images5/13/38/77 inspected. Eight selected baselines and17previous prepared packages hash/inventory PASS, unchanged.14 Main/Circle functions +6new integration contracts remain pending. No Qt/CAM implementation. [Final QA](drafts/tubekit/B07/R01/FINAL-QA.md), [integrity](drafts/tubekit/B07/R01/PACKAGE-INTEGRITY.json), [handoff](handoff-tubekit-cam-implementation.md), [resume](HANDOFF-B07-RESUME.md).

Earlier checkpoints below are historical where superseded.

Current checkpoint2026-11-10 — B06 approved / B07 planned

**B06 R02 APPROVED** on2026-11-10:16states/5contracts, exact baseline TK-FILES-006-B06-R02-P1,203artifacts. [Approved B06](approved-view/TK-FILES-006.html), [decision](approval-decisions/2026-11-10-tubekit-b06-files-r02.json), [registry](APPROVALS.md). Eight selected baselines verify PASS. Source file-format/round-trip/native project gaps and target summary/tab-only snapshot limitations remain effective. **Next: B07 workflow liên thông và handoff (P7)** per [phase brief](plan-tubekit-b07-workflow-handoff.md), PLANNED. Main/Circle14functions remain NOT_REVIEWED; no Qt/CAM implementation.

Earlier review checkpoints below are historical where superseded.

Current checkpoint2026-11-10: **B06 R02 REVIEW READY / NOT_REVIEWED**,16states/5contracts, [exact viewer](drafts/tubekit/B06/review/FILES-R02-P1/REVIEW.html).44 actual native images + manual73–75 text/full images inspected. Current/all EPF scratch files verified; checked Save As/Cancel observed. Project dirty/tab snapshot remains PROPOSED; LTCP summary only, native payload/round-trip and target serializer OPEN.161 authoring +67 final package steps PASS. Seven approved baselines unchanged. [B06 handoff](HANDOFF-B06-RESUME.md), [registry](APPROVALS.md). Older checkpoints below are historical.

> Historical checkpoint — B04 R02 APPROVED on 2026-11-10: all 11 states / 6 contracts, baseline TK-NEST-004-B04-R02-P1 (164 artifacts). All six active baselines verify PASS. Exact decision: approval-decisions/2026-11-10-tubekit-b04-nest-r02.json. B05 Sort/Simulation source study and focused R02 review are now IN_PROGRESS; B05/B06 are NOT_REVIEWED. Preserve approved SPEC limitations and immutable packages. No Qt/CAM implementation.
> Historical plan reference: docs/plan-tubekit-b05-live-r02.md. Older sections below are historical checkpoints.

Current checkpoint2026-11-09: **B03 APPROVED** —18 visual states /10 target contracts, frozen B03-R01-P1; SPEC limits remain. **B04 Nest → B05 Sort/Simulation → B06 Files/Export in progress** as separate review scopes. [Active plan](plan-tubekit-b04-b06.md), [registry](APPROVALS.md). Previous checkpoints below are historical.

Current checkpoint 2026-11-09: **B03 CRAFT REVIEW READY**, UI/functions NOT_REVIEWED. [Open B03](../OPEN-REVIEW.html), [comparison viewer](drafts/tubekit/B03/review/CRAFT-R01-P1/REVIEW.html), [SPEC](drafts/tubekit/B03/review/CRAFT-R01-P1/SPEC.md).18 English1366×768 states /10 contracts;19 source images and8 manual pages viewed;113 authoring steps +99 final package steps PASS. [QA](drafts/tubekit/B03/R01/FINAL-QA.md). B02 approved19 states/10 contracts; R02 approved6 layouts only. Next B04 Nest → B05 Sort/Simulation → B06 Files/Export. Earlier notes below are historical where superseded.

# TubeKit UI coverage and remaining batches

Checkpoint2026-11-10: B06 R02 READY / NOT_REVIEWED,16states/5contracts; seven selected baselines unchanged. See PROJECT_STATUS.md / APPROVALS.md. No full-coverage percentage or Qt/CAM implementation claimed.

User approved “UI R02 cơ bản”. [Exact decision and selected baselines](approval-decisions/2026-11-09-tubekit-r02-basic-ui.json), [registry](APPROVALS.md).

## Historical R02 selected approval (superseded by B07)

| Scope | Selected basic layout states | Other R02 scope |
| --- | --- | --- |
| TK-MAIN-001 | loaded, selected, add-menu | Empty exact-source gap stays pending; 9 function contracts NOT_REVIEWED |
| TK-PART-001 | chooser, diameter, parameters | Diameter/parameter error layouts stay pending; 5 function contracts NOT_REVIEWED |

The six selected state images and prototype code are byte-identical to the reviewed R02-P1 package. The new UI1 subset snapshots only narrow approval scope. Approval does not establish factory defaults, numerical rules, staged-value persistence, end-angle calculations, naming collisions, CAD accuracy, file formats or machine behavior. The full prototype remains available for pending review, but only the six selected layouts are approved authority.

## Full workflow coverage

| Group / phase | What exists | What remains |
| --- | --- | --- |
| Workspace/View — P1 | English ribbon, Parts/viewport/Layers/Results/Log frame; D100 fixture; source-backed loaded/selected/Add layout | Exact empty source; full Display/View/Measure modes, context rules, multi-part behavior and function review |
| Standard/Import — P1 | R02 Circle context plus B02: four additional section/tube-end paths, Import picker/options, observed STEP success/errors/Cancel and multi-part results;19 English states/10 target contracts approved B02-R01-P1 | eedf/Manual-axis source; OEM numeric editing/ranges, nonzero ends, arbitrary units/models, option geometry/process effects, Square/Rectangle/Ellipse final OEM creation; remaining source/implementation dependencies |
| Correction/Craft — P2 | B03 APPROVED18states/10contracts, frozen B03-R01-P1 | Source batch effects/validation/solver dependencies remain; advanced Craft deferred |
| Nest/Results — P3 | B04 R02 APPROVED11states/6contracts; baseline TK-NEST-004-B04-R02-P1,164artifacts | Source move/remove/rotation, numeric errors/repeats/solver and multi-profile policy OPEN; approved target scope remains effective |
| Sort/Simulation — P4 | B05 R02 APPROVED10states/5contracts, TK-SORT-005-B05-R02-P1,137artifacts | Source optimizer/full custom order/multipliers/timing/path limitations remain OPEN; approved target adaptations remain effective |
| Files/Settings/Reports — P5 | B06 R02 Files/Export APPROVED16states/5contracts, baseline TK-FILES-006-B06-R02-P1 | Native project workflow/EPF payload/round-trip, EEDF generation and target serializer OPEN; Settings/Layers/Reports remain separate uncovered scope |
| Advanced authoring/craft — P6 | Visible entries/manual candidates | Draw/Quick Create, wrapping/railing/stair, holes/arrays, advanced correction, Flycut/Bridge/intersect/weld/anti-collision; include/defer/exclude by target need |
| Cross-screen handoff — P7 | B07 R01-P1 APPROVED: shared model,24states/20contracts; exact Main/Circle/Workflow baselines and source/code handoff | Actual Qt/CAM model/stages/persistence, geometry-aware validity and LTCP implementation plan/work remain separate |
| TubeHMI/Machine | Existing architectural separation decision | Separate UI/reference track; this TubeKit CAM review does not cover operating-machine screens, motion or I/O |

A visible ribbon button, a deferred-scope notice or a disabled control is not a completed destination UI. R02 originally had14 function contracts pending; B07 now approves their revised exact target contracts. B02 adds10 approved target contracts. B03 adds10 APPROVED contracts; B04 adds6APPROVED contracts in11states, B05 adds5APPROVED contracts; B06 adds5APPROVED contracts. B07 approves14 revised Main/Circle contracts and6 new workflow contracts within its exact reviewed scope. Source intake now covers Circle, four additional profile parameter paths, Stadium creation and STEP Import success/error/Cancel. Other menu branches remain open.

## Recommended next sequence

1. Finish selected P1 input paths: current-build Add from file/recognition preview using a suitable supported sample, plus needed standard profiles. Keep import units/profile recognition and Cancel/error state explicit. The interrupted STL request has not been resumed by this document.
2. Continue a small fixture through P2 Starting point/Lead/Compensation/Microjoint, then P3 Nest/results, P4 Sort/Simulation and P5 Files/export. Each batch follows manual + actual app -> HTML English -> render/compare/test -> scoped user review.
3. Expand P6 based on the user's required CAM scope and track open/deferred/excluded choices. Reuse the approved basic layout; do not reopen it without a requested or necessary scoped change.

No new application interaction or Qt/CAM implementation is authorized merely by this coverage document. Existing user-authorized source/review work can continue under its established scope. Current machine decisions and .ltcp primary output remain per ADR-002/003.

## Historical B02 source and review checkpoint (subsequently approved)

Manual PDF12/13 plus19 selected live source images actually viewed. Source Stadium final Next appends a second group; STEP Auto success appends a third D50/t2/L200mm current part; Import Cancel preserves it. The original STEP fixture also establishes an error example. B02 has7 Import states and12 profile states,90 authoring steps PASS plus124 packaged entry/viewer/flow checks. New scopes TK-IMPORT-001/TK-PROFILES-002 remain NOT_REVIEWED for UI and functions. Existing R02 baselines remain active. [B02 review](../OPEN-REVIEW.html), [source dossier](ui-reference/tubekit/B02-source/SOURCE-STUDY.md), [final QA](drafts/tubekit/B02/R01/FINAL-QA.md).

Next authorized batch: B03 Craft on the imported D50 fixture, then Nest, Sort/Simulation and Files/Export. B02 does not claim those destination UIs or a real import/CAD engine.
