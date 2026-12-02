# Qt/CAM Workflow Implementation Plan

## Latest supported-slice delivery — 2026-11-12

[R09 UI/workflow QA](../reviews/qt-sl-r09-ui-workflow/REVIEW.html) now supersedes
the R07 desktop/font status below:54actualPNGs/45receipts/6nativeinputs;11dialog
regions and Library/Results structure checked. Supported editor/Assign QA verified;
fonts ignored/similar icons accepted. Both QAprocesses closed;final inventory0.
Plan18 supported verification/report delivered;fullworkspace CONTEXT_MISMATCH,
DEP-01…05/fullV1/engine remain OPEN. No master D/S/I/Q checkbox is closed here.
Next foundation/import priority DEP-01/02 needs its own scoped plan;Reports/advanced
remain later. See CURRENT/status/coverage for exact evidence and boundaries.
The next routing section preserves the preceding R07 coordination checkpoint.

## Active routing — 2026-11-12

**SETTINGS_LAYERS_IMPLEMENTED_PARTIALLY / FIDELITY_OPEN / MASTER_ACCEPTANCE_OPEN**.
[Plan18 — Settings/Layers V1 closure](qt-cam/18-settings-layers-v1-closure.md) is the
single active execution plan; R07 M1–M3 changes/tests/captures are recorded, M4 GDI Assign checks verified with remaining matrix partial, M5 report integrity/links verified inline.
[CURRENT](../ui-inspire/CURRENT.md) and the latest
[status](../PROJECT_STATUS.md) carry the resume state.

[Registry](../APPROVALS.md) now selects **10 baselines**, including
`TK-LAYERS-008-SL-R02-P1`: SL-01…SL-04 and all 17 included states are approved target
design. R01 is requires-revision evidence. The layer model/binding registry, revision
guards, editor/Assign and inherited Qt shell have implementation evidence through
[R07](../reviews/qt-sl-closure-r07/FINDINGS.md), hashc2f1062e…:68/68CTests,18app-owned captures;[GDI follow-up](../reviews/qt-sl-r07-gdi01/REVIEW.html)37PNGs/36receipts. Native text access remains denied; full desktop matrix partial. R07 strict visual gate is FAIL;
implementation/engine acceptance remains OPEN.

The [coverage ledger](qt-cam/settings-layers-v1-coverage.md) maps all 17 states and
A01…A24 to existing evidence or missing dependencies. Its DEP-01…DEP-05 route back
to D/S/I/Q below: full multipart geometry/Create/import mapping, snapshot/dirty
New/Open/persistence, assigned-layer processing and real result flows remain open.
`LayerProject` is not the complete proposed `CamProject` migration. No global
D/S/I/Q checklist, G0, normal/arc or production exchange gate is closed by R02
approval, R06 tests, or this coordination update. Reports and advanced authoring/Craft
keep the sequencing in the [roadmap](../ROADMAP-tubekit-cam-delivery.md).

The remaining text is the **2026-11-10 engineering planning snapshot**. Its
IMPLEMENTATION_NOT_STARTED, R1-pending and environment statements describe that
date, not the current execution cursor. Preserve its technical proposals; consult
plan18/coverage before acting on a dependency or historical command.

## Original engineering plan — historical snapshot

> **For agentic workers:** REQUIRED SUB-SKILL: use `executing-plans` to execute task-by-task **inline**. User has not requested delegation; do not spawn subagents. This document authorizes no implementation by itself.

**Goal:** chuyển approved CAM workflow sang Qt/C++ với multi-part model, bounded operations, independent dirty/stale và validated Save/Open/Export `.ltcp`.

**Architecture:** CamProject sở hữu persisted authoring state; WorkspaceState giữ transient UI; TubeDocument giữ vai trò engine workset cho một part. DocumentController dispatch transactional commands, worker xử lý immutable requests; core LTCP codec và injected atomic store tách khỏi Qt/OCCT. Preserve explicit user stages và pre-kinematics Machine exchange boundary.

