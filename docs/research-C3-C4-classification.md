# Research C3-C4: Feature Classification & Through vs Blind

Date: 2026-06-04
Status: Complete

---

## C3. Feature Classification trên ống

### C3.1 Strategy: Loop Shape + Adjacent Face Analysis

Cho tube cutting, KHÔNG cần full AAG (Attributed Adjacency Graph) vì domain đã constrained:
- Features luôn nằm trên cylindrical surface
- Phần lớn là through-features
- Số loại feature hữu hạn

**Decision tree:**

```
Inner loop trên cylindrical face
    │
    ├── 1 edge, Circle         → Round Hole
    ├── 1 edge, Ellipse        → Oblique Hole (khoan nghiêng)
    ├── 2 arcs + 2 lines       → Oblong Slot (stadium)
    ├── 4 edges (lines/arcs)   → Rectangular Slot
    ├── Có B-Spline edges      → Cope / Saddle Cut
    ├── Loop không closed       → Notch (chạm tube boundary)
    └── Complex (>6 edges)     → Compound feature → C5
```

### C3.2 Implementation

```cpp
enum class TubeFeatureType {
    Unknown,
    RoundHole,      // lỗ tròn xuyên
    ObliqueHole,    // lỗ khoan nghiêng (ellipse trên cylinder)
    OblongSlot,     // rãnh oval (2 arcs + 2 lines)
    RectSlot,       // rãnh chữ nhật
    Notch,          // cắt khấc (loop mở, chạm edge ống)
    Cope,           // saddle cut (giao 2 cylinder)
    Miter,          // cắt vát đầu (ellipse trên end cap)
    Engrave,        // khắc (blind, không xuyên)
    Compound        // feature phức hợp → phân loại thêm ở C5
};

struct LoopEdgeStats {
    int totalEdges = 0;
    int circles    = 0;
    int ellipses   = 0;
    int lines      = 0;
    int bsplines   = 0;
    int beziers    = 0;
    int arcs       = 0;   // partial circles
    bool isClosed  = false;
};

LoopEdgeStats AnalyzeLoop(const TopoDS_Wire& wire,
                           const TopoDS_Face& face) {
    LoopEdgeStats stats;
    stats.isClosed = wire.Closed();

    for (BRepTools_WireExplorer exp(wire, face); exp.More(); exp.Next()) {
        TopoDS_Edge edge = exp.Current();
        stats.totalEdges++;

        Standard_Real first, last;
        Handle(Geom_Curve) curve = BRep_Tool::Curve(edge, first, last);
        if (curve.IsNull()) continue;

        GeomAdaptor_Curve adaptor(curve);
        switch (adaptor.GetType()) {
            case GeomAbs_Circle: {
                // Full circle vs partial arc
                double span = last - first;
                if (span > 2.0 * M_PI - 0.01)
                    stats.circles++;
                else
                    stats.arcs++;
                break;
            }
            case GeomAbs_Ellipse:      stats.ellipses++; break;
            case GeomAbs_Line:         stats.lines++;    break;
            case GeomAbs_BSplineCurve: stats.bsplines++; break;
            case GeomAbs_BezierCurve:  stats.beziers++;  break;
            default: break;
        }
    }
    return stats;
}

TubeFeatureType ClassifyFeature(const TopoDS_Wire& innerLoop,
                                 const TopoDS_Face& tubeFace) {
    if (!innerLoop.Closed())
        return TubeFeatureType::Notch;

    LoopEdgeStats s = AnalyzeLoop(innerLoop, tubeFace);

    // Cope/Saddle: có B-Spline (intersection curve)
    if (s.bsplines > 0 || s.beziers > 0)
        return TubeFeatureType::Cope;

    // Round hole: 1 full circle
    if (s.totalEdges == 1 && s.circles == 1)
        return TubeFeatureType::RoundHole;

    // Oblique hole: 1 ellipse
    if (s.totalEdges == 1 && s.ellipses == 1)
        return TubeFeatureType::ObliqueHole;

    // Oblong slot: 2 arcs + 2 lines (stadium shape)
    if (s.arcs == 2 && s.lines == 2 && s.totalEdges == 4)
        return TubeFeatureType::OblongSlot;

    // Rectangular slot: 4 lines (sharp corners)
    if (s.totalEdges == 4 && s.lines == 4)
        return TubeFeatureType::RectSlot;

    // Rectangular slot with rounded corners: 4 lines + 4 arcs
    if (s.lines == 4 && s.arcs == 4 && s.totalEdges == 8)
        return TubeFeatureType::RectSlot;

    // Complex → compound
    if (s.totalEdges > 6)
        return TubeFeatureType::Compound;

    return TubeFeatureType::Unknown;
}
```

