# Research C9-C10: Edge Chain Extraction & Seam Edge Handling

Date: 2026-06-04
Status: Complete

---

## C9. Edge Chain Extraction và Ordering

### C9.1 Mục tiêu

Từ inner loop (TopoDS_Wire) → chuỗi CL points liên tục cho toolpath.

```
TopoDS_Wire (feature boundary)
    │
    ├── BRepTools_WireExplorer (duyệt edges theo thứ tự)
    │     └── Per edge: BRepAdaptor_Curve
    │           └── GCPnts_QuasiUniformDeflection (adaptive sampling)
    │
    └── std::vector<gp_Pnt> (ordered CL points)
```

### C9.2 BRepTools_WireExplorer — Duyệt edges đúng thứ tự

**CRITICAL:** KHÔNG dùng `TopoDS_Iterator` (không đảm bảo thứ tự).
PHẢI dùng `BRepTools_WireExplorer`:

```cpp
#include <BRepTools_WireExplorer.hxx>
#include <BRepAdaptor_Curve.hxx>
#include <TopoDS.hxx>

void TraverseWire(const TopoDS_Wire& wire, const TopoDS_Face& face) {
    // PHẢI truyền face để PCurve ordering hoạt động đúng trên cylinder
    BRepTools_WireExplorer explorer(wire, face);

    for (; explorer.More(); explorer.Next()) {
        TopoDS_Edge edge = explorer.Current();
        TopoDS_Vertex startVtx = explorer.CurrentVertex();

        // Edge orientation trong context wire
        TopAbs_Orientation ori = edge.Orientation();
        bool isReversed = (ori == TopAbs_REVERSED);

        BRepAdaptor_Curve adaptor(edge);
        double pFirst = adaptor.FirstParameter();
        double pLast  = adaptor.LastParameter();

        // REVERSED edge: wire duyệt từ pLast → pFirst
        gp_Pnt ptStart = adaptor.Value(isReversed ? pLast : pFirst);
        gp_Pnt ptEnd   = adaptor.Value(isReversed ? pFirst : pLast);
    }
}
```

### C9.3 Edge Orientation (Forward vs Reversed)

```cpp
// BRepAdaptor_Curve luôn cho parameters theo hướng GỐC của Geom_Curve
// (first < last). Edge orientation cho biết wire đi hướng nào trên curve.

BRepAdaptor_Curve bac(edge);
double t1 = bac.FirstParameter();  // geometric start
double t2 = bac.LastParameter();   // geometric end

TopAbs_Orientation ori = edge.Orientation();

// Wire-direction parameter range:
double wireStart = (ori == TopAbs_FORWARD) ? t1 : t2;
double wireEnd   = (ori == TopAbs_FORWARD) ? t2 : t1;
```

### C9.4 Curve Type Inspection

```cpp
#include <GeomAbs_CurveType.hxx>

void InspectEdgeCurve(const TopoDS_Edge& edge) {
    BRepAdaptor_Curve bac(edge);

    GeomAbs_CurveType ctype = bac.GetType();
    // GeomAbs_Line, GeomAbs_Circle, GeomAbs_Ellipse,
    // GeomAbs_BSplineCurve, GeomAbs_BezierCurve, ...

    // Evaluate point + tangent tại parameter t
    double t = (bac.FirstParameter() + bac.LastParameter()) * 0.5;
    gp_Pnt pt;
    gp_Vec tangent;
    bac.D1(t, pt, tangent);  // point + 1st derivative
}
```

### C9.5 GCPnts_UniformAbscissa — Sampling đều theo arc length

```cpp
#include <GCPnts_UniformAbscissa.hxx>

std::vector<gp_Pnt> SampleEdgeUniform(const TopoDS_Edge& edge,
                                       double stepMm) {
    BRepAdaptor_Curve bac(edge);

    GCPnts_UniformAbscissa sampler;
    sampler.Initialize(bac, stepMm);  // step = arc length giữa 2 điểm

    std::vector<gp_Pnt> pts;
    if (!sampler.IsDone()) return pts;

    int n = sampler.NbPoints();
    pts.reserve(n);
    for (int i = 1; i <= n; ++i) {
        double t = sampler.Parameter(i);
        pts.push_back(bac.Value(t));
    }
    return pts;
}
```

### C9.6 GCPnts_QuasiUniformDeflection — Adaptive Sampling (Recommended)

Đặt nhiều điểm hơn ở chỗ cong nhiều, ít điểm ở chỗ thẳng.
**Đây là lựa chọn tốt nhất cho toolpath:**

