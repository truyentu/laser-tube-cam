# Wave 1A Engineering Specification — 5 Closed Tube Profiles, 4-Axis Miter Ends, STEP Recognition & `.ltcp` G3/G4

- **Date:** 2026-11-24
- **Status:** APPROVED_SCOPE (`Wave 1A` — 4-axis vertical cutting head only)
- **Closes / Advances:** `QT-G01` (Closed standard profiles + 4-axis miter tube ends + STEP rectangular/rounded/manual-axis import), `QT-G05` (`.ltcp` `G3`/`G4` producer coverage for closed profiles), `QT-W02`, `QT-W03`, `QT-W11`, `QT-W12`.
- **Survey Evidence Inputs:** `docs/full-survey/cards/AP-03.md`, `docs/full-survey/cards/AP-04.md`, `docs/APPROVALS.md` (`B02`, `B07`, `G4 Export`, `View Group`, `Manual Merge`).

---

## 1. Hard Scope & Mechanical Safety Boundaries (`ADR-001` & 4-Axis Law)

1. **Strictly 4-Axis Vertical / Surface-Normal Cutting Head (`0°` 5-Axis Bevel):**
   - Target machine kinematics for Wave 1A is **4-axis `XYZA` with a vertical / surface-normal cutting head**.
   - **5-axis laser head bevel tilting (`B/C` head tilt for V-groove weld prep) is OUT OF SCOPE.**
   - Every `SurfaceNode::normalLocal` in `CamContourPath` and `CamEvaluatedPoint::normal` in `evaluateCamJob` **MUST** remain the exact outward unit normal $\mathbf{n}(s)$ of the outer tube wall ($\mathbf{n} \cdot \hat{\mathbf{e}}_x = 0$), never tilted toward the miter plane normal.
2. **What "End Surface Angle" Means in 4-Axis CAM (`4-Axis Miter End Cut`):**
   - In `StandardPartDialog` (`Left end` / `Right end`, axis `Z` or `X`, angle $\theta \in (-90^\circ, 90^\circ)$), a non-zero angle tilts the **cross-sectional cutoff plane** that trims the left or right end of the tube stock.
   - Physically on a 4-axis tube laser, the vertical laser head cuts this tilted end contour by **interpolating linear feed `X` simultaneously with chuck rotation `A` (and `Y/Z` height following on non-round tubes)**.
   - Note on legacy field names in `src/core/cam_profile.h`: `CamProfile` stores the four persisted end-plane angles as `beginMiterDeg`, `beginBevelDeg`, `endMiterDeg`, `endBevelDeg` to avoid breaking `.ltcp` schema transport (`src/io/LtcpAuthoring.cpp`). In Wave 1A:
     - `beginMiterDeg` / `endMiterDeg` = Left / Right end-cut plane rotation around transverse **Z** axis (UI `Active axis = Z` / radio `Z`).
     - `beginBevelDeg` / `endBevelDeg` = Left / Right end-cut plane rotation around transverse **X_ui -> Y_local** transverse axis (UI `Active axis = X` / radio `X`).
     - Both represent **4-axis planar tube-end cut geometry**, **never** 5-axis head tilt. At most one transverse axis (`Z` or `X`) is non-zero per end in the wizard; if an authored `.ltcp` file specifies compound angles, `evaluateCamSurface` / `OcctPartBuilder` either evaluates the exact combined plane $x_{\text{end}}(y,z)$ or fails closed if self-intersecting.
3. **Open Profile Steel Deferred to `Wave 1B`:**
   - Open-section steel (`Angle L`, `Channel U`, `H-beam` from `AP-04` / `CF-02`) has non-periodic open flange topologies, off-plate `3 mm` lead extensions, and corner process-differentiation zones. `ImportOptions::isProfileSteel == true` remains explicitly gated (`UnsupportedProducer` / disabled checkbox in `ImportDialog`) until `Wave 1B`.
4. **Immutable Artifacts & Zero Deletion:**
   - Do **not** modify `docs/approved/`, historical review binaries (`laser-tube-cam-ui-r51.exe`, `laser-tube-cam-ui-pc-r01.exe`), or user files. Do **not** enable `BUILD_MACHINE_MODE`. Do **not** delete any file.