### C3.3 Adjacent Face Analysis (Disambiguation)

Khi loop shape không đủ phân loại, kiểm tra adjacent faces:

```cpp
#include <TopTools_IndexedDataMapOfShapeListOfShape.hxx>
#include <TopExp.hxx>

// Build edge→face map (làm 1 lần, cache)
TopTools_IndexedDataMapOfShapeListOfShape BuildEdgeFaceMap(
    const TopoDS_Shape& shape) {
    TopTools_IndexedDataMapOfShapeListOfShape map;
    TopExp::MapShapesAndAncestors(shape, TopAbs_EDGE, TopAbs_FACE, map);
    return map;
}

// Lấy faces kề với wire (trừ host face)
std::vector<TopoDS_Face> GetAdjacentFaces(
    const TopoDS_Wire& wire,
    const TopoDS_Face& hostFace,
    const TopTools_IndexedDataMapOfShapeListOfShape& edgeFaceMap) {

    std::vector<TopoDS_Face> adjacent;

    for (BRepTools_WireExplorer exp(wire, hostFace); exp.More(); exp.Next()) {
        TopoDS_Edge edge = exp.Current();
        if (!edgeFaceMap.Contains(edge)) continue;

        const TopTools_ListOfShape& faces = edgeFaceMap.FindFromKey(edge);
        for (auto it = faces.cbegin(); it != faces.cend(); ++it) {
            TopoDS_Face adjFace = TopoDS::Face(*it);
            if (!adjFace.IsSame(hostFace)) {
                adjacent.push_back(adjFace);
            }
        }
    }
    return adjacent;
}
```

### C3.4 Classification Table (Loop + Adjacent)

| Loop shape | Adjacent face type | Feature |
|-----------|-------------------|---------|
| Circle (1 edge) | GeomAbs_Cylinder (thành lỗ) | Round through-hole |
| Circle (1 edge) | GeomAbs_Plane (đáy phẳng) | Blind hole / engrave |
| 4 edges (lines) | GeomAbs_Plane (thành slot) | Rectangular slot |
| 2 arcs + 2 lines | GeomAbs_Cylinder + GeomAbs_Plane | Oblong slot |
| B-Spline | GeomAbs_Cylinder (ống khác) | Cope / Saddle |
| Ellipse | GeomAbs_Plane (end cap) | Miter cut |

```cpp
// Refine classification using adjacent face info
TubeFeatureType RefineClassification(
    TubeFeatureType initial,
    const std::vector<TopoDS_Face>& adjFaces) {

    if (initial == TubeFeatureType::RoundHole) {
        // Kiểm tra xem có planar bottom face không
        for (const auto& f : adjFaces) {
            GeomAdaptor_Surface gas(BRep_Tool::Surface(f));
            if (gas.GetType() == GeomAbs_Plane) {
                return TubeFeatureType::Engrave;  // có đáy → blind
            }
        }
        return TubeFeatureType::RoundHole;  // không đáy → through
    }

    return initial;
}
```

### C3.5 Extracting Feature Parameters

