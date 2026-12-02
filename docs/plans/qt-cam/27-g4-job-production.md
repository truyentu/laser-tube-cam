# G4 Machine-neutral CAM Job Implementation Plan — Plan27

> **For agentic workers:** REQUIRED SUB-SKILL: dùng `executing-plans` inline,
> TDD cho thay đổi engine/codec/transactions. Không agents, worktrees, commits,
> xóa dữ liệu hoặc sửa approved/prepared packages. Checkpoint từng milestone.

**Goal:** sinh và xuất validated machine-neutral `cam-job` từ đường CAM thật,
giữ normal/arc/source/layer/Craft/order/placements/repeats và chứng minh consumer
áp transform đúng một lần, trên chính Qt project hiện tại.

**Architecture:** typed chart-path/normal model trong core cạnh legacy CLPoint;
pure source/Craft producer chạy trên immutable request và chỉ commit candidate
đúng token. Job assembler/consumer headless, strict io codec và atomic store tách
khỏi Qt. Qt giữ Apply Craft và một Export flow; chuẩn bị path là tính toán nội bộ
của operation cần nó, không thêm bước Generate hoặc tự chạy full legacy pipeline.

**Tech Stack:** C++20/MSVC2022, Qt6.8, OCCT7.9 hiện có, GoogleTest,
nlohmann/json3.12.0 đã pin offline, Pillow/GDI và app-owned capture cho QA.

**Latest M5 checkpoint 2026-11-14:** T11–T12 GREEN in supported scope;
G4 engineering VERIFIED / implementation REVIEW_READY. Final R44 hash
`6E1ED6D98838CB7290AC5FB34F19553BF8E3728EF3F4E667FC571CDA0DAF9869`.
[Final results](../../reviews/qt-g4-job/REVIEW.md),
[evidence](../../reviews/qt-g4-job/EVIDENCE.json),
[visual](../../reviews/qt-g4-job/VISUAL-QA.md). User implementation acceptance
PENDING; full-workspace CONTEXT_MISMATCH/native transport and other ledger gaps
remain separate OPEN gates. No new unrelated work is authorized by completion.

**Historical pre-T11 status 2026-11-14:** **G4 TECHNICAL CONTRACT APPROVED / T03–T10 GREEN / M2–M4 GREEN / G4 OPEN**.
T01 audit/planning đã làm; T02 technical approval và freeze digest đã ghi tại
[G4 decision](../../decisions/2026-11-14-qt-g4-job.md). T02 Craft semantics đã đủ
cho T06; UI delta G4-EXPORT-R01-P3 đã prepared, chờ user review trước T11.
T03 core chart-path/surface/validation đã GREEN:32/32 focused CTest và271/271
core_tests; [T03 results](../../reviews/qt-g4-job/T03-RESULTS.md).
T04 source curves/provenance đã GREEN:18/18 focused và373/373 direct tests trên
7 targets (CTest18 và G3 subset14 là overlapping);
[T04 results](../../reviews/qt-g4-job/T04-RESULTS.md).
T05 raw chart paths/normals đã GREEN:28/28 focused CTest và411/411 direct tests
trên9 targets (overlapping); [T05 results](../../reviews/qt-g4-job/T05-RESULTS.md).
T02 Craft semantics đã chốt từ B03/manual + engineering contract; T06 GREEN:
40/40 focused CTest và460/460 direct tests trên10 targets (overlapping);
[T06 results](../../reviews/qt-g4-job/T06-RESULTS.md).
T07/M2 GREEN:239/239 direct + CTest19/19 overlap;
[results](../../reviews/qt-g4-job/T07-RESULTS.md).
T08/M3 GREEN:284/284 core +106/106 geometry, CTest14/14 overlap;
[results](../../reviews/qt-g4-job/T08-RESULTS.md).
T09 GREEN:453/453 direct tests (core307/geometry108/persistence38), CTest67/67
overlap; [results](../../reviews/qt-g4-job/T09-RESULTS.md).
T10/M4 GREEN:328/328 direct tests (core318/atomic10), CTest21/21 overlap;
[results](../../reviews/qt-g4-job/T10-RESULTS.md).
T02 UI-DELTA APPROVED/FROZEN: [exact P3](../../drafts/qt-g4-export/review/G4-EXPORT-R01-P3/REVIEW.html).
User approved nine states/five contracts; T11 Qt binding in progress, then T12 final QA.
Approval không thay producer/desktop acceptance.

Authority: [G4 contract](../../reviews/qt-g4-job/G4-DRAFT.md),
[preflight + hashes](../../reviews/qt-g4-job/PREFLIGHT.md),
[G0 decision](../../decisions/2026-11-13-qt-r5-g0-persistence.md),
[Plan25](25-r5-g0-persistence.md), [Plan26](26-g3-runtime-reconstruction.md),
[ADR-002/003](../../DECISIONS.md), [spec](../../spec-qt-cam-workflow-integration.md),
[registry](../../APPROVALS.md), [UI fidelity](../../ui-inspire/UI-FIDELITY.md).

## Phạm vi và điều kiện hoàn thành

Mốc đầu vào là R43 G3 supported-runtime CLOSED, SHA256
`C1E1F865BD8F7CBED82D6654AC689AA9B251D8A5A7C653A1D9EFE7CA0ACAD320`.
422/422 CTest,54/54 helpers,11/11 baseline là evidence lịch sử G3, không phải G4.
Không mở lại G3 chỉ vì viết plan; code G4 mới phải regression dependency bị tác động.

Required geometry/Craft/process matrix nằm trong contract section4. Mọi dòng
REQUIRED phải có real producer + tests; nếu thiếu, milestone ghi PARTIAL và G4
OPEN. Không lấy codec vocabulary hoặc UI intent để thay bằng engine acceptance.
Supported G4 không tự đóng arbitrary CAD/advanced authoring/geometric Nest/
Y-Face Sort/timed simulation/Reports pricing/output hoặc full-workspace parity.
Không có G-code, machine axes, kinematics, LinuxCNC hoặc hardware connection.

| Milestone | Tasks | Kết quả người dùng nhận được | Exit gate |
| --- | --- | --- | --- |
| M1 — Contract | T01–T02 | Ma trận có/thiếu, nghĩa normal/arc/frame/units/power và schema rõ | G4 technical decision thật; UI delta được map, fence còn nguyên |
| M2 — Source/Craft paths | T03–T07 | Producer sinh path thật cho required matrix, giữ qualified identity | Geometry/Craft numeric oracles + immutable worker/late-result tests GREEN |
| M3 — Result consumer | T08 | Job lấy đúng Results/order/placements/repeats/layers | Actual consumer chứng minh transform-once, stale/bounds/identity guards |
| M4 — Codec/output | T09–T10 | Round-trip strict cam-job và atomic export giữ file/document khi fail | Normals/arcs/provenance không mất; limits/negative fixtures/atomic tests GREEN |
| M5 — Qt/final QA | T11–T12 | Apply Craft→Nest/Sort→Export Current/Checked/All trên binary cuối | Đúng UI scope, final-binary workflow/visual/tests/hash/process evidence; G4 review-ready |

