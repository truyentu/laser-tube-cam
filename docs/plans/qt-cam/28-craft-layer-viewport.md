# Craft/Layer Viewport V1 Implementation Plan — Plan28

> **For agentic workers:** REQUIRED SUB-SKILL: use executing-plans and TDD inline,
> task by task. No subagents/delegation unless the user explicitly requests it.
> No worktree, commit, delete, install or security/provider changes are part of
> this plan. Steps below track evidence, not presumed completion.

**Goal:** show committed current-part Craft paths and assigned layers in the real
Qt viewport, with correct context/revision guards and same-context visual QA.

**Architecture:** extract the existing checked chart sampler for reuse by the
G4 job consumer and a pure source-scene adapter. Resolve only validated immutable
raw/crafted cache data, then render detached local XYZ segments in OCCT; the
viewer never generates or applies CAM work. Preserve the B07/SL shell.

**Tech Stack:** existing C++20/Qt6 Widgets/OCCT, GoogleTest, Python/Pillow/GDI and
Inspire local helpers; no new dependency.

---

## Execution ledger — 2026-11-15

**Latest final:** T01–T06 / M1–M4 GREEN within selected CV-R02-P1 current-part V1.
R46 b27 SHA256 `7C983CD51AA001217A89D38CFA6174E1ADB4EC8A23935B2206401877094E7DCE`.
All-target build exit0; CTest663/663; focused Craft/viewer13/13 (overlap);
guards57/57;13 selected baselines verify PASS.18 same-context R02 pairs and23
desktop PNGs actually opened. Required F02/F04/error-context gates closed using
approved R02 supported fixtures and real prior-scene Apply/Cancel diagnostics.
Closed-loop serial bug reproduced RED then fixed with camera-facing real cut/
engrave samples; project/CAM entry unchanged. Final desktop changed/no-op/Cancel/
selection/Rendering/error checks PASS. Owned QA PIDs17696/26124 closed/verified
gone; user TubeKit19852 untouched. [Final evidence](../../reviews/qt-craft-viewport/EVIDENCE.json).

| Task | Actual exit |
| --- | --- |
| T01 source | GREEN, scoped native effects/manual evidence; OEM numeric gaps retained |
| T02 exact target | GREEN, CV-R02-P1 approved/frozen18states/8contracts |
| T03 typed presentation | GREEN, shared sampler/detached scene and numeric guards |
| T04 Qt binding | GREEN, committed current-part overlay/context/view-only behavior |
| T05 final verification | GREEN, final build/tests/images/GDI/process cleanup |
| T06 delivery/checkpoint | GREEN, review/evidence/capability/current/status reconciled |

User implementation acceptance remains separate. QT-G02 picked tools/physical
placed Result CAM, timing, untested QT-G08 contexts, native/full-product/Machine/
hardware acceptance remain OPEN. Original unchecked steps and earlier ledger
paragraphs below are historical; final task results/evidence above govern status.

### Earlier R46/R45 checkpoints — superseded

Latest: explicit user R02 approval recorded and CV-R02-P1 frozen/selected
(18 states/8 contracts). All13 selected packages verify PASS; old/prepared bytes
unchanged. Final follow-up R46 adds real error-form/prior-scene/Cancel diagnostics
and fixes typed serial labels facing the camera (visibility RED then GREEN).
Final all-target build exit0; focused Craft/viewer12/12 and desktop guards57/57
PASS. Full regression and18-state R02/desktop QA IN_PROGRESS. M4 remains PARTIAL
until those actual evidence gates are checked. Prior R45 results below are
historical, not R46 evidence.

T01/T02 bounded source and CV-R01-P1 freeze, T03 sampler/scene and T04 Qt binding
are complete within their recorded scope. Initial unchecked lists below are the
original plan; use the task result files for actual execution evidence.
T05 final R45 build exit0, CTest660/660,17 inspected pairs and final-binary desktop
Apply/selection/Display/no-op/Cancel/save/cleanup are verified. M4 remains PARTIAL
because required F02/F04/error target-context gates are open. T06 review/evidence
artifacts and capability/checkpoint reconciliation are complete for the partial
delivery. [R02-RESULTS](../../reviews/qt-craft-viewport/R02-RESULTS.md) pins the
next exact pending target:18 states/8 contracts/120 artifacts,40 browser checks
and8 prepared-viewer checks PASS. No R02 approval or M4 completion is inferred.

