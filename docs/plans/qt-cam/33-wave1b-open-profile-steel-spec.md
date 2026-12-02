# Wave 1B Engineering Specification — Open Profile Steel (`Angle L`, `Channel U`, `H-Beam`), STEP `isProfileSteel`, `CF-02` Process Differentiation & `.ltcp` G3/G4

- **Date:** 2026-11-24
- **Status:** APPROVED_SCOPE (`Wave 1B` / `Plan 33` — 4-axis vertical cutting head only)
- **Closes / Advances:** `QT-G01` (Open profile steel creation & STEP `isProfileSteel` recognition), `QT-G05` (`.ltcp` `G3`/`G4` open-section & split-contour persistence), `QT-W02`, `QT-W03`, `QT-W05`, `QT-W06`, `QT-W07`, `QT-W08`, `QT-W11`, `QT-W12`.
- **Survey Evidence Inputs:** `docs/full-survey/cards/AP-01.md`, `docs/full-survey/cards/AP-04.md`, `docs/full-survey/cards/CF-02.md`, `docs/APPROVALS.md` (`B02`, `B07`, `SL-R02-P1`, `G4-EXPORT-R01-P3`, `VW-R01-P1`, `MM-R02-P2`).
- **Predecessor Baseline:** Wave 1A `laser-tube-cam-ui-r52.exe` (`2B6B64A4F61CF371A8D36540400D35D89C28BC8E14851825C112CA82A5485ED5`), preserved byte-for-byte.

---

## 1. Hard Mechanical & Architectural Boundaries (`ADR-001` & 4-Axis Law)

1. **Strictly 4-Axis Vertical / Surface-Normal Cutting Head (`0°` 5-Axis Bevel):**
   - Target machine kinematics for Wave 1B remains **4-axis `XYZA` with a strictly vertical / surface-normal cutting head**.
   - **5-axis laser head bevel tilting (`B/C` head tilt) is OUT OF SCOPE.**
   - Every `SurfaceNode::normalLocal` in `CamContourPath` and `CamEvaluatedPoint::normal` in `evaluateCamJob` **MUST** be a pure transverse unit surface normal perpendicular to the longitudinal `+X` axis ($\mathbf{n} \cdot \hat{\mathbf{e}}_x = 0$, i.e. `|normal.x| < 1e-9` everywhere).
2. **Non-Periodic Open-Section Topology (`Open Chains`, Never Closed Loops on Cutoffs):**
   - Unlike Wave 1A closed tubes (`Circle`, `Square`, `Rectangle`, `Ellipse`, `Stadium`) where `sMm` wraps modulo perimeter $P$, open profile steel (`Angle`, `Channel`, `HBeam`) has **free flange tips** and **non-periodic cuttable mold faces**.
   - End cutoffs on open profile steel **MUST** have `closed = false` (`CamContour::closed = false`, `LayerBinding::closed = false`, `CamContourPath::closed = false`). Never modulo-wrap `sMm` across free flange tips!
   - Interior holes punched through a flat flange or web (`HoleSpec` / STEP radial holes) remain closed (`closed = true`) within their host flat face.
3. **UI Fidelity Preservation (`B02` / `B07` / `SL-R02-P1`):**
   - **`StandardPartDialog` (`TK-PROFILES-002`) MUST NOT be altered** — it continues to display only the 5 approved closed tube profiles (`Circle`, `Square`, `Rectangle`, `Ellipse`, `Stadium`).
   - Open profile steel authoring uses a dedicated compact 2-step **`ProfileSteelDialog`** launched from a new `"Add profile steel..."` entry in `MainWindow::onAddPart()` (`addPartDialog`), preserving `Add standard part...`, `Add from file...`, and `Other authoring tools...`.
   - In `ImportDialog` (`TK-IMPORT-001`), the existing **`Profile / section steel`** checkbox (`ImportOptions::isProfileSteel`) is enabled and wired end-to-end.
   - On `RibbonToolbar` (`setupProcessGroup()`), clicking the main **`Process differentiation`** button runs direct profile-steel process differentiation on the active part (`CF-02`), while its caret menu exposes `Apply process differentiation`, `Manage process labels...`, and the existing `Assign layer...`.