**Tech Stack:** C++20/MSVC2022, CMake presets windows-core/windows-cam, Qt6.8.3 Widgets/Core/Test, existing OCCT engine, GoogleTest, nlohmann/json3.12.0 đề xuất pinned dependency theo ADR-002.

---

2026-11-10. **BASE_PLAN_AVAILABLE / R1_EXTENSION_REQUIRED / IMPLEMENTATION_NOT_STARTED**. [Delivery sequence](../decisions/2026-11-10-cam-delivery-sequence.md) đã được user đồng ý; product execution chưa bắt đầu. [Engineering spec](../spec-qt-cam-workflow-integration.md) là proposal cho plan; G0 cần review technical extensions trước I/O implementation. [Audit](../research-qt-cam-implementation-audit-2026-11-10.md) phân biệt actual code với đề xuất. B01–B07 giữ nguyên approval/hash. Layer tasks mới được bổ sung sau R1 handoff trước execution phần phụ thuộc.

## Execution order và deliverables

**Scheduling addendum 2026-11-10:** user đã đồng ý [delivery sequence](../decisions/2026-11-10-cam-delivery-sequence.md). [Roadmap hiện hành](../ROADMAP-tubekit-cam-delivery.md) và [Settings/Layers V1 brief](../plan-tubekit-settings-layers-v1.md) đặt UI source/HTML review trước model/process/I/O/Qt tasks phụ thuộc. Bốn subplans dưới đây vẫn là engineering proposal; câu đồng ý về trình tự không đóng G0 hoặc duyệt fields/UI mới. Catalogue `layers` trong D1 chưa đủ per-contour assignment contract; phải bổ sung layer/revision tasks từ handoff R1 trước execution phần liên quan. Reports review bắt đầu khi M1/M2 result data ổn định, advanced sau luồng cơ bản được kiểm chứng.

| Mốc | Subplan | Kết quả chạy/test độc lập | Phụ thuộc |
| --- | --- | --- | --- |
| M0 | Spec/G0 và roadmap R1 | Chốt technical inputs áp dụng; source/HTML review Settings/Layers và handoff layer contract trước tasks phụ thuộc | Không sửa registry UI để duyệt engineering proposal |
| M1 | [01 — model/state](qt-cam/01-document-model.md) | Headless CamProject/identity/demand/locked/stale/dirty tests | M0 |
| M2 | [02 — explicit stages](qt-cam/02-explicit-stages.md) | Value-based stage executor, atomic outcomes, no auto, capability guards | M1 |
| M3 | [03 — LTCP I/O](qt-cam/03-ltcp-io.md) | Headless project/job codecs+validator, atomic store interface, round-trip/failure tests | M1, part/result stamp contract M2 |
| M4 | [04 — Qt bindings](qt-cam/04-qt-bindings.md) | Controller/widgets/dialogs/New/Open/Save/Sort/Simulation bound to authoritative model | M2+M3 |
| Release | G4/G5 trong spec | Production job export enable chỉ khi normal/arc capabilities và path acceptance đủ | Không suy từ HTML/codec PASS |

M3 không phụ thuộc các worker/widgets Qt; M4 reuse widgets hiện có. Làm tuần tự để có checkpoints review rõ, không chạy song song. First supported vertical slice: Circle straightZ0 + recognized STEP với profile/geometry capabilities hiện có; recipe/intent model có thể chứa các profile khác nhưng capability-guarded engine behavior phải minh bạch.

## Approved reference map

| Selected baseline | Contracts dùng cho plan | Tasks chịu trách nhiệm |
| --- | --- | --- |
| TK-MAIN-001-B07-R01-P1 | F01,F05…F12 | D1–D5, S1/S4, Q1/Q2/Q5 |
| TK-PART-001-B07-R01-P1 | F02…F04,F13/F14 | D1/D2, S2, Q2 |
| TK-IMPORT-001-B02-R01-P1 | I01…I05 | D1/D2, S2, I3, Q2 |
| TK-PROFILES-002-B02-R01-P1 | P21…P25 | D1 recipe validation, S2 capability guard, I3, Q2 |
| TK-CRAFT-003-B03-R01-P1 | C01…C10 | D3/D4, S2/S3, Q3; full geometric producers riêng ở release gates |
| TK-NEST-004-B04-R02-P1 | N01…N06 | D2/D4/D5, S3, Q3 |
| TK-SORT-005-B05-R02-P1 | S01…S05 | D2/D4, S3, Q3/Q4 |
| TK-FILES-006-B06-R02-P1 | E01…E05 | I1…I5,Q5; tab snapshot behavior becomes disk extension subject G0 |
| TK-FLOW-007-B07-R01-P1 | W01…W06 | All subplans, especially D4/D5,S1/S4,I3/I4,Q5 |