Luồng phụ thuộc: **T01→T02→T03→T04→T05→T06→T07→T08→T09→T10→T11→T12**.
Chỉ release capability trong T11 sau khi M2–M4 GREEN; không dùng caller boolean.
G4 review-ready khác user acceptance; full R5 chỉ được đánh giá lại theo từng gate.

## File map và boundaries

Tên mới dưới đây là **PROPOSED**, chưa tồn tại/chưa compile ở thời điểm planning.
Giữ new files theo naming/size rules; tách test theo trách nhiệm, không tạo một
test file >400 dòng. Không refactor unrelated legacy files lớn.

| File mới | Trách nhiệm |
| --- | --- |
| `src/core/cam_path.h` | Value types: chart nodes/line/arc/normal/provenance/error/cache stamp |
| `src/core/cam_surface.h/.cpp` | Pure profile/chart→XYZ/normal evaluator; không OCCT |
| `src/core/cam_path_validation.h/.cpp` | Finite/geometry/face/normal/segment invariants |
| `src/core/cam_job.h` | Value-only job sources/layers/results/qualified paths; không machine fields |
| `src/core/cam_job_assembly.h/.cpp` | Scope selection, stamp/capability/identity validation và detached assembly |
| `src/core/cam_job_consumer.h/.cpp` | Reference evaluation, placements/repeats/stock bounds; transform một lần |
| `src/toolpath/CamPathProducer.h/.cpp` | Raw curves→typed surface path, bounded sampling, provenance |
| `src/compensation/CamCraftProducer.h/.cpp` | Áp accepted Craft lên typed curves, không dùng absent-intent defaults |
| `src/pipeline/CamGeneration.h/.cpp` | Value request/candidate/error, explicit CAM-only stage orchestration |
| `src/ui/CamGenerationFlow.cpp` | Controller snapshot/cache/token/commit integration, không live worker mutation |
| `src/io/CamJobCodec.h/.cpp` | Job1 schema read/write, không change project2 payload |
| `src/io/CamJobValidation.cpp` | Full semantic job validation và capability dispatch |
| `src/io/JobFile.h/.cpp` | Validated job encode/read + atomic export, không Save acknowledgment |
| `src/ui/JobExportFlow.cpp` | One staged export candidate, destination/cancel/receipt integration |
| `tests/g4_path_fixtures.h` | Small deterministic typed-path fixtures, dùng chung headless tests |
| `tests/test_cam_surface.cpp`, `tests/test_cam_path.cpp` | Profile/normal/line/arc invariants |
| `tests/test_cam_curve_provenance.cpp`, `tests/test_cam_path_producer.cpp` | Actual source/curve→path fixtures |
| `tests/test_cam_craft_start.cpp`, `tests/test_cam_craft_geometry.cpp` | Start/lead/offset/microjoint numeric fixtures |
| `tests/test_cam_generation_ui.cpp` | Snapshot/cancel/late candidate/cache dependency tests |
| `tests/test_cam_job_assembly.cpp`, `tests/test_cam_job_consumer.cpp` | Scope/provenance/order/placement/repeat evaluation |
| `tests/test_cam_job_codec.cpp`, `tests/test_cam_job_rejection.cpp` | Strict codec/negative schema fixtures |
| `tests/test_job_file.cpp`, `tests/test_job_export_ui.cpp` | Atomic/export transaction + actual Qt binding |

Existing seams sửa có giới hạn: core/io/toolpath/compensation/pipeline/UI/test
CMake; `IDxfReader.h`, `ContourBuilder.*`, `DxfImportStage.cpp`, source geometry/
recognition/discretization APIs cần giữ curves; `TubeDocument` runtime cache;
`DocumentController.*`, `PipelineWorker.*`, `MainWindow.cpp`,
`dialogs/ResultExportDialog.*`; `job_preview.*`, `LtcpFormat.h`, `LtcpTypes.h`,
`LtcpReader.cpp`, `LtcpWriter.cpp`, `LtcpPreflight.*`. Không serialize runtime cache.

### Lệnh verification dùng trong các task

Chạy PowerShell tại project root. Exact installed tools:

```powershell
$g4Cmake = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$g4Ctest = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe'
& $g4Cmake --build out/build/windows-cam --config Debug --target core_tests
& $g4Ctest --test-dir out/build/windows-cam -C Debug --output-on-failure -R '^CamSurface\.'
```

Mỗi test task: thêm assertion → build → chạy filter và lưu RED thực tế → sửa code
→ build/filter GREEN → chạy affected existing suite. Nếu target/API mới chưa có,
compile failure là RED được ghi đúng loại; sau đó cần runtime negative tests nữa.
Log mới dùng `debug_output/g4-<task>-<red|green>-a01.log`, không ghi đè receipts cũ.
Không ghi expected PASS thành observed PASS trước khi chạy.

## T01 — Preflight/reconcile coverage (M1)

**Files:** `docs/reviews/qt-g4-job/PREFLIGHT.md`, `G4-INPUTS.json`, contract và plan này.

- [x] Đọc authority/status/actual code: normal/arc, mapper, Craft, worker, Results,
  preview/codec/store và Qt routes. Pin R43/R42, selected baseline manifests,
  fixtures/source/decision hashes; ghi gaps theo từng seam, không launch app.
- [x] Phân biệt G3 persistence, editable project codec, experimental job transport,
  detached review và G4 path/consumer acceptance. Không đổi capability runtime.
- [x] Lập required supported matrix, milestones/dependencies, concrete tests và
  final desktop/visual/process conditions. Không có product build/test mới.

**Exit:** inputs tồn tại và digest khớp, mọi missing seam có task owner, không lấy
app state/PID lịch sử làm observation hiện tại. Đã khép planning audit; implementation
preflight đọc lại hash/free disk/process inventory trước T03/build/launch.

## T02 — G4 decision + Craft/UI delta preparation (M1)

**Read:** G4-DRAFT sections2–9; G0 `approval_required`; B03/B06/B07 exact SPEC,
function map, frozen images lấy qua registry; `UI-FIDELITY.md`, desktop guide trước
input. **Create:** `docs/reviews/qt-g4-job/CRAFT-CONTRACT.md`, `UI-DELTA.md`;
chỉ sau lời duyệt: `docs/decisions/2026-11-14-qt-g4-job.md`.