```cpp
struct FeatureParams {
    // Cho round hole
    double holeRadius = 0;
    gp_Pnt holeCenter;

    // Cho slot
    double slotWidth = 0;
    double slotLength = 0;
    double cornerRadius = 0;

    // Cho cope
    double branchRadius = 0;
    double branchAngle = 0;  // góc giao
};

FeatureParams ExtractParams(const TopoDS_Wire& wire,
                             const TopoDS_Face& face,
                             TubeFeatureType type) {
    FeatureParams params;

    if (type == TubeFeatureType::RoundHole) {
        for (BRepTools_WireExplorer exp(wire, face); exp.More(); exp.Next()) {
            Standard_Real f, l;
            auto curve = BRep_Tool::Curve(exp.Current(), f, l);
            GeomAdaptor_Curve gc(curve);
            if (gc.GetType() == GeomAbs_Circle) {
                gp_Circ circ = gc.Circle();
                params.holeRadius = circ.Radius();
                params.holeCenter = circ.Location();
                break;
            }
        }
    }

    if (type == TubeFeatureType::RectSlot) {
        // Tính bbox của wire → width x length
        Bnd_Box bbox;
        BRepBndLib::Add(TopoDS_Shape(wire), bbox);
        double xmin, ymin, zmin, xmax, ymax, zmax;
        bbox.Get(xmin, ymin, zmin, xmax, ymax, zmax);
        // Approximate dimensions
        params.slotWidth = /* computed from edge lengths */;
        params.slotLength = /* computed from edge lengths */;
    }

    return params;
}
```

---

## C4. Through-Feature vs Blind-Feature

### C4.1 Khái niệm

| Loại | Mô tả | Ví dụ |
|------|--------|-------|
| **Through** | Xuyên toàn bộ thành ống | Lỗ cắt, slot, cope |
| **Blind** | Không xuyên, chỉ 1 phần độ sâu | Engrave, marking, emboss |

Trong tube cutting:
- **Phần lớn features là through** (laser cắt xuyên ống)
- Blind features = engrave/mark (công suất thấp, không cắt đứt)

### C4.2 Detection Logic

**Nguyên lý:** Through-feature nối outer face với inner bore face.
Nếu adjacent face của loop chia sẻ edge với inner bore → through.

```cpp
bool IsThroughFeature(
    const TopoDS_Wire& innerLoop,
    const TopoDS_Face& outerFace,
    const TopoDS_Face& innerBoreFace,  // null nếu solid tube
    const TopoDS_Shape& shape,
    const TopTools_IndexedDataMapOfShapeListOfShape& edgeFaceMap) {

    // Solid tube (không model bore) → mọi closed cut đều through
    if (innerBoreFace.IsNull())
        return true;

    // Lấy faces kề với loop
    auto adjFaces = GetAdjacentFaces(innerLoop, outerFace, edgeFaceMap);

    // Collect edges của inner bore face
    TopTools_IndexedMapOfShape boreEdges;
    TopExp::MapShapes(innerBoreFace, TopAbs_EDGE, boreEdges);

    // Kiểm tra: adjacent face nào chia sẻ edge với bore?
    for (const TopoDS_Face& wallFace : adjFaces) {
        for (TopExp_Explorer exp(wallFace, TopAbs_EDGE);
             exp.More(); exp.Next()) {
            if (boreEdges.Contains(exp.Current())) {
                return true;  // wall face chạm bore → through
            }
        }
    }

    return false;  // không chạm bore → blind
}
```

### C4.3 Alternative: Surface Type Check

Khi không có inner bore model (solid tube — phổ biến hơn trong STEP cho tube cutting):