User requested approval/continuation. Proceed with a **new supported-fixture R02
target**, not a composite producer. R02 inherits B07/SL/CV-R01, defines actual
F02-B two-contour DXF and actual F04 loops, and proposes the existing inline Craft
dialog error instead of the unimplemented viewport toast. R02 must be presented
as a concrete pending target; CV-R01 approved bytes/selection remain unchanged
until a separate exact R02 decision. R45 engineering evidence is not full M4
implementation acceptance.

2026-11-14. **Plan prepared; source/review phase authorized by user agreement.**
Implementation NOT_STARTED; detailed visual adaptation awaits T02 exact review.
This is not a G5 technical gate or full-product acceptance.
[Design](../../reviews/qt-craft-viewport/DESIGN.md),
[initial source/code audit](../../reviews/qt-craft-viewport/SOURCE-COVERAGE.md),
[planning checks](../../reviews/qt-craft-viewport/PLAN-CHECKS.json).

## Authority, scope and exit

- Existing authority: [registry](../../APPROVALS.md), selected Craft B03/Main
  B07/Layers SL-R02, G4 technical contract and R44 typed Apply/Export delivery.
  Baseline manifest hashes and inspected PNGs are in SOURCE-COVERAGE/PLAN-CHECKS.
- User approved the next milestone/preparation, not an unpresented new PNG or
  picked-coordinate contract. T01 and T02 proceed; T02 resolves the new overlay
  representation before production UI binding. Preserve all frozen bytes.
- Required V1: **current-part** actual Start/Lead/offset/MicrojointGap geometry,
  assigned-layer colors, selection/Display/camera/read-only behavior, fresh/stale
  and Part/Result/New/Open clearing. Same supported geometry as G4.
- Picked Start/Microjoint remains OPEN after initial assessment: no current exact
  picked parameter model or native execution evidence. No physical placed CAM
  overlay/real timing, advanced CAD/Craft, new Nest/Sort or Machine output.
- Completion closes QT-G02 **physical current-part overlay sub-scope** only.
  QT-G02 picked tools and QT-G08 untested full-workspace states remain OPEN.
  R44 user implementation acceptance is a separate recorded decision.

| Milestone | Tasks | Required exit |
| --- | --- | --- |
| M1 Source and exact target | T01–T02 | Source gap ledger, concrete CV-01..08 contract, same-context fixtures and reviewed/frozen new visual delta |
| M2 Typed presentation | T03 | Checked sampler + immutable scene adapter numerically correct; G4 consumer behavior unchanged |
| M3 Qt workflow | T04 | Actual paths appear after explicit Apply; selection/view/cancel/no-op/stale/context guards work; no unintended mutations |
| M4 Final verification | T05–T06 | Final binary tests, inspected same-context pairs, scoped desktop QA and process cleanup; reviewable evidence |

## File ownership and proposed interfaces

Existing public types/functions are read from source; the new names below are
**PROPOSED**, to be introduced by T03/T04. Do not call them before their RED test.

| File | Responsibility / planned change |
| --- | --- |
| `src/core/cam_path_sampling.h/.cpp` (new) | Checked per-segment count/evaluation, extracted from current consumer; no placement or UI |
| `src/core/cam_job_consumer.cpp` | Reuse sampler, retain validation/order/repeats/one transform and exact budgets |
| `src/core/cam_path_scene.h/.cpp` (new) | Detached raw/crafted source scene, qualified identity, all-or-nothing validation/budget |
| `src/core/CMakeLists.txt` | Register the two pure modules |
| `src/ui/CamViewportFlow.h/.cpp` (new) | Read-only scene resolution from controller/cache; no generation/write actions |
| `src/ui/DocumentController.h`, `src/ui/CamGenerationFlow.cpp` | Expose current raw+crafted pair; notify presentation when a completed cache is published, without content mutation |
| `src/ui/MainWindow.h/.cpp` | Source/Result dispatch, refresh key, preserve camera and existing shell |
| `src/ui/TubeViewerWidget.h/.cpp` | Render/clear typed scene; role styling, stable picking and marker/serial placement |
| `src/ui/CraftViewportDiagnostics.h/.cpp` (new), `src/ui/main.cpp`, `src/ui/CMakeLists.txt` | Opt-in real-source diagnostic fixtures and final state receipts, never normal startup fixture |
| `tests/test_cam_path_sampling.cpp`, `tests/test_cam_path_scene.cpp` (new) | Independent numeric and validation oracles in core_tests |
| `tests/test_cam_viewport_ui.cpp` (new), `tests/CMakeLists.txt` | Controller/viewer/refresh/read-only regression in layer_ui_tests |
| `tools/capture-qt-workspace.py`, `tools/qt_desktop.py`, `tools/QT_DESKTOP.md` | Explicit new diagnostic states/final executable selection with existing guards intact |
| `docs/drafts/qt-craft-viewport/` (new mutable scope) | Source→target HTML review and immutable prepared revision after QA |
| `docs/reviews/qt-craft-viewport/` | Design/source/QA/evidence/review; update CURRENT/status/capabilities |

