# Architecture & Deep Parity Plan (`r63`) — System Configuration, Multi-Tier Cutting Head Presets & Support (`CF-01`) + Nesting Report Quotation Pricing, User Templates & Excel/PDF/Print Export (`CF-03`) (`QT-G06` 100% Closure)

- **Date:** 2026-11-29 (`Asia/Bangkok`)
- **Base Binary:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r62.exe` (`15,169,536` bytes · SHA-256 `19AB4B21811383C813EF181F9934FD3E18C61ED8B7B8C0787F5AB9A2864FF62A` — preserved byte-for-byte alongside `r49..r61`)
- **Target Side-by-Side Binary:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r63.exe`
- **Authoritative Mechanical Contract (`ADR-001`):** `BUILD_MACHINE_MODE=OFF`; strict 4-axis tube laser kinematics (`X/Y/Z + rotary chuck A`, `|normalLocal.x| < 1e-9` across 100% of G4 `.ltcp` evaluated samples and 4-axis `XYZA` head trajectories; 5-axis bevel/axial-tilt locked fail-closed as `BY_DESIGN_4AXIS`).
- **Authoritative Visual & Baseline Contract (`2026-11-12` + `UI-FIDELITY.md`):** `+Y_cam` screen-up 3D frame; zero text clipping or control overlap at `1366×768`; all `16/16` frozen packages under `docs/approved/**` (including `TK-REPORTS-009` / `RP-R01-P1` and `TK-FILES-006` / `B06-R02-P1`) preserved byte-for-byte.

---

## 1. Milestone 0 Live `EmpowerTubekit` (`PID 13592`) Audit vs `r62` Codebase

All sequential single-operator Computer Use captures are stored in `debug_output/boost-config-reports-r63/` (`01a` through `06k`), with `EmpowerTubekit` restored to clean `"No parts added. Please select:"` (`06k-m0-tubekit-restored-clean.png`, `CNY` / `0` prices restored).

### 1.1 Live `CF-01` Findings (`02a` → `02k` + `CF-01.md` `20-about.png`)
1. **QAT Gear Menu (`02a-m0-qat-gear-menu.png`):**
   - Top-left Quick Access Toolbar gear button (`⚙ ▾`) opens a 2-item popup menu:
     1. `User para config`
     2. `Layer config`
2. **`User para config` Dialog (`02b` → `02e`):**
   - 3 tabs with bottom-right `Confirm` / `Cancel` (staged; `Cancel` discards all unconfirmed changes, completely independent of geometry Undo stack):
     - **Tab 1 — `User preference` (`02b-m0-user-para-preference.png`):**
       - `[✓] Part thickness differentiation` (default ON)
       - `Circle expression`: `( ) Radius` | `(•) Dia` (default `Dia`)
       - `System unit:`: `(•) Metric` | `( ) Imperial` (default `Metric`)
     - **Tab 2 — `Algorithm accuracy` (`02d-m0-user-para-algorithm-accuracy-real.png`):**
       - `Points count for non-line segment`: `[ 100 ▾ ]` + red note `"Note: Modifying this value will only take effect after re-adding parts"` (unclipped in `r63`)
       - `Curve point angle`: `[ 2° ▾ ]` + red note `"Note: Modifying this value will only take effect after re-adding parts"`
       - `Identical co-edge accuracy`: `[ 0.1 mm ▾ ]`
       - `Island co-edge accuracy`: `[ 0.1 mm ▾ ]`
       - `Min co-edge accuracy`: `[ 1 mm ▾ ]`
     - **Tab 3 — `Pre-cut check` (`02e-m0-user-para-precut-check.png`):**
       - `[✓] Simulate detection of cutting head interference` (default ON; unclipped side-by-side with button in `r63`)
       - `[ Cutting head config ]` button -> opens `Cutting head para`.
