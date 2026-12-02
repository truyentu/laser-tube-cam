# LTCP Persistence and Exchange Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: `executing-plans`, inline only; no subagents.

**Goal:** đọc/ghi validated `.ltcp` project có thể phục hồi authoring và job machine-neutral đúng scope, với failure recovery giữ nguyên file/document cũ.

**Architecture:** nlohmann codecs/DTO validation trong io→core, inject asset digest và atomic file store; Qt adapters riêng. `kind` phân biệt project/job; không deserialize runtime TubeDocument/shapeHandle.

**Tech Stack:** C++20, nlohmann/json3.12.0, GoogleTest; Qt6.8 QSaveFile/QCryptographicHash adapter ở Q5.

---

Depends M1, input-stamp/path contract M2 và **G0 review mới** của [spec](../../spec-qt-cam-workflow-integration.md). Schema draft cũ1.0 không bị silently overwrite. Code blocks là proposed API/test implementation contract, chưa được compile trong planning task.

**R1 dependency:** [Settings/Layers V1 handoff](../../plan-tubekit-settings-layers-v1.md) bổ sung LayerId/per-contour assignment/default/units/revision và dangling-layer validation/round-trip trước khi chốt I2–I4 schema. Catalogue `layers` đơn lẻ không đủ. [Roadmap](../../ROADMAP-tubekit-cam-delivery.md) không đóng G0 hoặc ADR-002 normal/arc gate cho production exchange.

## I1. Offline-pinned dependency và I/O boundary