Proposed minimal pure API (exact types may be refined before code, with all call
sites/tests updated together; do not introduce synthetic Results for a source):

```cpp
struct CamSegmentSamples {
    std::vector<SurfaceValue> nodes;
};
Result<std::size_t, CamPathError> countCamSegmentSamples(
    const CamProfile&, const CamPathSegment&, LayerIntent, std::size_t maxSamples);
Result<CamSegmentSamples, CamPathError> sampleCamSegment(
    const CamProfile&, const CamPathSegment&, LayerIntent, std::size_t maxSamples);

struct CamPathSceneSegment {
    ContourRef contour;
    LayerId layerId;
    CamPathRole role;
    bool rawReference = false;
    std::vector<SurfaceValue> nodes;
};
struct CamPathScene {
    PartId partId;
    CamInputStamp stamp;
    std::vector<CamLayer> layers;
    std::vector<CamPathSceneSegment> segments;
};
Result<CamPathScene, CamPathError> buildCamPathScene(
    const CamPart&, const std::vector<CamLayer>&,
    const CamSourcePaths& raw, const CamSourcePaths& crafted,
    std::size_t maxSamples);
```

Use existing `cam_surface.h`, `cam_source_paths.h`, `cam_part.h`, `cam_project.h`
and `cam_result.h` types (`CamLayer` is declared in cam_project.h, `CamInputStamp`
in cam_result.h). Marker/ordinal anchors are derived from scene order and
existing ContourRef mapping, not arbitrary pixel or first boundary-point data.
Full DTO schema remains unchanged. T02 pins styles and error copy separately.

## T01 — targeted source and implementation preflight

**Read:** DESIGN/SOURCE-COVERAGE, B03 dossier/functions, G4 CRAFT-CONTRACT,
UI-FIDELITY, desktop guide and computer-use skill before any Windows input.
**Write:** append new observations to a new Plan28 source dossier under
`docs/ui-reference/tubekit/craft-viewport-v1-source/`; keep historical B03 intact.

- [x] Read current checkpoint/ledger/registry and inspect relevant source code.
- [x] Read manual34/35/38/40/41 text and open full PNGs; open four B03 effects,
  B07 part, SL workspace and historical native Lead19 (12 images total).
- [x] Initial picked assessment: record missing exact position contract and defer
  product implementation from V1 required exit; keep manual/native gap explicit.
- [x] Recheck R44 SHA, doctor, selected12 baseline packages and build flags.
- [ ] Fresh exact-app inventory/capture/view; reuse user TubeKit. Establish current
  ownership/dirty/fixture state before any mutation. Preserve existing user work.
- [ ] On a disposable in-memory fixture, target the **missing effects**: before/
  after batch Start, Lead, nonzero Compensation, Count/Interval microjoint and
  selected vs All as necessary. One guarded action per observed image, fresh
  after-frame. No full resurvey of previously evidenced dialog fields.
- [ ] Record source fixture/profile/layers/selection/toggles, relevant log and
  visible marker/gap behavior. Distinguish OEM observed from target decisions.
  A blocked/unsafe native branch stays OPEN with manual-backed adaptation in T02.
- [ ] Finalize source gap ledger and T01-RESULTS. No modal/pending input or new
  unused QA app at handoff. No save/export/machine command is needed for intake.

