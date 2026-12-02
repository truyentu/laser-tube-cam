# Plan 36 Specification — Wave 3A: Smart Draw (`Draw part` Extrusion Base + Extrusion Cut + Feature Tree + Edit Re-entry) & DXF Surface Wrapping (`Add wrapping part`) (`r56`)

- **Wave ID:** `WAVE-3A` (`Plan 36`)
- **Target Side-by-Side Build:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r56.exe`
- **Survey Authorities:**
  - `AP-01` (`Draw part: Main profiles, Feature Tree & Edit re-entry`, Manual PDF pp. 14–16, 18)
  - `AP-02` (`Draw part: Branch extrusion cuts, Arrays, Sharp V-groove, Plane Cut & Arc tube top`, Manual PDF pp. 15–18)
  - `AP-05` (`Add wrapping part: 2D DXF surface wrapping on 5 closed profiles`, Manual PDF p. 14)
- **UI Baseline Authorities:** `TK-MAIN-001/B07-R01-P1`, `TK-PROFILES-002/B02-R01-P1`, `TK-IMPORT-001/B02-R01-P1`, `QT-CRAFT-VIEWPORT-011/CV-R02-P1`, plus live observed `TubeKit` reference captures in `debug_output/full-survey-ap-01/`, `ap-02/`, and `ap-05/`.

---

## 1. Non-Negotiable Mechanical, Coordinate & Architectural Laws (`ADR-001`)

1. **4-Axis Vertical / Surface-Normal Cutting Head ONLY:**
   - Every emitted `SurfaceNode` and `CamEvaluatedPoint` across all `Smart Draw` and `Wrapping` contours, `ViewPathScene`, `ResultScene`, and `.ltcp` `G4` `evaluateCamJob` MUST satisfy `|normal.x| < 1e-9` and `|normal.length() - 1.0| < 1e-6`.
   - **NEVER** introduce 5-axis bevel head tilt (`B`-axis inclination). `BUILD_MACHINE_MODE` stays `OFF`. Tilted branch holes, V-grooves, angled end planes, and arc pipe copes define the **outer-surface 3D cut trajectory** projected onto the 4-axis stock surface (`CamProfile`), never a tilted laser nozzle.
2. **Canonical Coordinate Frame Mapping (`TubeKit` Survey $\leftrightarrow$ `LaserTubeCam` Core):**
   - In `LaserTubeCam`, the longitudinal tube axis is **`+X`** (`x ∈ [0, lengthMm]`), while cross-section width lies along `Z` and height lies along `Y` (`gp_Ax2(gp_Pnt(0,0,0), gp_Dir(1,0,0), gp_Dir(0,1,0))`).
   - Note from `AP-02` survey: `TubeKit`'s internal `Draw part` editor places tube length along `Y`; in `LaserTubeCam`'s `DrawPartDialog`, axial coordinates map cleanly to longitudinal `+X` (`Axial position X (mm)`) so coordinates match the 3D `Origin display coordinate system` triad rendered inside `TubeViewerWidget` (`+X` red along tube, `+Y` green up, `+Z` blue lateral).
3. **UI Shell, Approved Baselines & Historical Binary Immutability:**
   - `docs/approved/**`, `src/ui/dialogs/StandardPartDialog.h`, `src/ui/dialogs/StandardPartDialog.cpp`, and all 6 pinned binaries (`r51.exe`, `pc-r01.exe`, `r52.exe`, `r53.exe`, `r54.exe`, **`r55.exe`**) are **strictly read-only**.
   - Keep `MainWindow` ribbon/panels (`1366×768 DPR 1.0`) intact; non-Smart-Draw library cards in `PartsListWidget` preserve their exact `B07` visual layout (`296px` width, `105px` row height), showing the compact pen `Edit` button ONLY on parts authored with `authoredInSmartDraw == true`.
   - Zero clipped or overlapping controls (`x >= 0`, `y >= 0`, `x + width <= parent.width()`, `y + height <= parent.height()`).
   - Never run `git` commands (not installed), never delete files without user approval, never write UTF-8 BOM into JSON files, and keep `docs/PROJECT_STATUS.md` and `docs/QT_CAPABILITY_STATUS.md` strictly `< 150` lines.

---

## 2. Smart Draw Domain Schema & Backward-Compatible `.ltcp` `G3/G4` Codec (`W3A-M1`)

### 2.1 Core Types (`src/core/smart_draw.h` & `src/core/smart_draw.cpp` — Zero OCCT Leak)

Define clean, value-semantic C++20 structs with `operator== = default`:

```cpp
namespace ltc {

enum class SmartFeatureKind {
    BranchHole,
    SharpVGroove,
    PlaneCut,
    ArcEnd
};

enum class BranchShapeKind {
    Circle,
    Rectangle,
    Waist,
    Ellipse
};

struct SmartBranchHole {
    BranchShapeKind shape = BranchShapeKind::Circle;
    double diameterMm = 16.0;       // Used when shape == Circle (> 0)
    double widthMm = 20.0;          // Local axial/major dimension (> 0 for non-Circle)
    double heightMm = 12.0;         // Local transverse/minor dimension (> 0 for non-Circle)
    double cornerRadiusMm = 0.0;    // Used when shape == Rectangle (>= 0, < 0.5*min(width, height))
    bool throughAll = false;        // true = cut completely through both walls; false = single-direction depth
    double extrusionLengthMm = 50.0;// Used when !throughAll (> 0)
    bool reverseDirection = false;  // Reverses cutter extrusion direction along its local axis
    bool isMark = false;            // AP-02 Mark: non-penetrating surface intersection contour on Layer 8 (Mark)
    double xMm = 50.0;              // Longitudinal position along tube (+X)
    double yMm = 0.0;               // Transverse Y offset from tube centerline
    double zMm = 0.0;               // Transverse Z offset from tube centerline
    double rxDeg = 0.0;             // Rotation around tube +X axis (selects face / circumferential angle, [-360, 360])
    double ryDeg = 0.0;             // Oblique tilt around Y axis ([-75, 75])
    double rzDeg = 0.0;             // Oblique tilt around Z axis ([-75, 75])
    bool arrayEnabled = false;
    int axialCount = 1;             // [1..64]
    double axialPitchMm = 30.0;     // Finite; if axialCount > 1, |axialPitchMm| > tol::coincident
    int rotaryCount = 1;            // [1..36]
    double rotaryStepDeg = 90.0;    // Finite; if rotaryCount > 1, |rotaryStepDeg| > tol::angleDeg
    bool operator==(const SmartBranchHole &) const = default;
};

struct SmartSharpVGroove {
    double xMm = 50.0;              // V-tip longitudinal position along +X
    double vAngleDeg = 90.0;        // Included V opening angle in (10.0, 160.0)
    double bottomClearanceMm = 1.0; // Remaining uncut ligament thickness Z at bottom >= 0.0
    double faceRotationDeg = 0.0;   // Rotation around +X selecting which side of tube receives V-groove
    bool isMark = false;            // Optional mark-only mode
    bool arrayEnabled = false;
    int axialCount = 1;             // [1..32]
    double axialPitchMm = 50.0;     // If axialCount > 1, |axialPitchMm| > tol::coincident
    bool operator==(const SmartSharpVGroove &) const = default;
};

struct SmartPlaneCut {
    double xMm = 0.0;
    double yMm = 0.0;
    double zMm = 0.0;
    double rxDeg = 0.0;
    double ryDeg = 0.0;
    double rzDeg = 45.0;            // Normal begins as (+1, 0, 0), rotated by Rz * Ry * Rx; requires |nx| >= 0.25
    bool cutLeftSide = true;        // true = discard -X side (left cutting surface); false = discard +X side
    bool operator==(const SmartPlaneCut &) const = default;
};

struct SmartArcEnd {
    bool rightEnd = false;          // false = left end near x=0; true = right end near x=L
    double radiusMm = 25.0;         // Mating cylinder radius (> 1.0)
    double centerOffsetMm = 0.0;    // Transverse offset of mating cylinder axis from tube centerline
    double penetrationMm = 15.0;    // Axial distance from tube end to mating cylinder center (> -radiusMm + 0.5)
    double rotateXDeg = 0.0;        // Rotation around +X axis (e.g. 0° or 90°)
    bool reverseAxis = false;       // Swaps mating cylinder axis orientation (Z vs Y) before rotateXDeg
    bool operator==(const SmartArcEnd &) const = default;
};

using SmartFeaturePayload = std::variant<SmartBranchHole, SmartSharpVGroove, SmartPlaneCut, SmartArcEnd>;

struct SmartDrawFeature {
    std::string id;
    std::string name;
    bool hidden = false;
    SmartFeaturePayload data = SmartBranchHole{};
    SmartFeatureKind kind() const;
    bool isMarkFeature() const;
    bool operator==(const SmartDrawFeature &) const = default;
};

bool validateSmartDrawFeature(const SmartDrawFeature &feature, const TubeProfile &baseProfile, std::string *error = nullptr);
std::string defaultSmartFeatureName(const SmartFeaturePayload &payload);

} // namespace ltc
```

### 2.2 Extending `PartDrawSpec`, `CamSourceRecipe` & `LtcpAuthoring.cpp`
1. In `src/core/part_draw_spec.h`:
   - Include `"smart_draw.h"`.
   - Add default-initialized fields to `PartDrawSpec`:
     - `bool authoredInSmartDraw = false;`
     - `std::vector<SmartDrawFeature> smartFeatures;`
   - In `PartDrawSpec::isValid()`: validate every entry in `smartFeatures` via `validateSmartDrawFeature(f, profile)` and enforce total expanded feature instance count `<= 256`.
2. In `src/core/cam_part.h`:
   - Include `"smart_draw.h"`.
   - Add to `CamSourceRecipe`:
     - `bool authoredInSmartDraw = false;`
     - `std::vector<SmartDrawFeature> smartFeatures;`
3. In `src/io/LtcpAuthoring.cpp`:
   - Register `ENUM(BranchShapeKind, ...)` and `ENUM(SmartFeatureKind, ...)`.
   - Add `FIELDS(...)` for `SmartBranchHole`, `SmartSharpVGroove`, `SmartPlaneCut`, `SmartArcEnd`, and tagged variant serialization/deserialization for `SmartDrawFeature` (`id`, `name`, `hidden`, `type`, `value`).
   - Add `F(authoredInSmartDraw); F(smartFeatures)` to `FIELDS(CamSourceRecipe, ...)`.
   - **Zero-Regression Golden Fixture Rule:**
     - In `Writer::operator()`: omit `"authoredInSmartDraw"` when `false` and omit `"smartFeatures"` when `.empty()`.
     - In `Reader::operator()`: allow `"authoredInSmartDraw"` and `"smartFeatures"` to default to `false` and `{}` when absent, while strictly validating types/ranges when present.
     - Result: 100% of existing `G0–G4` `.ltcp` fixtures remain byte-for-byte compatible!

---

## 3. OCCT Sequential Extrusion/Boolean Engine & 4-Axis Extraction (`W3A-M2`)

### 3.1 Cutter Solid Construction (`src/geometry/occt/OcctPartBuilder.h/.cpp`)
Expose both full-part building AND individual preview cutter building (for the translucent green 3D preview in `DrawPartDialog`!):

```cpp
class OcctPartBuilder : public IPartBuilder {
public:
    Result<bool, std::string> buildInto(const PartDrawSpec& spec, ITubeAnalyzer& analyzer) override;
#ifdef LTC_HAS_OCCT
    static TopoDS_Shape buildHollowTube(const PartDrawSpec& spec, std::string& err);
    static TopoDS_Shape buildSmartFeatureCutter(const SmartDrawFeature& feature,
                                                const TubeProfile& baseProfile,
                                                std::string& err);
    static TopoDS_Shape buildSolidShape(const PartDrawSpec& spec, std::string& err);
#endif
};
```

Exact 3D cutter semantics for `buildSmartFeatureCutter`:
1. **`SmartBranchHole`:**
   - Build planar 2D wire on local `XZ` plane centered at origin:
     - `Circle`: radius `diameterMm / 2.0`.
     - `Rectangle`: `widthMm × heightMm` with optional 4-corner arcs `cornerRadiusMm >= 0`.
     - `Waist`: stadium wire with `R = 0.5 * std::min(widthMm, heightMm)` along the longer axis (degenerating cleanly to circle if `|widthMm - heightMm| <= tol::coincident`).
     - `Ellipse`: semi-axes `widthMm / 2.0` and `heightMm / 2.0`.
   - Extrude prism along local cutter direction `-Y`:
     - Let `reach = baseProfile.isRound() ? baseProfile.outerRadius : std::hypot(baseProfile.width, baseProfile.height) * 0.6 + 5.0`.
     - If `throughAll`: prism starts at `y_local = +reach` and extrudes by `(0, -2.0 * reach, 0)` (cutting completely across all walls).
     - If `!throughAll`: prism starts at `y_local = +reach` (outside the top `+Y` face) and extrudes inward by `(0, -extrusionLengthMm, 0)` (or opposite if `reverseDirection`; note default `extrusionLengthMm = 50.0` reaches from `y_local = reach` inward by `reach + extrusionLengthMm`? Wait: to match intuitive user input on any tube size, measure `extrusionLengthMm` inward from the outer stock envelope `y_outer` so e.g. `extrusionLengthMm = wallThickness + 2.0` cuts **only the near wall**, whereas `extrusionLengthMm >= 2 * reach` or `throughAll == true` cuts **both walls**! Specifically, start cutter outside at `y_start = y_outer + margin` and extrude `-Y` by `margin + extrusionLengthMm` when `!reverseDirection`, or start at `y = 0` and extrude `+Y` by `y_outer + extrusionLengthMm` when `reverseDirection`!).
   - Apply orientation `R_X(rxDeg) * R_Y(ryDeg) * R_Z(rzDeg)` around `(0, yMm, zMm)` and translate to `(xMm, yMm, zMm)`.
   - Expand `arrayEnabled`: loop `ia = 0 .. (arrayEnabled ? axialCount - 1 : 0)` (`dx = ia * axialPitchMm`) and `ir = 0 .. (arrayEnabled ? rotaryCount - 1 : 0)` (`dRx = ir * rotaryStepDeg` around global tube axis `+X`), combining instances into a `TopoDS_Compound` (`BRep_Builder`).
2. **`SmartSharpVGroove`:**
   - Let cross-section radial extent along `+Y` (after rotating by `-faceRotationDeg`) be `[yMin, yMax]` (e.g. `[-H/2, +H/2]` or `[-R, +R]`).
   - V-tip lies at `y_tip = yMin + bottomClearanceMm` (leaving `bottomClearanceMm` intact at the bottom wall!).
   - Above `y_tip` up to `y_top = yMax + margin`, half-width in `X` opens as `dx = (y - y_tip) * std::tan((vAngleDeg * 0.5) * M_PI / 180.0)`.
   - Build triangular prism in `(X, Y)` extruded across `Z ∈ [-spanZ, +spanZ]` (`spanZ = std::max(baseProfile.width, baseProfile.height) + 2*baseProfile.outerRadius + 10.0`), shift to `xMm` (+ `ia * axialPitchMm` when `arrayEnabled`), and rotate by `faceRotationDeg` around global `+X`!
3. **`SmartPlaneCut`:**
   - Compute unit normal `n = R_X(rxDeg) * R_Y(ryDeg) * R_Z(rzDeg) * (1, 0, 0)`. Verify `std::abs(n.x) >= 0.25`. Ensure `n.x > 0` canonically before applying `cutLeftSide`:
     - Plane through `(xMm, yMm, zMm)` with normal `n`.
     - If `cutLeftSide == true`, build `BRepPrimAPI_MakeHalfSpace` containing reference point `(xMm - 1000.0 * n.x, yMm - 1000.0 * n.y, zMm - 1000.0 * n.z)` (removing the `-X` side).
     - If `cutLeftSide == false`, reference point is on the `+X` side (removing the `+X` side).
4. **`SmartArcEnd` (`Pipe cope`):**
   - Axial center `x_c = rightEnd ? (baseProfile.length - penetrationMm) : penetrationMm`.
   - Default cylinder axis is along `(0, 0, 1)` (`!reverseAxis`) or `(0, 1, 0)` (`reverseAxis`), shifted transversely by `centerOffsetMm` along the perpendicular transverse axis, then rotated around global `+X` by `rotateXDeg`.
   - Build cylinder of radius `radiusMm` spanning well beyond the tube cross-section (`length = 4 * maxDim`).
   - Note: As shown in `33-arc.png`, `Arc tube top` notches the tube end WITH the cylinder (boolean `Cut(tube, cylinder)`), producing a concave cylindrical saddle (`pipe cope`) at the selected tube end!

### 3.2 Sequential Boolean Execution, `hidden` & `isMark` Handling (`SourceGeometry.cpp`)
1. **Hidden Features (`feat.hidden == true`):**
   - Ignored during boolean solid construction and contour extraction, but preserved intact inside `PartDrawSpec::smartFeatures` and `.ltcp` `G3` authoring recipes so toggling `Show feature` in `DrawPartDialog` restores them losslessly.
2. **Cut Features (`!feat.hidden && !feat.isMarkFeature()`):**
   - Applied sequentially via `BRepAlgoAPI_Cut(tube, cutter)` (`SimplifyResult()`).
   - Non-intersecting cutters (e.g. a branch hole translated outside the tube bounds, as observed in `AP-02` step `12`) are permitted if `tube` remains a valid non-empty solid; however, if `tube` becomes empty, disconnected into invalid shells, or fails `BRepCheck_Analyzer(tube).IsValid()`, `buildInto` returns `Result::err("Invalid part geometry after feature cut")`.
   - After all cuts complete, compute tight axial bounding box `[xmin, xmax]`. If `xmax - xmin <= tol::gapClose`, fail closed. Translate `tube` by `(-xmin, 0, 0)` so the resulting part always starts cleanly at `x = 0` with `effectiveLengthMm = xmax - xmin`!
3. **Mark Features (`!feat.hidden && feat.isMarkFeature()`):**
   - Do **NOT** subtract from the final `tube` solid!
   - Instead, cut a temporary copy of the un-marked `tube` with `cutter`, run outer-surface loop extraction to obtain the new intersection loop(s) not present on the un-marked `tube` (shifted by the same `-xmin` and clipped to `[0, effectiveLengthMm]`), and emit each loop as a `CutFeature` with `type = FeatureType::Mark`, `isThrough = false`, `origin = FeatureOrigin::Drawn`!
   - In `DocumentController::appendSource` / `updateSmartDrawnPart`, any `FeatureType::Mark` contour on a drawn part defaults to **`layerId(8)` (`Mark / Engrave`)** instead of `layerId(1)` (`Default Cut`) so `CamPathProducer` compiles it with `LayerIntent::Engrave` (`CamPathRole::Engrave`)!
4. **Contour Extraction & Classification (`buildParametricSource` in `src/pipeline/SourceGeometry.cpp`):**
   - When `spec.smartFeatures.empty()` and `spec.authoredInSmartDraw == false`: keep the existing `W1A/W1B` code path 100% unchanged!
   - When `!spec.smartFeatures.empty()` or `spec.authoredInSmartDraw == true`:
     - Extract all actual outer-surface loops/chains from `analyzer`:
       - **Closed profiles (`Circle, Square, Rectangle, Ellipse, Stadium`):** Use `RecognitionStage` (`getCutLoops` + `getInnerLoops` on outer faces + `sourceLoopEdges` + `innerWallLoop`). Classify the loop touching `x ≈ 0` (`minX <= tol::roundTrip` and spanning around the perimeter) as `Cutoff` (`CutoffEnd::Start`) and the loop touching `x ≈ effectiveLengthMm` (`maxX >= effectiveLengthMm - tol::roundTrip` and spanning around the perimeter) as `Cutoff` (`CutoffEnd::End`, `AngledEndCut` if non-planar/tilted else `StraightEndCut`); classify all interior through-cut loops (including angled branch holes and `Sharp V-groove` cutouts) as `Hole` (`FreeformCutout`), ordered deterministically!
       - **Open steel profiles (`Angle, Channel, HBeam`):** Use `analyzer->openProfileGeometry(effectiveProfile)` (extending `OcctTubeAnalyzer::openProfileGeometry` if needed so V-grooves/angled cuts/face holes on `L/U/H` flat faces extract clean `SourceLine2D` / `SourceArc2D` / `SourceEdge3D` chains with `CamFace` tags and `|normal.x| < 1e-9`!).
     - Ensure `PortableProjectCapture` and `PortableProjectRestore` serialize and reconstruct `PartDrawSpec::{authoredInSmartDraw, smartFeatures}` losslessly (preserving `source.profile.length == effectiveLengthMm` while storing authoring base `lengthMm` inside `CamPart::profile.lengthMm`!).

---

## 4. DXF Surface Wrapping Producer (`W3A-M3` — `Add wrapping part`, `AP-05`)

### 4.1 `WrappingPartSpec` & `DocumentController::createWrappingPart`
Define `WrappingPartSpec` (in `src/core/smart_draw.h` or `src/ui/DocumentController.h`):
```cpp
struct WrappingPartSpec {
    TubeProfile sectionProfile;     // Must be one of the 5 closed profiles: Round, Square, Rectangular, Ellipse, Stadium
    QString dxfPath;
    double rotateAngleDeg = 0.0;
    double wrapStartingMm = 0.0;    // Circumferential start offset (sMm / yOffset)
    double leftDistanceMm = 10.0;   // >= 0
    double rightDistanceMm = 10.0;  // >= 0
};
```

Exact producer behavior (`AP-05` contract):
1. Validate `sectionProfile`: must be closed (`Round, Square, Rectangular, Ellipse, Stadium`), finite positive dimensions, `wallThickness > 0` valid for inward wall offset, `Stadium` strictly `width > height` with `cornerRadius = height / 2.0`.
2. Validate `dxfPath`: if empty or `!QFileInfo::exists(dxfPath)`, fail with `"File does not exist."`.
3. Parse DXF via `AcceptedSourceFile` + `DxfImportStage`. Compute actual 2D entity bounding box `[minX, maxX] × [minY, maxY]` across all imported contours **after rotating by `rotateAngleDeg`** (`spanX = maxX - minX`, `spanY = maxY - minY`). Reject empty/zero-span DXF cleanly.
4. Compute tube axial length & alignment:
   - `tubeLengthMm = leftDistanceMm + spanX + rightDistanceMm` (must be `> tol::gapClose` and `<= 12000.0`).
   - `wrapAlignment.rotation = rotateAngleDeg`
   - `wrapAlignment.scale = 1.0`
   - `wrapAlignment.xOffset = leftDistanceMm - minX` (places rotated DXF minimum `X` at exact `x = leftDistanceMm`!)
   - `wrapAlignment.yOffset = wrapStartingMm - minY` (places rotated DXF minimum circumferential coordinate at `s = wrapStartingMm`!).
5. Generate complete `LibraryPart`:
   - `source.profile = sectionProfile; source.profile.length = tubeLengthMm;`
   - `source.geometry.source = ImportSource::DXF;`
   - `source.acceptedAsset = accepted.asset();`
   - Run `DxfWrapStage` to wrap all DXF contours onto the 3D surface (`Cut`, `Engrave`, `Mark`).
   - **End Cutoffs (`AP-05` contours `1` and `N`):** Also generate the two straight planar end-cutoff `CutFeature`s at `x = 0.0` (`CutoffEnd::Start`, `id = 1`) and `x = tubeLengthMm` (`CutoffEnd::End`, `id = last`) using `SourceLine2D` chart curves (`0 -> perimeter`, matching `CamSourceKind::Dxf` non-XYZ rule in `CamPathProducer.cpp:95`!). Re-index wrapped DXF contours as `2 .. N-1`.
   - Assign `Mark / Engrave` DXF contours to `layerId(8)` and `Cut` / `Cutoff` contours to `layerId(1)`.
6. **3D Solid Rendering & `.ltcp` `G3/G4` Round-Trip:**
   - Update `TubeViewerWidget::displaySourceGeometry` (`src/ui/TubeViewerWidget.cpp`) and `TubeViewerWidget::displayResultScene` so `ImportSource::DXF` parts build and display their hollow 3D tube body (`PartDrawSpec{profile}` via `OcctPartBuilder`) alongside their wrapped 3D cut paths!
   - Update `PortableProjectCapture` & `PortableProjectRestore` (`CamSourceRecipe`: add `bool hasEndCutoffs = false;` omitted when `false` in `LtcpAuthoring.cpp`) so legacy F02/F04 DXF fixtures (which have no synthesized end cutoffs) restore unchanged, while `Add wrapping part` sources reconstruct their exact 2 end cutoffs + wrapped DXF contours across 3 `Save -> Open` cycles!

---

## 5. Qt Authoring Dialogs: `WrappingPartDialog` & `DrawPartDialog` (`W3A-M4`)

### 5.1 `WrappingPartDialog` (`src/ui/dialogs/WrappingPartDialog.h/.cpp`)
- Fixed frameless/styled modal dialog `520×396` (`objectName = "wrappingPartDialog"`), 3 pages (`page_ = 0, 1, 2`):
  - **Page 0 (`wrapChooserPage`):** 5 profile buttons (`wrapProfileCircle`, `wrapProfileSquare`, `wrapProfileRectangle`, `wrapProfileEllipse`, `wrapProfileStadium`).
  - **Page 1 (`wrapSectionPage`):** Dynamic dimension inputs (`wrapDiameter` for Circle; `wrapWidth`, `wrapHeight`, `wrapCornerRadius` for Square/Rect/Ellipse/Stadium; `Stadium` auto-locks `wrapCornerRadius = H/2` on text edit and rejects `W <= H` with `"Width must exceed height for Stadium section"`).
  - **Page 2 (`wrapParamsPage` — `AP-05` `13-loaded.png`):**
    - `wrapSelectDxfBtn` (`"Select dxf file"`), `wrapDxfPathEdit` (read-only `QLineEdit`, plus programmatic `setDxfFilePath(const QString &)` helper for deterministic tests/diagnostics), `wrapDxfSizeLabel` (`"DXF size: --"` before load, `"DXF size: <W> × <H> mm"` actual rotated bounds after load!).
    - `wrapRotateAngle` (`QDoubleSpinBox` or `QLineEdit`, default `0`), `wrapStarting` (`0 mm`), `wrapLeftDistance` (`10 mm`), `wrapRightDistance` (`10 mm`), `wrapWallThickness` (`2 mm`), and 2D cross-section sketch `wrapSectionPreview` (`110×100`).
    - Inline error label `wrapError` + `wrapBack`, `wrapNext` (`"Next"` on pages 0–1, `"Confirm"` on page 2), `wrapCancel`.
    - Blank/missing DXF on Confirm displays `"File does not exist."` in `wrapError` without closing or mutating the document.

### 5.2 `DrawPartDialog` (`src/ui/dialogs/DrawPartDialog.h/.cpp`)
- Modal editor window `1180×700` (`objectName = "drawPartDialog"`, fits cleanly inside `1366×768`!).
- Supports two entry modes:
  - **Create mode:** `DrawPartDialog(DocumentController &controller, QWidget *parent = nullptr)` — starts with empty `Resource tree` (`Branch`, `Sharp V-groove`, `Cut`, `Confirm` disabled until `Main tube` is applied!).
  - **Edit re-entry mode (`AP-01`):** `DrawPartDialog(DocumentController &controller, const std::string &editPartId, const PartDrawSpec &existingSpec, QWidget *parent = nullptr)` — populates `Resource tree` with `Extrusion base--<Kind>` and all `existingSpec.smartFeatures`, renders the committed 3D solid immediately, enables `Branch / V-groove / Cut / Confirm`, and on `Confirm` calls `controller.updateSmartDrawnPart(editPartId, committedSpec, &error)`! Closing via `×` or `Cancel` discards all editor changes without mutating `DocumentController`.
- **Top Bar & Ribbon (`height = 76`):**
  - Quick buttons: `drawUndoBtn`, `drawRedoBtn` (editor-local `Undo/Redo` stack over committed `PartDrawSpec` states; properly invalidates/syncs pending preview so `AP-01`'s native H-steel Undo mismatch bug NEVER occurs!).
  - Tool buttons:
    - `drawMainTubeBtn` (`"Main tube"` — popup menu with 8 items: `Circle`, `Square`, `Rectangle`, `Waist / Stadium`, `Ellipse`, `Angle steel`, `U / Channel steel`, `H steel`; disabled once base exists unless base is undone, or editable by clicking the `Extrusion base` node in `Resource tree`!).
    - `drawBranchBtn` (`"Branch"` — popup menu: `Circle hole`, `Rectangle hole`, `Waist hole`, `Ellipse hole`).
    - `drawVGrooveBtn` (`"Sharp V-groove"`).
    - `drawCutBtn` (`"Cut"` — popup menu: `Plane cut`, `Arc tube top`).
    - `drawConfirmBtn` (`"Confirm"`).
    - `drawViewBtn` (`"View"` — presets `Isometric`, `Front`, `Top`, `Right`, `Fit All`).
- **Left Dock Column (`width = 300`):**
  1. `drawResourceTree` (`QTreeWidget`, `height = 175`):
     - Root `Part1` -> child `0`: `Extrusion base--<Profile>` -> children `1..K`: `SmartDrawFeature` nodes (`[Hidden] ` prefix when `hidden == true`).
     - Selecting any tree node loads its committed parameters into `drawParaStack` for inspection/editing (`Apply` updates that existing node in-place!).
     - Right-clicking a non-base feature node opens context menu (`drawTreeContextMenu`) with 3 actions (`AP-02`): `treeCopyFeature` (`"Copy feature"`), `treeDeleteFeature` (`"Delete feature"`), `treeToggleHideFeature` (`"Hide feature"` / `"Show feature"`). Right-clicking base node does NOT allow deleting base.
  2. `drawParaPanel` (`height = 305`):
     - Scrollable/stacked parameter editors (`drawParaStack`) for `MainTube`, `BranchHole`, `SharpVGroove`, `PlaneCut`, `ArcEnd`, plus inline `drawErrorLabel` and `drawApplyBtn` (`"Apply"`).
     - **Pending Preview vs Committed Model Separation (`AP-01 / AP-02` Law):**
       - Selecting a tool from the ribbon or editing fields updates the **pending preview** (rendering the translucent green cutter shape over the purple/steel committed tube in the 3D viewport!), WITHOUT adding a node to `drawResourceTree`.
       - Switching tools discards the unapplied pending preview cleanly.
       - Clicking `drawApplyBtn` validates parameters, tests that `OcctPartBuilder` produces a valid solid (if invalid, shows error in `drawErrorLabel` without corrupting the tree), and commits the node into `drawResourceTree` (pushing an editor-local Undo state).
       - Clicking `drawConfirmBtn` ignores any unapplied pending tool preview and commits ONLY the `Resource tree` model (`committedSpec_`) to `DocumentController`!
  3. `drawDiagramPreview` (`height = 130`):
     - Custom `QPainter` schematic widget illustrating the active tool's dimension labels (`D / W / H / r / t / L` for tubes, `X / Rx / through` for branch hole, `V-angle / Z bottom clearance / X` for V-groove, `r / offset / L` for Arc pipe cope).
- **Right 3D Viewport (`DrawPartViewport` / `TubeViewerWidget`):**
  - Add a dedicated preview helper on `TubeViewerWidget` (`displaySmartDrawPreview(const PartDrawSpec &committed, const std::optional<SmartDrawFeature> &pendingCutter)`):
    - Displays the committed `PartDrawSpec` solid in shaded tube purple/steel (`Quantity_Color(0.52, 0.45, 0.78, Quantity_TOC_sRGB)`), AND if `pendingCutter` is provided, builds `OcctPartBuilder::buildSmartFeatureCutter` and displays it as a second `AIS_Shape` in translucent green (`Quantity_Color(0.25, 0.72, 0.35, Quantity_TOC_sRGB)`, transparency `0.55`, non-selectable) — matching `22-sharp.png` and `33-arc.png`!

---

## 6. MainWindow Integration, Edit Re-Entry & Side-by-Side `r56` Closure (`W3A-M5` & `W3A-M6`)

### 6.1 `DocumentController` Authoring & Re-Edit APIs (`src/ui/DocumentController.h/.cpp`)
- `bool createSmartDrawnPart(PartDrawSpec spec, QString *error = nullptr)`:
  - Sets `spec.authoredInSmartDraw = true`, builds `LibraryPart` via `buildParametricSource(spec)`, assigns `Mark` contours to `layerId(8)` and cut/hole contours to `layerId(1)`, appends to library with atomic `Undo/Redo`!
- `bool updateSmartDrawnPart(const std::string &partId, PartDrawSpec spec, QString *error = nullptr)`:
  - Rejects if workspace is busy or if any **locked** `LayerResult` references `partId` (`"Affected Result is locked - unlock before editing drawn part"`).
  - Sets `spec.authoredInSmartDraw = true`, rebuilds `LibraryPart` via `buildParametricSource(spec)`.
  - Preserves `partId`, `name` (or updates descriptive subtitle), and `demand`!
  - Increments `part.epoch`, `source.geometryRevision`, and `doc_.layerProject.contentRevision`; resets `source.craft = CraftState{part.epoch}` and `part.craftRevision = 0`; updates `part.sectionKey = stockSectionKey(source.profile)` and `part.contours` (`Mark` -> `layerId(8)`, `Cut/Hole` -> `layerId(1)`).
  - Marks every unlocked `LayerResult` containing `partId` as stale (`result.stale.insert("GeometryChanged")`), clears `doc_.camCache[partId]`, pushes atomic `Undo/Redo` snapshot, and activates `partId`!
- `bool createWrappingPart(const WrappingPartSpec &spec, QString *error = nullptr)`:
  - Builds wrapped DXF `LibraryPart` (with 2 straight end cutoffs + wrapped DXF contours + embedded `.dxf` `SourceAsset`), appends with atomic `Undo/Redo`!

### 6.2 `PartsListWidget` & `MainWindow` Wiring
1. **`PartsListWidget` (`src/ui/PartsListWidget.h/.cpp`):**
   - Add signals `void wrappingPartRequested();` and `void editDrawnPartRequested(const QString &partId);` (`drawPartRequested()` already exists in `PartsListWidget.h`!).
   - In `setupEmptyState()`: enable buttons `0` (`"Add from file"`), `1` (`"Add standard part"`), `2` (`"Add wrapping part"` -> `wrappingPartRequested`), and `3` (`"Draw part"` -> `drawPartRequested`).
   - In `setDocument(const TubeDocument &doc)`: when `part.geometry.isDrawn() && part.geometry.drawSpec && part.geometry.drawSpec->authoredInSmartDraw`, add a compact `24×21` pen button (`objectName = "editDrawnPart-" + id`, text `"\u270E"`, tooltip `"Edit drawn part"`, styled cleanly in `#1d5bbf`) on `quantityLine` right of `row.quantity` (`45×21`), strictly inside `partRow` bounds without changing row height `105` or affecting standard/STEP parts! Clicking emits `editDrawnPartRequested(id)`.
2. **`MainWindow` (`src/ui/MainWindow.h/.cpp`):**
   - Connect `wrappingPartRequested`, `drawPartRequested`, and `editDrawnPartRequested` from `partsListWidget_`.
   - Update `MainWindow::onAddPart()` (`addPartDialog`, `250×276`, 6 rows × `39px` + `32px` header = `266px <= 276px`, zero clipping!):
     - `addPartChoice0`: `"Add standard part..."`
     - `addPartChoice1`: `"Add from file..."`
     - `addPartChoice2`: `"Add wrapping part..."` -> opens `WrappingPartDialog`
     - `addPartChoice3`: `"Draw part..."` -> opens `DrawPartDialog` (create mode)
     - `addPartChoice4`: `"Add profile steel..."` -> opens `ProfileSteelDialog`
     - `addPartChoice5`: `"Other authoring tools..."` -> `showAuthoringScopeNotice()` (updated body: `"Railing, Quick create and Stair are separate future scopes. Document preserved."`)

### 6.3 Side-by-Side Build (`r56`), Diagnostic States & QA Closure (`W3A-M6`)
- Register `'r56'` in `tools/qt_desktop.py` (`select_build`, choices, and error message `through r56`) + `tools/tests/test_qt_desktop.py`.
- Add `src/ui/Wave3ADiagnostics.h/.cpp` (`wave3a-*` states whitelisted in `LayoutDiagnostics.cpp`) driving **real production dialogs/controllers** at `1366×768 DPR 1.0`:
  1. `wave3a-add-menu`: `addPartDialog` (`250×276`) open showing all 6 authoring entries unclipped.
  2. `wave3a-draw-base-branch-preview`: `DrawPartDialog` with committed `Rectangle 60×40 R3 t2 L120` base + tilted `Branch` cutter translucent green preview + 2D schematic diagram.
  3. `wave3a-draw-vgroove-preview`: `DrawPartDialog` with committed branch hole + pending `Sharp V-groove` (`90°`, `Z = 1 mm`) translucent green cutter preview (`AP-02` `22-sharp.png` parity).
  4. `wave3a-draw-arc-end-preview`: `DrawPartDialog` with committed V-groove + pending `Arc tube top` (`Pipe cope`) translucent green cylinder preview (`AP-02` `33-arc.png` parity).
  5. `wave3a-draw-confirmed-workspace`: Main workspace showing confirmed Smart Draw part (holes + V-groove + arc end + `Mark` contour on Layer 8) with pen button `✎` (`editDrawnPart-part-1`) visible on the part card and valid 4-axis CAM paths in `TubeViewerWidget`.
  6. `wave3a-draw-reedit-tree`: `DrawPartDialog` reopened via `editDrawnPart-part-1` showing restored `Resource tree` and context menu (`Copy / Delete / Hide`).
  7. `wave3a-wrap-dialog-loaded`: `WrappingPartDialog` page 2 (`520×396`) with loaded triangle DXF showing real measured `DXF size` and section preview (`AP-05` `13-loaded.png` parity).
  8. `wave3a-wrap-confirmed-workspace`: Main workspace showing confirmed wrapped `Rectangle 90×50` part with hollow 3D body, 2 end cutoffs, and wrapped 3D DXF contour.
- Build `laser-tube-cam-ui-r56.exe` (`-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r56`), run full `windows-cam` CTests, full `windows-core` CTests, Python tool tests, `15/15` `inspire.mjs verify`, capture all 8 `wave3a-*` PNGs + 1 desktop capture, visually inspect every PNG, verify `0` leftover processes (`TubeKit.exe` untouched), write UTF-8 no-BOM `docs/reviews/qt-wave3a/R56-EVIDENCE.json` + `R56-VERIFICATION.md`, and update `docs/PROJECT_STATUS.md` & `docs/QT_CAPABILITY_STATUS.md` (`< 150` lines each).
