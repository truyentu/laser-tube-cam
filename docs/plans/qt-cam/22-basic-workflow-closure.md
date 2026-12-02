# Basic Qt UI/workflow closure — execution plan22

> **For agentic workers:** REQUIRED SUB-SKILL: use `executing-plans` task-by-task
> **inline**. No agents/delegation. Preserve the current workspace; no worktree,
> commit, deletion or approved-package edits. Continue routine authorized
> source inspection, scoped fixes, build, capture and QA across checkpoints.

**Goal:** giao một binary Qt với controls/layout và luồng UI cơ bản bám selected
approved TubeKit, được kiểm chứng liên tục trên cùng fixture/context trong scope
capability công bố, cùng coverage rõ cho mọi gap còn lại.

**Architecture:** giữ `TubeDocument`/per-source `LibraryPart`, `LayerProject` là
owner catalogue/bindings/revisions, `DocumentController` là transaction boundary,
và `ProjectSessionFlow` cho snapshot trong session. Kế thừa R31 shared stock và
R32 result-owned scene; không tạo model song song hoặc ngầm gọi legacy pipeline.
Basic Craft còn thiếu phải tách UI/intent metadata khỏi geometric producer.

**Tech Stack:** C++20/MSVC2022, Qt6 Widgets, OCCT hiện có, CMake/CTest/GoogleTest,
Python/Pillow/GDI helper đã được user cho phép, Node cho integrity/layout checks.

Updated: 2026-11-13, Asia/Bangkok. **T01–T12 SUPPORTED_SCOPE_CLOSED / M1–M4 CLOSED in bounded scope**.
User authorized sequential long-task execution. Final R40 hash
`e90c55ea2f2c93a28a136dd2d911992dfc26cfee3e6b15c312bcba55ca599948`:
[review](../../reviews/qt-workflow-v1/REVIEW.md),
[evidence](../../reviews/qt-workflow-v1/EVIDENCE.json),
[final coverage](../../reviews/qt-workflow-v1/COVERAGE-FINAL.md).
Final6 CTest289/289, helper51/51,10baselines PASS;93 normalized images and73
desktop images inspected. Final QA process19684 closed normally and exit verified.
Full workspace CONTEXT_MISMATCH, native screenshots UNVERIFIED, production
geometry/disk/fullV1 OPEN. Versioned task receipts below retain their original
hashes; they are not relabelled as final-hash live runs. No code change after pin.

## 1. Điểm xuất phát và authority

- [CURRENT](../../ui-inspire/CURRENT.md), latest [status](../../PROJECT_STATUS.md).
- [Registry](../../APPROVALS.md): hiện có 10 selected baselines, tổng 60 approved
  function IDs. B07 chỉ áp dụng reviewed variant subsets trong registry; filename
  mới nhất hoặc chữ pending lịch sử trong frozen SPEC không thay authority.
- [UI-FIDELITY](../../ui-inspire/UI-FIDELITY.md),
  [WORKFLOW](../../ui-inspire/WORKFLOW.md),
  [desktop guide](../../../tools/QT_DESKTOP.md),
  [TubeKit guide](../../../tools/TUBEKIT_DESKTOP.md),
  [checkpoint template](../../ui-inspire/CHECKPOINT-TEMPLATE.md).
- [Plan18](18-settings-layers-v1-closure.md), [plan19](19-part-library-import-bridge.md),
  [plan20](20-shared-section-stock.md), [plan21](21-result-viewport.md) là nguồn
  receipt; không chạy lại checklist lịch sử như thể chưa có implementation.
- R32 closed: [review](../../reviews/qt-result-r32/REVIEW.md),
  [manifest](../../reviews/qt-result-r32/EVIDENCE.json). Binary
  `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r32.exe`, SHA256
  `4961939120141498e699b5a416ce8c7cce1bbb5cd483cb107a34823936e4b8cc`.
  Receipt cũ: build exit0, CTest250/250, helper43/43, 10 baselines intact,
  regional UI verified. Đây không phải kết quả test mới của plan22.
- Ledger `settings-layers-v1-coverage.md` vẫn mang disposition R07/R09. T02 phải
  reconcile với R11–R32; không kết luận DEP-01…05 hoàn toàn chưa được làm.
- Source inspection khi lập plan thấy `RibbonToolbar::setupGraphicProcessGroup`
  tạo các Craft actions disabled; `LayerPart`/`LibraryPart` chưa có bộ basic Craft
  intent per-contour tương ứng B03. Đây là finding từ code, chưa phải desktop
  observation mới. T07 phải xác minh và xử lý; không gọi toàn chuỗi Craft đã xong.

