# View group — source audit and implementation design

2026-11-15; proposed target, not approved. User requested full first group in supplied comparison, interpreted as Select/Display/View/Measure.

## Options

| Option | Trade-off | Recommendation |
| --- | --- | --- |
| Complete the four controls in one bounded View slice | Shared context/selection/camera state can be verified together; needs exact new UI review | Recommended |
| Only enable seven existing View presets | Smaller change, leaves the reported group incomplete | Insufficient for request |
| Copy all native behavior including localization and unsupported contour types | Larger than current producers and English/eight-layer decisions | Separate later scope; do not imply support |

## Current source audit

- `RibbonToolbar.cpp::setupViewGroup`: three Select actions appended by MainWindow; Display only Rendering/Serial/Path starting/Coordinate axes; View seven entries in centered WorkspaceMenu; Measure unsupported/disabled.
- `MainWindow.cpp::setupRibbonToolbar`: source selection commands bound directly to DocumentController; explicit Result-context routing must be checked when extending.
- `TubeViewerWidget.cpp::setViewPreset`: current Front=Yneg, Rear=Ypos, Left=Xneg, Right=Xpos; native observed Front is a section normal to tube axis. Project tube length=+X; target Front=X-axis end view. Proposed camera directions: Front look +X, Rear look −X, Left look +Y, Right look −Y, Top look −Z, Bottom look +Z. “look” means eye-to-target direction; use documented OCCT API semantics during implementation.
- `mousePressEvent/mouseMoveEvent`: left drag orbit, MMB pan, lacks native Ctrl/Shift+MMB semantics. Measure/picked-point state is absent.
- R46 actual empty desktop captured/opened; no new populated Qt run or regression tests in this source/design task.

## Components and data flow

1. `ViewPreferences`: session rendering/overlay flags, theme and camera. Never edit project or invalidate CAM. Existing four flags remain compatible.
2. `SelectionQuery`: current qualified contour inventory + type/layer/planar-face/path-length filters. Advanced captures context/document token; computes detached set, then commits selection atomically. Native unknowns stay separate from proposed target semantics. No assignment to layer by selecting a layer.
3. `MeasureController`: Idle→AwaitStart→AwaitEnd→Complete/Idle. World coordinates in mm from the actual visible model, preserving placement transform exactly once. Euclidean distance and signed deltas. Clear on context change; never infer millimeters from pixel distance.
4. `TubeViewerWidget`: actual overlays/camera/hit-testing. Cut direction/beam-off/normals from current geometry or immutable current cache. Empty/stale/unsupported data disables relevant controls and clears stale overlays. Section adapter requires explicit profile-plane support; no invented CAD intersection.

No refactor outside this View slice. No recipe, postprocessor, automatic Craft/Nest/Sort, file schema or hardware changes.

## UI mapping

| Region/control | Reference | Existing Qt / target binding |
| --- | --- | --- |
| View group x3..201, y27..132 | B07/CV-R02 ribbon | RibbonToolbar ribbonGroup-View; keep199px group |
| Select x8 y108 width206,13 rows | Native02 | tool-select → compact QMenu; qualified query |
| Layer submenu adjacent;8 rows | Native19 (10 native) + SL8 decision | project LayerIds1..8; no L9/L10 addition |
| Advanced312×635 center | Native04 | staged selection dialog; VW-02 |
| Display x56 y108 width254,14 rows | Native06 | displayMenu/Display; expanded actions |
| View x103 y108 width144,7 rows | Native08 | viewMenu, presets; compact popup is explicit delta |
| Measure tooltip in viewport; log in existing bottom-right | Native12/13 | tool-measure + transient controller |

## Capture/behavior matrix

14 candidate states: workspace/select/layer/advanced/invalid/display/theme/language/view/front/measure-ready/measure-first/measure-result/empty. In implementation additionally require supported Part + Result + raw/current/stale, selection preserved, background miss, modal Cancel/no-op/error/context race, gesture modifiers and reopen/New/Open clearing; do not claim these from HTML alone.