- [x] Chốt chart x/s vs evaluated x/a, normal law/rectangle face/seam, signed arc/
  full-circle rule, explicit units/optional power, required producer matrix, limits.
  User đã duyệt contract theo separate G0 gate ngày2026-11-14; decision pin exact
  contract SHA256, giữ nguyên presented bytes. Không đổi output fence.
- [x] CRAFT-CONTRACT map từng Start/Lead field hiện có tới B03 source và công thức
  engineering cụ thể: angle origin/direction, priority order/tie-break, allowed
  section/hole positions, inward/outward, joint distribution/range/moveStart.
  Với source chưa đủ, đọc manual text+page PNG/app thật trong scope trước T06;
  label OBSERVED/MANUAL/PROPOSED/OPEN. Không biến thiếu nghĩa field thành default.
- [x] UI-DELTA preparation pin baseline ID/state/PNG/hash cho Export form/preview/errors và
  shell; map existing controls→Apply/preview/write/Done/Cancel. Đề xuất thêm
  `Export .ltcp…` sau preview, native destination chooser và receipt. Nếu delta
  vượt target approved no-write, trình exact delta review trước T11, không sửa
  approved package. Không yêu cầu dựng lại toàn shell bằng HTML.
  Prepared G4-EXPORT-R01-P3:9 states/5 contracts;50 browser checks PASS,
  final PNGs inspected; [T02 results](../../reviews/qt-g4-job/T02-UI-RESULTS.md).
- [x] User decision/freeze for G4-EXPORT-R01-P3 before T11. Technical approval
  remains effective; user explicitly approved nine states/five contracts and
  continuing T11–T12. Decision2026-11-14-g4-export-r01-p3.json; registry selects
  new QT-G4-EXPORT-010/G4-EXPORT-R01-P3 baseline. No prior baseline replaced.
- [x] Freeze contract input digests trong decision khi được duyệt; update plan
  pointer. M1 technical gate không cấp approval cho UI delta chưa được review.

**Exit:** không còn ambiguity normal/arc/units/producers để code T03–T10; Craft
semantics phải đủ trước T06, UI delta phải đủ trước T11. Fence R43 vẫn nguyên.

## T03 — Typed chart path, surface evaluator và validation (M2)

**Create:** `cam_path.h`, `cam_surface.*`, `cam_path_validation.*`,
`tests/g4_path_fixtures.h`, `test_cam_surface.cpp`, `test_cam_path.cpp` theo file map.
**Modify:** `src/core/CMakeLists.txt`, `tests/CMakeLists.txt`, `core/tolerances.h`
chỉ nếu cần đặt tên central tolerance mới, không thay tolerance đã có.

- [x] RED `CamSurface.RoundQuarterNormal`, `RectangleFourFacesNonSquare`,
  `SharpCornerNeedsFace`, `CamPath.ArcMajorAndSeam`, `RejectsInvalidNormal`.
  Concrete numeric oracle:

```cpp
// R=25, seam=0, chart=(x=10,s=25*pi/2)
EXPECT_NEAR(value.position.x, 10.0, tol::roundTrip);
EXPECT_NEAR(value.position.y, 0.0, tol::roundTrip);
EXPECT_NEAR(value.position.z, 25.0, tol::roundTrip);
EXPECT_NEAR(value.normal.z, 1.0, tol::parallel);
// Rectangle W=60,H=40: s=15 -> Y=-20,Z=-15,n=-Y.
// At s=60 use Bottom and Right one-sided normals; no face -> typed error.
```

- [x] Implement value types, tagged primitive and pure evaluator entry points:

```cpp
enum class CamPathIssue { InvalidGeometry, UnsupportedProducer, InvalidNormal,
  InvalidArc, MissingPath, StaleInput, InvalidIdentity, LimitExceeded, Cancelled };
struct CamPathError { CamPathIssue code; std::string path, message; };
enum class CamFace { Bottom, Right, Top, Left };
struct ChartPoint { double xMm=0, sMm=0; };
struct SurfaceNode { ChartPoint chart; Vec3 normalLocal; std::optional<CamFace> face; };
struct ChartLine { SurfaceNode start, end; };
struct ChartArc { SurfaceNode start, end; ChartPoint center;
  double radiusMm=0, sweepDeg=0; };
using ChartCurve = std::variant<ChartLine,ChartArc>;
struct SurfaceValue { Vec3 position, normal; double aDeg=0; };
Result<SurfaceValue,CamPathError> evaluateCamSurface(
    const CamProfile &, ChartPoint, std::optional<CamFace>);
Result<bool,CamPathError> validateChartCurve(const CamProfile &, const ChartCurve &);
```

  Dùng công thức contract section2; check positive dimensions/perimeter trước
  divide/mod, finite input trước trig, explicit side tại cạnh sắc. Arc validator
  kiểm start/end distance tới center, end từ signed sweep, normals/law và face
  interval; full circle/major arc/seam không rút về shortest route.
- [x] GREEN build core_tests; chạy CTest regex `'^Cam(Surface|Path)\.'` rồi
  affected math/profile tests. No Qt/OCCT includes/link trong new core/io APIs.

**Exit:** normal/curve space có thể evaluate độc lập, không còn normal giả hoặc
degree/mm circle. Types là contract đã compile, không phải sửa CLPoint rồi bật cờ.

**Observed 2026-11-14:** bootstrap compile RED; stub behavior RED28/30 (2 existing
unsupported-profile rejections already passed); first GREEN30/30. Review added
2 regression tests, both observed RED then GREEN: sub-tolerance rounded feature
must reject, and a tiny positive-radius arc must not bind an endpoint to its center.
Final focused32/32 and full core271/271 PASS (overlapping); current R43 executable
and approved G4 bytes unchanged. No source producer/codec/UI/desktop release.

## T04 — Giữ analytic curves và qualified source provenance (M2)

**Modify:** `src/geometry/api/IDxfReader.h`, `src/import/ContourBuilder.h/.cpp`,
`src/import/DxfImportStage.cpp`, `src/core/tube_document.h`,
`src/geometry/api/ITubeAnalyzer.h`, `src/geometry/occt/OcctTubeAnalyzer.*`,
`src/pipeline/SourceGeometry.*`, portable restore seams khi cần.
**Create:** `tests/test_cam_curve_provenance.cpp`;
`tests/fixtures/ltcp/g4-line-arc-circle.dxf`, `g4-open-engrave.dxf` và digest entries
trong existing fixture SHA256.json. Register `g4_geometry_tests` tại tests CMake.