---

## 2. Canonical Coordinate Frame & 5 Closed Profiles

All runtime geometry, OCCT solids, surface mappers, and CAM chart evaluators share one right-handed part frame:
- **`+X`:** Tube longitudinal axis. Datum `X = 0` is the minimum axial bounding coordinate (`minX = 0`) of the normalized outer tube solid (`shiftMinXToOrigin()`).
- **`Y`, `Z`:** Cross-sectional axes centered on the tube centerline `(y, z) = (0, 0)`:
  - **Width / Major axis** spans `Z` in `[-width/2, +width/2]`.
  - **Height / Minor axis** spans `Y` in `[-height/2, +height/2]`.

### 2.1 Profile Parameter Domain & `stockSectionKey`

| `CamProfileKind` | `ProfileType` | Valid Domain (`wall = t > 0`) | `cornerRadiusMm` (`r`) | `stockSectionKey(TubeProfile)` | Exact Outer Perimeter $P$ |
| --- | --- | --- | --- | --- | --- |
| `Circle` | `Round` | $D = 2R > 2t$ | $0$ | `round/<R>/<t>` | $2\pi R$ |
| `Square` | `Square` | $W = H > 2t$ | $0 \le r \le W/2$ | `square/<W>/<H>/<r>/<t>` | $4W - (8 - 2\pi)r$ |
| `Rectangle` | `Rectangular` | $W \ge H > 2t$ (or general $W, H > 2t$ in STEP/codec) | $0 \le r \le \min(W,H)/2$ | `rect/<W>/<H>/<r>/<t>` | $2(W+H) - (8 - 2\pi)r$ |
| `Ellipse` | `Ellipse` | $W \ge H > 2t$ ($a = W/2$ along $Z$, $b = H/2$ along $Y$) | $0$ | `ellipse/<W>/<H>/<t>` | $4 a E(1 - b^2/a^2)$ (AGM / Gauss-Legendre, err $< 10^{-12}\text{ mm}$) |
| `Stadium` | `Stadium` | **$W > H > 2t$** (strictly $W > H$ per `AP-03` `宽度要大于直径/高度`) | **$r = H/2$** (locked) | `stadium/<W>/<H>/<t>` | $2(W - H) + \pi H$ |

> **Backward Compatibility Note:** Existing `stockSectionKey` format for `Round`, `Square`, and `Rectangular` (`src/core/tube_profile.cpp`) **MUST** remain byte-for-byte identical so all existing `G3` / `G4` / `Nest` tests pass unchanged.

---

## 3. Unwrapped Chart `(xMm, sMm)`, Winding Sign & `CamFace` Contract

### 3.1 Chart Traversal & `aDeg` Rotation Sign Law
In `cam_job_consumer.cpp` and `ViewPathScene.cpp`, rotating a placed part by `placement.rotationDeg` around `+X` shifts `aDeg`:
- **Positive right-hand chart traversal (`+Y -> +Z -> -Y -> -Z`):**
  - `Circle`: $\phi = s/R + \phi_{\text{seam}}$, $(y, z) = (R\cos\phi, R\sin\phi)$, outward normal $(\cos\phi, \sin\phi)$. Shift: `+placement.rotationDeg`.
  - `Ellipse`: Parametric angle $\theta(s)$ increasing from $0$ at `+Y` toward $\pi/2$ at `+Z`:
    $$(y(\theta), z(\theta)) = (b \cos\theta, a \sin\theta), \quad \frac{ds}{d\theta} = \sqrt{b^2 \sin^2\theta + a^2 \cos^2\theta}$$
    Outward unit normal:
    $$\mathbf{n}(\theta) = \frac{(0,\; a\cos\theta,\; b\sin\theta)}{\sqrt{a^2\cos^2\theta + b^2\sin^2\theta}}, \quad a_{\text{Deg}} = \operatorname{atan2}(n_z, n_y) \cdot \frac{180}{\pi}$$
    Because $\theta$ traverses `+Y -> +Z` (same right-hand sense as `Circle`), placement shift is `+placement.rotationDeg` (when $180^\circ$ symmetry rotation is applied).
