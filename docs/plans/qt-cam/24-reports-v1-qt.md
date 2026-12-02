# Reports V1 Qt Implementation Plan24

> **For agentic workers:** REQUIRED SUB-SKILL: use `executing-plans` inline,
> task-by-task, with TDD for model/workflow changes. No agents/delegation,
> worktree/commit/deletion. User approved RP-R01-P1 on2026-11-13 with “ok,đồng ý”
> after its exact review delivery; continue the authorized Reports milestone.

**Goal:** implement the approved Reports V1 buttons, layout and read-only
workflows directly in the existing Qt project, then verify the final executable
against TK-REPORTS-009-RP-R01-P1 with real source/result data.

**Architecture:** a pure core snapshot aggregates library source IDs and
result-owned placements/stocks. DocumentController provides a const adapter and
busy guard. A separate modal Qt ReportsDialog renders the detached snapshot with
real template/navigation/Close controls and bounded unavailable destinations.
MainWindow only binds two File entries; existing shell/engine/session code stays
outside the change. Unknown geometry/pricing/output values remain unavailable.

**Tech Stack:** C++20, existing Qt6 Widgets/OCCT CAM configuration, GoogleTest,
CMake Visual Studio2022 Debug; Machine OFF. Existing app-owned normalized capture
and exact-build Pillow/GDI. English1366×768/DPR1. Candidate `r41`.

Updated2026-11-13 21:45+07. **T01?T07 complete; T08 desktop boundary recorded;
T09 checkpoint published. Final implementation acceptance remains pending.**

Execution checkpoint: controller/dialog/File tests established RED before logic.
`R41-dialog-green.log` records22/22 (3controller+6dialog+13workflow); helper29/29
and selected11baseline integrity PASS. Current full product build session37017,
`debug_output/reports-v1-20261113/R41-product-a01-build.log`. Native desktop
inventory succeeded; no R41 desktop launched. Capture-only real-command native/
shared fixtures and explicitly detached repeats/weighted examples now added;
first normalized capture/inspection is next. No font-only work.

## Authority and boundaries

- [Registry](../../APPROVALS.md) selects
  [TK-REPORTS-009-RP-R01-P1](../../approved/TK-REPORTS-009/RP-R01-P1/BASELINE.json).
  Manifest SHA256 `FAE1520BD4F3DBDD25CB3A2B0939F9649E47D1CECDF87F340FDAC7B8A01952FB`.
  [Decision](../../decisions/2026-11-13-reports-rp-r01-p1.json):20variants and
  TK-R01…TK-R06, including declared adaptations. Snapshot SHA256
  `DEC093782C5F85B8BD9BDCDF34756E9DF3DAE2A2B5FA247BF82EE43820DD2476` unchanged.
- Read frozen SPEC/FUNCTIONS/DATA-CONTRACT/DELTAS/STATE-MATRIX; their historical
  NOT_REVIEWED/PROPOSED text does not override the registry. Approved target rules
  are not native OEM facts. Native untested branches remain OPEN.
- Shell references remain B07/SL selected packages. Change only File destinations
  and the new report surface. Font/equivalent icons ACCEPTED_COSMETIC; controls,
  groups/columns/states, clipping and workflow remain acceptance requirements.
- No editable templates/prices, print job, Excel/PDF/report file, new geometric
  producer, disk project/LTCP/G0 or hardware operation. Seven deferred report
  buttons retain real scope notices. Built-in Save template stays disabled.
- [Qt capability status](../../QT_CAPABILITY_STATUS.md) remains product authority.
  R40 and its historical QA remain available; no fabricated final-R41 acceptance.

## Files and responsibilities

