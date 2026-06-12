# Research F4-F8: Advanced Intersections, OCCT & Discretization

Date: 2026-06-04
Status: Complete

---

## F4. Cylinder vs Rectangular Tube Intersection

### F4.1 Bản chất: Piecewise Intersection

Round branch pipe giao rectangular main tube → intersection **KHÔNG phải 1 curve mượt**:

| Vùng trên rect tube | Surface type | Intersection với cylinder |
|---------------------|-------------|--------------------------|
| Flat face | Plane | Ellipse (arc) |
| Corner fillet | Cylinder nhỏ (radius r_c) | Cylinder-cylinder curve |
| Transition | C0 junction | Stitch point |

→ Kết quả = 4 ellipse arcs + 4 cylinder-cylinder arcs (nếu có corner radius).

### F4.2 Flat Face Segment — Ellipse Formula

Branch cylinder (radius r_b, axis **û**) giao flat face (plane **n̂·x = d**):

```
Point trên branch: P(θ, t) = c + t·û + r_b·(cosθ·e1 + sinθ·e2)

Substitute vào plane equation:
n̂·P = d

Solve cho t(θ):
t(θ) = [d - n̂·c - r_b·(cosθ·(n̂·e1) + sinθ·(n̂·e2))] / (n̂·û)
```

Kết quả: ellipse arc (chỉ phần nằm trong face boundary).

### F4.3 Corner Fillet Segment

Fillet = cylinder nhỏ (radius r_c) → 2 cylinders giao nhau:

```
Branch: (x - cx_b)² + (z - cz_b)² = r_b²
Fillet: (x - cx_f)² + (z - cz_f)² = r_c²

→ A·cosθ + B·sinθ = C (linear combination)
→ θ = atan2(B,A) ± arccos(C/√(A²+B²))
```

### F4.4 OCCT Approach (Recommended cho Rect Tube)

OCCT xử lý tự động mọi geometry phức tạp:

```cpp
#include <BRepAlgoAPI_Section.hxx>
#include <ShapeAnalysis_FreeBounds.hxx>

TopoDS_Wire ComputeRectTubeIntersection(
    const TopoDS_Shape& rectTube,
    const TopoDS_Shape& branchCylinder) {

    BRepAlgoAPI_Section section(rectTube, branchCylinder);
    section.ComputePCurveOn1(Standard_True);
    section.Approximation(Standard_True);  // → B-spline edges
    section.Build();

    if (!section.IsDone()) return TopoDS_Wire();

    // Collect edges
    Handle(TopTools_HSequenceOfShape) edges = new TopTools_HSequenceOfShape;
    for (TopExp_Explorer ex(section.Shape(), TopAbs_EDGE);
         ex.More(); ex.Next()) {
        edges->Append(ex.Current());
    }

    // Stitch thành wire
    Handle(TopTools_HSequenceOfShape) wires;
    ShapeAnalysis_FreeBounds::ConnectEdgesToWires(
        edges, /*tol=*/ 0.001, Standard_False, wires);

    if (wires->Length() > 0) {
        return TopoDS::Wire(wires->Value(1));
    }
    return TopoDS_Wire();
}
```

### F4.5 Khi nào dùng OCCT vs Analytical

| Condition | Analytical | OCCT |
|-----------|-----------|------|
| Round-on-round (any angle) | ✓ Preferred | OK |
| Round-on-flat (single face) | ✓ Ellipse | OK |
| Round-on-rect WITH corners | Phức tạp (8 segments) | **✓ Preferred** |
| Non-standard profiles | Không | **✓ Only option** |

---

## F5. Multiple Branch Intersections trên cùng 1 ống

### F5.1 Per-Branch Computation

Mỗi branch tính riêng → list of TopoDS_Wire:

```cpp
struct BranchIntersection {
    int branchId;
    TopoDS_Wire curve;
    double axialPosition;     // centroid X trên main tube
    double angularSpan;       // degrees chiếm trên chu vi
};

std::vector<BranchIntersection> ComputeAllBranches(
    const TopoDS_Shape& mainTube,
    const std::vector<TopoDS_Shape>& branches) {

    std::vector<BranchIntersection> results;

    for (int i = 0; i < branches.size(); ++i) {
        BRepAlgoAPI_Section section(mainTube, branches[i]);
        section.ComputePCurveOn1(Standard_True);
        section.Approximation(Standard_True);
        section.Build();

        if (!section.IsDone()) continue;

        auto wire = StitchEdges(section.Shape());
        if (wire.IsNull()) continue;

        BranchIntersection bi;
        bi.branchId = i;
        bi.curve = wire;
        bi.axialPosition = ComputeCentroidX(wire);
        bi.angularSpan = ComputeAngularSpan(wire, mainTubeRadius);
        results.push_back(bi);
    }

    return results;
}
```