## 2. Phạm vi và tiêu chí không được đánh tráo

Included: approved shell/menus, Create/Import/Library, Settings/Layers, basic B03
Craft UI và bounded intent, shared Auto/manual Nest, placement/result viewport,
Manual Sort, result review playback, read-only Export preview, session snapshot
New/Save/Open, dirty/stale/identity/Cancel/no-op và các transitions giữa chúng.

Basic B03 gồm Starting Point, Lead, Compensation, Microjoint trong contract đã
duyệt; không gộp advanced Reverse/Overcut/Flycut/Bridge vào đây. Đọc exact selected
SPEC/FUNCTIONS và mở PNG trước sửa. Metadata Apply không phải tính toolpath.

Các gate riêng: geometric Nest/collision/arbitrary solids, Y/face Sort, exact
geometric placement của start/joint, lead/offset/joint producers, production
normal/arc/timing, rotation UI ngoài approved scope, material/universal/multiple
stock-length compatibility, disk LTCP/G0, Reports và advanced authoring.
Không dùng số0 thay dữ liệu unavailable; không bật legacy G-code để giả LTCP.

- Font differences và icon gần giống đúng ý nghĩa: `ACCEPTED_COSMETIC`.
- Missing button/dialog, sai hierarchy/columns, clipping/overlap: `FAIL` cần sửa.
- Thiếu producer: `DEPENDENCY_OPEN` với capability/reason/owner cụ thể. Disabled
  button không chứng minh destination coverage hoặc workflow PASS.
- Không cùng client/DPR/fixture/state: `CONTEXT_MISMATCH`, không full-state PASS.
- Behavior, regional/full UI, baseline integrity và engine là các cột riêng.
- Plan22 chỉ được ghi **SUPPORTED_SCOPE_CLOSED** khi các task trong scope đạt.
  Nếu còn UI/behavior defect thì **NEEDS_CHANGES**; một report đã viết xong không
  có nghĩa implementation đã khép. Full V1 vẫn OPEN khi dependency bắt buộc còn mở.

## 3. Milestones và thứ tự

| Mốc | Task | Điều kiện qua mốc |
| --- | --- | --- |
| M1 — Coverage/contract | T01–T03 | preflight, 60 function IDs, 17 SL states/A01…A24, fixture và baseline mapping đầy đủ; gaps có owner |
| M2 — UI/authoring | T04–T07 | shell/Create/Import/Layers/basic Craft đủ controls, đúng scope và transaction semantics; geometric gaps tách rõ |
| M3 — Integrated workflow | T08–T11 | Nest/result/Sort/review playback/Export preview/session flows chạy liên tục, counts/identity/dirty/stale đúng |
| M4 — Final QA/delivery | T12 | đúng final hash, tests/captures/desktop/cleanup/review đã kiểm; kết luận riêng cho từng gate |

Không đặt ngày hoàn tất trước audit. Mỗi task có checkpoint; tiếp tục task kế tiếp
khi gate đạt, không dừng xin lại quyền cho routine fixes/build/QA trong scope.

## 4. Fixtures dùng xuyên suốt

| ID | Dữ liệu và mục đích | Kết quả có thể kiểm chứng |
| --- | --- | --- |
| F-A | Real Circle D100/t2, source A L100 và B L200, demand1 mỗi source, stock6000/gap2/tail0 | cùng section; mixed2, span302, remnant5698; move đổi order giữ counts; remove B còn span100/remnant5900, chỉ B unplaced1 |
| F-B | Source C D80/t2/L100 đặt cạnh F-A | section khác; không nhập C vào stock D100; bị chặn không partial commit |
| F-C | Circle D100/t2/L100 demand3; một stock khóa chứa1 và current stock chứa2 | span100/202, remnant5900/5798; current khác checked; match B06 accounting khi các field/context còn lại cũng khớp |
| F-D | Stock6000, hai placement L100, gap2, repeats3; fixture do producer hoặc diagnostic được gắn nhãn rõ | span202/remnant5798 mỗi stock;6 placed,3 stocks; không nhân span theo repeats |
| F-E | Hai source có cùng local contour ID,8layers; L1 Cut/L8 Engrave; unused L7; một Hole nếu source có provenance thực | selected/all/filter đúng current PartId; no cross-part edit; unset khác0; affected revisions dedup |
| F-S | Model/view state tái tạo exact selected approved PNG, client1366×768/DPR1/en-US | đo shell/dialog/state match; ghi rõ nếu chỉ có schematic capture, không giả real producer |

