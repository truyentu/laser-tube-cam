# Plan28 target delta — CV-R01

NOT_REVIEWED; only the new viewport representation CV-01…08 is being proposed.

- Inherit B07/SL shell geometry, ribbon groups, Library / Current context, Results columns, log, swatches and existing controls. Four CSS/ribbon assets remain byte-identical; see INHERITANCE.json. Do not replace the left hierarchy with B03's inspector.
- Replace fixed schematic boundaries with a review projection of raw/current role paths. White committed entry; red solid/dashed in/out; assigned-layer Cut/Engrave; white raw offset reference; orange dashed beam-off gaps; dotted selection/purple serial. Exact role colors/lead-entry/gap indicator are the proposed adaptation.
- Existing preview-status/message regions state current/missing/stale/errors; unobtrusive viewport reason/role legend proposed. No new Generate/Prepare/Apply toolbar button.
- Display retains Rendering mode, Serial number, Path starting and Coordinate axes. Native processing-path/highlight-lead observations are evidence, not automatically new product UI requirements.
- Recipe/timed playback unavailable remains disabled even when geometry is current. Result context shows existing source boundaries; no current-part Craft markers leak into Result/New.
- Craft, Settings/Assign, Nest/Sort/File dialogs retain existing approved/implemented contracts. Their layouts are not redesigned or reapproved by this package. workflow-demo.html is a separate TEST HARNESS, not a product dialog or engine. Non-overlay controls in the HTML shell are context-only.
- Fixture changes are explicit in FIXTURES.json. Native80x80/R5 is different context from targetD50/sharpRectangle; no full-screen/native/numeric parity PASS. F05 supplies the new same-context shell acceptance target for final Qt.
- Fonts and equivalent icons ACCEPTED_COSMETIC. Missing/clipped controls, wrong groups/layout/state/workflow remain blocking.

Widget mapping: #ribbon→RibbonToolbar; #parts-list→camLibrary; #tube-scene/#contours→camViewer/TubeViewerWidget; #preview-status/#message→MainWindow scoped status; #bindings→layer binding summary; #results→ResultsWidget; #event-log→LogWidget; #layer-colors→LayerPaletteWidget; existing basicCraftDialog/craftApply/craftCancel own authoring. New pure scene/API names remain PROPOSED in DESIGN.md.
