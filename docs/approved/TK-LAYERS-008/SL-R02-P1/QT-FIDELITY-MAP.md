# Qt fidelity handoff — mapping before implementation

This is a source audit, not implemented Qt or visual PASS. Selected B07 remains authority for inherited screens. New Settings/Layers controls require exact R02 approval. Do not derive the Qt shell from R01.

| Target region / control | Existing Qt location (observed source) | Required repair / capture |
| --- | --- | --- |
| Title27 / ribbon105,8 groups and SVGs | `MainWindow.cpp:204` setupRibbonToolbar, `ribbonToolbar_`; `RibbonToolbar.cpp`, `RibbonToolbarLayout.cpp`, `RibbonGroup.cpp` | Map each B07 tool ID/label/icon/group to QToolButton. Most widgets have no objectName; proposed names `camRibbon`, `toolSelect`, etc. must be added and verified, not assumed present. Preserve groups/order at1366px. Record native frame versus client title treatment. |
| Library x0,w296 | `MainWindow.cpp:244` setupPartsListPanel, `partsListDock_`, `partsListWidget_`; `PartsListWidget.cpp` | Existing resize260/min220 is not B07. Retain Add/stock/place/checks/cards/demand/footer. Measure actual dock separators and client coordinates. |
| Viewport x299,y132,w1037,h464 | `MainWindow.cpp` setupCenterPanel, `viewer_`; `TubeViewerWidget.cpp:264` existing objectName `tubeInfoOverlay` | Seed same part/result/selection/capabilities. Real CAD scene may differ from fixture; evaluate shell and scene separately. Do not mask chrome. |
| Playback inside viewport bottom | `MainWindow.cpp:522` setupAnimationPanel, `progressSlider_`; `AnimationController.cpp` | Move/size only after tracing controller ownership. Capture stopped/selected/result/stale states, not only an empty viewport. |
| Results/Log y600,h145,65%/35% | `MainWindow.cpp:286` nestingDock_/nestingResults_; `NestingResultsWidget.cpp:25`8 columns, :49/:53 tabs; LogWidget | Existing Results/Log tabs and120px differ from side-by-side B07. Use7 approved headers, preserve lock/current/check semantics. New stale details fit existing cells/context. |
| Layer strip x1339,w27 | `MainWindow.cpp:263` layerDock_, fixed34; `LayerPanelWidget.cpp:22` fixed32 | Match27px target,8 swatches only after new delta approval; click remains view-only. Don't bind Assign to swatch. |
| New Project layers / Assign dialogs | No matching catalogue/Assign widget identified. `dialogs/PreferencesDialog.cpp` is not automatically this editor | New scoped widgets after approval; stable LayerId, staged atomic Apply/Cancel, protected intents, validation and focus. Proposed objectNames must be recorded with source file/actual coordinates when built. |

`LayoutDiagnostics.cpp` currently emits geometry JSON via `LTC_LAYOUT_REPORT`. It does not capture screenshots. Before claiming any Qt screen is finished: build correct Machine-OFF binary, record executable SHA/time/config; seed fixture; set **client1366×768/DPR1/en-US**; capture actual render via working Computer Use or app-owned harness (including OpenGL and dialogs); open beside exact selected PNG; findings→fix→recapture. Missing usable image = UNVERIFIED. Different fixture = CONTEXT_MISMATCH for full-state acceptance. No global pixel score grants approval.

Capture slices: (1) populated B07 shell/part context, (2) result context + playback/placement + lock/checks, (3) Select/Display/View/File/Add menus and existing approved wizard slices, (4) after R02 approval Project layers/default/L8/metadata/invalid/intent, (5) Assign selected/all/filter/empty/Mixed/Cancel/stale/import/dirty. Use selected state IDs/hashes, not latest filename. Do not wait for all Qt features before checking slice1.

No Qt edits/build/launch/native capture were performed for R02 authoring. Previous audit's Computer Use capture timed out twice; its old binary/window state is historical and must be freshly observed if used.