Scope matrix là traceability implementation, không xác nhận tất cả approved schematic contracts đã có thuật toán. Không reopen user approvals; đề xuất hành vi mới cần quyết định kỹ thuật/phạm vi riêng. Exact empty Main, Settings/Layers/Reports/advanced engines không tự nhập scope.

## Concrete file ownership

| Module | New files (proposed) | Existing files to adapt |
| --- | --- | --- |
| Authoring core | src/core/cam_project.h, cam_ids.h, craft_intent.h, source_definition.h, workspace_state.h, document_state.h/.cpp, project_commands.h/.cpp, project_validation.h/.cpp | src/core/CMakeLists.txt; keep tube_document.h as workset |
| CAM operations | src/pipeline/CamOperation.h, CamExecutor.h/.cpp, NestPlanner.h/.cpp, ResultPathBuilder.h/.cpp, EngineCapabilities.h | PipelineRunner.h/.cpp legacy preview boundary, pipeline/CMakeLists.txt |
| LTCP | src/io/LtcpFormat.h, LtcpValidation.h/.cpp, LtcpWriter.h/.cpp, LtcpReader.h/.cpp, IAtomicFileStore.h, Base64.h/.cpp, CMakeLists.txt; cmake/FindProjectJson.cmake | root CMakeLists.txt/tests CMakeLists.txt; core has no JSON includes |
| Qt | src/ui/QtAtomicFileStore.h/.cpp, ProjectFileCoordinator.h/.cpp, dialogs/CraftDialog.h/.cpp, NestDialog.h/.cpp, ExportJobDialog.h/.cpp | DocumentController, PipelineWorker, MainWindow, PartsListWidget, NestingResultsWidget, TubeViewerWidget, RibbonToolbar, AnimationController, ui/CMakeLists.txt |
| Tests | tests/test_cam_project.cpp, test_document_state.cpp, test_project_commands.cpp, test_cam_executor.cpp, test_nest_planner.cpp, test_result_paths.cpp, test_ltcp.cpp; tests/ui/test_document_controller.cpp, test_project_file_flow.cpp, test_workspace_bindings.cpp | tests/CMakeLists.txt; keep existing pipeline regression tests |

New files listed here are planned, **do not exist yet**. Do not confuse proposed API names in code examples with installed APIs. Each subplan contains RED→GREEN action/checkpoint instructions and acceptance examples; use project existing `ltc::Result` (`core/result.h`), not a new error framework.

## Verified commands and environment limits

Working directory = project root. CMake/CTest/git not on PATH in this planning session; CMake exists inside VS2022 Community. PowerShell execution policy blocked invoking build_project.ps1/find-cmake.ps1; **do not change policy or use Bypass**. Call CMake executable directly:

```powershell
$camCmake = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$camCtest = Join-Path (Split-Path $camCmake -Parent) 'ctest.exe'
& $camCmake --list-presets
& $camCmake --preset windows-core -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="$PWD/build/_deps/googletest-src"
& $camCmake --build --preset windows-core-debug --parallel
& $camCtest --test-dir out/build/windows-core -C Debug --output-on-failure
& $camCmake --preset windows-cam -DQt6_DIR="$PWD/out/sdk/qt/lib/cmake/Qt6" -DOpenCASCADE_DIR="$PWD/out/sdk/occt-vc144-64/cmake" -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST="$PWD/build/_deps/googletest-src"
& $camCmake --build --preset windows-cam-debug --parallel
& $camCtest --test-dir out/build/windows-cam -C Debug --output-on-failure
```