3. **`Cutting head para` Dialog (`02f-m0-cutting-head-bm03e.png`, `02g-m0-cutting-head-bd08k.png`):**
   - Header: **Cutting head para** / `Configure the cutting head para for interference detection and model for simulation`.
   - Left `List` panel: `+` (add custom), `−` (delete custom; disabled on built-ins), `Copy` (duplicate selected preset into editable custom preset); list of presets with active-head checkbox + `Name`; bottom `Import config` / `Export config`.
   - Right panel:
     - `Name:` `QLineEdit` (read-only/disabled for built-in presets, editable for custom presets).
     - `Size` group:
       - Left 2D revolved profile cross-section diagram (`CuttingHeadDiagramWidget`) stacking tiers from top (row `0`, widest upper body) down to nozzle orifice tip (row `N-1`, `(3.2, 7, 10)`).
       - Right 4-column table (`Bottom dia.`, `Top dia.`, `Height`, `Operation` `+`/`−`).
       - Exact built-in **`BC.BM03E.1002`** (9 rows, top-to-bottom):
         `(78, 78, 50)`, `(60, 60, 13)`, `(48, 48, 8.5)`, `(34, 48, 9.9)`, `(23, 34, 30)`, `(29.8, 29.8, 11)`, `(15.1, 18, 7.1)`, `(7, 15.1, 4.5)`, `(3.2, 7, 10)`.
       - Exact built-in **`BD08K`** (10 rows, top-to-bottom):
         `(70, 70, 50)`, `(42, 42, 41.6)`, `(38, 42, 3.5)`, `(21, 26.29, 38.5)`, `(25, 25, 12)`, `(18, 18, 1.2)`, `(15.6, 18, 4.6)`, `(15.6, 15.6, 1.2)`, `(7, 15.1, 3.3)`, `(3.2, 7, 10)`.
     - `3d model` group:
       - `Associate 3D files:` `[ Select ]` `[ Clear ]` + current filename indicator.
       - Red warning: `"Attention: The 3D model and its display for simulation purposes are not intended for interference detection!"`
   - Bottom `Confirm` / `Cancel` (staged inside `Cutting head para`).
4. **`Help -> Support -> About Tubekit` (`CF-01/18-help-menu.png`, `20-about.png`):**
   - `Help ▾` menu contains `Support` -> opens modal `About Tubekit` (`652×458`) with red geometric `Tube` emblem on left, product/version/copyright labels + read-only description box (`It's used to auto extract STP 3D file info and auto generate processing code of NC tube cutter` / `T:400-6701510`) + `Confirm` button on right.

### 1.2 Live `CF-03` Findings (`04a` → `05g`)
1. **`General config para for report` (`Quotation config para`, `04c` → `04g`, `CF-03/14-price-breakdown.png`):**
   - Reachable from `File -> Quotation config para` AND from bottom-left `Quotation config` inside `Nesting report`.
   - Tab `Quotation para`:
     - `Price unit`: dropdown with `CNY`, `USD`, `TWD`, `HKD`, plus `+ New currency` (`*Excluding currency conversion` in orange — changing currency unit updates symbol `CNY -> 元`, `USD -> $`, `TWD -> NT$`, `HKD -> HK$` without scaling numeric unit prices).
     - `Unit price of part` 4-column table: `Number` | `Thumbnail` | `Part name` | `Unit price of part` (numeric edit + `▾` button launching inline arithmetic mini-calculator popup with `MC/MR/MS/M+`, `Back/CE/C`, `0-9`, `.`, `+/-`, `+`, `-`, `*`, `/`, `sqrt`, `%`, `1/x`, `=`).
     - Rejects negative/invalid unit prices fail-closed on `Confirm`; `Cancel` discards staged edits; `Confirm` never pushes onto geometry Undo/Redo history (`04h`).