- [x] RED `CamCurve.DxfArcSurvivesImportAndOpen`, `TransformsCenterAndSweep`,
  `TilingHasQualifiedIdentity`, `StepUsesEmbeddedEdges`, `RejectsMixedSourceContour`.
  Fixture: DXF chart arc center(20,30), R5, start0/end90; scale2 rồi rotate90 tạo
  R10, center(-60,40) trước offset. Circle không thành N unqualified line points.
- [x] Giữ ordered source-curve chain cạnh display samples, gắn qualified
  ContourRef/topology epoch và source entity/edge key. Transform curve và endpoints
  cùng pipeline; preserve orientation; tách tiling instances deterministic theo
  identity đã dùng ở G3, không phát minh row-index identity mới.

```cpp
// CamPathProducer.h (value request chỉ giữ source curves, không live analyzer):
struct CamSourceCurve { ContourRef contour; std::string sourceKey;
  ChartCurve curve; std::optional<double> approximationBoundMm;
  std::optional<std::string> sourceDigest; };
```

  STEP/parametric không có chart analytic curve: trích actual normalized edges
  qua version-verified OCCT API, adaptive sample theo chord/length và mặt tube;
  ghi approximation bound/provenance, không fit analytic arc từ samples. Đọc
  installed OCCT7.9 headers/examples trước sửa API; record names/version trong
  `docs/reviews/qt-g4-job/GEOMETRY-RESEARCH.md`. Imported sourceDigest là SHA256
  accepted embedded bytes; parametric không giả lập CAD asset digest.
- [x] Reconstruct curves từ embedded assets/options khi Open vào temporary
  candidate; không dựa originalFile hoặc serialized shapeHandle. Không thay
  editable project2 schema chỉ để lưu runtime sampled paths.
- [x] GREEN target `g4_geometry_tests`; CTest `'^CamCurve\.'`; affected DXF import/
  contour/unwrap và G3 portable-source tests. Original G3 fixture bytes giữ nguyên.

**Exit:** producer nhận curve/provenance từ actual source; display tessellation
không còn là sole authority cho analytic arc.

**Observed 2026-11-14:** initial12/12 behavior RED→GREEN; review exposed digest
trust and unsupported DXF/bulge/closed-polyline loss, reproduced and fixed.
Final seven-target build exit0,373/373 direct tests and focused CTest18/18 PASS
(overlap); G3 portable-source14 is included in persistence38. STEP independent
intersection/chord oracle and embedded Open edge keys/parameters/bounds pass.
New SourceCurve is a raw-source boundary; T05 still supplies surface-aware
ChartCurve/normal conversion. No project2 schema, Export fence or R43 change.

## T05 — CAM-only raw path producer (M2)

**Create:** `src/toolpath/CamPathProducer.*`, `tests/test_cam_path_producer.cpp`.
**Modify:** toolpath/test CMake, mapper validation ở `OcctSurfaceMapper.*` nếu
shared code còn dùng sai face; giữ actual G3 profile frame.

- [x] RED `CamProducer.RoundCutoffs`, `SharpRectangleFaceSplit`, `ThroughHole`,
  `EmbeddedStepBoundedError`, `DxfArcNotFlattened`, `OpenEngrave`,
  `RejectsUnsupportedProfile`, `NoAbsentCraftDefaults`.
- [x] Implement typed path wrappers và pure input boundary:

```cpp
enum class CamPathRole { Cut, Engrave, LeadIn, LeadOut, MicrojointGap };
struct CamPathSegment { ChartCurve curve; CamPathRole role;
  std::string sourceKey; std::optional<double> approximationBoundMm; };
struct CamContourPath { ContourRef contour; LayerId layerId;
  LayerIntent intent; bool closed=false; std::vector<CamPathSegment> segments; };
struct CamSourcePaths { PartId partId; CamInputStamp stamp;
  std::uint64_t layerRevision=0; std::string producerSignature;
  CamProfile profile; std::vector<CamContourPath> paths;
  std::optional<std::string> sourceDigest; };
Result<CamSourcePaths,CamPathError> produceCamPaths(
    const CamPart &, const std::vector<CamLayer> &,
    const std::vector<CamSourceCurve> &, std::uint64_t layerRevision);
```

  Resolve every enabled contour's assigned layer; emit exactly its geometry,
  process intent và role. Validate closure, seam winding, curve continuity,
  profile/normal consistency. Split rectangle face boundaries, preserve analytic
  arcs where permitted. Round cutoff length=2*pi*R; Rectangle length=2*(W+H),
  không dùng outerRadius cho Rectangle. Reject malformed/open Cut và any missing
  enabled path; preserve open Engrave. Không tạo arbitrary links giữa contours.
- [x] GREEN g4_geometry_tests; regex `'^CamProducer\.'` plus existing toolpath/
  surface mapper tests. Check STEP point→actual edge distance independent of
  producer sampler, không chỉ compare encode/decode hay repeat own formula.

**Exit:** all required source branches có raw paths/normals đúng, chưa release
export chỉ vì raw geometry pass.

**Observed 2026-11-14:** actual boundary uses T04 `vector<SourceCurveChain>`;
no transform reapplication, Craft defaults or UI binding. Bootstrap compile RED;
stub behavior16/20 failed; resume5/24 failed then24/24 GREEN. Further source
coverage plus a CAD-seam fixture gives final28/28 producer tests. Broader regression
exposed a periodic trim wire misread as another hole; reproduced/fixed by excluding
seam-containing fallback wires without relaxing source extraction completeness.
Final nine-target Debug build exit0, direct411/411 and focused CTest28/28 PASS
(overlap). Independent actual STEP edge distance, sharp parametric Open and
transformed/tiled DXF across3 profiles pass. R43, contract and11 selected manifests
unchanged; production fence retained. [Notes](../../reviews/qt-g4-job/T05-NOTES.md),
[exact evidence](../../reviews/qt-g4-job/T05-EVIDENCE.json). M2 still needs T06–T07;
finish T02 Craft semantics before T06. No R44/full-product/desktop acceptance.

## T06 — Accepted Craft producer, không default giả (M2)

**Create:** `src/compensation/CamCraftProducer.*`,
`tests/test_cam_craft_start.cpp`, `tests/test_cam_craft_geometry.cpp`.
**Modify:** compensation CMake; API adapter tại `ICurveOperations`/OCCT only if
needed, new analytic arc results không bị old sampled interface nuốt mất.
**Prerequisite:** CRAFT-CONTRACT đủ source/engineering semantics từ T02.

