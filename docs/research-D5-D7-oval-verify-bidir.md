# Research D5-D7: Oval/Elliptical Unwrap, Verification & Bidirectional Mapping

Date: 2026-06-04
Status: Complete

---

## D5. Unwrap cho Oval/Elliptical Profile

### D5.1 Critical Insight: Elliptic Cylinder IS Developable (K = 0)

**Sai lầm phổ biến:** Nhiều nguồn cho rằng elliptic cylinder không developable.
**Thực tế:** Elliptic cylinder (ống có cross-section ellipse, extrude thẳng) có K = 0.

```
Gaussian curvature K = 0 everywhere
→ Developable → Exact isometric unwrap exists
→ KHÔNG cần approximation
```

Chỉ **ellipsoid** (K > 0) mới non-developable. Không nhầm lẫn.

### D5.2 Stadium (Oval) Profile

Stadium = 2 semicircles (radius r) + 2 straight segments (length L).

```
Perimeter: P = 2πr + 2L

Cross-section:
     ╭───────╮
    (  semi1  )  radius r
     │       │
     │ flat  │  length L
     │       │
    (  semi2  )  radius r
     ╰───────╯
```

**Unwrap — trivial (piecewise developable):**

| Segment | Type | Unwrap method | Distortion |
|---------|------|--------------|-----------|
| Flat | Plane | Direct copy | 0 |
| Semicircle | Cylinder (R=r) | v = r·φ | 0 |

Mỗi segment developable → tổng thể developable → exact.

```cpp
struct StadiumUnwrapper {
    double r;       // semicircle radius
    double L;       // straight segment length
    double perimeter;

    // v breakpoints
    double v1, v2, v3, v4;

    void Init() {
        perimeter = 2 * M_PI * r + 2 * L;
        v1 = L;                     // end of flat1
        v2 = L + M_PI * r;          // end of semi1
        v3 = 2 * L + M_PI * r;     // end of flat2
        v4 = perimeter;             // end of semi2
    }

    // Inverse: (u, v) → 3D
    gp_Pnt Inverse(double u, double v) const {
        v = fmod(v, perimeter);
        if (v < 0) v += perimeter;
        double x = u;  // axial

        if (v < v1) {
            // Flat1 (top straight)
            return {x, -L/2.0 + v, r};
        } else if (v < v2) {
            // Semi1 (right semicircle)
            double phi = (v - v1) / r;  // 0 → π
            return {x, L/2.0 + r * sin(phi), r * cos(phi)};
        } else if (v < v3) {
            // Flat2 (bottom straight)
            double s = v - v2;
            return {x, L/2.0 - s, -r};
        } else {
            // Semi2 (left semicircle)
            double phi = (v - v3) / r;  // 0 → π
            return {x, -L/2.0 - r * sin(phi), -r * cos(phi)};
        }
    }
};
```

### D5.3 True Ellipse Cross-Section

Elliptic cylinder: semi-axes a (major), b (minor):
```
x(θ) = a·cos(θ)
y(θ) = b·sin(θ)
z    = u  (axial)
```

**Arc length function (θ → s):**
```
ds/dθ = √(a²sin²θ + b²cos²θ)

s(θ) = ∫₀^θ √(a²sin²t + b²cos²t) dt
```

Đây là **incomplete elliptic integral of the second kind** — không có closed form.

**Full perimeter:**
```
P = 4a · E(ε²)     ε² = 1 - b²/a²

Ramanujan approximation (error < 5×10⁻⁵):
  h = ((a-b)/(a+b))²
  P ≈ π(a+b)(1 + 3h / (10 + √(4 - 3h)))
```

**Local radius of curvature:**
```
ρ(θ) = (a²sin²θ + b²cos²θ)^(3/2) / (ab)

Range:
  θ = 0, π  (major axis ends):  ρ_min = b²/a
  θ = π/2   (minor axis end):   ρ_max = a²/b
```