Confirm local GoogleTest source/SDK paths before configure; dependency install/download is not performed in this plan. nlohmann dependency procurement is an explicit I1 action, no unpinned configure-time network. New headless `workflow_tests`/`io_tests` executables should use GTest test discovery; Qt tests register ordinary CTest entries to avoid OCCT load at configure/discovery time.

Baseline integrity command: `C:/Program Files/nodejs/node.exe docs/skills/inspire/scripts/inspire.mjs verify --project .`. It validates selected review packages, not the product implementation. Build/test commands above are for execution; this planning task only ran read-only tool/test discovery, not a product build or the future tests.

Before coding, inspect Git/worktree availability and local changes. No destructive reset/clean/move/delete. If Git is available and repository state permits, use isolated worktree for implementation; otherwise preserve workspace and checkpoint exact changed files. No blanket `git add .`; commits after coherent green tasks only when Git exists and user workflow permits. No worktree or commit created by this documentation task.

## Global acceptance scenarios

1. Create/import two parts with same local contour IDs → identities separate, previous parts/results retained; invalid/Cancel append nothing.
2. Fresh document → edit demand → dirty and Nest stale. Nest completion remains dirty. Export remains dirty. Project Save success cleans saved marker but keeps stale if no rebuild. Failed Save leaves both bytes and dirty unchanged.
3. Craft selected contour only → one intent changed, one revision increment; invalid/filter-empty/Cancel no commit. Locked stale row blocks Nest atomically; explicit unlock allows rebuild.
4. Demand0 with locked placement1 → Nest rejects, rows/order unchanged. Checked Nest follows all-unlocked replacement rule across checked scope. Stock/repeats arithmetic agrees B04 example202/6000 and5798remnant.
5. Manual sort4,1 then Finish → order4,1,2,3; IDs/placement offsets unchanged. Cancel restores prior order. Simulation selected/all, speed/seek/Stop preserve B05 semantics without modifying project.
6. Start worker then New/Open generation changes → late result ignored even if numeric contentRevision repeats. Stage error/cancel leaves previous outputs intact and stale flags truthful.
7. Save project, restart app/process, Open → source recipe/assets, Craft/revisions/demand/results/locks/order retained; checks/selection/playback cleared. Missing asset/unknown kind/version/invalid refs never replaces existing live project.
8. Export current while another row checked → only current in job; checked/all each exact scope. Stale/empty/no-checked blocks before any file write. Job reader cannot silently become editable project; Machine reader rejects cam-project.
9. Exported paths contain part-local x/a, layer/Craft provenance/order/placements/repeats; applying offset once reconstructs expected stock coordinates. No machine axes/G-code/shapeHandle in payload.
10. Inject short-write/commit failure → old destination preserved; pending New/Open cleared, old project remains. Unicode filename/path round-trip. Production export stays unavailable until G4.

## Execution checklist / completion evidence

- [ ] G0 technical design accepted; record exact envelope/assets/compatibility decision in a new decision file, not UI APPROVALS.
- [ ] D1–D5 green; headless model/state checkpoint.
- [ ] S1–S4 green; explicit-stage/controller migration checkpoint.
- [ ] I1–I5 green; persistence and exchange codec checkpoint.
- [ ] Q1–Q6 green; actual Qt target workflow/visual checkpoint.
- [ ] G4 normal/arc/path producer gate demonstrated or clearly leave production export unavailable; do not claim released exchange otherwise.
- [ ] Relevant existing core/CAM suites pass; new tests recorded by name/report, no inherited old counts represented as new runs.
- [ ] Selected UI baseline bytes intact; product screenshots compared to correct selected state evidence, intended differences recorded.

Rollback by keeping old engine adapter callable only for legacy preview/tests until replacement verified; feature availability guards disable unfinished primary actions. Failed transaction never mutates committed project. Retain old baselines/files, do not rollback by deleting user data. Update PROJECT_STATUS and implementation checkpoint after each mốc; UI Inspire CURRENT only links to this new track, without extending UI runbook into implementation.