4. **Immutable Artifacts & Zero Deletion:**
   - Do **not** modify `docs/approved/`, historical binaries (`r51`, `pc-r01`, `r52`), or user files. Do **not** run `git` commands. Do **not** delete any file. Build Wave 1B review executable side-by-side as **`laser-tube-cam-ui-r53.exe`**.

---

## 2. Canonical Coordinate Frame & 3 Open Profile Steel Sections

All runtime geometry, OCCT solids, surface mappers, and CAM chart evaluators use the same right-handed part frame as Wave 1A:
- **`+X`:** Longitudinal extrusion axis (`minX = 0` after `shiftMinXToOrigin()`).
- **`Y`, `Z`:** Transverse cross-sectional axes centered on the **outer bounding box center `(0, 0)`** (`y in [-H/2, +H/2]`, `z in [-W/2, +W/2]`):
  - **Width `W`** spans `Z` in `[-widthMm/2, +widthMm/2]`.
  - **Height `H`** spans `Y` in `[-heightMm/2, +heightMm/2]`.

### 2.1 Type & Parameter Extensions (`types.h`, `cam_profile.h`, `tube_profile.h`)

- Extend `ProfileType`: `Angle`, `Channel`, `HBeam`.
- Extend `CamProfileKind`: `Angle` (`"angle"`), `Channel` (`"channel"`), `HBeam` (`"h-beam"`).
- Add `double webThickness = 0.0` to `TubeProfile` and `double webThicknessMm = 0.0` to `CamProfile`:
  - For `Angle` and `Channel`: `wallMm = d > 0` is the uniform leg/wing & web thickness; `webThicknessMm` is `0.0` (or normalized to `wallMm` via helper `effectiveWebThicknessMm(p) = p.webThicknessMm > 0 ? p.webThicknessMm : p.wallMm`).
  - For `HBeam`: `wallMm = d1 > 0` is **flange thickness**, `webThicknessMm = d2 > 0` is **web thickness** (matching TubeKit `AP-01` `24-hsteel.png`), and `cornerRadiusMm = r >= 0` is the inner flange-to-web root fillet radius.
  - **Backward-Compatible `.ltcp` Codec (`LtcpAuthoring.cpp`):** Add `F(webThicknessMm)` to `FIELDS(CamProfile, ...)` and include `"webThicknessMm"` in `Reader::operator()`'s missing-field neutral-default allowlist so all legacy `.ltcp` `G3` projects and `G4` `CamJob` fixtures without `"webThicknessMm"` continue to decode with `webThicknessMm = 0.0`!

### 2.2 Valid Parameter Domains & `stockSectionKey`

| `CamProfileKind` | `ProfileType` | Valid Domain | Inner Root Fillet `r = cornerRadiusMm` | `stockSectionKey(TubeProfile)` | Open Cuttable Span $S$ |
| --- | --- | --- | --- | --- | --- |
| `Angle` | `Angle` | $W > d > 0,\; H > d > 0$ | $0 \le r < \min(W - d,\; H - d)$ | `angle/<W>/<H>/<r>/<d>` | $H + W$ |
| `Channel` | `Channel` | $W > 2d > 0,\; H > d > 0$ | $0 \le r < \min(H - d,\; (W - 2d)/2)$ | `channel/<W>/<H>/<r>/<d>` | $2H + W$ |
| `HBeam` | `HBeam` | $W > d_2 > 0,\; H > 2d_1 > 0$ | $0 \le r < \min((W - d_2)/2,\; (H - 2d_1)/2)$ | `hbeam/<W>/<H>/<r>/<d1>/<d2>` | $2W + (H - 2d_1)$ |

Helper predicates (`tube_profile.h` / `cam_surface.h`):
- `bool camIsOpenProfile(const CamProfile &)` (`true` for `Angle`, `Channel`, `HBeam`).
- `bool TubeProfile::isOpenProfile() const` (`true` for `Angle`, `Channel`, `HBeam`).