2. **`Nesting report` Multi-Count Pricing, User Templates & Export (`05b` → `05g`):**
   - Exact pricing formula verified on `3× Part1# @ 25.5 USD + 1× Part2# @ 10 USD`:
     - Stock `Price($) = 3 * 25.5 + 1 * 10 = 86.5` (multiplied by `stock.repeats` across multi-bar results).
   - Exact live geometric metrics verified on `Rect 80×40 R0` Island co-edge bar:
     - `Cut distance(mm)` in `Tube info` = `reservedTailMm` (`10`).
     - `Contour count` = `14` (actual active/decomposed contours on nested bar).
     - `Cutting length(mm)` = exact 3D cutting/marking path length on nested bar (`~1853.615 mm`).
   - **User Templates (`05f`, `05g`):**
     - Built-in `Simple template` and `Detailed template` keep `Save template` **disabled** and show `Print preview`.
     - `Save as new template` clones the current template into `User template`, selects it, enables `Save template`, and activates the **`Report view` | `Print preview`** tabs + right-hand customization inspector (`Module info`, `Section info`, `Part info` columns including `Contour count`, `Cutting length`, `Price`, `Thumbnail`, plus editable `Title` & `Remark`).
     - `Import template` / `Export template` read/write portable JSON `.ltcrt`/`.json` template definitions.

---

## 2. Core Data Schema & Backward-Compatible `.ltcp` G3 / G4 Persistence

### 2.1 New Core Header `src/core/system_config.h` (+ `src/core/system_config.cpp`)
```cpp
namespace ltc {

enum class CircleExpressionMode { Diameter, Radius };
enum class SystemUnitMode { Metric, Imperial };

struct AlgorithmAccuracyConfig {
    int nonLineSegmentPoints = 100;
    double curvePointAngleDeg = 2.0;
    double identicalCoEdgeAccuracyMm = 0.1;
    double islandCoEdgeAccuracyMm = 0.1;
    double minCoEdgeAccuracyMm = 1.0;
    bool operator==(const AlgorithmAccuracyConfig &) const = default;
};

struct CuttingHeadTier {
    double bottomDiaMm = 10.0;
    double topDiaMm = 10.0;
    double heightMm = 10.0;
    bool operator==(const CuttingHeadTier &) const = default;
};

struct CuttingHeadPreset {
    std::string id;
    std::string name;
    bool builtIn = false;
    std::vector<CuttingHeadTier> tiers; // Ordered top-to-bottom matching OEM Cutting head para table
    std::string associated3DFile;       // Display-only mesh path (.step/.stp/.stl/.brep)
    bool operator==(const CuttingHeadPreset &) const = default;
};

struct SystemConfig {
    bool partThicknessDifferentiation = true;
    CircleExpressionMode circleExpression = CircleExpressionMode::Diameter;
    SystemUnitMode systemUnit = SystemUnitMode::Metric;
    AlgorithmAccuracyConfig accuracy{};
    bool simulateHeadInterference = true;
    std::string activeCuttingHeadName = "BC.BM03E.1002";
    std::vector<CuttingHeadPreset> customHeadPresets{};
    std::map<std::string, std::string> builtinAssociated3DFiles{};
    bool operator==(const SystemConfig &) const = default;
};

struct ReportQuotationConfig {
    std::string priceUnit = "CNY";
    std::vector<std::string> customCurrencies{};
    std::map<std::string, double> partUnitPrices{}; // Keyed by stable partId (with fallback by part name)
    bool operator==(const ReportQuotationConfig &) const = default;
};

struct ReportUserTemplate {
    std::string id;
    std::string name;
    std::string titleText = "Nest report";
    std::string remarkText = "Nest report";
    bool showPartInfo = true;
    bool showTubeInfo = true;
    bool showNestSummary = true;
    bool showNestList = true;
    bool showSectionNumber = false;
    bool showSectionThumbnail = true;
    bool showSectionName = true;
    bool showPartType = true;
    bool showTotalPartCount = true;
    bool colNumber = true;
    bool colPartName = true;
    bool colCount = true;
    bool colPartLength = true;
    bool colContourCount = false;
    bool colCuttingLength = false;
    bool colPrice = false;
    bool colThumbnail = false;
    bool operator==(const ReportUserTemplate &) const = default;
};

} // namespace ltc
```