F-E không tự thêm Hole rồi gọi đó là imported geometry. Nếu cần controlled synthetic
contour cho filter test, label `DIAGNOSTIC_FIXTURE` và kiểm real source riêng.
F-D cần xác minh repeats/context ở native/model riêng; fixture arithmetic không
là bằng chứng desktop production. F-S và real OCCT evidence luôn phân biệt.

## 5. Quy tắc thực hiện mỗi task

1. Đọc đúng authority/function và receipt cũ; mở ảnh nguồn/approved liên quan.
2. Observe actual state; ghi finding có control/objectName, expected/actual,
   trigger, fixture, ảnh/hash, severity và file chịu trách nhiệm.
3. Behavior bug: thêm một regression có ý nghĩa vào suite hiện có, chạy thấy
   failure đúng lý do, sửa tối thiểu, rồi chạy focused suite. Layout-only fix dùng
   measured geometry và ảnh; không thêm test chỉ lặp lại paint constants.
4. Nếu cần code mới, ghi một change sheet trước edit: exact file/API hiện hữu,
   contract, regression assertion/command và patch dự kiến. Không đoán API hay
   lập sẵn patch cho lỗi chưa được quan sát. Contract mở trong approval thì đọc
   manual text + full page PNG và app thật trước; hỏi user chỉ về lựa chọn sản
   phẩm còn thiếu, không hỏi lại các quyết định trong registry.
5. Build/capture vùng vừa sửa → mở ảnh cạnh exact baseline → fix/recapture tới
   khi hết lỗi UI/workflow trong scope. Giữ findings/evidence lỗi để truy vết.
6. Ghi receipt/task checkbox, remaining gaps và process inventory; chuyển tiếp.

Đây là execution/acceptance plan có bước audit trước fix, không phải danh sách
patch suy đoán. Các task đều có đầu ra và exit criteria cụ thể bên dưới.

## 6. Các task nhỏ và điều kiện đạt

### T01 — Preflight và bảo vệ kết quả R32

**Files/read:** CURRENT/status/registry, `CMakeCache.txt`, desktop guides,
`tools/qt_desktop.py`, `tools/capture-qt-workspace.py`.
**Output:** `docs/reviews/qt-workflow-v1/PREFLIGHT.md`.

- [x] Xác minh hash R32, inventory process hiện tại và exact paths/runtime thực có.
- [x] Kiểm disk trước build; hiện khoảng660MiB ở receipt T01, chỉ documentation/read-only an toàn.
  Không xóa build/temp/ảnh; nếu thiếu dung lượng ghi exact build error và audit
  cleanup riêng theo quyền user, không cho chạy các build chồng nhau.
- [x] Chạy doctor và baseline integrity; ghi capability thực tế. Đọc Computer Use
  skill trước native input; khi lỗi đọc desktop-app-recovery. Không retest native
  screenshot liên tục nếu GDI phù hợp đã hoạt động.
- [x] Chọn candidate output mới chỉ khi cần code changes. R33 là tên dự kiến đầu
  tiên, phải kiểm chưa tồn tại/chưa chạy; không relink binary đang dùng.

**Đạt:** pinned starting hash/10 baseline results, capability/disk/process inventory
và quyền fallback rõ. Không đóng hoặc thay thế dữ liệu của user.

### T02 — Reconcile coverage thay cho ledger lịch sử

**Read:** registry + exact BASELINE/SPEC/FUNCTIONS, receipts R11–R32 và old SL ledger.
**Create:** `docs/plans/qt-cam/basic-workflow-v1-coverage.md`.
**Modify:** thêm con trỏ latest vào old ledger, giữ toàn bộ receipt lịch sử.

- [x] Index đúng60 approved function IDs từ10 selected baselines, đúng reviewed
  subset của B07; index17 SL states và A01…A24, không tính package extras là approved.
- [x] Mỗi row có baseline/state/hash, function/control, source/widget/test,
  old evidence/version, current disposition, gap owner và task T04–T11.
- [x] Chia DEP-01…05 thành các sub-capability đã có/partial/missing; phân biệt
  session snapshot với disk persistence và preview với production exchange.
- [x] Đưa Basic Craft missing UI/intent vào T07; không ghi toàn DEP đã closed từ
  counts test hoặc vì đã có disabled button.