- **Negative right-hand (Bottom -> Right -> Top -> Left) chart traversal:**
  - `Square` (`r == 0` or `r > 0`), `Rectangle` (`r == 0` or `r > 0`), and `Stadium` (`r = H/2`, where `flatW = W - H > 0`, `flatH = 0`):
    1. Bottom flat: $y = -H/2$, $z \in [-W/2 + r,\; +W/2 - r]$, $\mathbf{n} = (0, -1, 0)$
    2. Bottom-Right arc ($r > 0$): center $(-H/2 + r, +W/2 - r)$, angle $\alpha \in [0, \pi/2]$, $\mathbf{n} = (0, -\cos\alpha, \sin\alpha)$
    3. Right flat ($H - 2r > 0$): $z = +W/2$, $y \in [-H/2 + r,\; +H/2 - r]$, $\mathbf{n} = (0, 0, +1)$
    4. Top-Right arc ($r > 0$): center $(+H/2 - r, +W/2 - r)$, angle $\alpha \in [0, \pi/2]$, $\mathbf{n} = (0, \sin\alpha, \cos\alpha)$
    5. Top flat: $y = +H/2$, $z \in [+W/2 - r,\; -W/2 + r]$, $\mathbf{n} = (0, +1, 0)$
    6. Top-Left arc ($r > 0$): center $(+H/2 - r, -W/2 + r)$, angle $\alpha \in [0, \pi/2]$, $\mathbf{n} = (0, \cos\alpha, -\sin\alpha)$
    7. Left flat ($H - 2r > 0$): $z = -W/2$, $y \in [+H/2 - r,\; -H/2 + r]$, $\mathbf{n} = (0, 0, -1)$
    8. Bottom-Left arc ($r > 0$): center $(-H/2 + r, -W/2 + r)$, angle $\alpha \in [0, \pi/2]$, $\mathbf{n} = (0, -\sin\alpha, -\cos\alpha)$
    Note: For `Stadium` ($r = H/2$), segments (2)+(4) form a continuous right semicircle of arc $\pi r$ and segments (6)+(8) form the left semicircle of arc $\pi r$. Shift: `-placement.rotationDeg`.

### 3.2 Sharp vs Smooth `SurfaceNode::face` Contract
- **Sharp `Square` / `Rectangle` (`cornerRadiusMm == 0`):**
  - Surface normal jumps $90^\circ$ at $s \in \{0, W, W+H, 2W+H\}$.
  - `SurfaceNode::face` (`Bottom/Right/Top/Left`) **remains REQUIRED**, and `validateChartCurve` enforces single-face primitive intervals (`100%` backward-compatible with all existing `G4` `.ltcp` fixtures).
- **Smooth $C^1$ Closed Profiles (`Circle`, `Ellipse`, `Stadium`, and `Square`/`Rectangle` with `cornerRadiusMm > 0`):**
  - Outward unit normal $\mathbf{n}(s)$ is continuous and uniquely defined at every $s \in \mathbb{R}$.
  - `SurfaceNode::face` is `std::nullopt` (if a caller supplies a matching flat `CamFace` on a flat sub-interval of rounded rect/stadium, `evaluateCamSurface` may validate consistency or canonicalize `faceAt` to `std::nullopt` for all $C^1$ smooth profiles so primitives do not require artificial `CamFace` enum tags on corner fillets).
  - **Transverse Curvature Bound in Sampling & Projection (`cam_path_sampling.cpp`, `CamEdgeProjection.cpp`):**
    - Define maximum cross-sectional curvature $\kappa_{\perp,\max}(p)$:
      - `Circle`: $2 / D$
      - Sharp `Square`/`Rectangle` ($r = 0$): $0$ (within each flat face)
      - Rounded `Square`/`Rectangle` ($r > 0$): $1 / r$
      - `Stadium` ($r = H/2$): $2 / H$
      - `Ellipse` ($a = W/2 \ge b = H/2$): $a / b^2$
    - In `checkedSubdivisions`: include `acceleration += speed_s * speed_s * kappa_perp_max` (or full `speed * speed * kappa_perp_max`) so 3D chord deflection on curved corners / ellipses never exceeds `tol::chordCut` (`tol::chordEngrave`).
    - In `CamEdgeProjection.cpp::projectionBound`: replace the `Circle`-only `ds*ds / (8*R)` bound with `ds*ds * kappa_perp_max / 8.0` (evaluating exact midpoint / sub-interval error when a segment spans a flat-to-fillet $C^1$ junction; sub-sampling source edges at $C^2$ intervals in `OcctSourceCurves.cpp` already splits flat and cylindrical OCCT faces cleanly!).