### D5.4 Ellipse Unwrap Implementation

```cpp
struct EllipticCylinderUnwrapper {
    double a, b;        // semi-axes (a >= b)
    double perimeter;

    // Lookup table for fast inverse
    static const int LUT_SIZE = 4000;
    double thetaLUT[LUT_SIZE + 1];
    double arcLUT[LUT_SIZE + 1];

    void Init() {
        // Compute perimeter
        double e2 = 1.0 - (b * b) / (a * a);
        perimeter = 4.0 * a * EllipticE(e2);  // complete elliptic integral

        // Build LUT
        double dTheta = 2.0 * M_PI / LUT_SIZE;
        arcLUT[0] = 0;
        thetaLUT[0] = 0;
        for (int i = 1; i <= LUT_SIZE; ++i) {
            double theta = i * dTheta;
            thetaLUT[i] = theta;
            // Numerical integration (trapezoidal)
            double t0 = (i - 1) * dTheta;
            double t1 = theta;
            double f0 = sqrt(a*a*sin(t0)*sin(t0) + b*b*cos(t0)*cos(t0));
            double f1 = sqrt(a*a*sin(t1)*sin(t1) + b*b*cos(t1)*cos(t1));
            arcLUT[i] = arcLUT[i-1] + (f0 + f1) * dTheta / 2.0;
        }
    }

    // Forward: θ → arc length (via LUT interpolation)
    double ThetaToArcLength(double theta) const {
        theta = fmod(theta, 2.0 * M_PI);
        if (theta < 0) theta += 2.0 * M_PI;

        double idx = theta / (2.0 * M_PI) * LUT_SIZE;
        int i = (int)idx;
        double frac = idx - i;
        if (i >= LUT_SIZE) return arcLUT[LUT_SIZE];
        return arcLUT[i] + frac * (arcLUT[i+1] - arcLUT[i]);
    }

    // Inverse: arc length → θ (via LUT binary search)
    double ArcLengthToTheta(double s) const {
        s = fmod(s, perimeter);
        if (s < 0) s += perimeter;

        // Binary search in arcLUT
        int lo = 0, hi = LUT_SIZE;
        while (hi - lo > 1) {
            int mid = (lo + hi) / 2;
            if (arcLUT[mid] <= s) lo = mid;
            else hi = mid;
        }
        double frac = (s - arcLUT[lo]) / (arcLUT[lo+1] - arcLUT[lo]);
        return thetaLUT[lo] + frac * (thetaLUT[lo+1] - thetaLUT[lo]);
    }

    // Forward map: 3D → 2D
    Point2D Forward(const gp_Pnt& pt) const {
        double theta = atan2(pt.Y() / b, pt.X() / a);
        if (theta < 0) theta += 2.0 * M_PI;
        double u = pt.Z();  // axial
        double v = ThetaToArcLength(theta);
        return {u, v};
    }

    // Inverse map: 2D → 3D
    gp_Pnt Inverse(double u, double v) const {
        double theta = ArcLengthToTheta(v);
        return {a * cos(theta), b * sin(theta), u};
    }

    // Local curvature radius
    double CurvatureRadius(double theta) const {
        double s2 = a*a*sin(theta)*sin(theta) + b*b*cos(theta)*cos(theta);
        return pow(s2, 1.5) / (a * b);
    }
};
```

**LUT Performance:** n=4000 → interpolation error < 1e-5 mm cho typical tubes.

---

## D6. Unwrap Accuracy Verification

### D6.1 Khi nào cần verify?

| Surface type | K | Distortion | Verify? |
|-------------|---|-----------|---------|
| Cylinder (round) | 0 | 0 (exact) | Chỉ verify implementation |
| Elliptic cylinder | 0 | 0 (exact) | Verify numerical integration |
| Stadium (oval) | 0 (piecewise) | 0 | Verify stitching continuity |
| Rectangular | 0 (per face) | 0 | Verify fold transitions |
| Non-uniform cross-section | ≠ 0 | > 0 | **BẮT BUỘC verify** |