### 2.2 Backward-Compatible `.ltcp` G3 Serialization (`src/io/LtcpAuthoring.cpp`)
- Added to `CamProject` (`src/core/cam_project.h`) and `TubeDocument` (`src/core/tube_document.h`):
  - `SystemConfig systemConfig{};`
  - `ReportQuotationConfig reportQuotation{};`
  - `std::vector<ReportUserTemplate> reportUserTemplates{};`
- In `LtcpAuthoring.cpp`:
  - `metadata(V &v, A &a)` omits `systemConfig`, `reportQuotation`, and `reportUserTemplates` when equal to default/empty values — guaranteeing **100% byte-for-byte compatibility** with all existing G0/G3/R5 `.ltcp` fixtures and tests!
  - `readAuthoring` decodes them via `meta.optional(...)`, and `PortableProjectCapture` / `PortableProjectRestore` preserve them losslessly across 3+ `.ltcp` G3 Save/Open cycles (including `partThicknessDifferentiation == false` section keys).
- All internal CAD/CAM coordinates, `CamJob` paths, and `.ltcp` G4 evaluated toolpaths remain strictly in canonical millimeters (`mm`) with `|pt.normal.x| < 1e-9` (`ADR-001`).

---

## 3. Milestone 1 Architecture — `CF-01` System Configuration, Multi-Tier Cutting Heads & Support

1. **QAT & Help Wiring (`MainWindow.cpp`, `RibbonToolbar.cpp`):**
   - Add QAT Undo (`qatUndoButton`), Redo (`qatRedoButton`), and Gear dropdown (`qatSettingsButton` `⚙ ▾` -> `User para config` [`qatUserParaAction`] + `Layer config` [`qatLayerConfigAction`]) to `camTitleBar`, while keeping `projectLayersEntry` intact on the right.
   - Update `Help ▾` (`tool-help`) menu to include `Support` (`help-support` -> opens `AboutTubekitDialog`) + `User para config...` (`help-user-para`).
2. **Dialogs (`src/ui/dialogs/SystemConfigDialogs.h` & `.cpp`):**
   - `UserParaConfigDialog` (`620×460`, zero text clipping at `1366×768`):
     - Tab 1 `User preference`, Tab 2 `Algorithm accuracy`, Tab 3 `Pre-cut check` (`Simulate detection of cutting head interference` + `Cutting head config` button).
     - Staged `SystemConfig` draft; `Cancel` restores exact pre-dialog state without touching Undo history; `Confirm` commits to `DocumentController::setSystemConfig(...)` and refreshes workspace labels/units/circle expression/section keys.
   - `CuttingHeadParaDialog` (`700×612`, zero text clipping at `1366×768`):
     - Built-in catalogue (`BC.BM03E.1002` [9 rows], `BD08K` [10 rows], plus standard Raytools presets `BM1100012`, `BMH111036A`), active head checkbox, `+`/`−`/`Copy`, read-only `Name:` & tiers on built-ins, editable `Name:` & row `+`/`−` on custom presets, live 2D `CuttingHeadDiagramWidget`, `Import config` / `Export config` (`.json`), `Associate 3D files` `Select` / `Clear`, and red simulation-only mesh disclaimer.
   - `AboutTubekitDialog` (`652×458`):
     - Left painted red geometric `Tube` emblem, right OEM/r63 version metadata + read-only description box + `Confirm`.