**Đạt:** không ID/state/acceptance nào mất dấu; mỗi gap có next action. M1 audit
coverage không biến receipt cũ thành final-binary QA mới.

### T03 — Chốt state/fixture và source-to-widget mapping

**Files:** `src/ui/LayerReviewFixture.h`, `LayerReviewScene.cpp`,
`MainWindow.cpp::prepareReviewCapture`, `LayoutDiagnostics.cpp`, capture helper.
**Output:** `docs/reviews/qt-workflow-v1/STATE-MATRIX.md` và `SOURCE.md`.

- [x] Mỗi capture có exact selected PNG/function/hash, viewport/DPR, fixture,
  selection/current/checks/locks/stale, producer/capability và expected dialog.
- [x] Tái dùng F-A…F-S; thêm capture-only state nhỏ nếu thiếu, không sửa baseline.
- [x] Shell/dialog checks dùng client1366×768/DPR1. Record raw desktop bounds
  riêng; không lấy desktop maximized frame làm bằng chứng normalized client.
- [x] Mở exact baseline và real Qt ảnh từng region; classify renderer difference
  riêng. Nếu fixture không khớp, giữ CONTEXT_MISMATCH và sửa fixture trước full claim.
Receipt: `docs/reviews/qt-workflow-v1/STATE-MATRIX.md`, `STATE-MATRIX.json`,
`SOURCE.md` and `T03-VALIDATION.json`:40 rows/10 baselines;71 PNG and31 layout
hashes verified;60 exact function titles corrected/verified. Nine missing
captures/destinations have owners T04/T05/T07; no final-binary acceptance inferred.
T07 remains OPEN_UI_OR_INTENT; renderer/context mismatches remain labelled.

**Đạt:** capture matrix cho T04–T11 thực sự tái tạo được; real/diagnostic không lẫn.

### T04 — Shell, Library, Results và navigation

**Files:** `RibbonToolbar.cpp`, `MainWindow.cpp`, `PartsListWidget.cpp`,
`NestingResultsWidget.cpp`, `LayerContextWidget.cpp`, `PlacementStripWidget.cpp`.
**Regression references:** `LibraryShowsThreeCardsAndCountsUnplacedDemandFromResults`,
`LibraryDemandUsesStableIdentityAfterSortAndRefresh`,
`ResultChecksAreIndependentOfCurrentRowAndCanBeToggled` trong `test_layer_ui.cpp`.

- [x] Audit ribbon groups/order/controls; Library tools/cards/demand; Results7
  columns/lock; Log; layer8 strip; Current context; Pn strip/playback.
- [x] Sửa missing/overlap/clipping/sai panel placement; bỏ qua font/icon cosmetic.
- [x] Kiểm source/result switch, current khác checked, selection và lock đúng ID
  sau refresh/sort; thao tác view không dirty hoặc thay bindings.
- [x] Capture source/result/selected/menu states và so vùng approved tương ứng.

**Đạt:** đủ controls/hierarchy và navigation đúng; không còn lỗi layout/usability
ở các region trong matrix. Geometry renderer vẫn có cột kết luận riêng.

Receipt: `docs/reviews/qt-workflow-v1/T04-VALIDATION.json` and
`docs/reviews/qt-workflow-v1/T04-DESKTOP.md`. R34 final hash and fresh
CTest/helper results are recorded there. Regional UI is closed; full fixture,
native screenshot and engine gates remain separate.

### T05 — Create/Import append và source identity

**Files:** `StandardPartDialog.cpp`, `ImportDialog.cpp`, `ImportLayerDialog.cpp`,
`DocumentController.cpp`, `src/core/layer_import.cpp`.
**Regression references:** `CircleWizardRetainsDraftBackRejectsInvalidAndCancelsAtomically`,
`CirclePreparationAppendsRealContoursAndNeverChains`,
`ImportMappingStagesCancelsAndCommitsAtomically`.

- [x] Circle chooser→diameter→parameters, Back, invalid, Cancel, Confirm trên F-A.
  Confirm append đúng một source; giữ source cũ và IDs; view layer không đổi L1 default.
- [x] Import recognized marking ON/OFF, explicit mapping, unknown-key acknowledgment,
  mixed-segment/invalid-target failure và Cancel; ghi exact input asset/hash.
- [x] Kiểm demand0/1 và current/checks độc lập; no automatic Craft/Nest/Sort.
- [x] Unsupported profile/end geometry giữ control/message đúng capability; không
  tạo geometry thay thế rồi nói import/profile đầy đủ.