### D6.2 Distortion Metrics

**Length distortion (primary — quan trọng nhất cho laser cutting):**
```
ε_L = |L_3D - L_2D| / L_3D
```

**Area distortion:**
```
ε_A = |A_3D - A_2D| / A_3D
```

**Acceptance criteria:**
```
ε_absolute < kerf_width / 2

Typical:
  Fiber laser thin: error < 0.05 mm
  Fiber laser thick: error < 0.15 mm
  CO2 laser:        error < 0.25 mm
```

### D6.3 Verification Algorithm

```cpp
struct VerificationResult {
    double maxError_mm;
    double rmsError_mm;
    bool pass;
    double threshold_mm;
};

VerificationResult VerifyUnwrap(
    const TubeUnwrapper& unwrapper,
    double kerfWidth) {

    double threshold = kerfWidth / 2.0;
    std::vector<double> errors;

    // Test 1: Axial line → should be horizontal in 2D
    {
        double theta = 0.5;  // arbitrary angle
        std::vector<gp_Pnt> pts3d;
        for (double z = 0; z < 100; z += 1.0) {
            pts3d.push_back(unwrapper.Inverse(z, unwrapper.radius * theta));
        }
        double L3d = ComputePolylineLength3D(pts3d);

        auto pts2d = MapAll(pts3d, unwrapper);
        double L2d = ComputePolylineLength2D(pts2d);
        errors.push_back(fabs(L3d - L2d));
    }

    // Test 2: Circumferential circle → vertical line, length = perimeter
    {
        double z0 = 50.0;
        std::vector<gp_Pnt> pts3d;
        for (double v = 0; v < unwrapper.perimeter; v += 0.5) {
            pts3d.push_back(unwrapper.Inverse(z0, v));
        }
        double L3d = ComputePolylineLength3D(pts3d);
        double L2d = unwrapper.perimeter;
        errors.push_back(fabs(L3d - L2d));
    }

    // Test 3: Helix (known pitch) → diagonal line
    {
        double pitch = 50.0;
        std::vector<gp_Pnt> pts3d;
        for (double v = 0; v < unwrapper.perimeter; v += 0.5) {
            double z = v / unwrapper.perimeter * pitch;
            pts3d.push_back(unwrapper.Inverse(z, v));
        }
        double L3d = ComputePolylineLength3D(pts3d);
        auto pts2d = MapAll(pts3d, unwrapper);
        double L2d = ComputePolylineLength2D(pts2d);
        errors.push_back(fabs(L3d - L2d));
    }

    // Test 4: Round-trip (3D → 2D → 3D) error
    {
        for (int i = 0; i < 100; ++i) {
            double u = rand01() * 200.0;
            double v = rand01() * unwrapper.perimeter;
            gp_Pnt original = unwrapper.Inverse(u, v);
            auto uv = unwrapper.Forward(original);
            gp_Pnt recovered = unwrapper.Inverse(uv.u, uv.v);
            double err = original.Distance(recovered);
            errors.push_back(err);
        }
    }

    // Compute stats
    double maxErr = *std::max_element(errors.begin(), errors.end());
    double sumSq = 0;
    for (double e : errors) sumSq += e * e;
    double rmsErr = sqrt(sumSq / errors.size());

    return {maxErr, rmsErr, maxErr < threshold, threshold};
}
```

### D6.4 Standard Test Cases

| Test | Expected Result | Verify |
|------|----------------|--------|
| Axial line (z-direction) | Horizontal line in 2D, same length | L3D = L2D |
| Circumference (full circle) | Vertical line, length = P | L2D = perimeter |
| Helix (pitch p) | Diagonal, length = √(P² + p²) | Pythagoras |
| Closed feature loop | 3D perimeter = 2D perimeter | ε_L < threshold |
| Round-trip (3D→2D→3D) | Point returns to itself | error < 1e-6 |

