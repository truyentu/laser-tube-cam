# Industrial HMI UI/UX Comprehensive Polish (`r66`) Implementation Plan

> **For agentic workers:** Execute sequentially with strict preservation of all `60` historical binaries (`r02..r65.exe`), `16/16` frozen `docs/approved/**` baselines, `BUILD_MACHINE_MODE=OFF` (`ADR-001` 4-axis law), and `100%` of existing `925/925` CTests plus new `IndustrialHmiR66.*` verification tests.

**Goal:** Elevate `Laser Tube CAM` (`laser-tube-cam-ui-r66.exe`) to commercial industrial CAD/CAM HMI visual and ergonomic quality across both Shell/Theme/Viewport/Dialogs (Wave 1) and 3D Chuck Situational Awareness, Drag-and-Drop, Rapid Travel & `EN/VI` Shop-Floor Ergonomics (Wave 2).

**Architecture:** Introduce a clean, modular `src/ui/IndustrialHmiTheme.{h,cpp}` subsystem encapsulating 2-tone Ribbon iconography, commercial window branding, global thin scrollbars, unified card dialog styling, `GCodeSyntaxHighlighter`, input select-all-on-focus, and `EN/VI` industrial translation lookup, wired surgically into `MainWindow`, `RibbonToolbar`, `PartsListWidget`, `NestingResultsWidget`, `PlacementStripWidget`, `LayerPanelWidget`, `TubeViewerWidget`, `PostProcessorDialog`, and `CuttingHeadParaDialog` without breaking any `LayoutDiagnostics` or `layer_ui_tests` widget/contract invariants.

**Tech Stack:** C++20, Qt 6 Widgets (`QPainter`, `QSyntaxHighlighter`, QSS), OpenCascade 7.x (`V3d_View` vertical gradient, `ZBufferTriedronSetup`, `AIS_Shape` translucent 3D chuck & dead-zone), GoogleTest / CTest.

---

## Non-Negotiable Compatibility & Safety Invariants

1. **Binary Preservation:** Set `LTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r66` before building so `laser-tube-cam-ui-r65.exe` (`A144D0126BB360EEF23B091CC9C1265C0C1AFDD71762ED192306E52706F9B947`) and `r02..r64.exe` (`60` binaries) remain byte-identical.
2. **Test Contract Preservation:**
   - Keep `currentContext` (`QScrollArea`) `isVisibleTo(&PartsListWidget) == true` even when empty (styled as a compact, scrollbar-free muted card at empty state, expanding on part load) and retain internal `LayerContextWidget` strings (`"No source part"`, `"No source contour selection"`, `"Activate a source part to assign layers"`, `"No part"`, `"Craft revision 0"`).
   - Keep exactly `8` `QToolButton` swatches (`viewLayer1..8`) inside `LayerPanelWidget` (`✓` / `×` header buttons use `QPushButton`) so `LayoutDiagnostics` exclusive-swatch check passes.
   - Keep `viewTheme` property (`"light"` / `"dark"`) on `MainWindow` when `theme-light` / `theme-dark` actions trigger, and keep `camStatusUnits` (`QLabel`) updated with unit/language text.
   - Keep `ADR-001` strict 4-axis constraints (`BUILD_MACHINE_MODE=OFF`, `|normal.x| < 1e-9`).

---

## Tasks

### Task 1: Create `IndustrialHmiTheme.{h,cpp}` Design System & Helpers (`Wave 1A/1B/2 Core`)
- **Create:** `src/ui/IndustrialHmiTheme.h`, `src/ui/IndustrialHmiTheme.cpp`
- **Modify:** `src/ui/CMakeLists.txt`
- [x] Implement `makeLaserTubeAppIcon()` (`64x64` crisp vector app icon), `formatProductWindowTitle()`, `makeIndustrialRibbonIcon(id, small)` (combining bundled colorful `:/icons/resources/icons/*.png` with `@2x` 2-tone vector icons), `globalThinScrollbarQss()`, `applyUnifiedDialogCardStyle(QDialog*)`, `GCodeSyntaxHighlighter`, `installShopFloorSelectOnFocus(QObject*)`, and `UiLanguage` (`English` / `Vietnamese`) dictionary.