### 2.3 Exact 2D Cross-Section Polygon / Wire Geometry (`OcctSectionWires`)

1. **`Angle (L)`** (`y in [-H/2, +H/2]`, `z in [-W/2, +W/2]`, outer corner at `(y, z) = (-H/2, -W/2)`):
   - Outer L-boundary goes from top of vertical leg `(+H/2, -W/2)` down to `(-H/2, -W/2)` and right to `(-H/2, +W/2)`.
   - Leg tips: horizontal top edge at `y = +H/2, z in [-W/2, -W/2 + d]`; vertical right edge at `z = +W/2, y in [-H/2, -H/2 + d]`.
   - Inner L-walls: `z = -W/2 + d` and `y = -H/2 + d`, joined at inner corner `(-H/2 + d, -W/2 + d)` by either a sharp $90^\circ$ vertex ($r = 0$) or a concave quarter-circle inner fillet of radius $r > 0$ centered at `(-H/2 + d + r, -W/2 + d + r)`.
2. **`Channel (U)`** (`y in [-H/2, +H/2]`, `z in [-W/2, +W/2]`, top web at `y = +H/2`, wings pointing to `-Y` matching `AP-01` `20-channel.png`):
   - Outer U-boundary: left wing `z = -W/2, y in [-H/2, +H/2]`, top web `y = +H/2, z in [-W/2, +W/2]`, right wing `z = +W/2, y in [-H/2, +H/2]`.
   - Wing tips at `y = -H/2`: `z in [-W/2, -W/2 + d]` and `z in [+W/2 - d, +W/2]`.
   - Inner U-trough: inner left wing `z = -W/2 + d`, inner web `y = +H/2 - d`, inner right wing `z = +W/2 - d`, with inner corners filleted by radius $r \ge 0$ centered at `(+H/2 - d - r, -W/2 + d + r)` and `(+H/2 - d - r, +W/2 - d - r)`.
3. **`HBeam (H)`** (`y in [-H/2, +H/2]`, `z in [-W/2, +W/2]`, top & bottom flanges of thickness $d_1$, central web of thickness $d_2$ along `z in [-d2/2, +d2/2]`):
   - Top flange outer face `y = +H/2, z in [-W/2, +W/2]`, inner faces `y = +H/2 - d1` for `|z| >= d2/2 + r`.
   - Bottom flange outer face `y = -H/2, z in [-W/2, +W/2]`, inner faces `y = -H/2 + d1` for `|z| >= d2/2 + r`.
   - Web faces `z = ±d2/2` for `|y| <= H/2 - d1 - r`.
   - 4 concave inner quarter-circle root fillets of radius $r \ge 0$ centered at `(±(H/2 - d1 - r), ±(d2/2 + r))`.

---

## 3. Non-Periodic Unwrapped Chart `(xMm, sMm)`, `CamFace` & 4-Axis Normals

Extend `CamFace` (`src/core/cam_path.h` & `LtcpAuthoring.cpp`) with `Web` (`"web"`):
`enum class CamFace { Bottom, Right, Top, Left, Web };`

All 3 open profiles have `camHasSharpCorners(p) == true`: every `ChartCurve` primitive **MUST** carry an explicit `SurfaceNode::face` and stay within a single non-periodic face interval `[s_min(face), s_max(face)]` (`validateChartCurve` enforces non-periodic interval membership with **zero modulo wrapping** when `camIsOpenProfile(p)` is true!).

### 3.1 Exact Face Intervals & 4-Axis Transverse Outward Normals

