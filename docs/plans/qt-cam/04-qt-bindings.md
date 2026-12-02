# Qt Workflow Bindings Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: `executing-plans`, inline. No agents or native TubeKit actions required for coding; actual source re-study only for a new unresolved UI question.

**Goal:** bind existing Qt workspace/widgets/dialogs to authoritative project model and persistence, preserving approved user-triggered workflow and cancellation boundaries.

**Architecture:** controller owns model/state/caches, widgets emit ID-based intents and render snapshots, worker returns value outcomes. File coordinator handles pending New/Open/Close and atomic-store adapters; simulator reads result CAM samples independent of machine preview.

**Tech Stack:** Qt6.8.3 Widgets/Core/Test, C++20, existing UI/OCCT viewer, GoogleTest, M1–M3 modules.

---

Depends M1–M3. Engineering spec/plan approval before implementation. Actual geometry capability gates still apply; no visual redesign of already-approved layouts inferred from refactor.

**R1 dependency:** process layer editor/Assign/settings bindings là scope mới theo [Settings/Layers V1 brief](../../plan-tubekit-settings-layers-v1.md), phải có exact UI/function approval và implementation tasks/tests riêng trước code. Q2 view-only active layer dưới đây giữ contract B07. Reports và advanced controls theo [roadmap](../../ROADMAP-tubekit-cam-delivery.md), không tự mở chức năng từ menu label.

R02 **APPROVED** on 2026-11-11: [decision](../../approval-decisions/2026-11-11-settings-layers-v1-r02.json), [selected frozen package](../../approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json), [SPEC](../../approved/TK-LAYERS-008/SL-R02-P1/SPEC.md), [B07 shell comparison](../../approved/TK-LAYERS-008/SL-R02-P1/FIDELITY.html), [existing Qt source/widget mapping](../../approved/TK-LAYERS-008/SL-R02-P1/QT-FIDELITY-MAP.md). All17states and SL-01…SL-04 are approved target design. Historical pending labels stay unchanged; registry/decision select approval. Concrete model/stage/I/O/Qt tracing is complete in plan05. Q-SHELL-01 now has existing Qt source edits, successful Machine-OFF build and3actual state captures; scoped shell layout PASS. Full-state/model/dialog gates remain open. See [findings](../../reviews/qt-workspace-r02/FINDINGS.md); HTML QA does not accept Qt slices.

## Q1. Controller and worker transaction bridge

User authorized implementation after R02 approval. Execute [05 R02 workspace plan](05-r02-workspace-fidelity.md) first: concrete SL-01…04 trace, then existing Qt shell repair and actual screenshot gate before adding editor/Assign dialogs. Diagnostic fixture stays opt-in/presentation-only; never infer model/stage/I/O acceptance from shell checks.

**Prerequisite for every visual slice:** [UI fidelity gate](../../ui-inspire/UI-FIDELITY.md) và [R01 audit](../../reviews/ui-fidelity/2026-11-10-R01/AUDIT.md). Select exact approved state/image/hash; map regions/controls→widgets/objectNames/source; preserve shell and record scoped deltas. Run correct just-built executable with same client1366×768/DPI/fixture/context, capture and open next to reference, fix and recapture before completing that slice. Missing actual image is UNVERIFIED, mismatch is FAIL/CONTEXT_MISMATCH. Do not defer all visual checks until Q7 or accept build/tests/geometry-only reports as visual evidence. SL-R01-P1 is unapproved and requires shell revision; it cannot authorize a Qt redesign.

**Modify:** `src/ui/DocumentController.h/.cpp`, `PipelineWorker.h/.cpp`, `src/ui/MainWindow.h/.cpp`; **Create:** `tests/ui/test_document_controller.cpp`. **Modify:** UI/tests CMake add `ui_workflow_tests`, link Qt6::Test/Widgets plus needed controller/pipeline sources, ordinary CTest registration under BUILD_UI; set QT_QPA_PLATFORM=offscreen for non-OCCT controller tests.