### Task 2: Upgrade Shell Header, 2-Tone Ribbon, Left Empty State, Selection Blue, Placement Strip & Layer Swatches (`Wave 1A`)
- **Modify:** `src/ui/MainWindow.cpp`, `src/ui/RibbonToolbar.cpp`, `src/ui/PartsListWidget.cpp`, `src/ui/NestingResultsWidget.cpp`, `src/ui/PlacementStripWidget.cpp`, `src/ui/LayerPanelWidget.{h,cpp}`
- [x] Remove duplicate `− □ ×` window buttons from `camTitleBar`; set commercial window title & app icon.
- [x] Wire `makeIndustrialRibbonIcon`, raise disabled icon opacity (`0.36 -> 0.62`) and text contrast (`#5B6472`), hide duplicate bottom captions on single-button groups (`Sort`, `File`, `Help`).
- [x] Upgrade `PartsListWidget` empty buttons (`36px` height), standardize `28x28` mini-toolbar icons, make `currentContext` compact & scrollbar-free when empty and full-height when populated.
- [x] Switch `NestingResultsWidget` row selection from dark red `#834949` to Selection Steel Blue (`#DBEAFE`, `#0F172A` text, `3px #2563EB` accent bar) and right-align numeric columns.
- [x] Color-code `PlacementStripWidget` per distinct `partId` with amber tail badge and elided non-overlapping labels.
- [x] Upgrade `LayerPanelWidget` with functional `✓` / `×` `QPushButton` header controls and `L1..L8` corner micro-badges.

### Task 3: Upgrade 3D Viewport Gradient, Bright XYZ Triad, Floating View Pills, Dark Simulate HUD & Dialogs (`Wave 1B`)
- **Modify:** `src/ui/TubeViewerWidget.{h,cpp}`, `src/ui/MainWindow.cpp`, `src/ui/MainWindowView.cpp`, `src/ui/dialogs/PostProcessorDialog.{h,cpp}`, `src/ui/dialogs/SystemConfigDialogs.cpp`
- [x] Default 3D viewport to Midnight CAD vertical gradient (`#0F172A -> #1E293B`) with 1-click toggle for Classic Black (`#000000`), Light, and Dark themes.
- [x] Configure bright RGB `ZBufferTriedronSetup` + `Quantity_NOC_SNOW` labels (`0.10` scale) so `X / Y / Z` axes are unmistakable.
- [x] Add `floatingViewBar` (`[Fit] [Iso] [Top] [Front] [Right] [G0 Rapid]`) at top-right of `TubeViewerWidget`.
- [x] Restyle `camPlayback` (`Simulate` bar) as a sleek dark translucent HUD bar (`#0F172AE8`) and upgrade stale status into an actionable banner with `[Auto Nest]` button.
- [x] Add `GCodeSyntaxHighlighter` + colored Safety Pill Badges (`4-Axis`, `Chuck`, `Rotary`, `Compression`) + unified card styling to `PostProcessorDialog`; widen `CuttingHeadParaDialog` `headPresetList` (`248px`) and update `.igs/.iges` placeholder text.

### Task 4: Implement 3D Chuck + Dead-Zone Visualization, Drag & Drop, Select-on-Focus & 1-Click `EN/VI` + `mm/in` Switch (`Wave 2`)
- **Modify:** `src/ui/TubeViewerWidget.{h,cpp}`, `src/ui/MainWindow.{h,cpp}`, `src/ui/main.cpp`
- [x] Build & render 3D metallic 4-jaw chuck + translucent crimson `Dead-Zone` cylinder (`reservedTailMm`) in `TubeViewerWidget::displayResultScene` (toggleable in `Display` menu).
- [x] Implement window-wide `dragEnterEvent` / `dropEvent` on `MainWindow` for `.ltcp`, `.step/.stp`, `.dxf`, and `.eedf/.modelpart` files.
- [x] Install global shop-floor numeric select-all-on-focus filter in `main.cpp` and add interactive `[EN/VI]` + `[mm/in]` quick-toggle buttons in `camStatus` synced with `RibbonToolbar`.

### Task 5: Automated Tests (`IndustrialHmiR66.*`), Build `r66.exe`, Full CTest Gate & Live Computer Use Hybrid v2 Verification
- **Create:** `tests/test_industrial_hmi_r66.cpp`
- **Modify:** `tests/CMakeLists.txt`, `docs/QT_CAPABILITY_STATUS.md`, `docs/PROJECT_STATUS.md`, `docs/ui-inspire/CURRENT.md`, `docs/reviews/qt-wave10/BOOST-HMI-UI-UX-POLISH-R66.md`
- [x] Configure `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r66 -DBUILD_MACHINE_MODE=OFF`, build `laser-tube-cam-ui-r66.exe` + `layer_ui_tests`, run `IndustrialHmiR66.*` + full `925+` CTest suite + `16/16 inspire.mjs verify` + `60/60` historical binary SHA-256 check, and run live Computer Use Hybrid v2 visual QA at `1366x768`.