**Đạt:** append/mapping atomic, prior sources giữ nguyên; các wizard/import error
states có ảnh và interaction evidence mới. Reader capability missing có owner.

### T06 — Settings/Layers trên multipart thật

**Files:** `LayerDialogs.cpp`, `LayerContextWidget.cpp`, `DocumentController.cpp`,
`src/core/project_layers.cpp`, `tests/test_project_layers.cpp`, `test_layer_ui.cpp`.
**Regression references:** `InvalidApplyStaysOpenAndValidMetadataCommitsOnce`,
`AssignUsesCapturedSelectionAndSameTargetIsNoOp`,
`AllHoleFilterAndChangedContextCannotCommit`,
`ProcessEditsDeduplicatePartRevisionsAndRetainSnapshots`.

- [x] Catalogue8, protected L1/L8; editor rows/name/color/intent/suggestions,
  optional unset vs0, error/Apply/Cancel/close/Escape và no-op.
- [x] Assign Selected/All current part, target/filter, mixed/matched/changed0;
  current part A và B có local contour IDs trùng vẫn không đổi nhầm source.
- [x] Metadata-only edit giữ Craft/results fresh; process edit stale đúng affected
  parts/results, dedup một revision mỗi affected part. Unused L7 không stale sources.
- [x] Changed selection/context/generation/busy reject toàn draft; result/no-part
  Assign disabled; settings fixed mm/deg/en-US đúng approval.

**Đạt:**17 SL states/A01…A24 có disposition mới; supported rules verified, dependency
engine/disk tách riêng. Không coi chỉ chụp editor là đủ Assign/revision QA.


R38B scoped receipts: docs/reviews/qt-workflow-v1/T05-VALIDATION.json and T06-VALIDATION.json.
SL-dirty/A23/A24 continuity remains T11; A21 downstream remains T08/T10.
No native/full-workspace/engine acceptance is inferred.

### T07 — Basic Craft UI/intent, tách khỏi advanced và solver

**Authority:** selected B03 TK-C01…C10 + B07 integrated scope; manual physical
34–38/40–42 và source dossier có sẵn. Historical pending trong SPEC không phủ định
registry. Phải mở exact selected PNG và text/full manual images cần dùng.
**Existing files:** `RibbonToolbar.cpp`, `MainWindow.cpp`, `DocumentController.*`,
`src/core/tube_document.h`, `project_layers.*`, `tests/CMakeLists.txt`.
**New files nếu audit xác nhận missing:** `src/core/craft_intent.h/.cpp`,
`src/ui/dialogs/BasicCraftDialogs.h/.cpp`, `tests/test_craft_intent.cpp`.
Đây là proposed paths, không là API/code hiện đã tồn tại.

- [x] Lập `docs/reviews/qt-workflow-v1/CRAFT-CONTRACT.md`: field/control map đúng
  B03, selected/all current-part scope, filter/units/validation/exit, owner per
  PartId+epoch+local contour, snapshot copy và dedup revision/stale rules.
- [x] Xác minh existing feature override có giữ per-source và đủ approved semantics
  không. Chỉ reuse khi chứng minh được; không dùng global params làm fallback.
- [x] Hoàn thiện approved menus/dialogs cho batch Starting Point, Lead, Compensation,
  batch Microjoint với staged values, conditional fields, Apply/Cancel, invalid,
  no selection/no matching và same-value no-op. Không redesign B03.
- [x] Nếu cần intent model, RED→GREEN tests phải chứng minh: source B không đổi khi
  edit A; invalid/Cancel/no-op không mutate; changed affected contours commit atomic,
  bump content/affected Craft đúng1 lần, stale dependents; switch/snapshot giữ values.
- [x] Direct start/joint placement chỉ hoạt động khi có real picked contour/point
  và contract tương ứng; fixed demo marker không là geometric placement. Thiếu
  capability phải hiện lý do và ghi branch DEPENDENCY_OPEN, không bỏ menu/dialog.
- [x] Không auto lead/offset/joint trajectory, không nối legacy Generate như producer
  được duyệt; geometric producers/advanced Craft giữ gate riêng và owner rõ.

**Đạt:** UI destinations/metadata workflow cơ bản trong scope được triển khai và
verified; remaining geometric branches ghi rõ. Nếu thiếu approved dialog hoặc Apply
metadata thì T07 còn NEEDS_CHANGES, không đánh dấu xong nhờ disabled state.