| File | Responsibility |
| --- | --- |
| `src/core/report_snapshot.h/.cpp` | Pure source/result snapshot, validation, placed/repeats/shared-stock/weighted accounting; no Qt or writes |
| `tests/test_report_snapshot.cpp` | Numerical/ownership/stale/empty/read-only regression fixtures |
| `src/core/CMakeLists.txt`, `tests/CMakeLists.txt` | Register new module/tests using existing targets |
| `src/ui/DocumentController.h/.cpp` | `ReportSnapshot reportSnapshot() const`; read current Library and LayerProject, busy guard |
| `src/ui/dialogs/ReportsDialog.h/.cpp` | Modal detached report, Simple/Detailed, scrollable paper, deferred notices, Close/Escape/focus |
| `src/ui/RibbonToolbar.cpp`, `MainWindow.h/.cpp` | File→Nesting report / Quotation config para bindings and busy availability; opt-in real capture fixtures |
| `src/ui/CMakeLists.txt` | Register dialog in product target |
| `tests/test_reports_ui.cpp`, `tests/test_reports_dialog_ui.cpp` | Controller and separate dialog/MainWindow tests: detached snapshot, no mutation, scope, navigation, guards, deferred controls |
| `tools/capture-qt-workspace.py`, `tools/qt_desktop.py` | Add exact R41 and report-state selectors; retain all guards |
| `docs/reviews/qt-reports-v1/` | Baseline pins/map, changes, QA, visual findings and final handoff |
| `debug_output/qt-reports-v1-20261113/` | Fresh build/test/desktop receipts; normalized captures remain under required `qt-workspace-r02` |

## Milestones and exit gates

| Mốc | Tasks | Exit gate |
| --- | --- | --- |
| M1 Approved target/preflight | T01 | Exact decision/freeze;11baselines verify; widget/state mapping and runtime paths recorded |
| M2 Model | T02–T03 | Core accounting and real-controller detached snapshot regressions RED→GREEN; no mutation/producer invention |
| M3 Qt UI/workflow | T04–T06 | All6contracts bound, layout regional captures inspected/fixed, notices/Close/template/guards tested |
| M4 Final binary delivery | T07–T09 | Final build/hash, relevant/full checks, final normalized + actual desktop QA, processes closed, review/checkpoint/capability updated |

## T01 — Approval, integrity and preflight

- [x] Record exact user quote/scope; freeze with existing helper. No prepared
  snapshot or previous approved package edited. Official verify11/11 PASS.
- [x] Read actual controller/results/library/CMake/test/capture seams; keep
  `.git` working checkout (git CLI unavailable on PATH), no worktree/commit.
- [x] Inspect selected approved Simple/Summary/Output/Empty full PNGs; record
  mapping before changing `src/ui/`. See `UI-MAP.md` in review directory.
- [x] Pin selected source/image hashes and R40; inventory current task processes
  before new app launches. Source TubeKit is user-owned; do not interact for this
  implementation when existing evidence is sufficient. Free disk about1.3GB;
  incremental existing build, no cleanup/deletion or duplicate SDK deployment.

## T02 — Pure report snapshot and aggregation

Create `report_snapshot.h/.cpp`; add source to existing core library and test file
to `core_tests`. Public seam:

```cpp
enum class ReportStatus { Ready, Empty, Stale, Invalid, Busy };
struct ReportSource {
  std::string id, name, sectionKey, sectionLabel;
  double lengthMm = 0;
  int demand = 0;
};
struct ReportPart {
  ReportSource source;
  std::int64_t placed = 0, unplaced = 0, overplaced = 0;
};
struct ReportRow {
  std::string id, name, sectionKey, sectionLabel;
  int repeats = 0;
  std::int64_t partCount = 0;
  double stockLengthMm = 0, gapMm = 0, tailMm = 0;
  double spanMm = 0, capacityMm = 0, remnantMm = 0, utilization = 0;
  std::vector<std::pair<std::size_t, std::int64_t>> sourceCounts;
};
struct ReportSnapshot {
  ReportStatus status = ReportStatus::Invalid;
  std::string reason;
  std::vector<ReportPart> parts;
  std::vector<ReportRow> rows;
  std::int64_t stockCount = 0, partCount = 0;
  double stockLengthMm = 0, spanMm = 0, remnantMm = 0, utilization = 0;
};
ReportSnapshot buildReportSnapshot(const std::vector<ReportSource>&,
                                   const LayerProject&);
```