- [x] RED tests `CamCraft.StartAnglePriorityDeterministic`, `AvoidCorner`,
  `StraightLeadLength`, `ArcLeadHasRadiusTangent`, `CompensateHoleVsOuter`,
  `ZeroDistanceNoOp`, `CountAndIntervalJointLength`, `RangeAndMoveStart`,
  `RejectsCollapsedOffset`, `RejectsUnsupportedOpenCraft`.
- [x] Pure entry point:

```cpp
Result<CamSourcePaths,CamPathError> applyCamCraft(
    const CamPart &, const CamSourcePaths &raw);
```

  Không có intent thì copy raw semantics. Có compensation thì offset simple
  closed chart contour bằng signed distance/outer-hole semantics; verify actual
  offset distance và reject self-intersection/collapse. Start reparameterizes,
  không đổi path geometry/ContourRef. Microjoint partition theo arclength sau
  compensation, gap giữ geometry nhưng role MicrojointGap/beam-off; tính total
  gap length và uniqueness. moveStart không đặt pierce trong gap. Lead Straight
  theo tangent+angle/length; Arc theo tangent normal, center/radius và signed
  sweep; preserve analytic primitive. Không dùng legacy addLeadIn arc→line.
- [x] Numeric fixtures: chart square20×20, outward1 ⇒ bbox22×22/perimeter88;
  straight lead length3; arc radius3/sweep90 ⇒ length=3*pi/2, dot tangent≈1;
  closed path length100, count5/width1 ⇒ gap length5, cut length95 trước leads.
  Ghi riêng projected chart geometry và surface-space deviation; tolerance không
  phải font/visual threshold. Test lastApplied/dialog settings không thay actual
  contour intent; Cut/Engrave/pierce restrictions theo assigned layer.
- [x] GREEN `g4_geometry_tests`; regex `'^CamCraft\.'` và existing compensation/
  craft_intent/layer tests. Nếu combination REQUIRED fail, sửa hoặc giữ M2 OPEN;
  không silent ignore intent để cho export.

**Exit:** mọi accepted Craft field có observable path effect/no-op/rejection đúng
contract, không chỉ revision metadata. Unsupported advanced Craft vẫn rõ scope.

**Observed 2026-11-14:** [Craft contract](../../reviews/qt-g4-job/CRAFT-CONTRACT.md)
đã đọc text/mở8 PNG manual B03; engineering formulas/tie-breaks được phân biệt với
OEM facts. Bootstrap compile RED; stub20/22 behavior failures→22/22 GREEN; review
tái hiện/fix vertex/priority/closure, tiny-span loss, joint-start avoidance,
invalid lead acceptance, tangent STEP false intersection và start work budget.
Final ten-target build + cross-face fixture rebuild exit0;460/460 direct tests
PASS, focused CTest40/40 overlap. Actual Circle/STEP holes/ends, sharp Square/
Rectangle Open và DXF arcs/Open đều qua. [Results](../../reviews/qt-g4-job/T06-RESULTS.md),
[evidence](../../reviews/qt-g4-job/T06-EVIDENCE.json). T06 closes headless composition;
T07 cache/atomic Qt binding còn thiếu, M2/G4 PARTIAL/OPEN, R43/fence giữ nguyên.

## T07 — Immutable CAM operations, derived cache và commit fence (M2)

**Create:** `src/pipeline/CamGeneration.*`, `src/ui/CamGenerationFlow.cpp`,
`tests/test_cam_generation_ui.cpp`. **Modify:** `DocumentController.*`,
`PipelineWorker.*`, `tube_document.h`, UI/pipeline/test CMake registrations.

- [x] RED `CamGeneration.NoLiveWorkerMutation`, `LateNewOpenDiscard`,
  `CraftLayerRevisionInvalidates`, `GeometryEpochInvalidates`,
  `DemandOnlyReusesRawCache`, `CancelAndFailurePreserveValidCache`,
  `OnlySuccessfulStagesValid`, `NoMachineStages`, `ApplyCommitsIntentAndPathOnce`,
  `NoOpApplyKeepsRevision`, `ExportRebuildIsDerivedOnly`.
- [x] Define immutable boundary and pass it by value/move to worker:

```cpp
struct CamGenerationRequest { DocumentToken token; std::uint64_t operationId=0;
  CamPart part; std::vector<CamLayer> layers; std::uint64_t layerRevision=0;
  std::vector<SourceCurveChain> curves; };
struct CamGenerationCandidate { DocumentToken token; std::uint64_t operationId=0;
  CamSourcePaths raw, crafted; };
Result<CamGenerationCandidate,CamPathError> generateCam(
    const CamGenerationRequest &);
```

  Run raw→Craft only; no Kinematics/PostProcess. On GUI-thread completion check
  current generation/content revision/operation/source stamps before install;
  derived-only cache commit không sửa authoring revision/saved marker. Apply
  giữ proposed intent riêng và chỉ commit authoring+cache một lần sau success,
  stamp của crafted candidate phản ánh revision mới; no-op không tăng revision.
  Dùng cùng LayerProject runtime clock hiện có, không thêm second authority.
  Cancel/failure/late
  completion discard candidate, preserve old cache bytes; stale old cache stays
  unusable. Không mark stage valid sau failure. Worker không reread live document.
- [x] `cam_producer` target trong pipeline CMake chỉ links required geometry/import/
  toolpath/compensation/core dependencies; no machine/postprocessor. Legacy runner
  giữ riêng; Apply Craft và Export internal path-build dùng new boundary, không
  route qua Generate legacy preview hay thêm Generate vào approved ribbon. Queued return uses
  immutable value types registered with Qt hoặc completion closure owner-safe.
- [x] GREEN build persistence_ui_tests/layer_ui_tests/g4_geometry_tests; run
  `'^CamGeneration\.'` và affected generation/project/controller tests. Actual
  Open fresh result thiếu cache được Export compile nội bộ từ committed source/
  intent; không đổi result stale status hoặc authoring.

**Exit:** edits/New/Open/delayed worker không phá document hoặc cấp path mới cho
input cũ; Apply và derived export build thực sự dùng producer mới, không ép bước
UI ngoài approved workflow.

**Observed exit:** T07/M2 GREEN. Final four-target Debug build exit0; direct239/239
and focused CTest19/19 PASS (overlap). Immutable cache/stamp guards, atomic Apply,
no-op/failed/superseded operations and actual disk Open derived rebuild verified.
No product binary/capability release; output UI binding remains T10-T11. The API
sketch above uses the actual SourceCurveChain; implemented candidate stores raw
and crafted values via one shared immutable CamPathCache.
[Results/review](../../reviews/qt-g4-job/T07-RESULTS.md),
[evidence](../../reviews/qt-g4-job/T07-EVIDENCE.json). Next T08.