**Exit:** enough scoped evidence to review the display adaptation; no inferred
OEM numeric solver acceptance. If transport fails, use desktop-app-recovery and
authorized exact-app fallback; no security or installed-skill edits.

## T02 — exact overlay contract and review fixtures

**Create:** mutable HTML/CSS/JS/SPEC/FUNCTIONS under the new draft directory;
`UI-DELTA.md`, `FIXTURES.json`, `CAPTURE-MATRIX.json` in the review directory.
Prepare a new revision with the existing Inspire tooling, then present it.

- [ ] Pin B07 shell + SL layer integration + B03 style references and image hashes;
  map region/control to actual widget/objectName/source. Do not inherit the old
  B03 left Craft inspector over B07 current-context/Library.
- [ ] Pin CV-01..08 from DESIGN, including lead-entry marker meaning, raw reference
  policy, gap indication, missing/stale reason and separation from legacy playback.
- [ ] Define F01: real D50/t2/L200/two cutoffs; F02: round hole + line/analytic arc;
  F03: nonsquare Rectangle60x40/t2/L200; F04: accepted transformed DXF/Open-STEP
  fixtures. Use real controller/producers for final Qt fixtures; arbitrary-ID
  test DTOs are unit tests, not native TubeKit evidence.
- [ ] Define F05 shell: Circle D100/t2/L100/demand3, one manual locked Result and
  one auto Result as in G4 diagnostic seed; exact checks/selection/stock/repeats
  and context pinned. Capture a separate selected/colored state using a genuinely
  supported hole/mark source. Do not claim the SL schematic's artificial contour
  geometry is a real source fixture.
- [ ] Render source and target side by side. Test Apply/Cancel/no-op/selection/
  toggles in local fixture logic; label simulated state and projected geometry.
- [ ] Inspect every candidate image at1366x768/DPR1, fix missing controls/clipping/
  layout; font/equivalent icons accepted. Prepare exact new package and list only
  actual state/function IDs. Record new user decision before T04 binding; do not
  reopen previous approvals or edit prepared/approved bytes.

**Exit M1:** exact new display target reviewed/frozen, fixture/state manifests
available. If awaiting this review, continue independent plan/source checks but
do not mark M1 GREEN or bind the unreviewed display semantics.

## T03 — checked shared sampler and source scene (TDD)

**Modify/create:** pure files/tests/CMake listed above. Extract existing private
`subdivisions` and `chartAt` behavior, preserving G4 sample count including both
segment endpoints. `countCamSegmentSamples` returns node count (subdivisions+1),
not subdivisions; replace the consumer's previous +1 exactly once. Keep the
consumer's source/result validation outside the sampler.

- [ ] RED: add sampler tests for round quarter arc, full and multiple-turn chart
  line, nonzero seam, negative winding, Rectangle incident face; assert exact
  start/end, finite unit normals and independent chord/length bounds.
- [ ] RED: add near-limit/invalid-arc/nonfinite/budget tests; count must reject
  before allocating and evaluation must agree with count. Baseline tests fail
  because proposed API does not exist; retain compile RED then runtime assertions.
- [ ] Implement checked sampler from existing algorithms. Route evaluateCamJob
  through it; run focused G4 consumer/sample/order/repeats/stock regression.
- [ ] RED: scene tests for qualified part/epoch/localId, complete enabled coverage,
  mismatched geometry/epoch/profile/layer stamps, missing/duplicate contours and
  unsupported geometry. No partial output on any invalid segment.
- [ ] Add regression for valid raw reuse after demand/Craft changes: normalize
  only raw stamp demand/Craft revision as existing CamGeneration::stampsMatch
  does; crafted stamp remains exact. Do not reject this valid cache or weaken
  geometry/source/layer identity checks. Copy layer styles into the scene so a
  later edit cannot recolor an older scene using unrelated live catalogue data.
- [ ] Implement buildCamPathScene with preflight total budget raw+crafted<=1e6,
  using checked summation. Retain separate segments/roles/face breaks; no cut wire
  across MicrojointGap. Do not mutate input DTOs or materialize a fake Result.
- [ ] Add independent oracles: 20x20 chart square offset1 gives22x22/perimeter88;
  C100/N5/W1 has5 beam-off gaps and95mm cut; straight Lead3, arc R3/90deg retains
  its surface-sampled geometry; compare typed export consumer within1e-3mm.
  Read-only input hashes/revisions must be identical before/after scene creation.
