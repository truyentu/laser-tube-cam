# Plan22 T03 — Source provenance and widget mapping

Updated: 2026-11-13 10:18 +07:00

## Authority and inspection order

1. `docs/APPROVALS.md` selects the frozen baselines. The registry manifest
   hashes, not directory recency, select the implementation target.
2. `docs/plans/qt-cam/22-basic-workflow-closure.md` defines T03, F-A–F-E/F-S,
   the T04–T11 owners and the accepted cosmetic exception.
3. `docs/plans/qt-cam/basic-workflow-v1-coverage.md` reconciles 60 functions,
   17 Settings/Layers states and A01–A24 without changing approval status.
4. The active handoff records direct inspection of B07 workspace/add-menu/chooser/
   parameters, SL workspace/editor/assign/intent, B04 nest/manual-placed/
   placement-menu, B05 sort-menu/sort-manual and B06 export-preview/dirty; actual
   R09 workspace/editor/assign, R11 chooser/import, R14 dirty, R21 preview,
   R23 Nest, R24 Manual Sort and R32 mixed/menu/stale. In this continuation,
   B07 workspace/R09 workspace and B04 Nest/R23 Nest were reopened directly.
   Other indexed PNGs remain historical evidence until inspected in their task;
   existence/hash does not mean viewed.
5. [STATE-MATRIX.json](STATE-MATRIX.json) pins 40 rows across all ten selected
   baselines, with 31 existing actual capture/layout records. Nine missing
   destinations/captures are explicit. RUN.json is absent in some old captures;
   their executable hash is UNKNOWN in this index, rather than guessed from
   the directory name. The r24-manual-sort folder actually pins an R23 binary.

## Renderer and context classification

| Evidence | What it proves | What it does not prove |
|---|---|---|
| Approved B07/SL/B04/B05/B06 PNG | Frozen shell, groups, panel hierarchy, labels, control placement and reviewed state | Native TubeKit internals or current Qt behavior |
| Qt `client.png` + layout / available `RUN.json` | Actual QWidget/layout/state at the recorded client size; available RUN pins binary hash | Native desktop parity, final-hash evidence if RUN missing, production solver or machine path |
| Qt `occt-framebuffer.png` / R32 scene | Result-owned profile envelope and transformed source boundary in the real Qt viewer | Arbitrary CAD solid acceptance or equality with schematic approved renderer |
| GDI/Pillow desktop receipt | Guarded foreground interaction/capture for the exact executable/window | Native Computer Use capability, other apps/DPI/occlusion |

R09/R11/R14/R21/R23/R24 app captures use a schematic or presentation fixture;
R31/R32 include bounded result-owned data and, in R32, an OCCT/profile-envelope
renderer. The approved screenshots are schematic review fixtures. Therefore rows
whose renderer/fixture differs retain `CONTEXT_MISMATCH` even when controls and
workflow are verified.

## Approved region → Qt widget/object → source → owner