## T08 — Job assembly và actual consumer offset-once (M3)

**Create:** `cam_job.h`, `cam_job_assembly.*`, `cam_job_consumer.*`,
`tests/test_cam_job_assembly.cpp`, `tests/test_cam_job_consumer.cpp`.
**Modify:** core/test CMake; reuse `job_preview` scope validation without converting
review DTO thành executable bằng cờ. Các record dùng `CamResult`, `CamLayer`,
`CamSourcePaths` đã định nghĩa; snapshot chỉ giữ selected referenced records.

- [x] RED `CamJob.CurrentCheckedAllIndependent`, `SameLocalIdDifferentParts`,
  `OrderIsPermutation`, `RejectsStaleMissingPath`, `AssignedLayerUnits`,
  `ConsumerOffsetExactlyOnce`, `RotationTransformsNormal`, `RepeatsSeparateStock`,
  `RectangleSymmetry`, `StockPathBounds`, `ExpansionBudget`.
- [x] Implement core APIs:

```cpp
struct CamJobSource { JobSourceProvenance captured; CamSourceKind kind;
  std::optional<std::string> sourceDigest; };
struct CamJob { JobPreviewScope scope; ProjectId projectId;
  std::uint64_t layerRevision=0; std::string producerSignature;
  std::vector<CamLayer> layers; std::vector<CamJobSource> sources;
  std::vector<CamSourcePaths> paths; std::vector<CamResult> results; };
struct CamEvaluatedPoint { ResultId resultId; int repeatIndex=0;
  std::string placementId; ContourRef contour; CamPathRole role;
  Vec3 position, normal; double aDeg=0; };
Result<CamJob,CamPathError> assembleCamJob(const CamProject &,
    JobPreviewScope, const ResultId &, const std::vector<ResultId> &checked,
    const std::vector<CamSourcePaths> &);
Result<std::vector<CamEvaluatedPoint>,CamPathError> evaluateCamJob(
    const CamJob &, std::size_t maxSamples);
```

  Resolve by qualified keys, not row/localId alone; compare all captured input/
  layer/path stamps with current snapshots. Check order permutation, stock/section/
  repeats consistency and complete path envelope. Optional suggestions stay
  optional; Engrave pierce and untyped power reject. Repeated source paths are
  shared by identity, result placements stay metadata. Reference consumer applies
  x translation and profile-permitted R_X once, rotates normals without translation.
  Check expansion multiplication before allocate. Sampling covers XYZ chord error
  and maxSegment, doesn't convert schema's analytic arc to a stored line path.
- [x] Assert numeric oracle, not metadata retention:

```cpp
EXPECT_NEAR(point.position.x, 312.0, tol::roundTrip); // local10 + offset302
EXPECT_NEAR(point.normal.y, 0.0, tol::parallel);      // Round R_X(90)
EXPECT_NEAR(point.normal.z, 1.0, tol::parallel);
// repeats=2: repeatIndex 0/1 both x=312, never a second 302 translation.
// independent qualified part IDs with localId="1" must keep distinct shapes.
```

- [x] GREEN core_tests regex `'^CamJob\.'`, existing JobExport/result/layer/report
  tests. No machine output required to prove reference consumer coordinates.

**Exit:** real paths assembled/evaluated in exact result order with geometry
oracles; missing/stale/unsupported selected result rejects the whole job.


**Completed 2026-11-14:** 13 focused core tests and one actual `produceCamPaths` integration test pass; see [T08-RESULTS](../../reviews/qt-g4-job/T08-RESULTS.md).

## T09 — Full strict job codec và resource accounting (M4)

**Create:** `src/io/CamJobCodec.*`, `CamJobValidation.cpp`,
`tests/test_cam_job_codec.cpp`, `tests/test_cam_job_rejection.cpp`,
`tests/fixtures/ltcp/g4-current-job-v1.json`, `g4-multi-result-job-v1.json`.
**Modify:** `LtcpFormat.h`, `LtcpReader.cpp`, `LtcpWriter.cpp`,
`LtcpPreflight.*`, io/test CMake. Giữ experimental LtcpJob fixture path riêng.

- [x] RED `CamJobCodec.FullProvenanceRoundTrip`, `LineArcNormalLossless`,
  `MajorArcUnwrappedSeam`, `ProjectV2Unchanged`, `OldReaderFailsClosed` và
  `CamJobReject` cases: duplicate key/ID, dangling qualified reference, wrong order,
  no normal/invalid law, zero radius, inconsistent sweep/endpoint, bool-as-number,
  wrong units/unknown capability/tag, stale/missing stamp, over-budget segments,
  repeat overflow và excessive evaluation budget.
- [x] New public API, core model không include JSON:

```cpp
// io/CamJobCodec.h: opaque optional extensions ở IO, không đưa JSON vào core.
struct CamJobDocument { CamJob job; std::map<std::string,std::string> extensions; };
std::string encodeCamJob(const CamJobDocument &, const LtcpLimits & = {});
CamJobDocument decodeCamJob(std::string_view, const LtcpLimits & = {});
void validateCamJob(const CamJob &, const LtcpLimits & = {});
```

  Root giữ2.0/kind cam-job; `jobSchema:"1.0"` và four required capabilities đúng
  contract. Encode all profiles/curves/normal laws/end normals/face/roles/layer
  units/stamps/read-only source provenance/Craft/stock/placements/repeats/order/
  signatures. Job không chứa editable source recipe/embedded assets; sourceDigest
  là provenance, không là file cần mở để consume paths.
  Generic decode dùng kind+jobSchema, `LtcpDocument` variant thêm CamJobDocument, không
  cast sang experimental flat fixture. Unknown required capabilities reject.
  Validate before encode và after decode; no UI flag or experimental=false bypass.
- [x] Extend SAX preflight counters/new arrays và decoded budget trước DOM;
  checked segment/point/sample/repeat multiplication. Dùng existing code/path
  error format với exact JSON pointer. Optional extensions retained semantically.
  Decode project2 remains byte/semantic-compatible; R43 fixture/job with empty
  capabilities không được promote thành production job.
- [x] GREEN core_tests regex `'^CamJob(Codec|Reject)\.'`, existing Ltcp/R5 codec/
  project-file suite. Golden job decoded bởi typed reader và reference consumer;
  compare numeric output với independent oracle trước/sau codec, không chỉ `==`.