### F5.2 Overlap Detection

```cpp
#include <BRepExtrema_DistShapeShape.hxx>

struct ProximityResult {
    int branch1, branch2;
    double minDistance;
    bool overlaps;
};

std::vector<ProximityResult> CheckProximity(
    const std::vector<BranchIntersection>& branches,
    double minClearance = 5.0) {  // mm

    std::vector<ProximityResult> results;

    for (int i = 0; i < branches.size(); ++i) {
        for (int j = i + 1; j < branches.size(); ++j) {
            BRepExtrema_DistShapeShape dist(
                branches[i].curve, branches[j].curve);
            dist.Perform();

            ProximityResult pr;
            pr.branch1 = i;
            pr.branch2 = j;
            pr.minDistance = dist.Value();
            pr.overlaps = (pr.minDistance < minClearance);
            results.push_back(pr);
        }
    }
    return results;
}
```

### F5.3 Cut Ordering cho Multiple Branches

```cpp
std::vector<int> OrderBranchCuts(
    std::vector<BranchIntersection>& branches) {

    // Sort by axial position (cut from one end to other)
    std::sort(branches.begin(), branches.end(),
        [](const BranchIntersection& a, const BranchIntersection& b) {
            return a.axialPosition < b.axialPosition;
        });

    std::vector<int> order;
    for (const auto& b : branches) {
        order.push_back(b.branchId);
    }
    return order;
}
```

---

## F6. Offset Intersection (Branch lệch tâm)

### F6.1 Setup

Branch tube KHÔNG centered trên main tube axis — offset distance e:

```
Main tube:   y² + z² = R²  (axis X)
Branch tube: center tại (e, y₀, z₀), axis Y, radius r
```

### F6.2 Analytical Formula

```
Point trên branch: (e + r·cosθ, t, z₀ + r·sinθ)

Substitute y² + z² = R²:
(e + r·cosθ)² + (z₀ + r·sinθ)² = R²?

→ Sai! y = e + r·cosθ trên branch, nhưng main tube check y²+z² = R²
→ Thực ra branch nằm trong mặt phẳng khác, cần setup lại.
```

**Correct setup (branch axis = Y, offset in X):**
```
Main tube:   x² + z² = R²  (axis Y)
Branch tube: center tại (e, 0, z₀), axis = (0, 1, 0), radius r

Point trên branch surface:
x = e + r·cosθ
z = z₀ + r·sinθ
y = t

Substitute vào main tube:
(e + r·cosθ)² + (z₀ + r·sinθ)² = R²

Expand:
e² + 2e·r·cosθ + r²cos²θ + z₀² + 2z₀·r·sinθ + r²sin²θ = R²

e² + z₀² + r² + 2r·(e·cosθ + z₀·sinθ) = R²

→ e·cosθ + z₀·sinθ = (R² - e² - z₀² - r²) / (2r) = C
```

Form: A·cosθ + B·sinθ = C, with A=e, B=z₀:

```
amplitude = √(e² + z₀²)
θ_base = atan2(z₀, e)
θ = θ_base ± arccos(C / amplitude)
```

### F6.3 Validity Condition

```
|C / amplitude| ≤ 1

Equivalently: |R² - e² - z₀² - r²| ≤ 2r·√(e² + z₀²)
```

| |C/amplitude| | Meaning |
|---------------|---------|
| < 1 | Full intersection (curve exists) |
| = 1 | Tangent (single contact line) |
| > 1 | No intersection (branch too far from main) |

### F6.4 Partial Intersection

Khi e + r > R nhưng |e - r| < R: branch chỉ giao 1 phần → angular range restricted:

```cpp
double ComputeEccentricIntersection(
    double R, double r, double e, double z0,
    double& thetaStart, double& thetaEnd) {

    double C = (R*R - e*e - z0*z0 - r*r) / (2.0 * r);
    double amplitude = sqrt(e*e + z0*z0);

    if (fabs(C) > amplitude) {
        return -1.0;  // no intersection
    }

    double thetaBase = atan2(z0, e);
    double delta = acos(std::clamp(C / amplitude, -1.0, 1.0));

    thetaStart = thetaBase - delta;
    thetaEnd = thetaBase + delta;

    return 2.0 * delta;  // angular span of intersection
}
```

### F6.5 Effect of Offset

| Offset e | Curve shape |
|----------|-------------|
| e = 0 | Symmetric saddle (standard F1) |
| 0 < e < R-r | Asymmetric saddle, one lobe tighter |
| e = R-r | Tangent at one point |
| e > R-r | Partial intersection only |
| e > R+r | No intersection |

---