1. **`Angle (L)`** (Open span $S = H + W$, matching TubeKit `AP-04` `1_1 -> 1_2` traversal):
   - `CamFace::Left` (`s in [0, H]`): $u = s \in [0, H]$, $(y, z) = (+H/2 - u,\; -W/2)$, outward normal $\mathbf{n} = (0, 0, -1)$, $a_{\text{Deg}} = -90^\circ$.
   - `CamFace::Bottom` (`s in [H, H + W]`): $u = s - H \in [0, W]$, $(y, z) = (-H/2,\; -W/2 + u)$, outward normal $\mathbf{n} = (0, -1, 0)$, $a_{\text{Deg}} = 180^\circ$ (or $-180^\circ$).
   - Connected junction at $s = H$ (`(-H/2, -W/2)`): 3D position agrees continuously across `Left` -> `Bottom` while `face` switches cleanly at the $90^\circ$ corner!

2. **`Channel (U)`** (Open span $S = 2H + W$, 3 connected outer mold faces `Left -> Top -> Right`):
   - `CamFace::Left` (`s in [0, H]`): $u = s \in [0, H]$, $(y, z) = (-H/2 + u,\; -W/2)$, $\mathbf{n} = (0, 0, -1)$.
   - `CamFace::Top` (`s in [H, H + W]`): $u = s - H \in [0, W]$, $(y, z) = (+H/2,\; -W/2 + u)$, $\mathbf{n} = (0, +1, 0)$.
   - `CamFace::Right` (`s in [H + W, 2H + W]`): $u = s - (H + W) \in [0, H]$, $(y, z) = (+H/2 - u,\; +W/2)$, $\mathbf{n} = (0, 0, +1)$.
   - Connected junctions at $s = H$ (`(+H/2, -W/2)`) and $s = H + W$ (`(+H/2, +W/2)`).

3. **`HBeam (H)`** (Disjoint cuttable mold faces, total chart span $S = 2W + (H - 2d_1)$):
   - `CamFace::Top` (`s in [0, W]`): $u = s \in [0, W]$, $(y, z) = (+H/2,\; -W/2 + u)$, $\mathbf{n} = (0, +1, 0)$.
   - `CamFace::Bottom` (`s in [W, 2W]`): $u = s - W \in [0, W]$, $(y, z) = (-H/2,\; +W/2 - u)$, $\mathbf{n} = (0, -1, 0)$.
   - `CamFace::Web` (`s in [2W, 2W + H_w]` where $H_w = H - 2d_1$): $u = s - 2W \in [0, H_w]$, $(y, z) = (-H_w/2 + u,\; +d_2/2)$, $\mathbf{n} = (0, 0, +1)$.
     - Note: On `HBeam`, the web cut path runs across the accessible flat web clear of inner fillets $u \in [r,\; H_w - r]$ (when $H_w > 2r$), while the `CamFace::Web` coordinate domain spans $[2W, 2W + H_w]$ so lateral kerf/lead evaluation within $[2W, 2W + H_w]$ remains well-defined!
     - Because `Top`, `Bottom`, and `Web` are **physically disjoint 3D faces** on an `HBeam`, each end of an `HBeam` produces **3 separate open `Cutoff` contours** (`Top` flange cutoff, `Bottom` flange cutoff, `Web` cutoff), whereas `Angle` (`Left -> Bottom`) and `Channel` (`Left -> Top -> Right`) each form **1 connected multi-face open `Cutoff` chain** per end (until split by `Process differentiation`)!

### 3.2 Stock Extension Margin for Open-Chain Leads & Kerf Offset
- For open cutoff contours on `Angle` and `Channel`, free-tip `LeadIn` / `LeadOut` or tangential extensions at free flange tips ($s = 0$ or $s = S$) may extend slightly past the free flange tip in air (up to `kOpenTipExtensionLimitMm = 25.0 mm` along the tangent of the first/last flat face!).
- Therefore, `evaluateCamStockSurface` / `evaluateCamSurface` on open faces (`Left`, `Bottom`, `Top`, `Right`) **allows tangential free-tip overtravel** up to `25.0 mm` past a free flange edge (extending the flat plane in air with the exact same transverse face normal $\mathbf{n}$!), while `Web` on `HBeam` clamps strictly within `[2W, 2W + H_w]` so the nozzle never collides with the inner flange wall!