3. **Direct 3D Simulation (`NS-05`) & Anti-Collision (`PC-12..13`) Coupling:**
   - `cuttingHeadRadiusAtHeightMm(const CuttingHeadPreset &preset, double uMm)` computes exact piecewise-linear frustum/cylinder radius at height `uMm` above the nozzle tip (`u = 0` at bottom of row `N-1`, ascending through row `0`).
   - `SimulationTrajectory.cpp`:
     - Uses `controller.activeCuttingHeadPreset()` for `traj.headModel` and `checkCuttingHeadSectionCollision(...)`.
     - Honors `controller.systemConfig().simulateHeadInterference`: when `false`, skips interference warning flagging (`collisionSampleCount = 0`, `simCollisionWarning` hidden).
   - `TubeViewerWidget.cpp`:
     - Rebuilds `impl_->simHeadShape` dynamically whenever the active `CuttingHeadPreset` (or its `tiers` / `associated3DFile`) changes! Builds exact multi-tier OCCT `BRepPrimAPI_MakeCone`/`MakeCylinder` geometry from `preset.tiers` (or loads associated `.step`/`.stp`/`.stl`/`.brep` display mesh when set).
   - `PartCorrectionProducer.cpp` & `PartCorrectionDialogs.cpp`:
     - `AutoAntiCollisionDialog` (`PC-12`) and `ManualContourVectorDialog` (`PC-13`) display the active head name (`BC.BM03E.1002`, `BD08K`, or custom) and pass active head tier envelope into `evaluateContourVectorInterference` & `solveAutoAntiCollision4Axis` while preserving `|normalLocal.x| < 1e-9` (`ADR-001`).

---

## 4. Milestone 2 Architecture — `CF-03` Quotation Pricing, User Templates & Excel/PDF/Print Export

1. **`QuotationConfigDialog` & `InlineCalculatorPopup` (`src/ui/dialogs/QuotationConfigDialog.h` & `.cpp`):**
   - `754×540` modal dialog titled `General config para for report`, tab `Quotation para`.
   - `Price unit` combo (`CNY`, `USD`, `TWD`, `HKD`, `+ New currency`) + `*Excluding currency conversion`.
   - 4-column table (`Number`, `Thumbnail`, `Part name`, `Unit price of part`) with inline `▾` button opening `InlineCalculatorPopup` (`MC`, `MR`, `MS`, `M+`, `Back`, `CE`, `C`, `0..9`, `.`, `+/-`, `+`, `-`, `*`, `/`, `sqrt`, `%`, `1/x`, `=`).
   - Blocks negative/NaN/infinite prices fail-closed on `Confirm` with inline error banner; `Cancel` discards staged edits; `Confirm` updates `DocumentController::setReportQuotation(...)` without mutating geometry Undo stack.
2. **Upgraded `ReportSnapshot` & `ReportsDialog` (`src/core/report_snapshot.*`, `src/ui/dialogs/ReportsDialog.*`):**
   - Preserves detached V1 `ReportsDialog(ReportSnapshot, QWidget*)` constructor untouched so all existing `ReportsDialogUi.*` / `ReportsUi.*` / `ReportSnapshot.*` tests remain 100% green.
   - Adds live `ReportsDialog(DocumentController&, QWidget*)` constructor used by `MainWindow::openReports()`:
     - Supports co-edge (`Identical` / `Island`), 3D miter/saddle interlock, `nestIsolatedClone` consolidation, all 12 section profiles, live `Cut distance (mm)`, `Contour count`, `Cutting length (mm)`, `Unit price`, and `Price(<symbol>)`.
     - Full `Simple template` / `Detailed template` / `User template` sidebar, `Save template` (disabled on built-ins, enabled on `User template`), `Save as new template`, `Report view` | `Print preview` tabs + right-hand `Module info` / `Section info` / `Part info` column checkboxes, `Import template` / `Export template`, and live `Quotation config` refresh.
