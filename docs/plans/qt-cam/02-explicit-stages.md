# Explicit CAM Operations Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: `executing-plans`, inline; do not spawn agents.

**Goal:** primary CAM commands run only their bounded operation, with truthful stage outcomes and atomic GUI-thread commit.

**Architecture:** pure executor contract/value request-result, per-part engine workset adapter, separate Nest/result path assembly. Legacy full PipelineRunner remains only preview/test until migrated.

**Tech Stack:** C++20, existing stages/ltc::Result, GoogleTest, Qt worker adapter in Q1.

---

Depends D1–D5 and [spec](../../spec-qt-cam-workflow-integration.md). Do not add a new visible Prepare toolbar action without separate UI review.

## S1. Request/result boundary and fake executor

Approved R02 layer/capability dependencies are concretely traced in [05 R02 workspace plan](05-r02-workspace-fidelity.md#task4-contract-trace--concrete-follow-on-tasks): assigned-layer-only suggestions, missing capability→unavailable, affected-part Craft staleness, no implicit stage execution. Follow the existing G0/engine gates; UI shell work does not implement or accept these stage behaviors.

**Create:** `src/pipeline/CamOperation.h`, `CamExecutor.h/.cpp`, `EngineCapabilities.h`, `tests/test_cam_executor.cpp`. **Modify:** pipeline/tests CMake; workflow tests requiring real pipeline use separate `cam_workflow_tests` target linked pipeline+GTest so `workflow_tests` stays core-only.

- [ ] RED `CamExecutor.ImportDoesNotChain`, `OperationFailureDoesNotReturnCandidate`, `StaleCompletionRejected`, `ProgressReportsOnlyExecutedOperations` with fake executor (no OCCT needed).
- [ ] Declare exact value protocol; project and ID types from M1:

```cpp
enum class CamOperation { PreparePart, ApplyCraft, Nest, Sort, BuildJobPaths, PreviewGcode };
struct OperationToken {
    std::uint64_t projectGeneration;
    std::uint64_t contentRevision;
    std::uint64_t requestId;
    auto operator<=>(const OperationToken&) const = default;
};
struct CamRequest {
    OperationToken token;
    CamOperation operation;
    CamProject snapshot;
    std::vector<std::string> targetIds;
    OperationParameters parameters;
};
struct CamFailure { std::string code, message; };
struct CamOutcome { OperationToken token; CamProject candidate; ArtifactDelta artifacts; };
class ICamExecutor {
public:
    virtual ~ICamExecutor() = default;
    virtual Result<CamOutcome, CamFailure> execute(const CamRequest&) = 0;
};
```

- [ ] `OperationParameters` is typed variant: PrepareOptions, CraftCommand, NestConfig, SortCommand, ExportBuildOptions, PreviewOptions; reuse domain types from D1 for values, define variant and all alternatives in CamOperation.h. `ArtifactDelta` contains per-part raw/crafted cache updates and result paths/stamps; never QObject/pointers to live controller/workspace. Runtime caches stay outside serialized CamProject.
- [ ] Controller token acceptance predicate is exact token/generation/revision equality; result commit occurs only on GUI thread. Reject old completion after New/Open even if revision0 matches. Cancellation returns error with no candidate commit; no partial stage-valid writes into project.
- [ ] GREEN test fake records operation vector. Request Nest yields only Nest; Sort/PreviewGcode counts0. Preserve raw request snapshot equality after fake failure. Commit protocol/fake tests.

## S2. Adapter over existing part engine

**Modify:** `src/pipeline/CamExecutor.cpp`, `PipelineRunner.h/.cpp`; **Test:** test_cam_executor.cpp + existing test_pipeline.cpp. New `EngineCapabilities.h` states supported profile/tool/normal/arc producer capabilities truthfully.

- [ ] RED `PartPreparation.DoesNotApplyCraftDefaults`, `CraftBuildStartsFromRawCache`, `UnsupportedProfileDoesNotMutate`, `StageFailureDoesNotBecomeValid`.
- [ ] Extract bounded stage calls from PipelineRunner using existing execute outputs; on failure propagate errorMessage and do not set valid. PreparePart handles recognized/parametric source → Recognition/Unwrap/raw paths required for that action only; no Compensation/Ordering/Kinematics/PostProcess. Runtime workset source materialization must not refer to an untrusted original absolute path after Open.
- [ ] ApplyCraft rebuilds from canonical raw cache + complete current per-contour intent; existing CompensationStage currently combines kerf+lead, so adapter must explicitly disable absent lead/kerf, resolve selected/current part intent per feature, preserve non-target contours and avoid applying offset twice. `featureOverrides` current code is not consumed by stages; connect override resolution deliberately rather than assuming map presence is functionality.
- [ ] Proposed bounded execute form (actual calls already exist, dependency injection wraps them):

```cpp
auto candidate = workset; // isolated per-request workset
auto out = compensation.execute(rawPaths, selectedFeatures,
                                resolvedParams, candidate.profile, curveOps);
if (!out.success)
    return Result<CamOutcome,CamFailure>::err({"CompensationFailed", out.errorMessage});
candidate.toolpaths = std::move(out.compensatedPaths);
// Publish candidate/cache only after all target contours succeed and input stamp matches.
```

- [ ] Existing ProfileType supports Round/Rectangular/Square only; Ellipse/Stadium/end recipes retained by model but unsupported engine requests return explicit capability error. Starting Point/Microjoint intent can persist; do not fake geometric application until corresponding engine work verified. UI capability binding follows Q3; these are incomplete engine features, not completed parity.
- [ ] GREEN fake stage failure + real supported Circle/DXF/STEP regression tests where SDK available. Keep old full pipeline tests called explicitly as internal preview/test; do not rename them to prove no-auto semantics.

## S3. Nest/result paths/order

**Create:** `src/pipeline/NestPlanner.h/.cpp`, `ResultPathBuilder.h/.cpp`, `tests/test_nest_planner.cpp`, `test_result_paths.cpp`. **Modify:** pipeline/tests CMake.

- [ ] RED `NestPlanner.AtomicInsufficientStock`, `SameProfileOnly`, `LockedOverDemand`, `GapAndTail`, `ResultPaths.OffsetAppliedOnce`, `Sort.KeepsContourIdentity`.
- [ ] Implement `planNest(const CamProject&,const NestConfig&,const set<string>& checked) -> Result<vector<StockResult>,CamFailure>` as deterministic same-profile zero-rotation1D planner. Precheck D5 locked rows; allocate residual checked/all demand, respect finite stock availability/repeats/gap/tail; construct full candidate before replacement. Unsupported common-line/rotation strategies error, no pretend optimizer.
- [ ] Group full identical patterns as repeats, partial remainder separate row; assigned pieces count placements×repeats; zero remaining demand adds no new row. ID allocator reserves IDs in candidate, only commit allocator advance on success. Use D2 validation again on completed candidate.
- [ ] `buildResultPaths(partCaches,result) -> Result<ResultArtifacts,CamFailure>` maps `(placementId,partId,epoch,contourId)` to part-local ordered paths; validates captured stamps/freshness. Geometry is not reordered by displayed ordinal. Job keeps local paths+placements; preview sampling applies offset once. Add test with part path x0/100, placement102 → preview102/202, not204/304.
- [ ] Manual Sort validates unique picks then appends untouched refs in natural order; Cancel drops draft only. Y/Face invoke explicit strategy adapter; until real strategy implemented, capability error rather than calling existing travel optimizer and labeling it Face. Nest natural traversal remains usable order without silently invoking Sort optimization.
- [ ] GREEN test B04 fixture demand3/result counts1+2, span202/remnant5798, locked retained UID stable and new unlocked UID different. Test manual order4→1→2→3 and unchanged offsets. Commit planner/path tests.

## S4. Preview boundary, signatures and late completion

**Modify:** CamExecutor/PipelineRunner, tests/test_cam_executor.cpp/test_pipeline.cpp; integration through Q1 later.

- [ ] RED `CamBoundary.ExportNeverRunsKinematics`, `PreviewDoesNotChangeCamArtifacts`, `WorkerToken.GenerationPreventsABA`, `FailedStageRetainsOldPaths`.
- [ ] Put legacy full rebuild behind `PreviewGcode` adapter. It operates on a copy of ready CAM state and local MachineConfig; output goes to preview cache only. Primary job paths/schema must not contain machine axes, absolute standoff, M-code or G-code. Ordering uses stock/process intent context, not UI hidden machine settings as implicit export precondition.
- [ ] Engine signature records build/schema capabilities used to produce cache; Open validates stamps/signature before marking artifact fresh. Artifact cache updates are derived-state changes; only explicit content changes bump DocumentState once. Raw/Craft/Nest/order validity remain separate.
- [ ] GREEN fake executor invocation counts and old explicit preview tests. No shared mutable TubeDocument pointer into QThread after Q1. One core+CAM suite at milestone, no machine connection/run.
- [ ] Checkpoint M2 and list unresolved capability gates (normal/arc, Ellipse/Stadium, real advanced Craft/Sort). Mark implemented command orchestration separately from geometry correctness; next I1.