- [ ] Run core_tests and affected g4_geometry_tests; update T03 result with exact
  counts/logs. Tests must assert scene semantics, not duplicate formatting logic.

Example independent coordinate oracle for `quarterArc()` from existing fixtures:

```cpp
TEST(CamPathSampling, RoundArcEndpointMatchesSurfaceLaw) {
    CamPathSegment s;
    s.curve = ltc::g4test::quarterArc();
    s.sourceKey = "fixture:arc";
    const auto out = sampleCamSegment(ltc::g4test::roundProfile(), s,
                                     LayerIntent::Cut, 10000);
    ASSERT_TRUE(out.isOk());
    const auto& p = out.value().nodes.back().position;
    EXPECT_NEAR(p.x, 10.0, 1e-3);
    EXPECT_NEAR(p.y, 25.0 * std::cos(1.0), 1e-3);
    EXPECT_NEAR(p.z, 25.0 * std::sin(1.0), 1e-3);
}
```

**Exit M2:** numeric/guard tests GREEN and G4 output behavior preserved. No Qt
visual PASS follows from these tests.

## T04 — bind current-part overlay to real Qt

**Modify/create:** UI flow/controller/viewer/MainWindow/diagnostics and tests.
Use reviewed T02 CV contracts and unchanged B07/SL regions.

- [ ] RED: controller presentation accessor returns paired immutable raw/crafted
  only for exact current cache; Assign/process/geometry change returns unavailable;
  valid Craft cache can display while legacy layerPreviewBlocked remains true.
- [ ] RED: refresh/selection/view-only layer/toggle/Cancel no mutation assertions
  for dirty, generation/content/Craft revision, demand, Result order/placements,
  project filename and serialized project. No implicit compile/generate/export.
- [ ] Implement read-only resolution and a presentation-only ready notification
  on successful cache publication. Ignore late/stale/cancelled candidates under
  existing token rules; no signal may publish half-committed Craft intent.
- [ ] Render complete typed scenes in OCCT; base layer colors + reviewed role
  styles, real start and serial anchors. Keep selection on actual contours only,
  make labels transparent to input and avoid duplicate raw/typed picking objects.
- [ ] Refresh on Craft/Assign/metadata/source/New/Open; preserve camera on
  selection/view-only changes; fit on source/geometry change. Clear old overlay
  immediately on unavailable context before rendering source-only fallback.
- [ ] Exercise Part→Result→Part, current source switch, stale Result and failed
  Apply. Result-owned scene/menu/Sort/ordinal playback must retain its existing
  behavior. Source overlay does not add physical Result paths or enable timing.
- [ ] Register opt-in diagnostics using actual controllers/producers and typed
  manifests; normal app startup must never install LayerReviewScene/schematic data.
- [ ] Run targeted layer_ui_tests, core and G4 consumer tests; inspect incremental
  captures against T02 before proceeding. Repair actual workflow/layout drift.

**Exit M3:** live Qt shows real committed paths in bounded current-part scope;
cancel/no-op/revision/stale/context behavior verified separately from visuals.

## T05 — final build and same-context QA

R45 is a **proposed name**, not an existing verified executable. Reuse existing
build tree; check fresh disk/processes first. Read CMake path from cache if moved.

```powershell
$cvCmake = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
$cvCtest = 'C:/Program Files/Microsoft Visual Studio/2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe'
& $cvCmake -S . -B out/build/windows-cam -DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r45 -DBUILD_MACHINE_MODE=OFF -DUSE_OCCT=ON
& $cvCmake --build out/build/windows-cam --config Debug
& $cvCtest --test-dir out/build/windows-cam -C Debug --output-on-failure
& 'C:/Program Files/nodejs/node.exe' --test tests/inspire-helpers.test.mjs tests/inspire-capture.test.mjs
& 'C:/Program Files/nodejs/node.exe' docs/skills/inspire/scripts/inspire.mjs verify --project .
Get-FileHash -Algorithm SHA256 -LiteralPath out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r45.exe
```

Check each exit code sequentially; a later PASS must not hide an earlier failure.
Run appropriate targeted tests during T03/T04; one full regression at final code,
repeat only for new change/failure/concern. Existing634 is historical, not a fixed
expected final count or a Plan28 run. No rebuild/tests are required for this plan.

