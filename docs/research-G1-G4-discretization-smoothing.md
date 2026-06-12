# Research G1-G4: Discretization, Sampling & Smoothing

Date: 2026-06-04
Status: Complete

---

## Tổng quan

Toolpath Generation = chuyển geometry (edges, contours) thành chuỗi CL points cho machine.

```
Feature boundary (Wire/Contour)
    │
    ├── G1: Discretize → CL points
    ├── G2: Sampling strategy (uniform vs adaptive)
    ├── G3: Chord error tolerance
    └── G4: Smoothing / Arc fitting
    │
    ▼
Machine-ready G-code (G1/G2/G3 moves)
```

---

## G1. Edge Chain → CL Points

### G1.1 Two Input Sources

| Source | API | Method |
|--------|-----|--------|
| BRep (STEP) | TopoDS_Wire → BRepAdaptor_Curve | GCPnts classes |
| DXF contour | Polyline/Arc segments | Direct parametric sampling |

### G1.2 CL Point Structure

```cpp
struct CLPoint {
    double X;   // tube feed axis (mm)
    double A;   // rotation axis (degrees)
    double Y;   // head height (mm, cho ống vuông)
    double Z;   // standoff distance (mm)
    double F;   // feedrate (mm/min)
    double P;   // laser power (% hoặc Watts)
};
```

### G1.3 BRep Path — OCCT Discretization

```cpp
#include <BRepAdaptor_Curve.hxx>
#include <GCPnts_TangentialDeflection.hxx>
#include <BRepTools_WireExplorer.hxx>

struct SamplingParams {
    double chordError   = 0.01;   // mm
    double angularTol   = 0.05;   // radians (~3°)
    double minStep      = 0.05;   // mm (floor)
    double maxStep      = 3.0;    // mm (ceiling)
};

std::vector<gp_Pnt> DiscretizeEdge(const TopoDS_Edge& edge,
                                    const SamplingParams& p) {
    BRepAdaptor_Curve adaptor(edge);
    std::vector<gp_Pnt> pts;

    GeomAbs_CurveType ctype = adaptor.GetType();

    if (ctype == GeomAbs_Line) {
        // Lines: GCPnts classes chỉ trả 2 points → subdivide manually
        gp_Pnt P0 = adaptor.Value(adaptor.FirstParameter());
        gp_Pnt P1 = adaptor.Value(adaptor.LastParameter());
        double len = P0.Distance(P1);
        int n = std::max(2, (int)ceil(len / p.maxStep) + 1);
        for (int i = 0; i < n; ++i) {
            double t = adaptor.FirstParameter() +
                (adaptor.LastParameter() - adaptor.FirstParameter()) * i / (n-1);
            pts.push_back(adaptor.Value(t));
        }
    } else {
        // Curves: GCPnts_TangentialDeflection (chord + angular combined)
        GCPnts_TangentialDeflection disc;
        disc.Initialize(adaptor, p.angularTol, p.chordError,
                        2, p.minStep, p.maxStep);
        for (int i = 1; i <= disc.NbPoints(); ++i) {
            pts.push_back(disc.Value(i));
        }
    }
    return pts;
}

std::vector<gp_Pnt> DiscretizeWire(const TopoDS_Wire& wire,
                                    const TopoDS_Face& face,
                                    const SamplingParams& p) {
    std::vector<gp_Pnt> allPts;

    BRepTools_WireExplorer exp(wire, face);
    for (; exp.More(); exp.Next()) {
        TopoDS_Edge edge = exp.Current();
        if (BRep_Tool::Degenerated(edge)) continue;
        if (BRep_Tool::IsClosed(edge, face)) continue;  // skip seam

        auto edgePts = DiscretizeEdge(edge, p);

        // Handle reversed edges
        if (edge.Orientation() == TopAbs_REVERSED) {
            std::reverse(edgePts.begin(), edgePts.end());
        }

        // Remove duplicate junction point
        if (!allPts.empty() && !edgePts.empty() &&
            allPts.back().Distance(edgePts.front()) < 1e-6) {
            edgePts.erase(edgePts.begin());
        }

        allPts.insert(allPts.end(), edgePts.begin(), edgePts.end());
    }
    return allPts;
}
```

### G1.4 DXF Path — Direct Sampling

```cpp
std::vector<Point2D> DiscretizeDxfContour(
    const DxfContour& contour,
    const SamplingParams& p) {

    std::vector<Point2D> pts;

    for (const auto& seg : contour.segments) {
        switch (seg.type) {
        case LINE: {
            double len = seg.length();
            int n = std::max(2, (int)ceil(len / p.maxStep) + 1);
            for (int i = 0; i < n; ++i) {
                double t = (double)i / (n - 1);
                pts.push_back(seg.pointAt(t));
            }
            break;
        }
        case ARC: {
            // Adaptive step based on radius
            double dTheta = 2.0 * acos(1.0 - p.chordError / seg.radius);
            dTheta = std::clamp(dTheta, p.minStep / seg.radius, p.maxStep / seg.radius);
            double span = seg.endAngle - seg.startAngle;
            int n = std::max(2, (int)ceil(fabs(span) / dTheta) + 1);
            for (int i = 0; i < n; ++i) {
                double angle = seg.startAngle + span * i / (n - 1);
                pts.push_back({seg.cx + seg.radius * cos(angle),
                               seg.cy + seg.radius * sin(angle)});
            }
            break;
        }
        case SPLINE: {
            // Evaluate De Boor at adaptive intervals
            pts = TessellateSplineAdaptive(seg, p.chordError);
            break;
        }
        }

        // Remove duplicate at junction
        if (pts.size() > 1 && /* junction check */) {
            // ...
        }
    }
    return pts;
}
```