**Exit:** complete strict transport GREEN, not a fixture-only claim of producer
acceptance. JSON3.12.0 dependency không tải/cài lại.
T09 closed with [results](../../reviews/qt-g4-job/T09-RESULTS.md),
[schema note](../../reviews/qt-g4-job/T09-SCHEMA.md) and
[evidence](../../reviews/qt-g4-job/T09-EVIDENCE.json). Legacy writer unchanged;
typed encoding is deliberately separate. Actual DXF/Open, sharp profiles and
Engrave producer→codec→consumer tests pass. M4 still requires T10.

## T10 — Atomic export/read, dirty và destination boundary (M4)

**Create:** `src/io/JobFile.*`, `tests/test_job_file.cpp`.
**Modify:** io/test CMake; reuse IAtomicFileStore/QtAtomicFileStore unchanged nếu
existing adapter đáp ứng. Không gọi ProjectFile Save acknowledgment.

- [x] RED `JobFile.SuccessKeepsDirty`, `ShortWritePreservesOldBytes`,
  `CommitFailurePreservesOldBytes`, `InvalidJobNeverBeginsWrite`,
  `ReadRejectsProjectKind`, `ReadRoundTripConsumer`, `BoundedRead`.
- [x] API uses existing store semantics:

```cpp
struct JobWriteReceipt { std::size_t bytes=0; };
JobWriteReceipt exportCamJobFile(IAtomicFileStore &,const std::filesystem::path &,
    const CamJobDocument &,const LtcpLimits & = {});
CamJobDocument readCamJobFile(IAtomicFileStore &,const std::filesystem::path &,
    const LtcpLimits & = {});
// Flow: validate -> encode -> writeAtomically -> receipt.
// Read: bounded store.read -> decodeCamJob -> validated detached DTO.
```

  Không truyền mutable DocumentState vào API nên không thể commitSave. UI token
  được recheck trước begin và late receipt không execute pending New/Open/Export
  khác. Atomic write already started returns receipt for its exact detached job;
  không tuyên bố file chứa revision mới hơn nếu document thay đổi.
- [x] GREEN core_tests regex `'^JobFile\.'` và atomic_store_tests. File fixtures
  chỉ dưới new debug_output attempt; không overwrite editable project fixture.

**Exit:** success/fail không clear dirty/savedRevision/path, old file preserved
trong short-write/commit failure. Không claim power-loss durability ngoài QSaveFile.

**Observed exit 2026-11-14:** T10/M4 GREEN. Bootstrap compile RED; stub runtime
RED11/11 JobFile +3/3 JobFileDisk. Final two-target Debug build exit0,328/328
direct tests PASS (core318/atomic10), focused CTest21/21 overlap. Real Unicode
QSaveFile replacement/read-back and injected seam failures preserve old bytes;
consumer x312/+Z/repeats2 and late edit/New receipts verified.17 preserved pins,
9 adapter/ProjectFile/codec inputs unchanged. No product build/launch or fence
release. Current-project path/alias and pre-write UI token guards remain T11;
T10 receives neither mutable state nor current project path.
[Results/inline review](../../reviews/qt-g4-job/T10-RESULTS.md),
[evidence](../../reviews/qt-g4-job/T10-EVIDENCE.json). Next T02 UI-DELTA, T11–T12.

## T11 — Qt Apply/Export binding theo approved workflow (M5)

**Prerequisites:** M2–M4 GREEN, T02 UI-DELTA đã được review cho phần vượt approved
no-write summary. **Create:** `src/ui/JobExportFlow.cpp`,
`tests/test_job_export_ui.cpp`. **Modify:** `DocumentController.*`,
`MainWindow.cpp`, `dialogs/ResultExportDialog.*`, UI/test CMake;
`job_preview.*` fence chỉ chuyển thành typed per-job capability resolver khi đủ.

- [x] RED `JobExportUi.ScopeAndPathGuards`, `PreviewNoWrite`,
  `DestinationCancelNoMutation`, `WriteSuccessDirtyUnchanged`,
  `WriteFailureKeepsDialogAndOldFile`, `ContextChangeRequiresReopen`,
  `SinglePrimaryRouteNoLegacyGcode`, `NoImplicitLegacyGenerateNestSort`,
  `RefusesCurrentEditableProjectDestination`.
- [x] Keep scope/filename/preview/Done/Cancel/Close and approved shell; bind staged
  immutable CamJob to `Export .ltcp…` only if producer report is fully valid.
  State machine:

```text
Form --Build review preview--> ValidatedPreview (no write)
ValidatedPreview --Export .ltcp…--> DestinationChooser
DestinationChooser --Cancel--> ValidatedPreview (no mutation)
DestinationChooser --confirm--> AtomicWrite --> SuccessReceipt | VisibleError
Form/Preview --Done/Cancel/Close--> Closed (no project mutation)
Any pre-write context change --> ReopenRequired; no stale candidate write
```

  Route ribbon/File/context to same controller flow; primary Export no longer
  invokes legacy G-code. Keep Apply/Cancel, busy/error/disabled states; no new
  Prepare/Generate control. Missing cache triggers bounded detached path build
  from committed intent, không tự execute Apply/Nest/Sort command. Unsupported
  intent shows qualified error, never silently excludes source/result. Native
  chooser handles overwrite; reject destination equal to active editable project
  using normalized/canonical path identity (including existing file aliases).
- [x] `requireProductionJobCapabilities()` unconditional guard không được chỉ xóa
  hoặc đổi bool. Replace call site by typed capability report produced from
  selected job/accepted producer matrix. Legacy experimental writer stays fenced.
  Label machine-neutral and optional layer suggestions accurately; no machine-ready
  or “No file written” after write success. Read-back inspect is read-only;
  `cam-job` không Open như editable project.
- [x] GREEN layer_ui_tests/persistence_ui_tests; regex
  `'^(JobExportUi|CamGeneration|JobFile|JobExport)\.'`; affected MainWindow/File/
  result/Craft/layer tests. Exact label/layout/state map tới UI-DELTA for captures.

**Exit:** complete explicit UI flow, capability guard real per job, no competing
legacy primary export route or silent auto pipeline.

## T12 — Final binary, desktop, visual, review và checkpoint (M5)

**Modify:** `tools/capture-qt-workspace.py`, `src/ui/LayoutDiagnostics.cpp`,
new `src/ui/JobDiagnostics.cpp` registered in UI CMake nếu cần deterministic
actual job export fixture. **Create:** `docs/reviews/qt-g4-job/REVIEW.md`,
`EVIDENCE.json`, `VISUAL-QA.md`, `CODE-REVIEW.md`; update CURRENT/status/capability,
Plan25 T04-job/T06 và checkboxes plan này theo kết quả thật.