- [x] Write failing behavior tests against this seam before production logic.
  Start with A100/B200 real core Nest inputs stock6000/gap2 and assert:

```cpp
const auto before = project;
const auto report = buildReportSnapshot(sources, project);
EXPECT_EQ(report.status, ReportStatus::Ready);
EXPECT_EQ(report.stockCount, 1);
EXPECT_EQ(report.partCount, 2);
EXPECT_NEAR(report.spanMm, 302, 0.001);
EXPECT_NEAR(report.remnantMm, 5698, 0.001);
EXPECT_EQ(project, before);
```

- [x] Configure/build core tests with existing SDK cache. Missing function/header
  first build is an interface RED; then establish behavior RED with the minimal
  returning-unavailable seam before implementing aggregation. Preserve logs.
- [x] Validate unique nonempty source/result/placement IDs, source registry and
  section identity, finite positive lengths, demand>=0, positive repeats, stock
  gap/tail/capacity, placement length/offset/span consistency at0.001mm. Reject
  missing producer-owned stock/placement metadata; no fallback to current source.
- [x] Empty/Stale/Invalid return no numerical rows/totals. Fresh locked included;
  stale locked blocks all. No current/checked arguments means fixed All results.
- [x] Count each stock once×repeats; each source occurrence×repeats; unplaced and
  overplaced clamp at0; capacity subtracts tail once and remnant includes tail.
  Weighted utilization uses unrounded total span/total stock length. Checked
  integer accumulation and finite aggregate values reject numeric overflow.
- [x] Add repeats6/3stocks/span606/remnant17394, weighted1606/20000=8.03%, retained
 906/18000, same-name/different-ID and different-length/section fixtures. Unknown
  contour/cutting/price/distance are absent from model, rendered Not available.
- [x] Run `core_tests --gtest_filter=ReportSnapshot.*`; expected zero failures and
  actual count from log. Existing ResultWorkflow/ProjectLayers regressions pass.

## T03 — Real document adapter and detached ownership

- [x] Write controller regression in `test_reports_ui.cpp`, register it in
  `layer_ui_tests`. Real Circle A100/B200→explicit Nest yields302/5698. Adapter is
  const and must not call `captureSnapshot()` (that stores active source).

```cpp
const auto before = controller.layerProject();
const auto workspace = controller.layerWorkspace();
const bool dirty = controller.isDirty();
const auto report = controller.reportSnapshot();
EXPECT_EQ(report.status, ReportStatus::Ready);
EXPECT_NEAR(report.spanMm, 302, .001);
EXPECT_EQ(controller.layerProject(), before);
EXPECT_EQ(controller.layerWorkspace().partId, workspace.partId);
EXPECT_EQ(controller.isDirty(), dirty);
controller.setPartDemand(workspace.partId, 2);
EXPECT_EQ(report.status, ReportStatus::Ready); // detached value
EXPECT_EQ(controller.reportSnapshot().status, ReportStatus::Stale);
```

- [x] Observe RED, then implement `ReportSnapshot DocumentController::reportSnapshot() const`:
  busy workspace returns Busy; source fields come only from Library, section key
  from matching LayerPart, dimension labels from its TubeProfile, missing identity
  returns Invalid. No current/check filtering, fallback length, source sync/write.
- [x] Verify busy/manual/playback, empty, stale, no-current, fresh locked, nested
  detached copies and revisions/dirty/order/check preservation with real objects.

## T04 — Reports dialog controls and paper

- [x] Write dialog tests first: modal object `reportsDialog`, seven deferred
  buttons plus disabled Save, Simple/Detailed switch, Empty/Stale no numbers.
  Observe RED before adding `ReportsDialog` and product/test CMake sources.