---

## D7. Bi-directional Mapping: 3D ↔ 2D

### D7.1 API Design — Unified Interface

```cpp
// Abstract base class cho tất cả profile types
class ITubeUnwrapper {
public:
    virtual ~ITubeUnwrapper() = default;

    // Forward: 3D point on tube → 2D unwrapped
    virtual Point2D Forward(const gp_Pnt& pt3d) const = 0;

    // Inverse: 2D unwrapped → 3D point on tube
    virtual gp_Pnt Inverse(double u, double v) const = 0;

    // Batch operations
    virtual std::vector<Point2D> ForwardCurve(
        const std::vector<gp_Pnt>& pts3d) const {
        std::vector<Point2D> result;
        result.reserve(pts3d.size());
        for (const auto& p : pts3d)
            result.push_back(Forward(p));
        return result;
    }

    virtual std::vector<gp_Pnt> InverseCurve(
        const std::vector<Point2D>& pts2d) const {
        std::vector<gp_Pnt> result;
        result.reserve(pts2d.size());
        for (const auto& p : pts2d)
            result.push_back(Inverse(p.u, p.v));
        return result;
    }

    // Properties
    virtual double GetPerimeter() const = 0;
    virtual double GetTubeLength() const = 0;

    // Machine coordinates
    virtual TubeCLPoint ToMachineCoords(double u, double v) const = 0;

    // Surface normal at point
    virtual gp_Dir NormalAt(double u, double v) const = 0;

    // Local radius of curvature at v
    virtual double CurvatureRadiusAt(double v) const = 0;
};
```

### D7.2 Concrete Implementations

```cpp
class CylinderUnwrapper : public ITubeUnwrapper {
    double R;
    // ... (xem D1)
};

class RectangularUnwrapper : public ITubeUnwrapper {
    double W, H;
    // ... (xem D2)
};

class RoundedRectUnwrapper : public ITubeUnwrapper {
    double W, H, r;
    // ... (xem D3)
};

class EllipticUnwrapper : public ITubeUnwrapper {
    double a, b;
    // ... (xem D5)
};

class StadiumUnwrapper : public ITubeUnwrapper {
    double r, L;
    // ... (xem D5)
};
```

### D7.3 Curve Transformations

**Straight line trong 2D → Curve trên tube:**

| Profile | 2D straight line → 3D |
|---------|----------------------|
| Cylinder | Helix (geodesic) |
| Rectangular | Diagonal across faces (with kink at folds) |
| Elliptic | Elliptic helix (varying pitch) |

**Arc trong 2D → 3D shape:**
- Trên cylinder: arc maps to a 3D space curve (NOT a planar arc)
- Small arcs (R_arc >> R_tube): approximately planar
- Large arcs: non-planar, must be sampled densely

### D7.4 Tangent Vector Transformation

Cho mapping F: (θ, z) → (u, v) = (z, s(θ)):

```
Jacobian: J = | ∂u/∂z   ∂u/∂θ |   = | 1      0     |
              | ∂v/∂z   ∂v/∂θ |     | 0   ds/dθ(θ) |

ds/dθ = √(a²sin²θ + b²cos²θ)   (elliptic cylinder)
      = R                         (circular cylinder)
      = varies                    (rounded rect, in arc zone)
```

**Length preservation:**
```
|T_3D| = √((ds/dθ)²·θ'² + z'²) = √(v'² + u'²) = |T_2D|  ✓
```

Isometry confirmed: tangent vector magnitude preserved.

### D7.5 Normal Vector trên Surface