- [x] Pre-build free disk/hash/process inventory. R44 là **tên dự kiến**, chưa
  binary đã tồn tại/QA. Giữ R43/R42; không cleanup để lấy chỗ khi chưa được phép.
  Configure existing tree, không tạo second build tree trên ổ đang ít dung lượng:

```powershell
& $g4Cmake -S . -B out/build/windows-cam -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r44
& $g4Cmake --build out/build/windows-cam --config Debug
& $g4Ctest --test-dir out/build/windows-cam -C Debug --output-on-failure
& 'C:/Program Files/nodejs/node.exe' --test tests/inspire-helpers.test.mjs tests/inspire-capture.test.mjs
& 'C:/Program Files/nodejs/node.exe' docs/skills/inspire/scripts/inspire.mjs verify --project .
Get-FileHash -LiteralPath 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r44.exe' -Algorithm SHA256
```

  No repeated full regression after GREEN unless code/new concern changes. Store
  actual counts/log digests; existing422 là baseline expectation, không đặt cứng
  final count bằng cộng tests thủ công. Confirm Machine OFF/OCCT ON from cache.
- [x] Tạo deterministic real-source fixture Round + nonsquare Rectangle +
  Round STEP + transformed arc DXF, two parts cùng localId, manual/length-Nest,
  sort, assigned layers, actual Craft, repeats2. Fixture phải sinh bằng controller/
  producer commands; distinguish app-owned injection vs desktop thao tác. Export
  new file→strict read-back→reference consumer→independent numeric/bounds oracle.
- [x] Exact-final-binary desktop via Computer Use nếu hoạt động, hoặc approved
  Pillow/GDI: inventory/reuse đúng executable/PID; Apply Craft, Current/Checked/All,
  unchecked/empty/stale/missing path, preview/no-write, actual Export/read-back,
  destination Cancel/overwrite Cancel, failure path, revision change/reopen và
  dirty unchanged. Không replay unknown input sau timeout; đọc desktop recovery.
  User TubeKit/user files untouched. Chỉ giữ QA instance khi next step thật sự dùng.
- [x] Capture actual Qt client1366×768/DPR1 hoặc đúng pinned baseline viewport;
  open ảnh cạnh **exact** B06/B07/B03/SL baseline selected in UI-DELTA. Inspect
  controls/groups/panels/labels/order/selected/disabled/error states. Fonts/icons
  ACCEPTED_COSMETIC. Fix missing controls/clipping/layout/workflow→recapture.
  New approved UI delta không sửa baseline cũ. Full-workspace differing fixture
  là CONTEXT_MISMATCH; same-fixture comparison phải riêng trước claim full match.
- [x] Inline code review: qualified identity/stamps, immutable worker ownership,
  normal/arc math, no implicit Craft defaults, per-job capabilities, expansion
  limits, atomicity/dirty and module links. Không spawn review agent. Review
  exact final source hashes; if fix, targeted rerun và update final binary evidence.
- [x] Close agent-created unused QA windows normally, verify exact process/window
  exit; don't discard unsaved user data/kill by name. Record preexisting/created/
  closed/retained inventory. No active build/QA child at final handoff unless
  checkpoint names exact job/reason.
- [x] Record final source/binary/fixture/job/reference/image hashes, viewport/DPR,
  observed vs historical tests, reviewed states, remaining OPEN gaps. Update
  QT-W11/QT-G02/QT-G05 only to tested scope; native transport/full hardware/
  advanced geometry never follows automatically. G4 CLOSED in supported scope
  only when all REQUIRED rows and M1–M5 gates pass; otherwise list exact OPEN row.

**Exit:** reviewable G4 delivery on exact binary, no unverified output bypass.
User implementation acceptance is a separate decision after this evidence.

## Failure/rollback và checkpoint rules

- T02 chưa duyệt: dừng trước code, giữ fence; không tự coi docs là approval.
- Source/curve/Craft invalid: fail typed result với ContourRef, không sửa live
  document hoặc bỏ intent. Failed path build giữ old cache nhưng stale cache không dùng.
- Codec/file invalid: no partial output; old destination bytes/document/dirty giữ
  nguyên. File job mới không được mở như project để mất authoring.
- UI fidelity regression: sửa current implementation/delta, không thay frozen PNG
  hoặc nới threshold. Cosmetic font/icon không mở lại vòng sửa.
- Resume: đọc CURRENT/latest status/Plan27 task checkboxes; recheck disk/tools/PIDs,
  không dùng stale handle/coordinates hoặc rerun prior mutation từ chat history.
- Scope đổi liên quan required matrix/normal/arc/units phải review contract delta;
  ordinary implementation choices/fixes/tests trong accepted scope tự tiếp tục.

## Plan self-review (planning, không product verification)

| Requirement / risk | Task / evidence dự kiến |
| --- | --- |
| Separate G4 decision, no premature output | T02, T11 typed resolver |
| Frame/units/normal/arc/sweep/seam/lossless transport | T03–T05, T09 |
| Actual source/Craft producers, all required G3 branches | T04–T07, required matrix |
| Assigned layers / optional W / no fake defaults | T05–T06, T08–T09 |
| Worker/live-state/late completion | T07, T10–T11 |
| Result identity/order/placements/repeats/consumer once | T08 numeric oracles |
| Full codec/provenance/strict limits/old-reader fail-closed | T09 |
| Atomic export/Cancel/dirty/project-path separation | T10–T11 |
| Approved controls/workflow, final binary/process lifecycle | T02 UI-DELTA, T11–T12 |
| No machine/hardware/unsupported-geometry acceptance | Contract scope + T12 report boundaries |

Planning review checks: signatures use existing CamPart/CamResult/LayerSuggestions/
DocumentToken/Result conventions; new types/file targets marked PROPOSED; no
planning test count represented as runtime result. Planned files are not local
links before creation. Verification receipts for this docs-only task live in
`docs/reviews/qt-g4-job/PLAN-CHECKS.json` after the read-only check is run.

## T11–T12 observed exit

Final typed Qt binding22/22 PASS; full634/634 before explanatory-copy-only edit,
affected96/96 after final build; fresh resume22/22 PASS (overlap). Baselines12/12,
helpers55/55; final d01 engine/visual and final desktop3 scopes use exact hash
above. Nine modal layouts/states pass scoped comparison; full workspace remains
CONTEXT_MISMATCH rather than PASS. No QA processes retained; user TubeKit untouched.
M1–M5 deliverable verified within required supported G4 matrix; ready for user
implementation review, no downstream Machine/hardware or full R5 acceptance.