---

## 4. 4-Axis Miter End-Plane Equation & Datum Normalization

Let nominal centerline/envelope length be $L = \text{lengthMm} > 0$, Left angles $(\alpha_{L,Z}, \alpha_{L,X}) = (\text{beginMiterDeg}, \text{beginBevelDeg})$, Right angles $(\alpha_{R,Z}, \alpha_{R,X}) = (\text{endMiterDeg}, \text{endBevelDeg})$, each in $(-90^\circ, 90^\circ)$.

1. **Unshifted End Planes (around cross-section center $(y,z)=(0,0)$):**
   - Left cut plane slope: $k_{L,y} = \tan(\alpha_{L,Z}),\; k_{L,z} = \tan(\alpha_{L,X})$.
   - Right cut plane slope: $k_{R,y} = \tan(\alpha_{R,Z}),\; k_{R,z} = \tan(\alpha_{R,X})$.
   - Over the outer cross-section $(y, z) \in \partial \Omega$, define:
     $$\Delta x_{\min} = \min_{(y,z) \in \partial \Omega} (k_{L,y} y + k_{L,z} z)$$
   - Shift axial datum by $-\Delta x_{\min}$ so that **$\min_{(y,z) \in \partial \Omega} x_{\text{left}}(y, z) = 0$** (`X = 0` datum law matches `OcctTubeAnalyzer::shiftMinXToOrigin()`!):
     $$x_{\text{left}}(y, z) = (k_{L,y} y + k_{L,z} z) - \Delta x_{\min}$$
     $$x_{\text{right}}(y, z) = L + (k_{R,y} y + k_{R,z} z) - \Delta x_{\min}$$
     *(Wait: verify total axial bounding span vs centerline length convention!)*
     - **Convention Pin:** On straight ends ($\alpha = 0$), $x_{\text{left}} = 0$ and $x_{\text{right}} = L$. When angled, centerline `(0,0)` has axial span $x_{\text{right}}(0,0) - x_{\text{left}}(0,0) = L$, `minX` of the outer part is `0`, and `maxX` of the outer part is $x_{\max} = \max_{(y,z) \in \partial\Omega} x_{\text{right}}(y,z)$.
     - **Validity / Non-Self-Intersection Guard:** Require strict separation across the entire outer cross-section:
       $$\max_{(y,z) \in \partial \Omega} x_{\text{left}}(y, z) + \text{tol::gapClose} < \min_{(y,z) \in \partial \Omega} x_{\text{right}}(y, z)$$
       If violated (e.g., short tube with steep opposing miter angles whose end planes cross each other), `OcctPartBuilder`, `SourceGeometry`, `StandardPartDialog`, and `evaluateCamSurface` **fail closed** with a descriptive validation error (`"Left and right end cut planes intersect within the tube section"`).
     - **Placement & Nest Span:** `LibraryPart` / `ResultPlacement::lengthMm` uses the true axial bounding length `maxX - minX` (or `profile.length` synced with the solid's outer axial span — keep `CamProfile::lengthMm` as the authored wizard tube length and document/test exact `G3` reconstruction equality!). Specifically:
       - Authored `CamProfile::lengthMm` stores the user's entered tube length $L$.
       - `evaluateCamSurface(profile, chart, face)` accepts `chart.xMm` within $[x_{\text{left}}(y(s), z(s)) - \text{tol::roundTrip},\; x_{\text{right}}(y(s), z(s)) + \text{tol::roundTrip}]$.
       - In `ResultScene` / `Nest`, placement bounding span accounts for `[0, axialEnvelopeMaxMm(profile)]` so nested parts with miter overhangs never collide axially!

---

## 5. OCCT Solid Builder, STEP Analyzer & Manual Axis

1. **`OcctPartBuilder` (`src/geometry/occt/OcctPartBuilder.cpp`):**
   - Extrudes exact closed outer & inner `TopoDS_Wire`s (`BRepPrimAPI_MakePrism`) over an axial range covering `[minX - margin, maxX + margin]`, trims both ends with exact `gp_Pln` half-spaces (`BRepPrimAPI_MakeHalfSpace` + `BRepAlgoAPI_Cut`) so straight ends and mitered ends share one clean `BRepCheck_Analyzer`-valid topology, shifts `minX` to `0`, and cuts radial through-holes (`HoleSpec`).
2. **`OcctTubeAnalyzer` (`src/geometry/occt/OcctTubeAnalyzer.cpp`):**
   - **Fix Rounded-Rectangle Misclassification:** Before declaring `ProfileType::Round` from a `GeomAbs_Cylinder` face, inspect whether cylindrical faces span full $360^\circ$ / coaxial single radius **without** coaxial longitudinal outer `GeomAbs_Plane` faces!
     - **Case A (`Round`):** Coaxial outer cylinder(s) of radius $R$ with no longitudinal outer flat walls; concentric inner cylinder gives $t = R - R_i$.
     - **Case B (`Square` / `Rectangular` with $r \ge 0$):** 4 coaxial longitudinal outer planes (`±Y`, `±Z`) + 0 or 4 quarter-cylinder fillets of equal radius $r$, paired with concentric/offset inner walls establishing uniform `wallThickness = t`. Set `ProfileType::Square` when $|W - H| \le \text{tol::gapClose}$, else `ProfileType::Rectangular`.
     - **Case C (`Stadium`):** 2 opposing longitudinal outer planes (`±Y`, spacing $H$) + 2 semicircular outer cylinders of radius $r = H/2$ whose centers are separated by $W - H > 0$, with uniform inner offset walls of thickness $t$.
     - **Case D (`Ellipse`):** Outer `GeomAbs_SurfaceOfExtrusion` / `GeomAbs_BSplineSurface` / elliptical section whose cross-section edges are `GeomAbs_Ellipse` with semi-axes $a \ge b$ and uniform inner wall thickness $t$.
   - **Manual Axis (`ImportOptions::ExtensionDirection::Manual`):**
     - Collect distinct candidate axial directions from solid faces (cylinder axes, extrusion directions, intersections of longitudinal planes, plus principal `X/Y/Z` fallback), sorted deterministically.
     - Add `int manualAxisIndex = 0` to `ImportOptions` (default `0`, optional on `.ltcp` read in `LtcpAuthoring.cpp` so legacy `.ltcp` files without `manualAxisIndex` decode cleanly!).
     - Enable `Manual` radio + `<` / `>` cycle buttons in `ImportDialog` (`AP-04`), updating 3D preview & recognition live on click.

---

## 6. Verification & Acceptance Criteria

1. **Headless & CAM Unit/Integration Tests:**
   - `core_tests`, `geometry_tests`, `unwrap_tests`, `recognition_tests`, `import_tests`, `g4_geometry_tests`, `persistence_ui_tests`, `import_ui_tests`, `layer_ui_tests` all exit `0` (`0` regressions on existing `739` tests + new Wave 1A tests).
   - Headless preset `windows-core` (`USE_OCCT=OFF`, `BUILD_UI=OFF`) continues to compile and pass `core_tests`.
2. **UI Baseline Integrity:**
   - `node docs/skills/inspire/scripts/inspire.mjs verify --project .` -> `15/15 PASS`.
3. **Desktop Smoke & Process Hygiene:**
   - Side-by-side executable `laser-tube-cam-ui-r52.exe` (with `'r52'` added to `tools/qt_desktop.py` + `tools/tests/test_qt_desktop.py`) launched, exercised on non-Circle + 4-axis miter creation, STEP import, `.ltcp` Save/Open + `G4` Export, captured under `debug_output/wave1a-r52/`, and closed with `0` leftover agent-spawned GUI processes.