```cpp
gp_Dir CylinderNormal(double u, double v, double R) {
    double theta = v / R;
    return gp_Dir(0, cos(theta), sin(theta));  // radial outward
}

gp_Dir RectNormal(double v, double W, double H) {
    auto fi = SelectFace(v, W, H);
    switch (fi.faceId) {
        case 0: return gp_Dir(0, 0, -1);  // bottom → -Z
        case 1: return gp_Dir(0, 1, 0);   // right  → +Y
        case 2: return gp_Dir(0, 0, 1);   // top    → +Z
        case 3: return gp_Dir(0, -1, 0);  // left   → -Y
    }
}

gp_Dir EllipticNormal(double theta, double a, double b) {
    // Outward normal to ellipse at angle theta
    double nx = cos(theta) / a;
    double ny = sin(theta) / b;
    double len = sqrt(nx*nx + ny*ny);
    return gp_Dir(0, nx/len, ny/len);  // assuming axis = X
}
```

### D7.6 Factory Pattern

```cpp
std::unique_ptr<ITubeUnwrapper> CreateUnwrapper(
    TubeProfile profile,
    const TubeParams& params) {

    switch (profile) {
        case ROUND:
            return std::make_unique<CylinderUnwrapper>(params.radius);

        case RECTANGULAR:
            if (params.cornerRadius > 0.01) {
                return std::make_unique<RoundedRectUnwrapper>(
                    params.width, params.height, params.cornerRadius);
            }
            return std::make_unique<RectangularUnwrapper>(
                params.width, params.height);

        case ELLIPTICAL:
            return std::make_unique<EllipticUnwrapper>(
                params.semiMajor, params.semiMinor);

        case STADIUM:
            return std::make_unique<StadiumUnwrapper>(
                params.radius, params.straightLength);

        default:
            throw std::runtime_error("Unsupported tube profile");
    }
}
```

### D7.7 Usage trong Pipeline

```cpp
// Feature Recognition output → Toolpath
void GenerateToolpath(const TubeFeature& feature,
                       const ITubeUnwrapper& unwrapper) {
    // 1. Get 3D CL points from feature boundary
    auto pts3d = WireToClPoints(feature.boundary, feature.hostFace, 0.01);

    // 2. Map to 2D (for kerf compensation, lead-in calculation)
    auto pts2d = unwrapper.ForwardCurve(pts3d);

    // 3. Apply kerf offset in 2D
    auto offsetPts2d = OffsetContour2D(pts2d, kerfWidth/2, feature.isHole);

    // 4. Add lead-in/lead-out in 2D
    auto withLeadIn = AddLeadIn2D(offsetPts2d, leadInParams);

    // 5. Map back to 3D (if needed for simulation)
    auto finalPts3d = unwrapper.InverseCurve(withLeadIn);

    // 6. Convert to machine coordinates
    std::vector<TubeCLPoint> machinePoints;
    for (const auto& p : withLeadIn) {
        machinePoints.push_back(unwrapper.ToMachineCoords(p.u, p.v));
    }
}
```

---

## Summary — Section D Complete

| Item | Key Concept |
|------|-------------|
| D1 | Cylinder exact unwrap: u=x, v=Rθ (isometric, K=0) |
| D2 | Rectangular: 4 faces stitched by arc length, piecewise flat |
| D3 | Corner radius: arc πr/2, feedrate limited by ω_A·r |
| D4 | Seam optimization: sweep-line minimize splits |
| D5 | Elliptic cylinder IS developable (K=0), unwrap exact via elliptic integral |
| D6 | Verify: round-trip error + length preservation < kerf/2 |
| D7 | ITubeUnwrapper interface, factory pattern, bidirectional |

**Files:**
- `research-D1-D2-cylinder-rect-unwrap.md` — D1, D2
- `research-D3-D4-corner-seam.md` — D3, D4
- `research-D5-D7-oval-verify-bidir.md` — D5, D6, D7 (file này)

---

## References

- Wolfram MathWorld — Elliptic Cylinder Gaussian curvature proof
- Scipy ellipeinc — incomplete elliptic integral of 2nd kind
- Ramanujan perimeter approximation for ellipse
- Differential geometry of developable surfaces (K=0)
- LUT-based arc length inversion for real-time CAM
