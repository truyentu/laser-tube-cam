# Settings/Layers — scoped text rendering and final visual QA

User authorized this next cycle on2026-11-11. Execute inline in this existing
workspace; no agents, worktree, commit or approved/prepared changes.

**Goal:** correct the R02 heading regression introduced by dialog-wide grayscale,
retain improved small captions/radio, investigate chevron coverage, then capture
five final states and audit shell with explicit context boundaries.

**Authority:** registry-selected TK-LAYERS-008-SL-R02-P1,
manifest2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010.
Reference crops and previous final PNGs in reviews/qt-layers-raster-r01 opened.

**Design already approved:** retain exact R02 hierarchy/geometry/copy/English,
live widgets and behavior. Rendering implementation can be tuned to that target.
Options considered: dialog-wide grayscale (current, harms heading), native-only
(earlier, harms small captions), or selective raster surfaces (preferred if probe
and actual captures demonstrate improvement). No new product choice or layout.

**Architecture investigation:** independent Qt diagnostic renders heading font
weights/hints/surface formats without product changes. Use its results to scope
the current raster effect or a live label renderer; do not replace controls with
reference pixels. Keep source font settings local. Chevron diagnostic varies only
vector parameters/coverage, never sample-copy approved pixels into artwork.

**Files:** LayerDialogs.cpp for scoped rendering; generator/chevron PNGs only if
diagnostic establishes an improvement; LayoutDiagnostics only if required to audit
actual common context, never to fabricate production solver state. New raw evidence
under debug_output/qt-layers-font-r01; new review docs/reviews/qt-layers-font-r01.

- [x] Fresh desktop observation; minimized guard blocked capture; native restore
  then fresh Pillow/GDI image02 confirmed QAtriangleL2/Craft1/hash18dc5f97….
- [x] Archive old source/exe; close observed QA app; process absent before relink.
  After-close capture found no window; retain receipt, no replay.
- [x] Diagnostic RED: title and count-caption reference/previous actual opened.
  Probe supported fonts/hints/surface formats; record metrics and images.
- [x] Implement smallest supported heading correction; compile/capture Assign
  and Editor; open native-size pair and measure. Retain experiment evidence.
- [x] Probe chevron mathematically; retain only supported visual improvement.
- [x] Final Debug/MachineOFF build, then57relevant CTests after linking.
- [x] Final5states client1366×768/DPR1; open each actual/reference pair; findings
  per region. Context mismatch cannot grant whole-workspace PASS.
- [x] Capture part and result shell context; inspect actual fixture/capability
  differences; audit geometry/panels/icons separately from real OCCT scene.
- [x] Fresh final-binary desktop editor/Assign smoke for render/input changes.
  Avoid needlessly repeating unchanged full path; pin scope/hash accurately.
- [x] Verify evidence/links/approved integrity; update entry/CURRENT/status.

Validation: visual before→after captures and existing meaningful behavior tests;
no QSS-constant unit tests or pixel threshold used as visual acceptance. CMake
targets layer_ui_tests,laser-tube-cam-ui Debug parallel2; CTest regex
`^(ImportOptions|LayerAssign|LayerUi|PipelineState|ProjectLayers|SelectionManager|TubeInfoFormat)\.`.
Use unique capture attempts; do not relink while desktop app is open. No Save/Open,
Reports/advancedCraft, machine/hardware/solver/export/persistence implementation.

Completed QA cycle: [review/findings](../../reviews/qt-layers-font-r01/FINDINGS.md), finalhash37b6…, desktopr08. Strict residual visual and common production context gates remain open; no implementation acceptance.