```cpp
#include <GCPnts_QuasiUniformDeflection.hxx>

std::vector<gp_Pnt> SampleEdgeAdaptive(const TopoDS_Edge& edge,
                                        double deflectionMm) {
    BRepAdaptor_Curve bac(edge);

    GCPnts_QuasiUniformDeflection sampler(bac, deflectionMm);

    std::vector<gp_Pnt> pts;
    if (!sampler.IsDone()) return pts;

    int n = sampler.NbPoints();
    pts.reserve(n);
    for (int i = 1; i <= n; ++i) {
        pts.push_back(sampler.Value(i));  // Value() trả gp_Pnt trực tiếp
    }
    return pts;
}
```

**Deflection values cho laser tube cutting:**
- Precision cut: 0.005 mm (rất mịn)
- Standard cut: 0.01 mm (đủ cho hầu hết)
- Rough/fast: 0.05 mm (hiếm dùng)

**Ví dụ:** Arc R=50mm, deflection=0.01mm → step ≈ 0.9° → ~400 pts/full circle.

### C9.7 Full Wire → CL Points Pipeline

```cpp
std::vector<gp_Pnt> WireToClPoints(const TopoDS_Wire& wire,
                                    const TopoDS_Face& face,
                                    double chordError = 0.01) {
    std::vector<gp_Pnt> clPts;

    BRepTools_WireExplorer explorer(wire, face);
    for (; explorer.More(); explorer.Next()) {
        TopoDS_Edge edge = explorer.Current();

        // Skip degenerated edges (pole edges trên cone/sphere)
        if (BRep_Tool::Degenerated(edge))
            continue;

        // Skip seam edges (không phải physical boundary)
        if (BRep_Tool::IsClosed(edge, face))
            continue;

        BRepAdaptor_Curve bac(edge);
        bool rev = (edge.Orientation() == TopAbs_REVERSED);

        GCPnts_QuasiUniformDeflection sampler(bac, chordError);
        if (!sampler.IsDone()) continue;

        int n = sampler.NbPoints();
        if (rev) {
            // Wire duyệt edge ngược → add points ngược
            for (int i = n; i >= 1; --i)
                clPts.push_back(sampler.Value(i));
        } else {
            for (int i = 1; i <= n; ++i)
                clPts.push_back(sampler.Value(i));
        }
    }

    return clPts;
}
```

### C9.8 ConnectEdgesToWires — Nối edges rời thành wire

Dùng khi có tập edges rời (ví dụ từ BRepAlgoAPI_Section):

```cpp
#include <ShapeAnalysis_FreeBounds.hxx>

TopoDS_Wire StitchEdgesIntoWire(
    const std::vector<TopoDS_Edge>& edges,
    double tolerance = 0.01) {

    Handle(TopTools_HSequenceOfShape) edgeSeq =
        new TopTools_HSequenceOfShape();
    for (const auto& e : edges)
        edgeSeq->Append(e);

    Handle(TopTools_HSequenceOfShape) wireSeq;
    ShapeAnalysis_FreeBounds::ConnectEdgesToWires(
        edgeSeq, tolerance, /*shared=*/Standard_False, wireSeq);

    // Dispatch closed vs open
    TopoDS_Compound closed, open;
    ShapeAnalysis_FreeBounds::DispatchWires(wireSeq, closed, open);

    // Lấy wire closed đầu tiên
    for (TopoDS_Iterator it(closed); it.More(); it.Next()) {
        return TopoDS::Wire(it.Value());
    }

    return TopoDS_Wire();  // empty
}
```

### C9.9 CL Points → Machine Coordinates

Sau khi có 3D CL points trên tube surface, convert sang machine coords:

```cpp
struct TubeCLPoint {
    double X;       // position dọc trục ống (mm)
    double A;       // góc xoay chuck (degrees)
    double Y;       // head offset (mm, cho ống vuông)
    double Z;       // standoff distance (mm)
};

TubeCLPoint ConvertToMachineCoords(const gp_Pnt& pt3d,
                                    const gp_Ax1& tubeAxis,
                                    double tubeRadius) {
    TubeCLPoint mc;

    // Project point lên tube axis → X (axial position)
    gp_Vec toPoint(tubeAxis.Location(), pt3d);
    gp_Dir axisDir = tubeAxis.Direction();
    mc.X = toPoint.Dot(gp_Vec(axisDir));

    // Tính angle quanh axis → A
    // Vector từ axis đến point (radial)
    gp_Pnt axisPoint = tubeAxis.Location().Translated(
        gp_Vec(axisDir) * mc.X);
    gp_Vec radial(axisPoint, pt3d);

    // Cần reference direction (zero angle) → thường chọn Y axis of tube
    // A = atan2(radial·refY, radial·refX) → degrees
    // (depends on machine convention)
    mc.A = atan2(radial.Y(), radial.Z()) * 180.0 / M_PI;

    mc.Y = 0;  // cho ống tròn, Y=0
    mc.Z = 0;  // standoff = 0 (sẽ set bởi post-processor)

    return mc;
}
```

