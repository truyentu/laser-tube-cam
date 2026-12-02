# Qt/CAM implementation planning audit

2026-11-10. Read-only source/tool review for [implementation plan](plans/2026-11-10-qt-cam-workflow.md). No product source edit, build or new product test execution. No TubeKit input, manual re-intake, dependency install, Git action, Windows security change or machine operation. Nine selected UI baselines remain authority; engineering proposals do not grant implementation/design approval by themselves.

## Repository findings

| Finding | Actual evidence inspected | Plan consequence |
| --- | --- | --- |
| Single-profile mutable workset | src/core/tube_document.h full, imported_geometry.h, cut_feature.h | Retain TubeDocument as per-part workset; add separate CamProject |
| IDs currently int/local; widgets index-based | CutFeature.id, PartsListWidget.partSelected(int), NestingResultsWidget.resultSelected(int) | Stable domain IDs + explicit context/placement mappings |
| No core stock results model or nesting engine found in scoped src search | src/ui/NestingResultsWidget.cpp creates empty table; no src/nesting module returned | New transactional model/1D planner; no optimizer claim |
| Import overwrites current geometry | DocumentController.importStep/importDxf | Stage import result then append; failed/Cancel preserve library |
| UI still auto-generates | MainWindow.h autoGenerateEnabled_=true; MainWindow.cpp importComplete QTimer::singleShot; onGenerate syncs hidden ParamsPanel through docMutable | Remove auto binding; migrate direct writes to commands |
| Worker receives live mutable pointer and emits all stages before work | PipelineWorker.h/.cpp full | Value request/outcome/token; truthful progress, commit on GUI thread |
| Runner marks stages valid even after output.success false | PipelineRunner.cpp full; Recognition/Toolpath/Compensation/Ordering branches | Propagate errors and atomic candidates; old full runner preview-only |
| Pipeline completion marks document saved | DocumentController.cpp:onPipelineComplete setDirty(false) | Independent saved marker; only successful project Save cleans |
| Current primary export is G-code | MainWindow.onExport → DocumentController.exportGcode | Primary validated LTCP command, separate internal preview |
| Profile support limited | ProfileType Round/Rectangular/Square; TubeProfile and PartDrawSpec fields | Preserve all approved recipes; guard Ellipse/Stadium/nonzero-end geometry capability |
| Current Craft fields/stage are incomplete for reviewed intentions | ProcessParams/FeatureOverride; CompensationStage combines kerf+lead; scoped rg found no cpp use of featureOverrides | Typed intent model and explicit adapter; no implicit stage support inferred from field presence |
| Simulation requires MachineToolpathSet today | AnimationController.h:setData | Add machine-neutral result samples; preserve explicit legacy preview only |
| CLPoint/Contour2D contain sampled points, no normal/arc representation | src/core/toolpath.h, contour.h full | G4 production gate per ADR-002; never fabricate normals or encode arcs in mixed-unit plane |
| No LTCP I/O module exists in scoped source search | No src/io or LtcpReader/Writer filenames returned | New Qt-free core codecs and injected I/O/digest adapters |
| Test/build patterns established | root/core/pipeline/ui/tests CMake, CMakePresets, build_project.ps1 (read) | Reuse C++20, GTest, windows-core/cam presets; new core-only workflow/io tests |

`DECISIONS.md` ADR-002/003 supersedes old QJsonDocument/auto-first/post-kinematics draft wording. Original LTCP draft is not a validated implemented schema; B06/B07 approval covers tab snapshot/export summary, not disk format. New two-kind/version2.0 proposal explicitly needs engineering design review.

## Environment and command verification

- SDK Qt6.8.3 read from `out/sdk/qt/lib/cmake/Qt6/Qt6ConfigVersionImpl.cmake`; Qt6Test.lib present. OCCT configuration present under out/sdk/occt-vc144-64/cmake; no SDK upgrade proposed.
- CMake/CTest actual3.31.6-msvc6 from VS2022 Community. Presets listed windows-core/windows-cam successfully. CTest **discovery only**:202entries core,156entries CAM. These counts are not fresh test PASS or source case counts.
- Local GoogleTest source `build/_deps/googletest-src/CMakeLists.txt` exists. Existing binaries under out/build/<preset>/bin/Debug confirm targeted command layout; future workflow_tests/io_tests/ui_workflow_tests do not exist yet.
- cmake/ctest/git absent PATH in the observed shell. Attempt to invoke find-cmake.ps1 was blocked by Windows execution policy. Used installed CMake/CTest executables directly for version/list commands; did not change/bypass policy. Plan records direct commands, not unsupported script invocation.
- No current configured NotebookLM/Tavily tools found; no historical connection/credentials restored. Repository decisions/source plus primary official API references below were sufficient for planning. No new algorithm correctness claim.

## Primary technical references actually opened

1. [Qt6.8 QSaveFile](https://doc.qt.io/qt-6.8/qsavefile.html): proposed QString constructor, whole-file temporary write/commit, disabled direct-write fallback; failure tests must preserve old destination. This is not a universal power-loss durability promise.
2. [Qt6.8 Threads and QObjects](https://doc.qt.io/qt-6.8/threads-qobject.html): worker execution + queued result to GUI-thread receiver; QWidget access stays on GUI thread. Immutable request/token policy is this project's design inference.
3. [Qt6.8 QCryptographicHash](https://doc.qt.io/qt-6.8/qcryptographichash.html): Qt SHA256 adapter proposal, keeping core reader independent through injected digest interface.
4. [nlohmann/json v3.12.0 README/CMake](https://github.com/nlohmann/json/blob/v3.12.0/README.md#cmake) and [release](https://github.com/nlohmann/json/releases/tag/v3.12.0): chosen proposed dependency pin and namespaced target. Version not installed/downloaded by this task. Direct json.nlohmann.me CMake page timed out; primary repository README used instead.

Online Qt pages describe6.8 maintenance docs; installed patch is6.8.3. Plan uses long-established6.8 APIs and avoids newer6.11filesystem-path overload. Compile/link validation of future code still belongs implementation, not this document.

## Planning verification records

Code/decision/build-input SHA256 pins and selected baseline manifest identities: [source-audit.json](../debug_output/qt-cam-plan-20261110/source-audit.json). Document link/task/placeholder review and selected-baseline integrity are recorded at the end of the planning task in [PLAN-VALIDATION.md](plans/qt-cam/PLAN-VALIDATION.md). These are planning checks, not implementation tests or approval of proposed APIs/schema.