### G1.5 Coordinate Transform → Machine Axes

```cpp
CLPoint ToMachineCoords(const gp_Pnt& pt3d,
                         const TubeGeometry& tube) {
    CLPoint cl;

    // X = axial position (projection lên tube axis)
    gp_Vec toPoint(tube.axisOrigin, pt3d);
    cl.X = toPoint.Dot(gp_Vec(tube.axisDir));

    // A = rotation angle
    gp_Pnt axPt = tube.axisOrigin.Translated(gp_Vec(tube.axisDir) * cl.X);
    gp_Vec radial(axPt, pt3d);
    cl.A = atan2(radial.Dot(gp_Vec(tube.refPerp)),
                 radial.Dot(gp_Vec(tube.refDir))) * 180.0 / M_PI;

    // Y, Z = 0 cho ống tròn (post-processor set standoff)
    cl.Y = 0;
    cl.Z = 0;
    cl.F = 0;  // set later
    cl.P = 0;  // set later

    return cl;
}
```

---

## G2. Sampling Density: Uniform vs Adaptive

### G2.1 OCCT GCPnts Classes

| Class | Method | Best for |
|-------|--------|----------|
| GCPnts_UniformAbscissa | Equal arc-length | Lines, fixed point count |
| GCPnts_UniformDeflection | Chord error only | Simple curves |
| GCPnts_QuasiUniformDeflection | Chord error (faster) | General curves |
| **GCPnts_TangentialDeflection** | **Chord + angular combined** | **Recommended cho toolpath** |

### G2.2 Adaptive Formula

```
Chord error: ε = Δs² / (8·R)

Solving for step:
Δs_max = √(8·R·ε)

Examples (ε = 0.01mm):
  R = 100mm → Δs = 2.83mm
  R = 10mm  → Δs = 0.89mm
  R = 2mm   → Δs = 0.40mm
  R = 0.5mm → Δs = 0.20mm
```

### G2.3 Practical Density Table

| Feature | Density | Points per feature |
|---------|---------|-------------------|
| Straight edge 100mm | 1pt/3mm | ~34 pts |
| Arc R=50mm, 360° | 1pt/1.5mm | ~210 pts |
| Arc R=10mm, 360° | 1pt/0.7mm | ~90 pts |
| Arc R=2mm, 360° | 1pt/0.3mm | ~42 pts |
| Sharp corner zone | cluster 3-5 pts | 5 pts |

### G2.4 Hybrid Approach (Recommended)

```cpp
// Combine chord error + angular + min/max step
SamplingParams GetDefaultParams(CutQuality quality) {
    switch (quality) {
        case HIGH_PRECISION:
            return {0.005, 0.03, 0.03, 2.0};
        case STANDARD:
            return {0.01, 0.05, 0.05, 3.0};
        case FAST_ROUGH:
            return {0.05, 0.1, 0.1, 5.0};
    }
}
```

---

## G3. Chord Error Tolerance

### G3.1 Values by Application

| Application | ε (mm) | Rationale |
|-------------|--------|-----------|
| Precision visible edge (thin metal) | 0.005 | ±0.01mm tolerance requires ε ≤ 0.005 |
| Standard industrial | 0.01 | Matches machine accuracy |
| Thick material (>3mm) structural | 0.02–0.05 | Sub-kerf accuracy irrelevant |
| Rough/fast cut | 0.05–0.1 | Speed priority |

### G3.2 Lower Bound Rule

```
ε_min = 2–5 × machine_encoder_resolution

Typical servo encoder: 0.001mm (1μm)
→ ε_min = 0.002–0.005mm

Setting ε < ε_min = wasteful (machine can't execute the precision)
```

### G3.3 File Size Impact

```
Circle R=10mm, ε=0.01mm:
  Δs = √(8×10×0.01) ≈ 0.89mm
  Points = 2π×10 / 0.89 ≈ 70 points

Full part (1000 features):
  ~50,000–200,000 G1 lines
  File size: ~5–20 MB G-code
  → Most controllers handle OK

If controller bottleneck: use G2/G3 arc fitting (G4 below)
  70 G1 points → 1 G2 command
```

### G3.4 Controller Interpolation Factor

```
Controller types:
  - G1 only: mọi điểm = linear move (phổ biến nhất cho tube laser)
  - G1 + G2/G3: có arc interpolation (giảm point count 60-80%)
  - G5/NURBS: hiếm cho tube laser
  - Path blending (G64 P[tol]): cho phép controller smooth corners
```

