# Multi-part Document Model Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: `executing-plans`, inline only. No delegation unless user explicitly requests it.

**Goal:** tạo model authoring/headless với stable IDs, transactional commands, dirty/stale độc lập và Nest allocation invariants.

**Architecture:** CamProject chứa part library/results; TubeDocument cũ là per-part runtime workset. Pure commands trả candidate hoặc error, controller commit một lần; WorkspaceState và DocumentState đứng ngoài serialized content.

**Tech Stack:** C++20, existing ltc::Result, GoogleTest/core target, no Qt/OCCT/JSON.

---

Depends on G0 của [master](../2026-11-10-qt-cam-workflow.md) và [spec](../../spec-qt-cam-workflow-integration.md). All checkboxes are future implementation work. Exact signatures below are proposed project APIs, not existing functions.

**R1 dependency:** [Settings/Layers V1 review](../../plan-tubekit-settings-layers-v1.md) phải chốt catalogue/contour assignment/default/revision semantics trước khi finalize phần layer của D1/D2/D4. Current `layers` table dưới đây chỉ là catalogue proposal; chưa xác định đầy đủ assignment. Bổ sung concrete implementation/test tasks từ R1 handoff trước execution; không suy B07 active view layer thành process assignment approval.

## D1. Domain records và IDs

R02 is now approved. Concrete SL-01…SL-04 model/validation/revision/assignment tasks and test cases are traced in [05 R02 workspace plan](05-r02-workspace-fidelity.md#task4-contract-trace--concrete-follow-on-tasks). The catalogue-only proposal below must be extended by that trace before layer implementation; source contract bytes remain historical/pinned. Shell slice Q-SHELL-01 runs first and does not accept model behavior.

**Create:** `src/core/cam_ids.h`, `source_definition.h`, `craft_intent.h`, `cam_project.h`, `workspace_state.h`; `tests/test_cam_project.cpp`. **Modify:** `tests/CMakeLists.txt` thêm `workflow_tests`, link core+GTest, `gtest_discover_tests(workflow_tests)`; không link Qt/geometry.

- [ ] Write RED tests `CamProject.IdentityDoesNotDependOnLibraryOrder`, `ContourRef.SameLocalIdInTwoPartsIsDistinct`, `ProfileRecipe.UnsupportedEngineShapeStillRoundTripsAsRecipe`.
- [ ] Build `workflow_tests` with windows-core-debug; run `out/build/windows-core/bin/Debug/workflow_tests.exe --gtest_filter=CamProject.*:ContourRef.*:ProfileRecipe.*`. Expected initially missing-header/API failure; record before implementation.
- [ ] Define ID types as strings with distinct domain wrappers or equivalent explicit fields; equality/ordering exact, no ordinal/row-index identity. Persist allocator next-values; reject reused IDs during validation. Example required contour reference type:

```cpp
struct ContourRef {
    std::string partId;
    std::uint64_t topologyEpoch = 1;
    std::string localId;
    auto operator<=>(const ContourRef&) const = default;
};
struct ResultContourRef {
    std::string placementId;
    ContourRef contour;
    auto operator<=>(const ResultContourRef&) const = default;
};
```

- [ ] Implement model fields from spec with these exact responsibilities:

| File/type | Complete field groups |
| --- | --- |
| source_definition.h / ProfileDefinition | kind enum Circle/Square/Rectangle/Ellipse/Stadium; diameter/width/height/cornerRadius/majorAxis/minorAxis/wallThickness/length mm; per-end axis X/Z + angle deg; section-steel lead settings; validate using B02/B07 contract ranges |
| SourceDefinition | enum Parametric/STEP/DXF; profile/end recipe + holes for Parametric; assetId/hash/import options axis/hole/marking/profile-section for imports; original filename as provenance |
| SourceAsset | assetId, media STEP/DXF, SHA256, raw bytes; no original absolute-path requirement and no shapeHandle |
| craft_intent.h / ContourCraftIntent | optional manual/batch start settings (location/accuracy/cutoff angle/priority/avoidance); independent in/out lead types/length/angle/radius/position rules; Compensation style+offset; manual joint locations/width + batch count-or-interval/width/move-start/path-length filters. Values are typed structs/enums, scope/filter resolved at Apply; no JSON value in core |
| PartDefinition | id/name/profile/source/demand0..9999; geometryRevision/craftRevision/topologyEpoch; contour inventory (ID, cutoff/hole/engrave kind, trajectory length if established); per-contour intent map |
| StockResult | id/profileKey/stockLength/gap/reservedTail/repeats/locked; placements; captured per-part stamps; committed order; sort strategy/config; validity reasons |
| Placement | id/partId/offsetXmm/rotationDeg; reference to part, not a copied second authoritative part |
| CamProject | id/info, ordered parts/results, assets, layers(id/color/intent/optional suggestions), lastNestConfig, next ID values, optional resumeContext |
| WorkspaceState | current context variant PartId/ResultId/none; checked part/result ID sets; selected ContourRefs; view prefs; staged dialog/manual order/playback; never authoritative copies of parts/results |

- [ ] Add `operator==` for value records needed in state/round-trip assertions; numeric geometry comparisons in tests use tol::distance or EXPECT_NEAR, not exact double expectations.
- [ ] GREEN tests: row reorder does not alter IDs; same local c1 in p1/p2 not equal; profile-kind serialization is not forced into existing ProfileType. Commit focused model/test files when Git is available.

Required minimal identity regression (complete test body after headers exist):

```cpp
TEST(ContourRef, SameLocalIdInTwoPartsIsDistinct) {
    const ltc::ContourRef a{"p1", 1, "c1"};
    const ltc::ContourRef b{"p2", 1, "c1"};
    EXPECT_NE(a, b);
    EXPECT_EQ(a, (ltc::ContourRef{"p1", 1, "c1"}));
    EXPECT_NE(a, (ltc::ContourRef{"p1", 2, "c1"}));
}
```

## D2. Validation và allocation arithmetic

**Create:** `src/core/project_validation.h/.cpp`, `tests/test_project_commands.cpp`, `tests/workflow_fixture.h`. **Modify:** core/tests CMake sources.

- [ ] RED `ProjectValidation.DuplicateIds`, `DanglingPartOrContour`, `NonFiniteDimensions`, `DemandRange`, `InvalidOrderPermutation`, `RepeatOverflow`, `StockGapTailAccounting`.
- [ ] Define `ValidationError {code,path,message}`; `validateProject(const CamProject&) -> vector<ValidationError>` validates all records/references/count ranges, finite dimensions/offsets/angles, profile consistency and order permutation. Empty project is valid; empty result permits empty order; nonempty result requires each enabled placed contour exactly once.
- [ ] Implement checked64-bit allocation counts: placements count by part×repeats; reject product/sum overflow before subtraction. Do not clamp negative unplaced to hide over-demand. IDs/counts are integer/string semantics; geometric fit comparisons use tol::distance.
- [ ] Separate structural project validation from operation eligibility: stale results may retain old allocation/stamps after demand/Craft edits, including locked1 with demand0. Such a project remains Save/Open-valid with stale reason. Reject over-demand/current-stamp mismatch only when Nest eligibility/production job validation demands freshness; do not make a demand edit or stale-project Save impossible.
- [ ] Implement helpers in project_validation.h/.cpp, with definitions:

```cpp
double usedSpanMm(const std::vector<double>& lengths, double gapMm) {
    if (lengths.empty()) return 0.0;
    return std::accumulate(lengths.begin(), lengths.end(), 0.0)
         + static_cast<double>(lengths.size() - 1) * gapMm;
}
// Validation precedes this helper; caller rejects non-finite/negative values.
```

- [ ] Add fixture builder `makeCircleFixture()` in tests/workflow_fixture.h: project"job1", part"p1" CircleD100/t2/L100/demand3, topologyEpoch1/c1+c2; result"r1" stock6000/repeats1/locked/one placement"v1" at0; result"r2" stock6000/repeats1/unlocked/placements"v2" at0 and"v3" at102; gap2/tail0, captured stamps equal current part, natural order per placement then c1/c2. All stamps/IDs explicit; no source parser/GUI dependencies.
- [ ] GREEN tests assert usedSpan202, remnant5798, utilization100×202/6000≈3.3666667; tail1000 reduces usable capacity but does not increase usedSpan. Large repeats cannot wrap count. Commit validator/fixtures/tests.

## D3. Independent unsaved marker

**Create:** `src/core/document_state.h/.cpp`, `tests/test_document_state.cpp`. **Modify:** core/tests CMake.

- [ ] RED `DocumentState.GenerateDoesNotSave`, `ExportDoesNotSave`, `SaveFailureKeepsDirty`, `SaveOlderRevisionDoesNotCleanNewerEdit`, `OpenGenerationRejectsOldCompletion`.
- [ ] Implement this state contract (header includes cstdint; generation is runtime-only, supplied/incremented by controller):

```cpp
struct DocumentState {
    std::uint64_t generation = 1;
    std::uint64_t contentRevision = 0;
    std::uint64_t savedRevision = 0;
    bool dirty() const { return contentRevision != savedRevision; }
    void committedEdit() { ++contentRevision; }
    void saved(std::uint64_t writtenRevision) { savedRevision = writtenRevision; }
    void replacedClean() {
        ++generation;
        contentRevision = 0;
        savedRevision = 0;
    }
};
```

- [ ] Guard overflow: content/generation counters must not wrap to a reused token; return controller error before commit at max uint64. A Save callback only calls saved if generation still matches captured generation; saved(writtenRevision) does not force clean if newer edits exist.
- [ ] GREEN representative test:

```cpp
TEST(DocumentState, SaveOlderRevisionDoesNotCleanNewerEdit) {
    ltc::DocumentState s;
    s.committedEdit();
    const auto written = s.contentRevision;
    s.committedEdit();
    s.saved(written);
    EXPECT_TRUE(s.dirty());
    s.saved(s.contentRevision);
    EXPECT_FALSE(s.dirty());
}
```

- [ ] Keep PipelineState unchanged here; do not name unsaved marker firstDirtyStage. Commit only when state tests green.

## D4. Pure editing commands và invalidation

**Create:** `src/core/project_commands.h/.cpp`; expand `test_project_commands.cpp` and `test_document_state.cpp`.

- [ ] RED `ProjectCommands.DemandStalesResults`, `CraftAffectsOnlyChosenContours`, `CancelLeavesValueEqual`, `TopologyEpochBreaksOldReferences`, `NaturalOrderIdentitySurvivesSort`.
- [ ] Define `CommandError {code,message}` and `using ProjectChange=Result<CamProject,CommandError>`. Pure APIs: `setDemand(project,partId,int)`, `applyCraft(project,partId,contourIds,intent)`, `appendPart(project,definition)`, `replaceOrder(project,resultId,vector<ResultContourRef>)`, `editPlacement(project,resultId,placementId,edit)`. No API mutates WorkspaceState or dirty marker; caller calls committedEdit exactly once if candidate differs.
- [ ] Validate before candidate copy/commit: demand integer0..9999; unknown/duplicate contour IDs or zero filtered matches error; Craft offset finite≥0; source/topology ownership exact; part append unique IDs. Cancel never calls a command. Set same value returns equal project and controller must not bump revision.
- [ ] Demand bump demand stamp and conservative B07 Nest stale; Craft bump part Craft revision once and mark result references stale; geometry edit bump geometry+epoch and invalidate old intent/order binding. Keep demand/placements unchanged on Craft. Order replacement validates exact permutation and does not reorder placement geometry.
- [ ] GREEN test using D2 fixture:

```cpp
TEST(ProjectCommands, DemandStalesResults) {
    const auto original = makeCircleFixture();
    auto changed = ltc::setDemand(original, "p1", 2);
    ASSERT_TRUE(changed.isOk());
    EXPECT_EQ(original.parts.front().demand, 3u);
    EXPECT_EQ(changed.value().parts.front().demand, 2u);
    EXPECT_FALSE(changed.value().results.at(1).validityReasons.empty());
    EXPECT_EQ(changed.value().results.at(1).placements,
              original.results.at(1).placements);
}
```

- [ ] Commit command/invalidation tests; no widget writes or PipelineRunner edits in this task.

## D5. Atomic locked-result rebuild policy

**Modify:** project_validation/project_commands; **Test:** test_project_commands.cpp.

- [ ] RED `NestEligibility.LockedOverDemand`, `LockedOldCraft`, `LockedOutsideCheckedScope`, `AllUnlockedReplaced`, `ManualEditLockedRemainsAllowed`.
- [ ] Define `validateLockedAllocation(project) -> vector<ValidationError>` and `replaceUnlockedResults(project,proposedResults) -> ProjectChange`. Validate retained locked stamps/allocation against **all** demand first, then candidate new results+locked rows; insufficiency/error returns no project candidate. Remove all unlocked old rows, including manual/outside checked scope, only on successful candidate commit.
- [ ] No implicit unlock/rebuild or hidden max(0). Demand0 vs locked1 produces LockedOverDemand and leaves bytes/value unchanged. Locked flag affects Auto replacement, not blanket manual edit; manual edit checks fit/current freshness and invalidates order/preview as defined.
- [ ] GREEN counts and no-mutation assertions for all five cases; run workflow_tests + existing core_tests. Check entire windows-core CTest once at milestone; new failures attributable to other modules need diagnosis before widening scope.
- [ ] Checkpoint M1: exact changed files/tests/report, current engineering design status, next S1. Stop after coherent checkpoint if execution scope only covered M1; do not infer permission to broaden beyond the approved implementation plan.