- [x] Constructor `ReportsDialog(ReportSnapshot snapshot, QWidget *owner)` owns
  the value; build real Qt buttons and scrollable widget paper per `UI-MAP.md`.
  Use grouped source/stock rows keyed by sectionKey; different source IDs never
  merge by name. Tube info groups equal lengths within one section. Display actual
  result stock name/ID; do not relabel production rows to fixture-only Nest names.
- [x] Simple order Part info→Tube info→Nest list→Totals; Detailed inserts Summary
  before List. Preserve exact column order/unknown columns and schematic thumbnail.
  Long names wrap/expand cell height; paper scrolls both axes. No embedded browser.
- [x] Real `reportSimple`, `reportDetailed`, `reportPreview`, `reportClose`,
  `reportStatus`, `reportScope`, `reportTemplateLabel` object names. Deferred IDs:
  `reportImportTemplate`, `reportExportTemplate`, `reportSaveAs`, `reportExcel`,
  `reportPdf`, `reportPrinting`, `reportQuotation`. `reportSaveTemplate` disabled.
- [x] `showScopeNotice(QString action)` shows approved470px modal title/reason/OK,
  preserves report template/scroll. Escape closes notice first, next Escape report.
  Modal tab cycle stays inside report; opener focus restored by MainWindow.
- [x] Tests verify fixed snapshot despite later source edit, all notices return,
  no revision/dirty/source/result/order/check mutations and no output producer.

## T05 — MainWindow/File binding

- [x] Add integration regression invoking real File QAction through actual menu
  input; empty report remains accessible, busy playback/manual prevents opening.
- [x] Insert `nesting-report` and `report-quotation` actions in existing File menu
  after export review, before legacy section. Keep every existing entry/state.
  This adapts the approved B07 Reports menu to existing session additions without
  changing ribbon geometry; document in change map and inspect popup controls.
- [x] Implement `openReports(bool quotation=false)` with live busy guard and
  single-instance focus reuse; create snapshot once, modal dialog, WA_DeleteOnClose,
  owner-client size/global position. Quotation entry opens report then its notice.
  Closing does not call any dirty/edit/refresh operation; restore File focus.
- [x] `refreshLayerBindings()` updates only new action availability. Reopen after
  demand change returns Stale; after explicit Nest returns fresh. No auto Nest.
- [x] Run `layer_ui_tests --gtest_filter=ReportsUi.*:WorkflowUi.*` with existing
  Qt/OCCT runtime PATH from the current build; zero failures.

## T06 — Capture fixtures and first regional comparisons

- [x] Add exact `r41` selector to capture/GDI helpers and existing guard tests;
  never broaden arbitrary executable/path input. Add `reports-*` capture states.
- [x] Use opt-in capture-only MainWindow fixture branch. Native fixture uses real
  commands: A D100/L100 demand3, B D100/L200 demand2, C D80/L200 demand1; manual
  A/B/A locked stock6000/gap2, then Auto All creates remaining A/B and C stocks.
  No injected result geometry. Metadata names may differ from HTML fixture; record
  exact context rather than hide it. Reports model numbers must906/17094/6/3.
- [x] Shared fixture A100+B200→302/5698. Repeats fixture two100mm per202mm stock,
  demand7→producer repeats3 plus remaining row; isolate core repeated-row fixture
  for exact partial-demand screenshot, explicitly diagnostic when not producer-
  achievable. Never claim injected fixture as continuous desktop acceptance.
- [x] Capture20applicable approved variants at1366×768/DPR1 using existing app-
  owned capture. Menu/Workspace preserve shell; Simple/Detailed/right edges and
  anchors cover columns, Totals, notices, empty/stale/check/no-current guards.
  Busy covered by interaction regression plus visible disabled entry capture.