- [ ] RED `Controller.ImportAppendsNoAutoGenerate`, `GenerateDoesNotClearDirty`, `LateResultAfterNewIgnored`, `WorkerErrorDoesNotMutate`, `BusyRejectsConflictingCommand` using injected fake ICamExecutor, no visible windows/real TubeKit.
- [ ] Replace controller global TubeDocument ownership with CamProject+DocumentState+WorkspaceState+runtime workset/cache map. Keep legacy doc() const adapter until callers migrated; replace every `docMutable()` UI write at constructor/onGenerate/import/craft handlers with commands. No two authoritative parts models.
- [ ] PipelineWorker slot takes request by value/shared immutable request DTO; result signal carries value outcome/error and token. Register custom queued metatypes on Qt6.8 as required; no mutable `TubeDocument*` into worker. Retain QThread quit/wait lifecycle and cancellation token; never destroy running worker or access QWidget from worker thread. [Qt6.8 thread/queued affinity](https://doc.qt.io/qt-6.8/threads-qobject.html).
- [ ] Remove both MainWindow autoGenerateEnabled_ true route and `QTimer::singleShot(...onGenerate)` import callback. Legacy Generate becomes explicit internal Preview G-code route; toolbar primary commands dispatch corresponding CamOperation only. No default hidden full pipeline from import/parameter edit/save/export.
- [ ] Remove `setDirty(false)` from pipeline success; commit edits through DocumentState and emit dirty signal only when marker changes. Failed/canceled/late outcome emits useful error/status without replacing project/artifacts. Enable/disable controls from real busy/stale/capability state, not temporary widget state.
- [ ] GREEN controller spies: importComplete once, generateStarted0 after import; oldDoc retained on executor error; new generation rejects old outcome; saved marker unchanged by prepare/Nest/export. Build existing UI and core tests, commit bridge.

## Q2. Library, context, selection and staged source forms

**Modify:** PartsListWidget.h/.cpp, TubeViewerWidget.h/.cpp, RibbonToolbar.h/.cpp, MainWindow; existing dialogs/ImportDialog.h/.cpp. **Test:** tests/ui/test_workspace_bindings.cpp.

- [ ] RED `Workspace.RowReorderKeepsPartId`, `CurrentDoesNotCheck`, `ChecksDoNotSelectContours`, `ContextClearsPlaybackSelectionOnly`, `WizardCancelAppendsNothing`, `ImportFailureKeepsLibrary`.
- [ ] PartsListWidget renders vector<PartSummary> derived from model. Signals carry stable PartId (QString at Qt boundary) for current/checked/demand; no persisted index. Checkbox checked IDs live WorkspaceState; demand edits invoke setDemand only. Results render ResultIds and separate checked/current/lock signals.
- [ ] Viewer's picked int feature IDs translate via active workset+ContourRef mapping. Result selection uses placement+part+epoch+contour refs, never ordinal alone. Context changes clear transient selection/playback progress according B05; selection/view changes do not mark dirty.
- [ ] Circle/profile wizard stores staged recipe until final confirmation; Back retains edits; Cancel/close/Escape clears staging, model unchanged. Import preview owns temporary result until Open accepted; successful import appends unique part, makes current, retains prior library/results, applies stale rules atomically. Profile geometry capability error is shown separately from numeric input validation; no successful ellipse/stadium solid claim when engine unsupported.
- [ ] View Display/presets/layer only set WorkspaceState camera/overlays/active layer. No process assignment/dirty mutation from view strip. Field validation ranges from approved specs; finite checks reject NaN/Infinity before core calls.
- [ ] GREEN with QSignalSpy and objectName-based controls; existing English labels/1366×768 hierarchy retained. UI snapshots for forms prepared after implementation, not new approval claim for unseen code.

## Q3. Craft, stock results and Sort bindings

**Create:** `src/ui/dialogs/CraftDialog.h/.cpp`, `NestDialog.h/.cpp`; **Modify:** RibbonToolbar, MainWindow, PartsListWidget, NestingResultsWidget, DocumentController. **Test:** controller/workspace tests.

- [ ] RED `Craft.CancelPreservesIntent`, `SelectedAllFiltersResolvedAtApply`, `Nest.LockedStaleErrorKeepsRows`, `Nest.ReplaceAllUnlockedWarning`, `Sort.ManualCancelKeepsOrder`, `LockedManualEditAllowed`.
- [ ] Craft dialog presents typed staged settings matching C01…C10, current-part scope and selected/all/filter selection; successful Apply invokes exactly one command, closes only on success. Unsupported geometric operation displays capability state and cannot silently mark paths fresh. B07 integrated representative remains Compensation; full other B03 bindings require producer tests before enabled real CAM action.
- [ ] Nest dialog captures stock availability/gap/tail/scope; show all-unlocked replacement policy including manual/outsidechecked scope before Confirm. D5 eligibility errors keep dialog+existing rows; unlock is explicit separate action. Manual stock creates empty repeat row; placement/repeat/menu operations call model commands, not UI-only row changes.
- [ ] NestingResultsWidget gets `setResults(vector<ResultSummary>)`; copy ResultId into Qt item user data; checkbox toggles independent current; lock changes are persisted edits. Display utilization/remnant using D2 values, not recomputing different sums in widget.
- [ ] Sort manual uses WorkspaceState staged permutation; Finish validates and commits, Cancel/Escape drops draft. Auto Y/Face explicit strategy; failure leaves old order. Update viewer ordinal labels while geometry/refs remain unchanged. Busy/playing/manual stage mutually exclusive according approved constraints.
- [ ] GREEN tests and actual target UI comparison with B03/B04/B05/B07 selected screenshots after build. No engine optimizer/time/collision acceptance inferred from visual match.

## Q4. Result-only simulation without machine execution

**Modify:** AnimationController.h/.cpp, MainWindow, TubeViewerWidget; **Test:** workspace bindings/controller tests.

- [ ] RED `Simulation.SelectedInCommittedOrder`, `StopRetainsProgress`, `ChangingSelectionResetsProgress`, `PartContextDisabled`, `StaleResultBlocked`, `DoesNotDirty`.
- [ ] Add machine-neutral sample input API `setCamData(vector<CamSimulationSample>)`, each sample carries result/contour ref, part-local x/a + placement offset and visibility. Preserve legacy setData(machinePaths,radius) only for explicit preview screen until migrated; no Kinematics precondition for ordinary result playback.
- [ ] Play freezes selected IDs in committed order, else all; speed1/2/4×, seek0..100, Stop retains progress, complete100% then next Play restarts. Timer/marker may be illustrative until actual sampling/time integration verified; UI wording stays truthful. Edits/Craft/Nest/Sort/Export controls blocked during active playback per reviewed guards, controller also validates.
- [ ] Selection/context changes reset transient playback only. Stop/seek has no project mutation/saved marker changes. Part context shows contour count and simulation unavailable in B07 integration.
- [ ] GREEN tests use deterministic clock/tick injection rather than flaky sleeps; actual Qt markers checked manually/visually with result fixture, no real machine link or collision claim. Commit simulator/controller tests.

## Q5. Real file flows and atomic Qt adapters

**Create:** `src/ui/QtAtomicFileStore.h/.cpp`, `ProjectFileCoordinator.h/.cpp`, `dialogs/ExportJobDialog.h/.cpp`, `tests/ui/test_project_file_flow.cpp`. **Modify:** MainWindow/File ribbon/controller/UI CMake.

- [ ] RED `Files.CancelDirtyPreserves`, `CancelSaveClearsPending`, `SaveFailureDoesNotNew`, `InvalidOpenPreservesProject`, `ProjectSaveAcrossRestart`, `ExportScopeIndependent`, `UnicodePath`, `DigestGoldenValue`.
- [ ] QtAtomicFileStore implements IAtomicFileStore with QString path decoded from UTF-8; source-compatible Qt6.8 constructor, no6.11 filesystem-path overload. Core encode/decode remains nlohmann/headless. Minimal store sequence to implement:

```cpp
QSaveFile file(QString::fromUtf8(utf8Path.data(),
                                static_cast<qsizetype>(utf8Path.size())));
file.setDirectWriteFallback(false);
if (!file.open(QIODevice::WriteOnly)) return ioFailure("OpenFailed", file.errorString());
const auto count = file.write(bytes.data(), static_cast<qint64>(bytes.size()));
if (count != static_cast<qint64>(bytes.size())) {
    file.cancelWriting();
    return ioFailure("ShortWrite", file.errorString());
}
if (!file.commit()) return ioFailure("CommitFailed", file.errorString());
return Result<WriteReceipt,IoError>::ok({static_cast<std::uint64_t>(bytes.size())});
```

`ioFailure(code,QString)` is a local Qt adapter helper returning `Result<WriteReceipt,IoError>::err({code,utf8Path,error.toUtf8().toStdString()})`; define it before use. No direct-write fallback; test injected failure through store interface and real Qt temp-directory success. QSaveFile failure semantics are documented in [Qt6.8](https://doc.qt.io/qt-6.8/qsavefile.html); power-loss durability is not promised.

- [ ] Implement IAssetDigest using QCryptographicHash::Sha256 on decoded bytes; test SHA256("abc")=`ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad`. Reader without digest verifier errors rather than accepting unverified imported assets.
- [ ] File coordinator owns pending intent enum None/New/Open/Close and destination token. Dirty prompt Save/Discard/Cancel; Save path+success required before continuing. Cancel/failure at prompt/save/open clears pending. For Open, parse/validate candidate before replacing existing model even after Discard choice; old data stays until a valid replacement exists. New clean/reset only after explicit destination completion.
- [ ] Save/Save As writes cam-project `.ltcp`; Export dialog emits cam-job current/checked/all request, name/scope/freshness errors remain open. On successful project commit update path/saved marker for captured generation/revision only. Export never changes dirty/path or auto-generates missing data. Opening cam-job opens separate inspect view; cannot replace editable project silently.
- [ ] Primary Production Export enabled only G4 passes; otherwise explicit capability explanation, not dummy success. Preserve `.review.json` as historical HTML fixture concept; migration to real file UI is engineering extension reviewed G0, not a changed approved HTML artifact.
- [ ] GREEN restart/temp-folder/short-write tests and real Qt temp destination. Never use TubeKit's original/user files as failure-test destinations. No overwrite of project without explicit Save action; OS replace failure keeps old file and current model. Commit file-flow tests/UI.

## Q6. Integration acceptance and release checkpoint

**Create:** `docs/verification-qt-cam-workflow.md` during execution; **Modify:** PROJECT_STATUS, implementation handoff. Do not update UI registry to claim implementation tests; leave frozen baselines immutable.

- [ ] Run master global10acceptance scenarios with two-part fixture and known result identities. Record every gate, unsupported capability and exact test command/result.
- [ ] Build/test windows-core Debug and windows-cam Debug with Machine mode OFF. Qt controller tests run offscreen; OCCT visual smoke uses a visible target app only under current user authorization/tool route. Compare actual product screenshots1366×768 to selected baseline states and open each selected screenshot; do not reuse HTML QA as proof.
- [ ] Verify approved package hashes after build. No new cleanup/reset/delete command; no Windows execution-policy/UAC changes. Any dependency install or unsupported engine scope follows existing permission constraints.
- [ ] Trace all relevant contracts to implemented behavior/tests vs capability-blocked work. Report foundation complete separately from full profile/Craft/optimizer and G4 production-job readiness. If any required gate remains open, state it; no broad “all B01–B07 implemented” claim.
- [ ] Save implementation checkpoint with actual remaining tasks, source/tool limitations and next command. If implementation is complete for approved scope and checks pass, present evidence; integration/merge/commit follows user workflow and installed tooling, not a fabricated Git operation.