### 3.3 4-Axis Miter End-Plane Envelope on Open Sections
- Exact same 4-axis miter plane equations as Wave 1A (`camSectionSupport`, `camEndBounds`, `axialEnvelopeMaxMm`), evaluated over the true outer convex hull / vertices of the open cross-section!
- Notice:
  - For `Channel` and `HBeam`, the outer convex hull vertices are `(±H/2, ±W/2)`, so `camSectionSupport` is identical to `H/2 * |ky| + W/2 * |kz|`.
  - For `Angle (L)`, the cross-section vertices are `(+H/2, -W/2)`, `(-H/2, -W/2)`, `(-H/2, +W/2)`, `(+H/2, -W/2 + d)`, `(-H/2 + d, +W/2)` — **NOT** `(+H/2, +W/2)` (which is empty air!). Compute `camSectionSupport` and `camEndBounds` over the **actual L-section polygon vertices** so `minX == 0` and `axialEnvelopeMaxMm` match `OcctTubeAnalyzer::shiftMinXToOrigin()` to `< 1e-6 mm`!

---

## 4. `CF-02` Process Differentiation (`ProcessLabelsConfig` & Contour Splitting)

Grounded directly in TubeKit `CF-02` (`12-manage.png`, `13-custom.png`, `15-differentiate.png`):

### 4.1 Persisted Configuration (`src/core/process_labels.h`)
```cpp
struct ProcessLabelsConfig {
  bool hBeamCustom = false;           // false = Recommendation, true = Custom
  double hBeamCoeffN = 2.0;           // N coefficient (Custom: d2 + N*r + 2*x)
  double hBeamExtraXMm = 6.0;         // x unilateral additional (mm)
  double hotRolledUBoundaryMm = 10.0; // Hot-rolled U (r > 0) web boundary extension (mm)
  double hotRolledUWingMm = 5.0;      // Hot-rolled U (r > 0) wing boundary extension (mm)
  double uBoundaryMm = 10.0;          // Cold/sharp U (r == 0) web boundary extension (mm)
  double uWingMm = 5.0;               // Cold/sharp U (r == 0) wing boundary extension (mm)
  double angleBoundaryMm = 5.0;       // Angle L corner boundary extension on each leg (mm)
  bool operator==(const ProcessLabelsConfig &) const = default;
};
```
- Stored on `CamProject::processLabels` (and mirrored in `DocumentController`), persisted in `.ltcp` `G3` projects with backward-compatible neutral default when absent in legacy `.ltcp` files.