| Approved region / control | Qt widget or objectName | Source file | Plan owner / change boundary |
|---|---|---|---|
| Ribbon groups, Nest/Sort/File/Help | `camRibbon`, `ribbonGroup-*`, actions `tool-nest`, `tool-sort`, `review-export`, `new-project`, `open-snapshot`, `save-snapshot` | `src/ui/RibbonToolbar.cpp`, `src/ui/RibbonToolbarLayout.cpp` | T04 shell; T08–T10 only change enabled state/route, not shell hierarchy |
| Library cards, demand, Add part, manual stock, Place | `camLibrary`, `partRow`, `partDemand-*`, `addPart`, `newManualStock`, `placeCheckedPart` | `src/ui/PartsListWidget.cpp` | T04/T05 navigation and source identity; T08 placement scope |
| Current context and actions | `currentContext`, `contextIdentity`, `contextSummary`, `contextExportCurrent`, `contextSortCurrent`, `contextManualStock`, `contextPlacePart` | `src/ui/PartsListWidget.cpp`, `src/ui/LayerContextWidget.cpp` | T04 shell; T08–T10 result-owned routes |
| Results table, empty state and log | `camResults`, `nestingTable`, `resultsEmpty`, `camLog` | `src/ui/NestingResultsWidget.cpp`, `src/ui/LogWidget.cpp` | T04 Results/lock/navigation; T08 result ownership |
| Layer strip / active view | `layerContextContent`, `viewLayer1`…`viewLayer8`, `contextViewState` | `src/ui/LayerContextWidget.cpp`, `src/ui/LayerPanelWidget.cpp` | T04 shell; T06 eight-layer semantics |
| Playback strip | `camPlayback`, `playbackScope`, `placementStrip` / `placement-*` | `src/ui/MainWindow.cpp`, `src/ui/PlacementStripWidget.cpp` | T04 shell; T09 review playback |
| Add/Circle wizard | `addPartDialog`, `standardPartDialog`, `profileCircle`, `circleDiameter`, `circleLength`, `circleWall`, `circleLeftAxis`, `circleRightAxis`, `circleBack`, `circleNext`, `circleCancel`, `circleError` | `src/ui/MainWindow.cpp`, `src/ui/dialogs/StandardPartDialog.cpp` | T05 staged append; import reader/options are a distinct B02 scope |
| Import mapping | `importRecognize`, `importSourceKey`, `importTarget`, `importMappingPreview`, `importAcknowledge`, `importCommit`, `importCancel` | `src/ui/dialogs/ImportLayerDialog.cpp` | T05 explicit mapping/atomic commit |
| Layer editor | `layerCatalogue`, `layerRow1`…`layerRow8`, `layerFieldsScroll`, `layerFields`, `layerRole`, `layerIntent`, `layerReadiness`, `layerError`, `layerImpact`, `layerApply`, `layerCancel` | `src/ui/dialogs/LayerDialogs.cpp` | T06 editor/transaction; T07 owns missing Craft intent |
| Assign dialog | `assignSelected`, `assignAll`, `assignFilter`, `assignTarget`, `assignCounts`, `assignImpact`, `assignApply`, `assignCancel` | `src/ui/dialogs/LayerDialogs.cpp` | T06 selected/all/filter/current-part guards |
| Nest / manual stock | `nestDialog`, `manualStockDialog`, `nestAppliedTo`, `nestPartsTable`, `nestParameters`, `nestTailPlacement`, `nestConfirm`, `nestCancel`, `manualStockConfirm`, `manualStockCancel` | `src/ui/dialogs/LayerDialogs.cpp` | T08 bounded stock/placement; geometry remains separate |
| Placement menu | `placementMenuDialog`, `placementClose`, `placementEarlier`, `placementLater`, `placementRemove` | `src/ui/dialogs/LayerDialogs.cpp` | T08 stable result-owned placement actions |
| Manual Sort | `manualOrderList`, `manualMoveUp`, `manualMoveDown`, `manualFinish`, `manualCancel` | `src/ui/dialogs/LayerDialogs.cpp` | T09 staged result order |
| Export preview | `resultExportDialog`, `exportScope`, `exportFilename`, `exportPreviewText`, `exportBuildPreview`, `exportDone`, `exportCancel`, `exportError` | `src/ui/dialogs/ResultExportDialog.cpp` | T10 read-only review preview; codec/LTCP remains G0 |
| Dirty New/Open/Save | `dirtyCancel`, `dirtyDiscard`, `dirtySave`, `saveSnapshotDialog`, `openSnapshotDialog`, `snapshotFilename`, `snapshotConfirm`, `snapshotCancel`, `retainedSnapshotChoice` | `src/ui/ProjectSessionFlow.cpp`, `src/ui/MainWindow.cpp` | T11 session coordinator; disk/restart persistence remains open |
| Review capture / fixture | `layerReviewScene`, `LTC_UI_REVIEW_STATE`, `LTC_UI_REVIEW_SCENE`, `LTC_UI_CAPTURE_DIR`, `LTC_LAYOUT_REPORT` | `src/ui/LayerReviewScene.cpp`, `src/ui/LayerReviewFixture.h`, `src/ui/LayoutDiagnostics.cpp`, `src/ui/MainWindow.cpp::prepareReviewCapture` | T03 evidence only; do not treat fixture paint as a producer |

## Source-to-evidence rules

- `LayerReviewFixture.h` is a bounded review fixture with display aliases and
  integer contour IDs. It is useful for shell/state capture but is not an
  import reader, solver or production geometry source.
- `LayerReviewScene.cpp` paints the review scene. R32 additionally composites
  the actual OCCT framebuffer in `LayoutDiagnostics.cpp`; the matrix labels this
  renderer difference instead of hiding it with a mask or tolerance.
- `LayoutDiagnostics.cpp` writes `layout.json` and dialog/menu child PNGs.
  `tools/capture-qt-workspace.py` writes `RUN.json`. Old direct diagnostic runs
  may lack RUN.json. The helper enforces a unique direct child under
  `debug_output/qt-workspace-r02`; the app also refuses capture overwrite.
- `MainWindow.cpp` routes the existing widgets/dialogs. T03 maps existing
  objectNames only; it does not authorize enabling disabled Basic Craft, Y/Face
  Sort, production export or other dependency-gated actions.
- The matrix is a handoff for T04–T11. Each implementation task must capture a
  fresh actual image against the exact selected PNG after code changes and must
  supersede old hashes rather than reusing another binary's acceptance.

## Open mapping gaps

1. Basic Craft has selected B03 reference images but no proven Qt destination or
   committed intent owner. T07 must add the UI/intent contract before claiming
   coverage.
2. T04/T06 need the F-A/F-B multipart fixture on the final candidate; R09
   Settings/Layers captures are regional and do not prove cross-part identity.
3. R31/R32 verify bounded result-owned stock/profile-envelope behavior, while
   the selected schematic nest/viewport remains a different renderer/context.
4. T11 has in-process snapshot receipts; restart/disk LTCP persistence is a
   separate G0 gate.
5. The T02 mutable ledger was corrected during this audit: all60 exact function
   titles now come from selected BASELINE.json. F05/F06/F07 are current/checks,
   contour selection and requested quantity; S01/S02 are Y/Face; E01/E02 are
   session dirty/snapshot; W01–W06 retain their actual integrated contracts.
   Frozen registry/approval bytes were untouched.