## F7. Numerical vs Analytical — Decision Matrix

### F7.1 When to Use What

| Geometry | Analytical | OCCT |
|----------|-----------|------|
| Round-on-round 90° | ✓ (F1, exact, <1ms) | Overkill |
| Round-on-round oblique | ✓ (F2, exact, <1ms) | OK |
| Miter cut (plane) | ✓ (F3, exact, <1ms) | OK |
| Round-on-rect (no fillets) | ✓ (piecewise ellipse) | Preferred |
| Round-on-rect WITH fillets | Hard (8 segments) | **✓ Use OCCT** |
| Offset/eccentric | ✓ (F6) | OK |
| Non-circular profiles | No | **✓ Only OCCT** |
| B-spline surfaces | No | **✓ Only OCCT** |
| Complex assemblies | No | **✓ Only OCCT** |

### F7.2 Performance

| Method | Time per joint | Accuracy |
|--------|---------------|----------|
| Analytical | < 1 ms | Exact (machine precision) |
| OCCT BRepAlgoAPI_Section | 20–200 ms | Model tolerance (~0.001mm) |
| OCCT + Approximation=True | 50–500 ms | B-spline fit |

### F7.3 Hybrid Strategy (Recommended)

```cpp
enum IntersectionMethod { ANALYTICAL, OCCT_NUMERICAL };

IntersectionMethod SelectMethod(
    TubeProfile mainProfile,
    TubeProfile branchProfile,
    bool hasCornerRadius) {

    if (mainProfile == ROUND && branchProfile == ROUND) {
        return ANALYTICAL;  // F1/F2/F6 — always analytical
    }
    if (mainProfile == RECTANGULAR && !hasCornerRadius) {
        return ANALYTICAL;  // piecewise ellipse per face
    }
    return OCCT_NUMERICAL;  // all other cases
}
```

### F7.4 OCCT Tolerance Tuning

```cpp
BRepAlgoAPI_Section section(mainShape, branchShape);
section.SetFuzzyValue(1e-4);        // model tolerance (mm)
section.ComputePCurveOn1(true);     // PCurve cho unwrap
section.Approximation(true);        // result → B-spline
section.Build();
```

---

## F8. Intersection Curve Discretization

### F8.1 Chord Error Fundamentals

Cho curve có local radius of curvature ρ, chord step Δs:
```
Chord error: δ ≈ Δs² / (8ρ)

Giải cho Δs:
Δs_max = √(8 · ρ · δ_max)
```

Laser cutting tolerance: δ_max = 0.005–0.01 mm.

### F8.2 Curvature of Intersection Curve

Cho F1 (90° T-joint), approximate curvature:
```
κ(θ) ≈ R / (R² - r²·sin²θ)     (simplified)

At saddle peak (θ = π/2):  κ_max → high curvature → more points
At midpoint (θ = 0):       κ_min → low curvature → fewer points
```

### F8.3 OCCT: GCPnts_QuasiUniformDeflection

```cpp
#include <GCPnts_QuasiUniformDeflection.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <BRepTools_WireExplorer.hxx>

std::vector<gp_Pnt> DiscretizeWire(
    const TopoDS_Wire& wire,
    const TopoDS_Face& face,
    double chordTolerance = 0.005) {

    std::vector<gp_Pnt> points;

    BRepTools_WireExplorer explorer(wire, face);
    for (; explorer.More(); explorer.Next()) {
        TopoDS_Edge edge = explorer.Current();
        if (BRep_Tool::Degenerated(edge)) continue;

        BRepAdaptor_Curve adaptor(edge);
        GCPnts_QuasiUniformDeflection sampler(adaptor, chordTolerance);

        if (!sampler.IsDone()) continue;

        bool reversed = (edge.Orientation() == TopAbs_REVERSED);
        int n = sampler.NbPoints();

        if (reversed) {
            for (int i = n; i >= 1; --i) {
                gp_Pnt pt = sampler.Value(i);
                if (points.empty() || pt.Distance(points.back()) > 1e-6)
                    points.push_back(pt);
            }
        } else {
            for (int i = 1; i <= n; ++i) {
                gp_Pnt pt = sampler.Value(i);
                if (points.empty() || pt.Distance(points.back()) > 1e-6)
                    points.push_back(pt);
            }
        }
    }
    return points;
}
```

### F8.4 Alternative: GCPnts_TangentialDeflection

Controls BOTH chord error AND angular deflection (better cho smooth motion):

