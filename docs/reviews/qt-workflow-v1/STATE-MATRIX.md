# Plan22 T03 ? state / fixture matrix

Final R40 captures/inspection are indexed in [EVIDENCE.json](EVIDENCE.json) and
[COVERAGE-FINAL.md](COVERAGE-FINAL.md). The T03 rows below retain their historical
pre-implementation evidence and do not override that final-hash disposition.

Authority: `docs/APPROVALS.md` -> exact selected `BASELINE.json`. This is a
handoff/index, not an approval or a new QA run. Full PNG SHA-256, manifest pins,
actual executable identity, dialog bounds, selection/current/locks/stale and
capture context are in [STATE-MATRIX.json](STATE-MATRIX.json). Missing run/hash
or checked-ID fields remain explicit; a directory name is never a binary pin.

Normalized target: **client1366x768, DPR1, en-US**. Font/raster differences and
equivalent icons are `ACCEPTED_COSMETIC`; clipping, missing controls, wrong layout
or state/workflow still fail. GDI raw desktop frames are separate evidence.

## Fixtures

| Fixture | Required context |
|---|---|
| F-A | Real Circle D100/t2 sources A L100/B L200, demand1 each; stock6000/gap2/tail0. Mixed2/span302/remnant5698. Remove B -> span100/remnant5900, only B unplaced1. |
| F-B | F-A plus C D80/t2/L100. Different section is rejected without partial commit. |
| F-C | D100/t2/L100 demand3; locked stock with1 and current stock with2. Span100/202, remnant5900/5798. Current differs from checked. |
| F-D | Stock6000/two L100/gap2/repeats3: span202/remnant5798 per stock, six placed/three stocks. Repeats does not multiply span. |
| F-E | Two source PartIds may share local contour IDs. Catalogue8/protected L1 Cut/L8 Engrave, unused L7. A real Hole requires provenance; synthetic Hole is DIAGNOSTIC_FIXTURE. |
| F-S | Reproduce exact approved state at1366x768/DPR1; synthetic/schematic and real OCCT evidence remain separate. |

R32 scene-mixed is a **variant**, not exact F-A/F-B: demands3/2/1; additional
locked manual stock with3 placements, and C is D80/L200. Its current result
does have mixed2/span302/remnant5698. R09 layer fixture has synthetic Hole/Mark
bindings and no imported geometry. These contexts cannot establish full-state
visual parity or a real import/solver workflow.

## Capture rows

Full hashes and actual field values are indexed by row ID in the JSON. Reference
links below are the registry-selected package, including B07 Part/Flow subsets.