3. **Genuine Excel `.xlsx` / SpreadsheetML, Multi-Page `QPdfWriter` & `QPrinter` (`src/core/report_excel_writer.*`, `src/ui/ReportDocumentRenderer.*`):**
   - **`ReportExcelWriter`**: Pure C++20 ISO/IEC 29500 OpenXML `.xlsx` archive writer (valid PKZIP local/central headers + IEEE 802.3 CRC-32 + `xl/workbook.xml`, `xl/styles.xml`, `xl/sharedStrings.xml`, `xl/worksheets/sheet1..N.xml` with typed numeric `<v>` cells and styled headers) plus `.xml` SpreadsheetML 2003 support.
   - **`ReportDocumentRenderer`**: Vector `QPainter` paginator shared by **`QPdfWriter`** (`Export pdf file`, 300 DPI A4, zero clipped columns, clean row-boundary page breaks, repeated table headers, `Page k / N` footers) and **`QPrinter` / `QPrintDialog`** (`Printing`, linked via `Qt6::PrintSupport`).

---

## 5. Layout Bounds (`1366×768`) & CTest Verification Matrix (`Milestone 3 & 4`)

New comprehensive suite `tests/test_system_config_and_reports_closure_ui.cpp` (`SystemConfigAndReportsR63.*`):
1. `QatUserParaConfigUnitsCircleExpressionAndThicknessDifferentiation`: Verifies QAT gear menu, staged `Confirm`/`Cancel`, `Dia` vs `Radius`, `Metric` vs `Imperial` conversion without canonical `mm` drift, `Part thickness differentiation` ON vs OFF stock grouping, and `Algorithm accuracy` persistence.
2. `CuttingHeadPresetsBm03eBd08kCustomDiagramImportExportAnd3DAssociation`: Verifies exact 9-row `BC.BM03E.1002` & 10-row `BD08K` dimensions, built-in name/edit lock, `+`/`−`/`Copy` custom preset, tier `+`/`−`, `Import/Export config`, `Associate 3D files` `Select`/`Clear`, and `Help -> Support -> About Tubekit`.
3. `ActiveCuttingHeadCouplesDirectlyToDynamicSimAndPc12AntiCollision`: Proves switching between `BD08K`, `BC.BM03E.1002`, and a wider custom preset changes 3D head mesh, live H-beam flange collision count, `Simulate detection of cutting head interference` toggle behavior, and `PC-12..13` `headName`/clearance.
4. `QuotationConfigInlineCalculatorNegativeGuardAndUndoIndependence`: Exercises inline calculator (`+`, `*`, `sqrt`, `1/x`, `M+`, `Escape`), currency selection (`CNY`/`USD`/`+ New currency` without currency conversion), negative-price rejection on `Confirm`, `Cancel` rollback, and zero pollution of geometry Undo/Redo stack.
5. `NestingReportPricingUserTemplatesExcelXlsxPdfAndPrintVerification`: Exercises `Simple` / `Detailed` / `User template` (`Save template` lock on built-ins, `Save as new template`, `Report view` module/column toggles, `Import/Export template`), exact multi-part/multi-repeat pricing (`86.5`), parses exported `.xlsx` ZIP/XML to verify cell values & totals, verifies multi-page `.pdf` via `QPdfWriter`, and exercises `QPrinter` rendering.
6. `ThreeCycleLtcpG3LosslessPersistenceAndStrict4AxisG4Export`: Runs 3 full `.ltcp` G3 Save/Open cycles with custom head preset, `Imperial`/`Radius`, quotation pricing, user report templates, and `r62` Island co-edge + `PC-12`, then exports G4 `.ltcp` asserting `|pt.normal.x| < 1e-9` across 100% of samples.
7. `UiBoundsAt1366x768ZeroTextClippingAcrossAllNewDialogs`: Verifies `UserParaConfigDialog`, `CuttingHeadParaDialog`, `AboutTubekitDialog`, `QuotationConfigDialog`, and `ReportsDialog` fit inside `1366×768` with zero text clipping or overlapping controls.