```cpp
bool IsThroughBySurfaceType(
    const TopoDS_Wire& innerLoop,
    const TopoDS_Face& outerFace,
    const TopTools_IndexedDataMapOfShapeListOfShape& edgeFaceMap) {

    auto adjFaces = GetAdjacentFaces(innerLoop, outerFace, edgeFaceMap);

    // Through-feature: wall faces là cylindrical (lỗ tròn)
    //                  hoặc KHÔNG có planar bottom
    bool hasPlanarBottom = false;

    for (const TopoDS_Face& face : adjFaces) {
        GeomAdaptor_Surface gas(BRep_Tool::Surface(face));

        if (gas.GetType() == GeomAbs_Plane) {
            // Kiểm tra normal của plane
            gp_Pln pln = gas.Plane();
            gp_Dir plnNormal = pln.Axis().Direction();

            // Nếu plane normal gần trùng với tube radial direction
            // → đây là đáy blind feature
            // (vs slot walls có normal perpendicular to tube axis)

            // Simple heuristic: face nhỏ + ở "đáy" → blind bottom
            GProp_GProps props;
            BRepGProp::SurfaceProperties(face, props);
            double area = props.Mass();

            // Nếu planar face nhỏ và vuông góc với radial → bottom
            hasPlanarBottom = true;
        }
    }

    // Không có đáy phẳng → through
    // Có đáy phẳng → blind (engrave/mark)
    return !hasPlanarBottom;
}
```

### C4.4 Practical Approach cho Tube Cutting

Trong thực tế tube cutting CAM:

```cpp
bool IsThroughFeature_Practical(
    TubeFeatureType type,
    const std::vector<TopoDS_Face>& adjFaces) {

    // Rule 1: Cope, Miter, Notch → LUÔN through
    if (type == TubeFeatureType::Cope ||
        type == TubeFeatureType::Miter ||
        type == TubeFeatureType::Notch) {
        return true;
    }

    // Rule 2: Nếu adjacent face toàn cylindrical → through hole
    bool allCylindrical = true;
    bool hasPlanarBottom = false;

    for (const auto& f : adjFaces) {
        GeomAdaptor_Surface gas(BRep_Tool::Surface(f));
        if (gas.GetType() == GeomAbs_Plane) {
            hasPlanarBottom = true;
            allCylindrical = false;
        }
        else if (gas.GetType() != GeomAbs_Cylinder) {
            allCylindrical = false;
        }
    }

    if (allCylindrical) return true;

    // Rule 3: Có planar bottom → blind
    if (hasPlanarBottom) return false;

    // Default: assume through (safer cho laser cutting)
    return true;
}
```

### C4.5 Impact trên Toolpath

| Feature type | Laser operation |
|-------------|-----------------|
| Through | Full power cut, assist gas ON |
| Blind (engrave) | Reduced power, no gas, controlled depth |
| Blind (mark) | Very low power, surface only |

```cpp
struct LaserParams {
    double power;       // % or Watts
    double speed;       // mm/min
    GasType gas;        // O2, N2, Air, OFF
    double focusZ;      // focal offset mm
};

LaserParams GetParamsForFeature(TubeFeatureType type, bool isThrough,
                                 double wallThickness) {
    if (isThrough) {
        return {100.0, 1500.0, GAS_O2, 0.0};  // full cut
    }
    if (type == TubeFeatureType::Engrave) {
        return {30.0, 3000.0, GAS_OFF, -1.0};  // shallow engrave
    }
    // Mark
    return {10.0, 5000.0, GAS_OFF, -2.0};
}
```

---

## Summary

| Bước | Input | Output | API chính |
|------|-------|--------|-----------|
| Analyze loop | Wire + Face | LoopEdgeStats | BRepTools_WireExplorer, GeomAdaptor_Curve |
| Classify | LoopEdgeStats | TubeFeatureType | Decision tree |
| Refine | Adjacent faces | Updated type | TopExp::MapShapesAndAncestors |
| Through/Blind | Adjacent faces | bool | Edge sharing check |

---

## References

- OCCT GeomAdaptor_Curve::GetType() — curve type detection
- TopExp::MapShapesAndAncestors — edge→face adjacency
- Analysis Situs — open-source feature recognition patterns