Receipt: [T07 desktop](../../reviews/qt-workflow-v1/T07-DESKTOP.md), [validation](../../reviews/qt-workflow-v1/T07-VALIDATION.json). Direct geometric branches remain DEPENDENCY_OPEN.

### T08 — Shared stock/Nest/manual placement/result viewport

**Files:** `LayerDialogs.cpp`, `DocumentController.cpp`, `src/core/result_workflow.cpp`,
`result_scene.cpp`, `TubeViewerWidget.cpp`, `MainWindow.cpp`.
**Regression references:** `SharedSectionAutoCombinesDistinctSourcesAndDialogPolicies`,
`SharedSectionLockedManualInsertionKeepsLockAndSourceDemand`,
`PlacementMenuCloseNoOpAndMoveRemoveKeepStableIds`, `ResultScene.*`.

- [x] F-A same-section shared stock và F-B mismatch; All/Checked scope và current
  source khác section representative; stock/availability/tail/gap/insufficient errors.
- [x] Manual stock Cancel/Confirm, Place, exhausted demand/fit failure; compatible
  locked manual row chấp nhận edit theo contract20, stale/busy giữ guards.
- [x] Body/Pn pick → Close no-op → Earlier/Later/Remove; counts/span/remnant/unplaced,
  stable IDs và lock giữ đúng. Auto rebuild retain locked demand/repeats đúng một lần.
- [x] Result-owned bodies/source contours, empty stock anchor, switch source/result,
  missing/invalid/stale clear geometry; không vẽ active source giả làm result.

**Đạt:** UI và accounting khớp F-A/F-B/F-D; source demands không bị sửa bởi placement;
không regression R31/R32. Profile envelopes không là arbitrary-solid acceptance.

Receipt: [versioned T08 desktop](../../reviews/qt-workflow-v1/T08-DESKTOP.md),
[final continuous run](../../reviews/qt-workflow-v1/FINAL-DESKTOP.md), final6
CTest and scene captures. F-B/F-D and additional fit/locked/Remove/Place branches
are test/versioned receipt coverage, not newly created final desktop fixtures.

### T09 — Manual Sort và result review playback

**Files:** `LayerDialogs.cpp`, `MainWindow.cpp`, `src/core/result_workflow.cpp`,
`DocumentController.cpp`.
**Regression references:** `ManualSortDialogStagesOrderAndCancelPreservesResult`,
`ManualSortCommandIsBusyAndAtomicThroughController`,
`ResultCommandsExposeReadOnlyExportAndPlaybackPlans`.

- [x] Strategy menu đủ approved entries; Manual inline staging/picks/Finish/Cancel
  đúng result-owned IDs, không reorder bằng lexical ID rồi gọi geometric Sort.
- [x] No-op/Cancel giữ order/revisions; real permutation không đổi placements/source
  contours/accounting; stale/locked/busy/context change reject theo contract.
- [x] Playback current/selected scope, Play/Pause/speed/seek/Stop kiểm theo exact B05;
  ordinal review và real timed path simulation được label/đánh giá riêng.
- [x] Y/face/geometric timing capability còn thiếu hiện rõ; nếu UI thiếu branch đã
  duyệt thì ghi FAIL và sửa controls trước khi kết luận regional UI verified.

**Đạt:** supported Manual/review playback đúng transitions/no mutation; engine
simulation/Y/face remains OPEN khi chưa có producer chứng minh.

Receipt: [T09 changes](../../reviews/qt-workflow-v1/T09-CHANGES.md), final6
WorkflowUi regressions and a05 menu/Face/Manual/review captures. Final desktop
036–046 proves real mouse Manual, Finish4→2→1→3, draft Cancel and review completion.

### T10 — Export preview và scope độc lập

**Files:** `ResultExportDialog.cpp`, `DocumentController.cpp`, `MainWindow.cpp`,
`src/core/result_workflow.cpp`.
**Regression references:** `ExportDialogStagesNameAndScopeAndPreviewNeverMutatesProject`,
`ExportDialogRejectsUncheckedStaleAndChangedContextWithoutMutation`,
`ExportAndResultTableUseResultOwnedStockAndStableChecks`.

- [x] F-C current khác checked: Current/Selected/All đúng IDs/counts; empty/no current/
  no checked/invalid basename/stale/context changed chặn, không partial preview.
- [x] Preview lấy stock/placements/repeats/order từ result-owned record; kiểm F-D
  repeats arithmetic, tail/gap/remnant. Unavailable field không được điền0 giả.
- [x] Build preview/Done/Cancel không mutate hoặc clear dirty/stale; File và result
  context cùng workflow, không auto Nest/Sort.