- [x] Open each actual PNG with exact approved PNG; record regional result,
  fixture/context mismatch, clipping/workflow defects and accepted cosmetics.
  Fix→recapture before final. No font-only loop or approved-image change.

## T07 — Build and final checks

Use actual configured tool paths; retain SDK paths in current cache:

```powershell
$reportsCmake = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$reportsCtest = Join-Path (Split-Path $reportsCmake -Parent) 'ctest.exe'
& $reportsCmake --preset windows-cam -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r41
& $reportsCmake --build --preset windows-cam-debug --parallel 1
& $reportsCtest --test-dir out/build/windows-cam -C Debug --output-on-failure
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' -m unittest discover -s tools/tests -p test_qt_desktop.py
& 'C:/Program Files/nodejs/node.exe' docs/skills/inspire/scripts/inspire.mjs verify --project .
Get-FileHash -Algorithm SHA256 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r41.exe'
```

- [x] Record new log names and command exit codes; complete focused/core/full
  required checks, no failed required regression left unexplained.
- [x] Pin final executable hash; normalized captures/desktop must reference that
  hash. Product change after capture invalidates affected/integrated final QA.
- [x] Baseline integrity PASS for11selected packages; original R40 preserved.

## T08 — Final desktop workflow and process lifecycle

- [x] Read current Computer Use skill and desktop guide; inventory exact binary/
  PID/window before launch. Reuse suitable instance, otherwise launch R41 through
  supported runtime; existing exact-app fallback only after fresh image inspection.
- [ ] Actual real workflow: create A/B→shared Nest→File report; inspect Simple,
  Detailed, sections/right edges/Totals; template/no-op/notice Escape/Close preserve
  data/checks/current. Reopen report after explicit demand mutation shows Stale;
  rebuild explicitly then reopen fresh. Empty/new and busy entry guarded.
- [x] One observed input→fresh after-frame per action; record hash/client/DPR.
  Native failures invoke recovery, no blind replay. App-owned capture does not
  substitute for actual desktop mutation proof. No TubeKit/user app input needed.
- [x] Close all clean agent-created QA processes through normal Close; verify
  PID/window gone. User TubeKit/Chrome untouched; record retained apps/why.

## T09 — Handoff and checkpoint

- [x] Publish `docs/reviews/qt-reports-v1/REVIEW.md` with exact binary/hash, baseline,
  per-contract/state findings and working review entry, tests/desktop/visual limits.
- [x] Update CURRENT, latest PROJECT_STATUS, QT-G06/new QT-W13 and this plan.
  Report supported Reports UI/workflow separately from pricing/output/native/engine
  and whole-workspace gates. No user implementation acceptance is invented.
- [x] Self-review code boundaries/read-only behavior and exact supported scope;
  record inline review honestly, no independent-agent approval. Final build/QA is
  evidence for implementation review, not hardware authorization.

### Execution checkpoint 2026-11-13 21:45 +07:00

- Final R41 hash is pinned in `docs/reviews/qt-reports-v1/REVIEW.md`.
- Full CTest 309/309, helper 29/29, Reports model 10/10 and baseline integrity
  11/11 passed on the final binary/registry.
- All 21 `r41-reports-a03-*` actual/comparison states were opened and reviewed.
- Exact R41 PID 8736 was closed and verified absent. User TubeKit/other apps were
  not touched.
- Native Computer Use could not initialize and remains UNVERIFIED. GDI fallback
  verified Empty Reports and guarded authoring Cancel; typed A/B/shared-Nest
  desktop flow remains OPEN because the authorized fallback has no text entry.

## Execution and rollback

Proceed inline under existing user authorization; no repeat confirmation for normal
edits/build/QA. No worktree/commit or unrelated refactor. If interrupted, checkpoint
last successful task/new hash/running job/last app context and next action. R40
remains a preserved executable; do not reset/delete changes or mutate approved
bytes as rollback. Blockers are exact missing evidence/tool/runtime/producer, not
an excuse to relabel a partial implementation complete.