---

## C10. Seam Edges trên Cylinder

### C10.1 Seam Edge là gì?

Trên cylindrical surface (U-periodic, U ∈ [0, 2π]):
- **Seam edge** = đường nối U=0 với U=2π (cùng 1 đường trong 3D)
- Edge thuộc face **2 lần** (1 forward ở U=2π, 1 reversed ở U=0)
- Có **2 PCurves** trên cùng face

```
Parametric space (U, V):

  V (dọc trục ống)
  │
  │  ┌─────────────────────┐
  │  │   Feature loop      │
  │  │      ○              │
  │  │                     │
  │  └─────────────────────┘
  │  ↑                     ↑
  │  SEAM (U=0)            SEAM (U=2π)  ← cùng 1 edge!
  └──────────────────────────→ U (quanh chu vi)
```

### C10.2 Detect Seam Edge

```cpp
#include <BRep_Tool.hxx>

bool IsSeamEdge(const TopoDS_Edge& edge, const TopoDS_Face& face) {
    // Seam edge có 2 PCurves trên cùng 1 face
    return BRep_Tool::IsClosed(edge, face);
}

// Kiểm tra surface có periodic không
bool IsSurfacePeriodic(const TopoDS_Face& face) {
    Handle(Geom_Surface) surf = BRep_Tool::Surface(face);
    GeomAdaptor_Surface gas(surf);
    return gas.IsUPeriodic();  // true cho cylinder
}

double GetSurfacePeriod(const TopoDS_Face& face) {
    Handle(Geom_Surface) surf = BRep_Tool::Surface(face);
    GeomAdaptor_Surface gas(surf);
    return gas.IsUPeriodic() ? gas.UPeriod() : 0.0;  // 2π cho cylinder
}
```

### C10.3 Vấn đề: Feature Cross Seam

Khi feature vượt qua seam (U=0/2π boundary):
- OCCT có thể trả về **2 open wires** thay vì 1 closed wire
- Endpoints 3D trùng nhau nhưng parametric cách 2π

```
Feature crosses seam:

  V │   ──wireB──
    │  /          \
    │ /     SEAM   \      ← 3D: 1 feature liên tục
    │ \            /      ← Parametric: bị split tại U=0
    │  \          /
    │   ──wireA──
    └──── U=0 ═══ U=2π ──→
```

### C10.4 Detect Wire Crossing Seam (via PCurve)

```cpp
#include <Geom2d_Curve.hxx>

bool WireCrossesSeam(const TopoDS_Wire& wire, const TopoDS_Face& face) {
    Handle(Geom_Surface) surf = BRep_Tool::Surface(face);
    GeomAdaptor_Surface gas(surf);
    if (!gas.IsUPeriodic()) return false;

    double uPeriod = gas.UPeriod();

    for (BRepTools_WireExplorer exp(wire, face); exp.More(); exp.Next()) {
        TopoDS_Edge edge = exp.Current();
        Standard_Real pf, pl;
        Handle(Geom2d_Curve) pcurve =
            BRep_Tool::CurveOnSurface(edge, face, pf, pl);
        if (pcurve.IsNull()) continue;

        gp_Pnt2d ptStart = pcurve->Value(pf);
        gp_Pnt2d ptEnd   = pcurve->Value(pl);

        double uStart = ptStart.X();
        double uEnd   = ptEnd.X();
        double uDiff  = fabs(uEnd - uStart);

        // Normal edge: ΔU < π. Seam-crossing edge: ΔU > π
        if (uDiff > uPeriod * 0.5)
            return true;
    }
    return false;
}
```

### C10.5 Fix: Merge Split Wires

**Method 1: ShapeFix_Face (automatic — recommended)**

```cpp
#include <ShapeFix_Face.hxx>

TopoDS_Face FixSeamWires(const TopoDS_Face& face) {
    Handle(ShapeFix_Face) fixer = new ShapeFix_Face(face);
    fixer->FixWireMode() = 1;           // fix wire connectivity
    fixer->FixOrientationMode() = 1;    // fix wire orientation
    fixer->Perform();
    return fixer->Face();
}
```

**Method 2: Manual merge (khi ShapeFix không đủ)**