- [x] Label rõ review preview/no file written. Disk LTCP và production export giữ
  technical gate G0/engine riêng; không viết thử output tới file người dùng.

**Đạt:** đầy đủ B06/B07 preview controls/states/scopes trong reviewed subset, read-only
và đúng accounting; không claim codec, interoperability hoặc machine-ready file.

Receipt: [T10 changes](../../reviews/qt-workflow-v1/T10-CHANGES.md), final6
scope/invalid/context regressions, normalized F-C/F-D-labelled captures and final
desktop047–049/058–060. Live final fixture is F-A; F-C/F-D are separate diagnostics.

### T11 — Session New/Save/Open và một chuỗi liên tục

**Files:** `ProjectSessionFlow.cpp`, `DocumentController.cpp`, `MainWindow.cpp`,
`tests/test_layer_ui.cpp`.
**Regression references:** `SnapshotRoundTripDeepCopiesProjectAndResetsTransientContext`,
`DirtyDestinationSaveCancelClearsIntentAndSaveNewRetainsSources`,
`DirtyCancelAndOpenCancelPreserveDocumentDiscardNewClearsIt`,
`InvalidSnapshotNeverReplacesLiveProjectOrSelection`.

- [x] Session Save basename `.review.json`, invalid/Cancel; deep-copy catalogue/
  bindings/optional values/demand/results/order/revisions/stale và basic Craft intents.
- [x] Dirty New/Open: Save/Discard/Cancel; Cancel Save xóa pending destination; Save
  không làm stale fresh; invalid snapshot giữ document/selection hiện tại.
- [x] Open retained reset checks/selection/playback, preserve source identity,
  validate generation đổi và reject drafts cũ; restart process không có retained data.
- [x] Chạy trong cùng final candidate session: Create/Import → Layers/Assign →
  basic Craft intent → explicit shared Nest → result/body edit → Manual Sort →
  review playback → Export preview → Save snapshot → demand/process edit gây stale →
  các blocked actions → dirty Cancel/New/Open restore. Không inject kết quả giả
  giữa chuỗi rồi gọi đó là end-to-end desktop.

**Đạt:** một timeline liên tục có ảnh/receipts và before/after state; UI không tự
chain stages; dirty/stale tách biệt. Nếu Craft intent chưa xong thì chuỗi này còn
blocked bởi T07, không báo toàn chuỗi PASS. Session memory không là disk round-trip.

Receipt: [T11 changes](../../reviews/qt-workflow-v1/T11-CHANGES.md), final6
integrated and destination/Cancel/deep-copy regressions, final desktop009–076.
Pinned old target restores demand1/Fresh/order; subsequently retained Save restores
demand2/Stale. Checks/selection/review reset; clean status distinct from stale.

### T12 — Final hash QA, review và cleanup

**Output:** `docs/reviews/qt-workflow-v1/REVIEW.md`, `EVIDENCE.json`,
`CODE-REVIEW.md`, `FINDINGS.md`; cập nhật `OPEN-QT-REVIEW.html`, coverage, CURRENT/status.
Raw runs: unique children dưới `debug_output/qt-workflow-v1-20261113/`;
normalized captures vẫn theo direct-child constraint của capture helper.

- [x] Khi không còn code changes, build final candidate một lần, pin SHA256. Chạy
  focused regressions rồi full CTest, helper policy,10 baseline integrity checks.
- [x] Nếu thêm build selector, giữ exact fixed executable allowlist và isolation
  RED/GREEN tests; snapshot R32 không được input vào candidate khác. Không wildcard.
- [x] Capture toàn state matrix cuối ở1366×768/DPR1; mở từng actual/exact baseline,
  so region, ghi context/renderer deltas và fix/recapture. Shell checker chỉ bổ trợ.
- [x] Launch/reuse exact final executable; final-hash desktop run T11 và những
  branch chưa cover bởi chuỗi đó. Native launch/keys + GDI có thể phối hợp; observe
  → một action → after-image. Recovery khi lỗi, không replay unknown input.
- [x] Sau code changes mới, evidence hash cũ thành historical; rerun affected
  branches và chuỗi tích hợp khi shared behavior thay đổi. Không rebuild sau khi
  pin rồi tái dùng acceptance của binary khác.
- [x] Review inline requirements/transactions/identity/capability; không agents.
  Validate evidence hashes/local links; ghi tests là new run hay reused receipts.