Required capture/behavior matrix; T02 supplies concrete target state IDs:

| Case | Fixture / required observation |
| --- | --- |
| CV-S01 | F01 raw/no-cache; explicit unavailable vs boundary traversal marker |
| CV-S02 | F01 batch Start before/after + Path Starts off/on, independent marker XYZ |
| CV-S03 | F02 straight Lead + Line+Arc, independent in/out, no fake joining |
| CV-S04 | F02 nonzero compensation, actual/raw separation; zero/no-op no extra wire |
| CV-S05 | F01/F02 Count and Interval microjoints, real width/count/gaps; move-start |
| CV-S06 | F02 assigned L1/L2/L8, selected dotted highlight, view-only swatch no mutation |
| CV-S07 | Cancel/invalid/unsupported Apply retains prior valid scene and state |
| CV-S08 | Assign/process edit/cache missing clears old Craft overlay, reason visible |
| CV-S09 | F03 Rectangle corner faces + F04 transformed analytic DXF/accepted STEP |
| CV-S10 | Part/Result/source switch, New/Open and reopened current/stale cache behavior |
| CV-S11 | F05 populated B07 shell, same library/Results/context/viewport and controls |

- [ ] Pin final source/binary/fixture/target hashes, client1366x768/DPR1 and exact
  camera/toggle/selection context. Actual framebuffers plus widget capture.
- [ ] Open each actual PNG beside exact selected target PNG; inspect every region
  and state, fix→recapture any missing controls/clipping/layout/workflow issue.
  Font/icons ACCEPTED_COSMETIC; renderer differences limited/explained separately.
- [ ] Desktop: fresh inventory, reuse matching final binary or launch one instance;
  exact executable guard for r45 must be reviewed/tested before input. Observe→
  open PNG→one guarded action→open after. Exercise Apply/Cancel/no-op/selection/
  toggles and source/Result/stale transitions on owned fixtures. No blind retry.
- [ ] Confirm physical displayed points agree with typed samples and G4 consumer;
  sampling/engine PASS does not replace visual comparison or desktop mutation.
- [ ] Inspect final process/window state, Close unused agent QA instances normally,
  verify exact PID exit. Preserve unsaved user apps/TubeKit/other projects.

**Exit M4 verification:** no outstanding REQUIRED failure. CONTEXT_MISMATCH or
unviewed images stay explicit; do not silently downgrade required QA into PASS.

## T06 — inline review, delivery and checkpoint

**Create:** `REVIEW.html`, `REVIEW.md`, `VISUAL-QA.md`, `DESKTOP.md`,
`CODE-REVIEW.md`, `EVIDENCE.json` in the new review directory.

- [ ] Inline review sampler limits/count consistency, sharp-face/seam mapping,
  cache identity, read-only refresh, OCCT selection objects/cleanup and geometry
  vs recipe availability. Fix and rerun affected verification when needed.
- [ ] Provide actual→approved selector with immutable target references, final
  binary/source hashes, fixture/context manifests and all inspected states.
- [ ] Update QT-W04/W05/W06 and QT-G02 only for verified source overlay scope;
  QT-G08 per exact states. Keep picked/Results path/timing/unsupported gaps clear.
- [ ] Update CURRENT/latest PROJECT_STATUS and this plan's checks to observed
  exits, remaining work and process state. Present implementation for user review.

## Failure, rollback and self-review

Any unavailable/malformed/over-budget scene clears old Craft presentation and
preserves the document/cache/dirty state. Failed UI rendering must never invoke
generation or leave a misleading partial cutting wire. Cache failure does not
remove source geometry or discard saved user data. Rollback is scoped edits or
an existing prior executable, not deletion/reset/approved-snapshot rewrites.

Planning self-review: CV-01..08 map to T02 target/T03 math/T04 behavior/T05 visual;
raw+crafted sample budget is combined; frame/units/qualified identity and legacy
playback separation are explicit. Proposed files/APIs are distinguished from
current source. Native transport, OEM solver/full product/Machine claims remain
separate. PLAN-CHECKS records actual docs links/type/header/pin checks; it is not
product QA. User review remains the final step before an unreviewed UI delta is
bound. No new visual package exists at this planning checkpoint.