```cpp
#include <GCPnts_TangentialDeflection.hxx>

std::vector<gp_Pnt> DiscretizeTangential(
    const TopoDS_Edge& edge,
    double angularDeflection = 0.01,   // radians (~0.57°)
    double chordDeflection = 0.005) {  // mm

    BRepAdaptor_Curve adaptor(edge);
    GCPnts_TangentialDeflection td(adaptor,
        angularDeflection, chordDeflection,
        /*minNbPts=*/ 2, /*minLen=*/ 1e-9);

    std::vector<gp_Pnt> pts;
    for (int i = 1; i <= td.NbPoints(); ++i) {
        pts.push_back(td.Value(i));
    }
    return pts;
}
```

### F8.5 Analytical Curve: Adaptive Sampling

```cpp
struct AdaptiveIntersectionSampler {
    double R, r;            // tube radii
    double chordTol;        // mm (0.005 typical)

    // Curvature-based step cho F1 curve
    double StepAtTheta(double theta) const {
        double sinT = sin(theta);
        double denom = R*R - r*r*sinT*sinT;
        if (denom < 1e-10) return 0.001;  // near singularity

        double rho = denom / R;  // approximate radius of curvature
        double ds = sqrt(8.0 * rho * chordTol);
        double dTheta = ds / r;  // convert arc length → angle step

        return std::clamp(dTheta, 0.001, 0.1);  // min 0.06°, max 5.7°
    }

    std::vector<gp_Pnt> Sample(
        const CylCylIntersection90& curve) const {

        std::vector<gp_Pnt> pts;
        double theta = 0;

        while (theta < 2.0 * M_PI) {
            pts.push_back(curve.Eval3D(theta));
            theta += StepAtTheta(theta);
        }
        pts.push_back(curve.Eval3D(0));  // close
        return pts;
    }
};
```

### F8.6 Point Count Guidelines

| Case | Typical points | Rationale |
|------|---------------|-----------|
| 90° T-joint, r=25mm | 80–150 | Uniform curvature |
| Oblique 45°, r=25mm | 150–250 | Elongated, curvature varies |
| Round-on-rect (with corners) | 200–400 | 8 transitions |
| Small branch r=10mm | 40–80 | Short circumference |
| Miter cut (sinusoid) | 100–200 | Uniform curvature |

### F8.7 3D Points → Machine Coordinates

```cpp
TubeCLPoint ToMachineCoords(const gp_Pnt& pt3d,
                             const gp_Ax1& tubeAxis,
                             double R) {
    TubeCLPoint cl;

    // X = axial position
    gp_Vec toPoint(tubeAxis.Location(), pt3d);
    cl.X = toPoint.Dot(gp_Vec(tubeAxis.Direction()));

    // A = rotation angle
    gp_Pnt axPt = tubeAxis.Location().Translated(
        gp_Vec(tubeAxis.Direction()) * cl.X);
    gp_Vec radial(axPt, pt3d);
    // Compute angle from reference direction
    cl.A = atan2(radial.Y(), radial.Z()) * 180.0 / M_PI;

    cl.Y = 0;  // round tube
    cl.Z = 0;  // standoff (post-processor)
    return cl;
}

// Convert full curve
std::vector<TubeCLPoint> CurveToMachine(
    const std::vector<gp_Pnt>& pts3d,
    const gp_Ax1& tubeAxis, double R) {

    std::vector<TubeCLPoint> machine;
    for (const auto& pt : pts3d) {
        machine.push_back(ToMachineCoords(pt, tubeAxis, R));
    }

    // Fix A-axis wrap-around (avoid 0°→360° jump)
    for (int i = 1; i < machine.size(); ++i) {
        double diff = machine[i].A - machine[i-1].A;
        if (diff > 180.0) machine[i].A -= 360.0;
        if (diff < -180.0) machine[i].A += 360.0;
    }

    return machine;
}
```

---

## Architecture Summary

```
Input: main tube shape + branch shapes
    │
    ▼
SelectMethod() → ANALYTICAL or OCCT
    │
    ├── ANALYTICAL ──→ CylCylIntersection90/Oblique/Offset
    │                   → AdaptiveIntersectionSampler::Sample()
    │
    └── OCCT ──────→ BRepAlgoAPI_Section
                     → ConnectEdgesToWires
                     → DiscretizeWire (GCPnts_QuasiUniformDeflection)
    │
    ▼
std::vector<gp_Pnt> (3D points, ordered)
    │
    ▼
CurveToMachine() → std::vector<TubeCLPoint> (X, A)
    │
    ▼
Fix wrap-around → G-code ready
```

---

## References

- OCCT BRepAlgoAPI_Section — boolean section operation
- OCCT GCPnts_QuasiUniformDeflection — chord-error sampling
- OCCT GCPnts_TangentialDeflection — combined angular + chord
- BRepExtrema_DistShapeShape — minimum distance between shapes
- ShapeAnalysis_FreeBounds — wire stitching
- Wolfram Demonstrations — branched pipe connection offset formula