### 4.2 Exact Splitting Geometry When Executing `Apply Process Differentiation`
- **Eligibility:** Active source part in Part context (`!workspace.resultContext && !workspace.busy`) whose profile is `Angle`, `Channel`, or `HBeam`. (On closed profiles or empty workspace, log a clean non-destructive notice and return `false` without mutating state).
- **Target Layer:** Thick root/corner sub-contours are assigned to `layerId(2)` (`Layer 2`, yellow by default in `defaultLayers()`), while normal thin flange/web sub-contours keep the contour's base cut layer (default `layerId(1)`).
- **Exact Sub-Contour Split Zones along Cutoff Contours:**
  1. **`Angle (L)`** (junction at $s = H$ between `Left` $[0, H]$ and `Bottom` $[H, H+W]$):
     - Let $e = \min(\text{angleBoundaryMm},\; 0.45 \min(H, W))$.
     - Splits each end cutoff chain `[0, H + W]` into:
       - Outer vertical leg `[0, H - e]` (`Layer 1`)
       - Thick L-corner zone `[H - e, H + e]` (`Layer 2` — spanning `e` before corner on `Left` and `e` after corner on `Bottom`, matching `15-differentiate.png`!)
       - Outer horizontal leg `[H + e, H + W]` (`Layer 1`)
  2. **`Channel (U)`** (junctions at $s = H$ and $s = H + W$):
     - Select `(bExt, wExt) = (r > 0) ? (hotRolledUBoundaryMm, hotRolledUWingMm) : (uBoundaryMm, uWingMm)`, clamped so zones stay strictly inside their faces (`wExt <= 0.45 * H`, `bExt <= 0.45 * W`).
     - Splits each end cutoff `[0, 2H + W]` into 5 sub-contours:
       - Left wing `[0, H - wExt]` (`Layer 1`)
       - Left corner `[H - wExt, H + bExt]` (`Layer 2`)
       - Center web `[H + bExt, H + W - bExt]` (`Layer 1`)
       - Right corner `[H + W - bExt, H + W + wExt]` (`Layer 2`)
       - Right wing `[H + W + wExt, 2H + W]` (`Layer 1`)
  3. **`HBeam (H)`** (root T-junctions centered at $z = 0$, i.e. $u = W/2$ on `Top` `[0, W]` and `Bottom` `[W, 2W]`):
     - Total thick root zone width $w_{\text{root}}$ on each flange (`12-manage.png` & `13-custom.png`):
       - If `!hBeamCustom` (`Recommendation`):
         $$w_{\text{root}} = \begin{cases} 2 d_2 & \text{if } r \ge 0.5 d_2 \\ d_2 + r & \text{if } r < 0.5 d_2 \end{cases}$$
       - If `hBeamCustom` (`Custom`):
         $$w_{\text{root}} = d_2 + N \cdot r + 2 x$$
     - Clamped to $w_{\text{root}} \le 0.85 W$. Half-width $h_{\text{root}} = 0.5 w_{\text{root}}$.
     - Splits each flange cutoff (`Top` and `Bottom`) into 3 open sub-contours:
       - Left flange wing `[0, W/2 - h_root]` (`Layer 1`)
       - Thick web-root zone `[W/2 - h_root, W/2 + h_root]` (`Layer 2`)
       - Right flange wing `[W/2 + h_root, W]` (`Layer 1`)
     - `Web` cutoff remains on `Layer 1`.
- **Idempotency, Revision & Undo:**
  - Applying `Process differentiation` increments `topologyEpoch` / `geometryRevision` cleanly, marks dependent unlocked/locked Results `Stale` (same safety law as Part/Layer topology mutations), is idempotent if re-applied with identical `ProcessLabelsConfig` (rebuilds from canonical unsplit end geometry rather than recursively chopping corners!), and registers an atomic Undo snapshot so `Undo` restores the exact pre-differentiation contours & layers (`CF-02` step 18)!

---

## 5. STEP Recognition (`isProfileSteel = true`) & Open-Chain Craft

1. **STEP Analyzer (`OcctOpenProfileRecognition.h/.cpp` + `OcctTubeAnalyzer.cpp`):**
   - **Strict Mode Gate:**
     - When `ImportOptions::isProfileSteel == false`: keep Wave 1A `recognizeOcctClosedSection` ONLY; open `L / U / H` shapes **MUST** fail closed (`"Open section requires Profile / section steel option"`).
     - When `ImportOptions::isProfileSteel == true`: run `recognizeOcctOpenProfile` (rejecting closed hollow tubes with `"Closed tube requires turning off Profile / section steel"` and rejecting solid rectangular bars!).
   - **Cross-Sectional Topology Recognition (Multi-Station Slice `{0.47, 0.23, 0.79} * L`):**
     - Slice the normalized shape perpendicular to `+X` (avoiding interior holes via multi-station fallback) to obtain a single closed 2D material polygon of the steel wall.
     - Classify by outer bounding box `(W, H)`, symmetry, wall thickness(es), concave inner fillets `r`, and material area $A$:
       - **`Angle (L)`:** Asymmetric L-polygon touching 2 adjacent bounding-box sides (`z = -W/2`, `y = -H/2`) of full lengths `H` and `W`, uniform leg thickness `d`, inner fillet `r >= 0` (canonicalize axial roll around `+X` by $90^\circ$ multiples + optional flip if needed so the two full outer faces lie on `z = -W/2` and `y = -H/2`!).
       - **`Channel (U)`:** Single-axis symmetric U-polygon touching 3 bounding-box sides (`z = -W/2`, `y = +H/2`, `z = +W/2`), uniform thickness `d`, 2 symmetric inner fillets `r >= 0` (canonicalize roll around `+X` so the outer web lies on `y = +H/2`!).
       - **`HBeam (H)`:** Doubly-symmetric I/H-polygon touching 2 opposite parallel bounding-box sides (`y = ±H/2` of full width `W`) connected by central web of thickness `d2` along `z in [-d2/2, +d2/2]`, flange thickness `d1`, 4 symmetric inner fillets `r >= 0` (canonicalize roll around `+X` by $90^\circ$ so flanges lie at `y = ±H/2`!).
   - Supports `Auto`, `X`, `Y`, `Z`, and `Manual` (`<` / `>`) axis selection identically to Wave 1A.