---

## G4. Smoothing / Fitting

### G4.1 Output Options

| Format | Support | Ưu/Nhược |
|--------|---------|----------|
| G1 only | Universal | Velocity discontinuities at corners |
| G1 + G2/G3 | Most controllers | Smooth arcs, 60-80% fewer lines |
| G5 NURBS | Advanced only | Smoothest, but rare for tube laser |

### G4.2 Arc Fitting Algorithm

Detect sequences of G1 points that fit a circle → emit G2/G3:

```cpp
struct ArcFitResult {
    bool valid;
    double cx, cy;    // center
    double radius;
    double maxError;
    bool clockwise;
    int startIdx, endIdx;
};

ArcFitResult FitCircle(const std::vector<Point2D>& pts,
                        int startIdx, int endIdx) {
    // Least-squares circle fit (algebraic method)
    // Solve: 2cx·xi + 2cy·yi + (R² - cx² - cy²) = xi² + yi²
    // → Linear 3×3 system

    int n = endIdx - startIdx + 1;
    if (n < 3) return {false};

    // Build system Ax = b
    double sumX=0, sumY=0, sumX2=0, sumY2=0, sumXY=0;
    double sumX3=0, sumY3=0, sumX2Y=0, sumXY2=0;
    for (int i = startIdx; i <= endIdx; ++i) {
        double x = pts[i].x, y = pts[i].y;
        sumX += x; sumY += y;
        sumX2 += x*x; sumY2 += y*y; sumXY += x*y;
        sumX3 += x*x*x; sumY3 += y*y*y;
        sumX2Y += x*x*y; sumXY2 += x*y*y;
    }

    // Solve for cx, cy, R...
    // (standard algebraic circle fit)
    // ...

    // Check max deviation
    double maxErr = 0;
    for (int i = startIdx; i <= endIdx; ++i) {
        double dist = hypot(pts[i].x - cx, pts[i].y - cy);
        maxErr = std::max(maxErr, fabs(dist - radius));
    }

    // Determine CW/CCW from cross product
    bool cw = /* cross product of consecutive segments < 0 */;

    return {maxErr < tolerance, cx, cy, radius, maxErr, cw, startIdx, endIdx};
}

// Greedy arc fitting pass
std::vector<GCodeMove> ArcFitPass(
    const std::vector<Point2D>& pts,
    double tolerance = 0.02) {  // 2× chord error

    std::vector<GCodeMove> output;
    int i = 0;

    while (i < pts.size() - 1) {
        // Try to grow an arc from point i
        int bestEnd = i + 1;
        for (int j = i + 2; j < std::min(i + 100, (int)pts.size()); ++j) {
            auto fit = FitCircle(pts, i, j);
            if (fit.valid && fit.maxError <= tolerance) {
                bestEnd = j;
            } else {
                break;
            }
        }

        if (bestEnd > i + 2) {
            // Emit G2/G3
            auto fit = FitCircle(pts, i, bestEnd);
            output.push_back(ArcMove{
                pts[bestEnd], fit.cx, fit.cy, fit.clockwise});
            i = bestEnd;
        } else {
            // Emit G1
            output.push_back(LinearMove{pts[i + 1]});
            i++;
        }
    }
    return output;
}
```

### G4.3 Arc Fitting Tolerance

```
Arc fit tolerance = 1.5–2× chord error used for discretization

If chord_error = 0.01mm → arc_fit_tolerance = 0.015–0.02mm

This ensures arc fitting doesn't introduce MORE error than original sampling.
```

### G4.4 Corner Handling

Tại geometric corners (real direction change):
- Arc fitting STOPS (không fit qua corner)
- Insert deceleration zone (3-5 points trước corner)
- Optional: corner blend arc (small radius tangent to both sides)

```cpp
bool IsCorner(const std::vector<Point2D>& pts, int idx,
              double angleThreshold = 150.0) {
    if (idx == 0 || idx >= pts.size() - 1) return false;

    Vec2D v1 = pts[idx] - pts[idx-1];
    Vec2D v2 = pts[idx+1] - pts[idx];
    double angle = acos(v1.dot(v2) / (v1.length() * v2.length()));
    return (angle * 180.0 / M_PI) < angleThreshold;
}
```

### G4.5 Recommended Post-Processor Pipeline

```
1. Discretize (GCPnts_TangentialDeflection, ε=0.01mm, angular=0.05rad)
   → ~100-300 points per feature

2. Arc fitting pass (tolerance = 0.02mm)
   → Reduces G1 count by 60-80%
   → Circles become single G2/G3

3. Corner detection → mark deceleration zones

4. Feedrate assignment (Section G, later)

5. Output: G1 + G2/G3
```

---

## References

- OCCT GCPnts documentation — TangentialDeflection vs QuasiUniformDeflection
- CNC toolpath chord error fundamentals
- Arc fitting for G-code post-processing
- Zhong et al. 2019 — curvature-continuous smoothing for high-speed CNC