| Row / owner | Exact selected PNG | Existing actual PNG | Fixture / expected scope | Disposition |
|---|---|---|---|---|
| shell-source / T04 | [TK-LAYERS-008 / workspace.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/workspace.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-workspace/client.png) | F-S/F-E; pA current, contour1 selected; pA checked, pB unchecked; rA locked, all results fresh | CONTEXT_MISMATCH |
| shell-result / T04 | [TK-MAIN-001 / workspace.png](../../approved/TK-MAIN-001/B07-R01-P1/screens/workspace.png) | [actual](../../../debug_output/qt-workspace-r02/r32-opaque-mixed/client.png) | F-A/F-B variant; Result current independent of checked source; Result/Log seven columns, locks, Pn strip; source/result navigation | CONTEXT_MISMATCH |
| shell-empty / T04 | [TK-LAYERS-008 / empty.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/extra-r02/empty.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-empty/client.png) | F-S empty; No sources/results; Project layers remains available; Assign/result actions disabled | RECHECK |
| add-menu / T04/T05 | [TK-MAIN-001 / add-menu.png](../../approved/TK-MAIN-001/B07-R01-P1/screens/add-menu.png) | No valid capture yet | F-S; Add menu preserves source/context; Standard part and Import destinations | CAPTURE_REQUIRED |
| display-menu / T04 | [TK-MAIN-001 / display-menu.png](../../approved/TK-MAIN-001/B07-R01-P1/screens/display-menu.png) | No valid capture yet | F-S; View-only display checks/overlays; no dirty/binding mutation | CAPTURE_REQUIRED |
| view-menu / T04 | [TK-MAIN-001 / view-menu.png](../../approved/TK-MAIN-001/B07-R01-P1/screens/view-menu.png) | No valid capture yet | F-S; Approved presets; selected state and no document mutation | CAPTURE_REQUIRED |
| circle-chooser / T05 | [TK-PART-001 / chooser.png](../../approved/TK-PART-001/B07-R01-P1/screens/chooser.png) | [actual](../../../debug_output/qt-workspace-r02/r11-circle-chooser/client.png) | F-A append; Circle chooser; source IDs/current/checks preserved until final commit | REGIONAL_RECHECK |
| circle-parameters / T05 | [TK-PART-001 / parameters.png](../../approved/TK-PART-001/B07-R01-P1/screens/parameters.png) | [actual](../../../debug_output/qt-workspace-r02/r11-circle-parameters/client.png) | F-A append; Diameter -> parameters; Back/Cancel/invalid/Confirm atomic append; L1 default independent of view layer | REGIONAL_RECHECK |
| import-options / T05 | [TK-IMPORT-001 / import-options.png](../../approved/TK-IMPORT-001/B02-R01-P1/screens-v2/import-options.png) | No valid capture yet | F-A/F-E; File preview, section/extrusion and import options per exact B02; layer mapping does not prove these branches | UI_CAPABILITY_AUDIT_REQUIRED |
| profile-section / T05 | [TK-PROFILES-002 / square-section.png](../../approved/TK-PROFILES-002/B02-R01-P1/screens-v2/square-section.png) | No valid capture yet | F-S/B02; Non-Circle dimensions/radius/end forms; preserve capability boundary if producer absent | UI_CAPABILITY_AUDIT_REQUIRED |
| import-layer-map / T05 | [TK-LAYERS-008 / import.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/import.png) | [actual](../../../debug_output/qt-workspace-r02/r11-import-mapping/client.png) | F-E; Recognize marking ON/OFF; source key/target, unknown-key acknowledgement; no automatic stages; exact asset/hash at T05 | REGIONAL_RECHECK |
| craft-start / T07 | [TK-CRAFT-003 / start-batch.png](../../approved/TK-CRAFT-003/B03-R01-P1/screens-v3/start-batch.png) | No valid capture yet | F-E; Current PartId+epoch+contour owner; batch staged Apply/Cancel/invalid/no-op; direct placement geometric branch separate | OPEN_UI_OR_INTENT |
| craft-lead / T07 | [TK-CRAFT-003 / lead-arc.png](../../approved/TK-CRAFT-003/B03-R01-P1/screens-v3/lead-arc.png) | No valid capture yet | F-E; Lead conditional fields/filter/scope and atomic intent; no fabricated lead path | OPEN_UI_OR_INTENT |
| craft-comp / T07 | [TK-FLOW-007 / compensation.png](../../approved/TK-FLOW-007/B07-R01-P1/screens/compensation.png) | No valid capture yet | F-A/F-E; Per-part Compensation/revision/stale and snapshot; staged Cancel/no-op | OPEN_UI_OR_INTENT |
| craft-micro / T07 | [TK-CRAFT-003 / micro-count.png](../../approved/TK-CRAFT-003/B03-R01-P1/screens-v3/micro-count.png) | No valid capture yet | F-E; Count/interval/type/path-length filter and staged intent; picked-point branch separate | OPEN_UI_OR_INTENT |
| nest-dialog / T08 | [TK-NEST-004 / nest.png](../../approved/TK-NEST-004/B04-R02-P1/screens/nest.png) | [actual](../../../debug_output/qt-workspace-r02/r29-final-nest-dialog/client.png) | F-S/B04 diagnostic; Applied-to, per-section stock/available, gap/tail, Tail/Common-line controls, Confirm/Cancel; Rectangle envelope is not Stadium geometry | REGIONAL_RECHECK |
| shared-dialog / T08 | [TK-NEST-004 / nest.png](../../approved/TK-NEST-004/B04-R02-P1/screens/nest.png) | [actual](../../../debug_output/qt-workspace-r02/r31-verified-shared-dialog/client.png) | F-A/F-B variant; Same-section source lengths share stock policy; current source can differ from section representative | CONTEXT_MISMATCH |
| placement-menu / T08 | [TK-NEST-004 / placement-menu.png](../../approved/TK-NEST-004/B04-R02-P1/screens/placement-menu.png) | [actual](../../../debug_output/qt-workspace-r02/r32-opaque-menu/client.png) | F-A/F-B variant; Body/Pn pick; Close no-op, Earlier/Later/Remove; stable IDs and lock; source demand unchanged | CONTEXT_MISMATCH |
| result-scene / T08 | [TK-FLOW-007 / nested.png](../../approved/TK-FLOW-007/B07-R01-P1/screens/nested.png) | [actual](../../../debug_output/qt-workspace-r02/r32-opaque-mixed/client.png) | F-A/F-B variant; Result owns stock/placements/contours; current mixed2/span302/remnant5698; extra locked stock and D80 source are a context delta | CONTEXT_MISMATCH |
| sort-menu / T09 | [TK-SORT-005 / sort-menu.png](../../approved/TK-SORT-005/B05-R02-P1/screens/sort-menu.png) | [actual](../../../debug_output/qt-workspace-r02/r24-sort-menu/client.png) | F-C/F-S variant; Y/Face/Manual entries; Y/Face have no geometric producer; do not claim TK-S01/S02 implemented | DEPENDENCY_OPEN |
| manual-sort / T09 | [TK-SORT-005 / sort-manual.png](../../approved/TK-SORT-005/B05-R02-P1/screens/sort-manual.png) | [actual](../../../debug_output/qt-workspace-r02/r24-manual-sort/client.png) | F-C/F-S variant; Current result rB; staged Move up/down/Finish/Cancel; keep placements/accounting/source unchanged | REGIONAL_RECHECK |
| review-playback / T09 | [TK-SORT-005 / simulation-playing.png](../../approved/TK-SORT-005/B05-R02-P1/screens/simulation-playing.png) | [actual](../../../debug_output/qt-workspace-r02/r24-result-playback/client.png) | F-C/F-S variant; Current/Selected, Play/Pause/Stop/speed/seek; ordinal review distinct from timed path simulation | PARTIAL |
| export-preview / T10 | [TK-FILES-006 / export-preview.png](../../approved/TK-FILES-006/B06-R02-P1/screens/export-preview.png) | [actual](../../../debug_output/qt-workspace-r02/r22-export-preview/client.png) | F-C/F-D variant; Current != checked; Current/Selected/All, validation, read-only stock/repeats summary; no file written | REGIONAL_RECHECK |
| session-dirty / T11 | [TK-FILES-006 / dirty.png](../../approved/TK-FILES-006/B06-R02-P1/screens/dirty.png) | [actual](../../../debug_output/qt-workspace-r02/r15-session-dirty/client.png) | F-A; Dirty New/Open Save/Discard/Cancel; Cancel nested Save clears destination | REGIONAL_RECHECK |
| session-save / T11 | [TK-FILES-006 / save.png](../../approved/TK-FILES-006/B06-R02-P1/screens/save.png) | [actual](../../../debug_output/qt-workspace-r02/r14-session-save/client.png) | F-A; Validate .review.json; retained in-process deep copy only; no disk persistence | REGIONAL_RECHECK |
| session-restore / T11 | [TK-FILES-006 / open-retained.png](../../approved/TK-FILES-006/B06-R02-P1/screens/open-retained.png) | [actual](../../../debug_output/qt-workspace-r02/r15-session-restored/client.png) | F-A; Restore resets transient checks/selection/playback; old generation drafts rejected | REGIONAL_RECHECK |
| stale-result / T08/T10/T11 | [TK-LAYERS-008 / stale.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/stale.png) | [actual](../../../debug_output/qt-workspace-r02/r32-opaque-stale/client.png) | F-A/F-B variant; Source demand/process edit stales affected result; clears viewport; blocked actions preserve source | CONTEXT_MISMATCH |
| sl-editor / T06 | [TK-LAYERS-008 / editor.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/editor.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-editor/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-metadata / T06 | [TK-LAYERS-008 / metadata.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/metadata.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-metadata/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-invalid / T06 | [TK-LAYERS-008 / invalid.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/invalid.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-invalid/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-assign / T06 | [TK-LAYERS-008 / assign.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/assign.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-assign/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-all / T06 | [TK-LAYERS-008 / all.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/all.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-all/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-mixed / T06 | [TK-LAYERS-008 / mixed.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/mixed.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-mixed/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-no-selection / T06 | [TK-LAYERS-008 / no-selection.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/no-selection.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-no-selection/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-suggestions / T06 | [TK-LAYERS-008 / suggestions.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/suggestions.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-suggestions/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-intent / T06 | [TK-LAYERS-008 / intent.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/intent.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-intent/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-engrave / T06 | [TK-LAYERS-008 / engrave.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/engrave.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-engrave/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-result / T06 | [TK-LAYERS-008 / result.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/result.png) | [actual](../../../debug_output/qt-workspace-r02/r09-final-result/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-import-blocked / T05 | [TK-LAYERS-008 / import-blocked.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/import-blocked.png) | [actual](../../../debug_output/qt-workspace-r02/r11-import-blocked/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |
| sl-dirty / T11 | [TK-LAYERS-008 / dirty.png](../../approved/TK-LAYERS-008/SL-R02-P1/qa/screens-r02/dirty.png) | [actual](../../../debug_output/qt-workspace-r02/r15-session-dirty/client.png) | F-E/F-S; 8-layer catalogue/protected roles; Assign current PartId, Selected/All/filter; optional unset != 0; metadata versus process revisions; Apply/Cancel/no-op/error/context guards | REGIONAL_RECHECK |

## Reproduction and acceptance boundaries

- Existing `tools/capture-qt-workspace.py` with exact `--review-build r32`
  supports layer, Nest, placement, result scene, Manual Sort, playback and
  export states listed in its argparse choices. Use a new unique direct child
  of `debug_output/qt-workspace-r02`; never overwrite an attempt.
- Circle/import/session/shared-dialog are supported by `prepareReviewCapture`
  but not all are exposed by the current capture CLI. T05/T08/T11 own exposing
  those exact bounded selectors and recording input asset/hash; do not claim
  a reproducible public selector or invent a missing image.
- Shell menu captures Add/Display/View are missing. T04 must capture actual
  menus through guarded desktop input or add an app-owned capture state.
- Basic Craft has no valid Qt destination or intent receipt. T07 must implement
  approved UI/intent; disabled ribbon actions cannot close it.
- Historical `r24-manual-sort` was actually captured from an R23 executable;
  `RUN.json` records hash416d53d6... . It is not final R24 evidence. Likewise
  `r23-nest-dialog2` predates corrected B04 controls; T08 uses R29/R31 as the
  latest starting reference and captures the final candidate again.
- Every task refreshes relevant source/actual images, then verifies on the
  changed binary. Final UI, behavior, baseline integrity and engine acceptance
  remain four separate decisions. No full-state PASS across context mismatch.
