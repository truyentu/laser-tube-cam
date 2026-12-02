# TubeKit-inspired CAM — implementation handoff

2026-11-10. Handoff from the current approved scopes plus **approved B07**. This is an evidence/dependency map, not authorization or a claim of Qt/CAM implementation. Use APPROVALS.md as approval authority; PROJECT_STATUS.md and B07 plan as current work state. No subagents; no hardware scope.

## Selected references

**2026-11-11 R02 APPROVED:** user “ok,duyệt R02”; [decision](approval-decisions/2026-11-11-settings-layers-v1-r02.json), [selected Settings/Layers baseline](approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json), [SPEC](approved/TK-LAYERS-008/SL-R02-P1/SPEC.md), [B07 shell comparison](approved/TK-LAYERS-008/SL-R02-P1/FIDELITY.html), [Qt source/widget mapping](approved/TK-LAYERS-008/SL-R02-P1/QT-FIDELITY-MAP.md), [handoff](HANDOFF-SETTINGS-LAYERS-V1-R02.md). All 17 included states and SL-01…SL-04 are approved target design; B01–B07 selections remain unchanged. R01 stays evidence only. No Qt changes or native capture in this approval task. Next trace the accepted rules into model/stage/I/O/Qt tasks, then modify the existing Qt project with actual-capture comparison for each slice. Prepared historical pending labels are preserved.

**2026-11-10 fidelity correction:** [mandatory gate](ui-inspire/UI-FIDELITY.md), [R01 audit/comparison](reviews/ui-fidelity/2026-11-10-R01/AUDIT.md). Map approved regions/controls before code and compare actual Qt screenshots each slice. Existing code predates selected baselines; HTML QA does not establish Qt fidelity. Settings/Layers SL-R01-P1 shell drift confirmed, no approval; repair in R02 before using its delta for implementation. Computer Use capture failed twice this audit; Qt visual remains UNVERIFIED.

| Scope | Active baseline | Approved scope |
| --- | --- | --- |
| Main | TK-MAIN-001-B07-R01-P1 |9states/9contracts; exact empty layout excluded |
| Circle | TK-PART-001-B07-R01-P1 |6states/5contracts; staged wizard/errors/append |
| Import | TK-IMPORT-001-B02-R01-P1 |7states/5contracts |
| Profiles | TK-PROFILES-002-B02-R01-P1 |12states/5contracts |
| Craft | TK-CRAFT-003-B03-R01-P1 |18states/10contracts |
| Nest | TK-NEST-004-B04-R02-P1 |11states/6contracts |
| Sort/Simulation | TK-SORT-005-B05-R02-P1 |10states/5contracts |
| Files/Export | TK-FILES-006-B06-R02-P1 |16states/5contracts |
| Workflow | TK-FLOW-007-B07-R01-P1 |9states/6contracts; identity/revision/atomic locked guards/extended snapshot |
| Settings/Layers | TK-LAYERS-008-SL-R02-P1 |17states/4contracts; scoped B07 shell inheritance, catalogue8/editor/Assign/suggestions/view ownership |

Each selected BASELINE.json pins SPEC/functions/source/actual rendered images. Preserve declared adaptations and source gaps; approval does not establish CAD/solver/file/hardware acceptance. B07 shared-model rules and revised Main/Circle functions are APPROVED target design within their declared limitations; read [contract audit](review-tubekit-b07-workflow-contracts.md).

## Actual code audit (read-only, no build this batch)

| Finding | Evidence inspected | Implementation implication |
| --- | --- | --- |
| One document contains one profile/imported geometry, features/toolpaths/machine paths/G-code | `src/core/tube_document.h`, full structure | Multi-part library, multiple stock results/repeats/placement identities and per-part Craft need an explicit core data model, not just widget rows. |
| STEP/DXF import replaces document geometry and invalidates pipeline | `src/ui/DocumentController.cpp`, importStep/importDxf | Reconcile with approved append-to-library behavior and retain previous parts. Do not assume existing importer is a multi-document library. |
| Import completion can auto-call Generate; autoGenerateEnabled_ defaults true in MainWindow.h:105 | `src/ui/MainWindow.cpp` importComplete handler; `MainWindow.h` | Reconcile with ADR-003 user-initiated stages. Default true and importComplete wiring were inspected; preserve explicit user stage boundaries in the implementation plan. |
| generate dispatches a worker for the full runner; successful completion clears dirty | `DocumentController.cpp`, generate/onPipelineComplete | Separate document unsaved state from derived-artifact validity. Generating a toolpath is not saving the project. |
| Runner proceeds Recognition→Unwrap→Toolpath→Compensation→Ordering→Kinematics→PostProcess | `src/pipeline/PipelineRunner.cpp`, rebuildFrom | Define deliberate CAM stage commands and the ADR-002/003 boundary. No automatic one-button pipeline inferred from HTML. |
| Existing controller export writes G-code | `DocumentController.cpp`, exportGcode; MainWindow export wiring | Primary .ltcp writer/reader and snapshot persistence remain separate implementation work. `.review.json` in HTML is not that implementation. |
| Core has selection/feature overrides and pipeline state; UI widgets exist | `src/ui/DocumentController.h`, `src/core/tube_document.h`; `src/ui/MainWindow.cpp`, PartsListWidget/NestingResultsWidget/TubeViewerWidget/RibbonToolbar files | Reuse actual selection/view widgets after a focused code audit; do not copy prototype keys into production without a model/ownership plan. |

No `src/io/` directory or LtcpWriter/LtcpReader file was returned by the scoped source search. This is repository evidence, not a claim that every external branch was searched. ADR-002/003 and `spec-ltcp-intermediate-format.md` remain design inputs; serializer/parser/round-trip is not established by current review code. No product source edited or build/test suite rerun for this HTML/docs-only batch.

## Acceptance scenarios before implementation acceptance

1. Successful Create/Import appends exactly one part; errors/Cancel leave committed library/results unchanged; no automatic downstream processing.
2. Library checks, current context, contour selection and result checks have distinct stable ownership. Sorting never moves contour identity/placement geometry.
3. Craft applies only intended current-part contours, retains demand; real CAM validates geometry/units/tolerances. B07 proposed revisions invalidate affected results.
4. Explicit Nest preserves eligible locked results, handles demand versus repeats without over-allocation, gives atomic errors for insufficiency/locked stale or excess demand, and computes real geometry-aware span/remnant.
5. Sort/Simulation remain deliberate. Selected/all playback and stop/reset policies match the reviewed contract; timing/collision/path validation requires separate engine checks.
6. Save/Open restore real document/Craft/stock/order with documented versioning and atomic failure recovery; dirty differs from stale validity. B07 snapshot is tab-only.
7. `.ltcp` round-trip preserves units, IDs, layer intent, normals, paths, placement/repeat/order and metadata required by the actual spec. CAD imports and downstream machine acceptance require distinct tests. No OEM EPF decryption/compatibility assumed.

## Remaining scope / sequence

B07 visual/function design approved2026-11-10:14 revised Main/Circle contracts and6 integration contracts. Next create an implementation plan from selected baselines and the code audit, with real core tests at boundaries and targeted Qt verification. B07 snapshot/title/spec historical pending/proposed text remains unchanged; registry and decision establish current approval. Settings/Layers/Reports, advanced Craft/authoring and full TubeKit parity remain separately OPEN/DEFERRED. TubeHMI/Machine UI, motion/I/O/commissioning are outside this CAM track.