2. **Open-Chain Basic Craft (`CamCraft` on `closed == false` Cutoffs):**
   - **Start:** On open contours (`!path.closed`), start point defaults to $s_{\text{arc}} = 0$ (or reverses the open chain when `Reverse` / `Far` start priority is requested); `rotateStart` is NOT used on open chains because open chains have distinct start/end tips!
   - **Compensation (Kerf Offset):** Shifts the open chain toward the **axial scrap side** (`x < x_left` at `CutoffEnd::Start`, `x > x_right` at `CutoffEnd::End` for `Automatic` / `Outward`; opposite for `Inward`), preserving sharp corner miter joins across `Left -> Bottom` (`Angle`) and `Left -> Top -> Right` (`Channel`) within each face's `CamFace` interval!
   - **Leads (`LeadIn` / `LeadOut`):** Attaches `LeadIn` at the open chain's start node and `LeadOut` at the open chain's end node on the scrap / free-tip side (staying within the flat face or allowed `25 mm` free-tip air extension; on `HBeam` `Web`, angled into axial scrap `±X` so it stays strictly inside `[2W, 2W + H_w]`!).
   - **Microjoint:** Inserts exact `MicrojointGap` breaks along interior arc-length positions of the open chain without disturbing endpoints.

---

## 6. Verification & Acceptance Criteria

1. **All Automated Suites Green:**
   - `windows-cam` CTest (all existing `760` entries + new Wave 1B unit/UI/integration tests) -> `0` failures.
   - `windows-core` headless CTest (`USE_OCCT=OFF`, `BUILD_UI=OFF`) -> `0` failures.
   - Python tools unittest (`PYTHONUTF8=1`) -> `100% PASS`.
   - Selected UI baselines (`node docs/skills/inspire/scripts/inspire.mjs verify --project .`) -> `15/15 PASS`.
2. **Side-by-Side Binary `laser-tube-cam-ui-r53.exe` & Desktop QA:**
   - Register `'r53'` in `tools/qt_desktop.py` + `tools/tests/test_qt_desktop.py`.
   - Verify `r51.exe`, `pc-r01.exe`, and `r52.exe` SHA-256 hashes remain 100% unchanged.
   - Capture & open real `r53` desktop PNGs under `debug_output/wave1b-r53/` covering:
     1) `ProfileSteelDialog` (`Angle`, `Channel`, `HBeam` + miter angles + invalid dimension guard)
     2) Created 3D `Angle`, `Channel`, `HBeam` parts in `MainWindow`
     3) `ImportDialog` with `Profile / section steel` checked importing STEP `Angle / U / H` + `Manual` axis cycle
     4) `Manage process labels` dialog (`Recommendation` vs `Custom`) + `Apply process differentiation` splitting `Layer 2` corner/root zones on `Angle` / `Channel` / `HBeam` + `Undo`
     5) Mixed `L + U + H` `Craft -> Nest -> G3 Save/Open -> G4 Export` chain with `evaluateCamJob` confirming **`normalXMax == 0`**.
   - Close all agent-launched processes cleanly (`0` leftover `r53` or test processes; user `TubeKit.exe` untouched).