Approved R02 catalogue/ContourRef/LayerId/optional-unit/dangling-reference and atomic round-trip tasks are traced in [05 R02 workspace plan](05-r02-workspace-fidelity.md#task4-contract-trace--concrete-follow-on-tasks). This satisfies the design prerequisite only; G0/version/assets/normal/arc gates remain separate. HTML in-tab snapshots and shell review fixture do not establish disk persistence acceptance.

**Create:** `cmake/FindProjectJson.cmake`, `src/io/CMakeLists.txt`, `LtcpFormat.h`, `IAtomicFileStore.h`, `Base64.h/.cpp`, `tests/test_ltcp.cpp`. **Modify:** root CMake add src/io before UI/tests; tests CMake add `io_tests` linked ltc_io+GTest only. Master file map phải bổ sung Base64 helper.

- [ ] Check locally installed nlohmann package first. If absent, acquire exactly3.12.0 source/header+license only through authorized dependency route, record artifact SHA256 and origin; do not add unpinned configure-time download. No install/download in this planning phase.
- [ ] Add interface target dependency via `find_package(nlohmann_json 3.12.0 EXACT CONFIG QUIET)` or explicit supplied source path using `add_subdirectory`; if neither available, fail configure with a useful dependency path message. `ltc_io` PRIVATE-links nlohmann, PUBLIC-links core; installed public headers have no nlohmann/Qt includes. [Official target/integration](https://github.com/nlohmann/json/blob/v3.12.0/README.md#cmake).
- [ ] RED `Ltcp.VersionAndKind`, `EmptyProjectValidEmptyJobInvalid`, `Base64.CanonicalAndRejectsInvalidPadding`; first build fails missing codec.
- [ ] Declare common interfaces:

```cpp
enum class LtcpKind { CamProject, CamJob };
struct IoError { std::string code, path, message; };
struct WriteReceipt { std::uint64_t bytes; };
struct ReadLimits {
    std::size_t maxFileBytes = 128u*1024u*1024u;
    std::size_t maxDecodedAssetBytes = 32u*1024u*1024u;
    std::size_t maxParts = 4096, maxPlacements = 100000, maxPoints = 1000000;
    std::size_t maxAggregateAssetBytes = 64u*1024u*1024u;
    std::size_t maxNestingDepth = 64;
};
class IAtomicFileStore {
public:
    virtual ~IAtomicFileStore() = default;
    virtual Result<WriteReceipt,IoError> replace(std::string_view utf8Path,
                                               std::string_view bytes) = 0;
};
class IAssetDigest {
public:
    virtual ~IAssetDigest() = default;
    virtual std::string sha256(std::span<const std::uint8_t>) const = 0;
};
```

- [ ] Base64 encode/decode pure bytes with checked output size before allocation, canonical padding, no whitespace/URL alphabet acceptance unless schema explicitly permits; decoding checks aggregate assets too. Digest is injected so reader reusable headless/Machine without Qt. Headless fixtures use precomputed known digests; Q5 tests real SHA256 adapter against known golden values.
- [ ] GREEN io_tests builds/runs under windows-core without Qt SDK/OCCT and does not transitively link geometry. Record dependency version/hash/license; commit only relevant dependency/CMake/io/tests.

## I2. Strict envelope/semantic validation

**Create:** `src/io/LtcpValidation.h/.cpp`; **Modify:** LtcpFormat, Base64 and test_ltcp; **Create fixtures:** `tests/fixtures/ltcp/empty-project-v2.json`, `two-results-project-v2.json`, `current-job-v2.json` after schema accepted.

- [ ] RED `Ltcp.BadVersion`, `WrongKind`, `DuplicateJsonKey`, `DuplicateId`, `DanglingContourRef`, `OrderNotPermutation`, `NonFiniteOverflow`, `WrongNumericType`, `LimitsBeforeAllocation`, `UnitsMismatch`.
- [ ] Validate byte size and parser depth/duplicate keys during parsing before full DOM expansion. nlohmann default behavior is not sufficient for duplicate-key rejection: use parser event/SAX guard and **error/throw**, not callback false that could drop a duplicate silently. Reject malformed UTF-8 and trailing content; catch parse/type/out-of-range errors into IoError with path.
- [ ] Version2.0 only initially; both kinds explicit; exact units from spec. No int/bool/string coercion for quantity/repeats, no unknown point type treated as Cut. Empty project valid; job requires nonempty selected results with valid references/order/stamps/paths.
- [ ] Validate all schema→core invariants D2 before exposing project. Unknown root required fields rejected; optional `extensions` object preserved in io DTO/opaque canonical UTF-8 envelope data for re-save, with no JSON dependency leaked to core. Unknown required capabilities error, not ignore.
- [ ] cam-project accepts structurally valid stale results whose captured stamps/allocation differ from current demand/Craft, retaining that reason; restore must not turn them fresh. cam-job Production rejects the same stale snapshot. Do not call validateLockedAllocation as a blanket project-reader precondition.
- [ ] Add deterministic valid fixtures including same local contour IDs on two parts, locked/full+partial result/repeats, Craft intent, stale result, selected context fallback, asset hashes. Valid golden job is codec/test-only until I4 production gate passes.
- [ ] GREEN tests use each malformed variant of the valid fixture and assert code/path plus original live project unchanged at controller level Q5. Commit validation and fixture files.

## I3. Full authoring project round-trip

**Create:** `src/io/LtcpWriter.h/.cpp`, `LtcpReader.h/.cpp`; **Modify:** LtcpFormat with `ProjectPayload {CamProject project; EnvelopeExtensions extensions;}`. `EnvelopeExtensions` defined here as map<string,string> of validated canonical JSON payloads, retained by ProjectFileCoordinator across Open→Save.

- [ ] RED `LtcpProject.RestoresAllAuthoringState`, `ImportedAssetPortable`, `NoRuntimeHandles`, `MissingAssetRejected`, `UnknownProfileDoesNotDegradeToRound`.
- [ ] API contract:

```cpp
Result<std::string,IoError> encodeProject(const ProjectPayload&, const IAssetDigest&);
Result<ProjectPayload,IoError> decodeProject(std::string_view, const ReadLimits&,
                                           const IAssetDigest&);
```

- [ ] Encode complete M1 source/profile/end/Craft/demand/layers/stocks/results/repeats/locks/order/config/IDs/stale reasons/captured stamps and optional resumeContext. Serialize no current checkbox selection, playback, camera, QObjects/shapeHandle or machinePaths/G-code. Save permits empty/stale project.
- [ ] Embed imported asset bytes base64 with media/hash, verify on both encode/decode via injected digest; path is provenance only. Extracted temporary filename derives validated digest and known media extension, not JSON relative/absolute paths. File I/O asset materialization belongs Qt/source adapter, not codec. Add managed-cache cleanup policy without touching user originals; no deleting persisted project assets on failed load.
- [ ] Restore authoritative state and engine provenance; cache fresh only if signature+input stamp and reference/numeric checks match. Missing caches mark rebuild-needed without auto-processing. If imported source cannot validate/restore, return error before replacing live project; recovery mode is separate explicit choice, not silent success.
- [ ] Required round-trip test shape:

```cpp
TEST(LtcpProject, RestoresAllAuthoringState) {
    const auto input = makePortableProjectPayload();
    const GoldenAssetDigest digest;
    auto bytes = ltc::encodeProject(input, digest);
    ASSERT_TRUE(bytes.isOk());
    auto output = ltc::decodeProject(bytes.value(), ltc::ReadLimits{}, digest);
    ASSERT_TRUE(output.isOk());
    EXPECT_EQ(output.value().project, input.project);
    EXPECT_EQ(output.value().extensions, input.extensions);
}
```

`makePortableProjectPayload` is defined in test_ltcp.cpp from D2 fixture, adds one Parametric and one imported asset with precomputed bytes/digest; `GoldenAssetDigest` maps exactly those fixture bytes to known SHA256 and errors on unknown inputs. It tests codec use of digest, not crypto implementation. Floating cached path values compare with tolerance separately if codec precision policy changes.

- [ ] GREEN full-field equality plus inspect JSON absence of shapeHandle/machinePaths/gcode; restart-style decode into a newly constructed project/store. Commit codecs/project tests; this proves authoring persistence, not Machine acceptance.

## I4. Exact-scope exchange job codec and production gate

**Modify:** LtcpFormat/Writer/Reader/Validation; ResultPathBuilder; **Test:** test_ltcp.cpp/test_result_paths.cpp. **Create:** `docs/spec-ltcp-v2.md` from accepted G0, retaining draft1.0 history.

- [ ] RED `LtcpJob.CurrentVersusChecked`, `AllExactCounts`, `StaleOrEmptyRejectedBeforeWrite`, `OffsetNotAppliedTwice`, `NoMachineCoordinates`, `ProjectKindRejectedByJobReader`, `MissingGeometryCapabilityBlocksProduction`.
- [ ] Define `ExportScope {Current,Checked,All}`, `ExportSelection {scope,currentResultId,checkedResultIds}`, `JobPayload` (project provenance, referenced part profile/layer/Craft stamps, part-local paths, selected stocks/placements/repeats/per-result order). `buildJobPayload(project,artifacts,selection)` is read-only; current ignores checked set, checked ignores current; reject no-current/no-checked/empty/stale/missing part paths before encoding/store call.
- [ ] Define `encodeJob(JobPayload,ValidationProfile)` / `decodeJob(bytes,limits,ValidationProfile)`, profiles `CodecFixture` and `Production`. Fixture profile restricted to tests/internal inspection and clearly experimental; primary UI always Production. Consumer must request/validate capabilities, never assume optional normal/arc missing is acceptable.
- [ ] **G4 producer dependency:** current CLPoint/Contour2D are sampled points with no normal/arc fields. Before Production can pass, finalize A2/A4 representation and physical frames/units in a new schema decision, implement producers and lossless conversion tests. Do not invent arc centers in mixed(mm,deg) coordinates or fake normals. Required tests: arc direction/sweep/seam-crossing preservation, normal frame/normalization, no loss flattening. If not yet implemented, Production validator returns RequiredCapabilityMissing; no real primary job export enabled.
- [ ] Schema test fixtures can validate basic x/a/Craft/layer/reference/repeat boundary while G4 is closed; their PASS is explicitly not a production .ltcp acceptance claim. Draft schema revision must precede implementing fields for normal/arc, no unreviewed field inference from old illustrative JSON.
- [ ] GREEN scope counts and stable references; no G-code, machine axes, absolute Z or runtime handles in exchange. Offset applied once in consumer test. Commit exchange boundary/gates/tests; record G4 status honestly.

## I5. Store failure contract and file-open transaction

**Modify:** IAtomicFileStore (no Qt implementation here), tests/test_ltcp.cpp; controller integration Q5.

- [ ] RED `AtomicStore.OpenFailure`, `ShortWrite`, `CommitFailure`, `OldBytesPreserved`, `ExportDoesNotMarkSaved`, `OpenFailurePreservesProject` using fake store and coordinator stubs.
- [ ] Fake store first writes temporary bytes; replaces `publishedBytes` only when all steps succeed. Inject failures separately. `saveProject` captures generation/revision, builds+validates bytes before store; only success+matching token sets saved marker/path. Job export never updates marker/path. Codec failure must not invoke store.
- [ ] File read via bounded byte loader into decodeProject/decodeJob; parse/validate and required asset checks complete before controller replace. Dirty New/Open/Close pending-flow behavior implemented Q5; failure/Cancel clears pending intent and leaves project exactly equal.
- [ ] GREEN headless io_tests + project workflow tests. Record M3 checkpoint: version/kind decision, dependency pin, tested fixture identities, asset/atomic limits, and G4 open/closed state. Next Q1, not automatic machine delivery.