- [x] Close normally exact agent-created QA processes không còn dùng; verify PID
  và windows gone. Preserve user app/data; ghi lý do mọi process còn giữ.
- [x] Mỗi60 function/17 SL state/A24 row có disposition cuối; separate UI/behavior/
  baseline/engine. Còn FAIL thì tiếp tục sửa; remaining dependencies có owner/next
  plan cụ thể, không đổi thành accepted exception nếu user chưa quyết định.

**Đạt:** review mở được, final-hash evidence đầy đủ, không process tích lũy. Chỉ
claim SUPPORTED_SCOPE_CLOSED cho scope thực sự đạt; full V1 và engine riêng rõ ràng.

## 7. Lệnh thực thi đã có trong project

Chạy từ project root. Xác minh paths ở T01. Các biến tên riêng không thay HOME.
Các lệnh dưới đây là kế hoạch, chưa chạy trong lượt lập plan.

```powershell
$workflowPython = 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe'
$workflowNode = 'C:/Program Files/nodejs/node.exe'
$workflowCmake = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$workflowCtest = Join-Path (Split-Path $workflowCmake -Parent) 'ctest.exe'
& $workflowNode docs/skills/inspire/scripts/inspire.mjs doctor --python $workflowPython
& $workflowNode docs/skills/inspire/scripts/inspire.mjs verify --project .
& $workflowCtest --test-dir out/build/windows-cam -C Debug -N
```

Candidate R33 chỉ dùng sau T01 xác nhận available và tool selectors đã bổ sung
exact scope. Giữ SDK/options hiện hữu trong CMake cache; Machine mode OFF.

```powershell
& $workflowCmake --preset windows-cam -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r33
& $workflowCmake --build --preset windows-cam-debug --parallel 1
& $workflowCtest --test-dir out/build/windows-cam -C Debug --output-on-failure -R '^(LayerUi|ProjectLayers|LayerAssign|ResultWorkflow|ResultScene)\.'
& $workflowCtest --test-dir out/build/windows-cam -C Debug --output-on-failure
& $workflowPython -m unittest discover -s tools/tests -p test_qt_desktop.py
& $workflowNode docs/skills/inspire/scripts/inspire.mjs verify --project .
Get-FileHash -Algorithm SHA256 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r33.exe'
```

Expected: configure/build exit0, tests0 failures, helpers0 failures và10 baselines
verified. Không đặt trước count tests mới; lấy actual count từ log. Record time,
commands/exit code và output logs riêng. CTest -N hoặc helper PASS không là desktop QA.

Một normalized capture ví dụ hợp lệ sau khi R33 selector đã được triển khai:

```powershell
& $workflowPython tools/capture-qt-workspace.py workflow-r33-scene-mixed-a01 --review-build r33 --state scene-mixed --scene occt
& $workflowNode tools/check-qt-workspace.mjs debug_output/qt-workspace-r02/workflow-r33-scene-mixed-a01
```

Expected: child exit0, client.png/layout.json/RUN.json, shell checks không failure;
phải mở actual PNG và exact reference. Attempt đã tồn tại không overwrite/replay.
Desktop coordinates/titles/handles chỉ lấy từ fresh inventory và ảnh vừa xem,
không lưu lệnh click có tọa độ cố định trong plan.

## 8. Receipt template cho từng task và final acceptance

```text
Task ID / timestamp / status:
Approved baseline + function/state + hash:
Fixture / context / capability / client-DPR:
Expected / observed control-workflow:
Finding + source file/objectName:
Patch + named RED/GREEN test hoặc measured layout evidence:
Executable/hash + command/exit/log:
Actual PNG/comparison/after-input receipts đã mở:
UI / behavior / baseline / engine dispositions riêng:
Remaining gate + owner + next action:
Agent-created PID/executable / cleanup verified / user app preserved:
```

Final checks: T01–T12 có receipt; approved UI controls không còn missing/clipped;
supported transactions/no-op/revision/stale đúng; final desktop timeline không dựa
trên injected results; hash/link integrity đúng; processes đóng. Cosmetic exceptions
theo user được ghi rõ. No full-state PASS ở context khác, no fullV1/production claim
từ ordinal playback, length-only Nest, metadata Craft hoặc read-only preview.

Sau plan22, đánh giá Reports source/HTML intake theo result arithmetic/provenance
đã verify; không cần chờ mọi production LTCP gate. Reports chưa có selected approval,
phải manual/app → review → approval trước implementation. Advanced authoring/Craft
theo roadmap sau khi luồng cơ bản được kiểm chứng.