```cpp
TopoDS_Wire MergeSeamSplitWires(const TopoDS_Wire& wireA,
                                 const TopoDS_Wire& wireB,
                                 const TopoDS_Face& face,
                                 double tol = 0.01) {
    // Collect tất cả edges từ 2 wires
    Handle(TopTools_HSequenceOfShape) edges =
        new TopTools_HSequenceOfShape();

    for (BRepTools_WireExplorer ex(wireA, face); ex.More(); ex.Next())
        edges->Append(ex.Current());
    for (BRepTools_WireExplorer ex(wireB, face); ex.More(); ex.Next())
        edges->Append(ex.Current());

    // ConnectEdgesToWires: nối bằng 3D distance
    // (endpoints 3D trùng nhau dù U khác 2π)
    Handle(TopTools_HSequenceOfShape) wires;
    ShapeAnalysis_FreeBounds::ConnectEdgesToWires(
        edges, tol, Standard_False, wires);

    // Lấy closed wire
    TopoDS_Compound closed, open;
    ShapeAnalysis_FreeBounds::DispatchWires(wires, closed, open);

    for (TopoDS_Iterator it(closed); it.More(); it.Next()) {
        return TopoDS::Wire(it.Value());
    }
    return TopoDS_Wire();
}
```

### C10.6 Filter Seam Edges khi Build Toolpath

Seam edges KHÔNG phải physical boundary → SKIP khi discretize:

```cpp
// Trong toolpath extraction, luôn filter:
BRepTools_WireExplorer exp(wire, cylFace);
for (; exp.More(); exp.Next()) {
    TopoDS_Edge edge = exp.Current();

    // Skip degenerated (zero 3D length)
    if (BRep_Tool::Degenerated(edge)) continue;

    // Skip seam (U-periodic closing boundary, không phải feature contour)
    if (BRep_Tool::IsClosed(edge, cylFace)) continue;

    // Process real feature edge
    // ... discretize ...
}
```

### C10.7 Wrap-Around trong Machine Coordinates

Khi feature cross seam, machine angle A cũng wrap 0°→360°:

```cpp
// Xử lý wrap-around khi convert CL points → machine coords
void FixAngleWrapAround(std::vector<TubeCLPoint>& pts) {
    for (int i = 1; i < pts.size(); ++i) {
        double diff = pts[i].A - pts[i-1].A;

        // Nếu jump > 180° → wrap-around xảy ra
        if (diff > 180.0) {
            pts[i].A -= 360.0;  // unwrap xuống
        } else if (diff < -180.0) {
            pts[i].A += 360.0;  // unwrap lên
        }
    }
    // Sau fix: A có thể < 0° hoặc > 360° — controller phải handle
}
```

### C10.8 Complete Pipeline Summary

```
Feature Recognition → TopoDS_Wire (inner loop)
    │
    ├── Check: WireCrossesSeam?
    │     ├── Yes → MergeSeamSplitWires() hoặc ShapeFix_Face
    │     └── No  → proceed
    │
    ├── BRepTools_WireExplorer(wire, face)
    │     ├── Skip Degenerated edges
    │     ├── Skip Seam edges (IsClosed)
    │     └── Per real edge:
    │           ├── BRepAdaptor_Curve
    │           ├── GCPnts_QuasiUniformDeflection(chordError)
    │           └── Reverse output if REVERSED orientation
    │
    ├── std::vector<gp_Pnt> (3D CL points, ordered)
    │
    ├── ConvertToMachineCoords(pt3d, tubeAxis, radius)
    │
    ├── FixAngleWrapAround()
    │
    └── std::vector<TubeCLPoint> (machine-ready toolpath)
```

---

## OCCT Headers Summary

| Class | Header | Mục đích |
|-------|--------|----------|
| BRepTools_WireExplorer | `BRepTools_WireExplorer.hxx` | Duyệt wire edges theo thứ tự |
| BRepAdaptor_Curve | `BRepAdaptor_Curve.hxx` | Edge → Adaptor3d_Curve |
| GCPnts_UniformAbscissa | `GCPnts_UniformAbscissa.hxx` | Sampling đều arc-length |
| GCPnts_QuasiUniformDeflection | `GCPnts_QuasiUniformDeflection.hxx` | Adaptive chord-error sampling |
| ShapeAnalysis_FreeBounds | `ShapeAnalysis_FreeBounds.hxx` | Nối edges/wires |
| BRep_Tool::IsClosed(e,f) | `BRep_Tool.hxx` | Detect seam edge |
| BRep_Tool::Degenerated(e) | `BRep_Tool.hxx` | Detect degenerated edge |
| BRep_Tool::CurveOnSurface | `BRep_Tool.hxx` | Lấy PCurve |
| ShapeFix_Face | `ShapeFix_Face.hxx` | Auto-fix seam wire issues |
| GeomAdaptor_Surface | `GeomAdaptor_Surface.hxx` | Check periodicity |

---

## References

- OCCT BRepTools_WireExplorer documentation
- OCCT GCPnts module — curve discretization
- OCCT Dev Forum: seam edge on cylinder handling
- ShapeAnalysis_FreeBounds — wire stitching
- ShapeFix_Face — automatic wire fixing on periodic surfaces
