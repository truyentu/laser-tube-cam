# Research C1-C2: Main Tube Face & Inner Loop Detection

Date: 2026-06-04
Status: Complete

---

## C1. Xác định Main Tube Face

### C1.1 Nguyên lý

Trong OCCT BRep, ống tròn có 3+ faces:
- 1 cylindrical face lớn = **thân ống** (main tube face)
- 2 planar faces = end caps
- Nếu có cut features → cylindrical face bị split thành nhiều mảnh

Main tube face = cylindrical face (hoặc group of fragments) có tổng diện tích lớn nhất.

### C1.2 API Chain

```
TopoDS_Shape
  → TopExp_Explorer(TopAbs_FACE)
    → BRep_Tool::Surface(face) → Handle(Geom_Surface)
      → GeomAdaptor_Surface::GetType() → GeomAbs_Cylinder
        → GeomAdaptor_Surface::Cylinder() → gp_Cylinder (axis, radius)
  → BRepGProp::SurfaceProperties(face) → GProp_GProps::Mass() = area
```

### C1.3 Implementation

```cpp
#include <BRep_Tool.hxx>
#include <BRepGProp.hxx>
#include <GeomAdaptor_Surface.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>
#include <TopoDS.hxx>

struct CylFaceInfo {
    TopoDS_Face face;
    double      radius;
    double      area;
    gp_Ax1      axis;
};

std::vector<CylFaceInfo> FindCylindricalFaces(const TopoDS_Shape& shape) {
    std::vector<CylFaceInfo> result;

    for (TopExp_Explorer exp(shape, TopAbs_FACE); exp.More(); exp.Next()) {
        TopoDS_Face face = TopoDS::Face(exp.Current());
        Handle(Geom_Surface) surf = BRep_Tool::Surface(face);
        GeomAdaptor_Surface adaptor(surf);

        if (adaptor.GetType() != GeomAbs_Cylinder)
            continue;

        gp_Cylinder cyl = adaptor.Cylinder();
        GProp_GProps props;
        BRepGProp::SurfaceProperties(face, props);

        result.push_back({face, cyl.Radius(), props.Mass(), cyl.Axis()});
    }

    // Sort by area descending
    std::sort(result.begin(), result.end(),
        [](const CylFaceInfo& a, const CylFaceInfo& b) {
            return a.area > b.area;
        });

    return result;
}
```

### C1.4 Phân biệt Outer vs Inner Bore

Ống rỗng (hollow tube) có 2 cylindrical faces:
- **Outer** = radius lớn hơn (thân ống bên ngoài)
- **Inner bore** = radius nhỏ hơn (bề mặt bên trong)

```cpp
bool IsInnerBore(const CylFaceInfo& fi,
                 const std::vector<CylFaceInfo>& allCylFaces) {
    if (allCylFaces.size() < 2) return false;
    double maxRadius = allCylFaces[0].radius;
    return (fi.radius < maxRadius - 1e-3);  // tolerance 0.001mm
}
```

### C1.5 Grouping Face Fragments

Khi cut features split main face thành nhiều mảnh, cần group lại:

```cpp
struct TubeFaceGroup {
    std::vector<TopoDS_Face> fragments;
    double radius;
    gp_Dir axisDir;
    double totalArea;  // sum of all fragments
};

std::vector<TubeFaceGroup> GroupFragments(
    const std::vector<CylFaceInfo>& cylFaces,
    double radiusTol = 0.01,   // mm
    double angleTol  = 0.01) { // radians

    std::vector<TubeFaceGroup> groups;

    for (const auto& fi : cylFaces) {
        bool added = false;
        for (auto& grp : groups) {
            bool sameR = fabs(fi.radius - grp.radius) < radiusTol;
            bool sameAxis = fi.axis.Direction().IsParallel(
                grp.axisDir, angleTol);
            if (sameR && sameAxis) {
                grp.fragments.push_back(fi.face);
                grp.totalArea += fi.area;
                added = true;
                break;
            }
        }
        if (!added) {
            TubeFaceGroup grp;
            grp.radius = fi.radius;
            grp.axisDir = fi.axis.Direction();
            grp.fragments.push_back(fi.face);
            grp.totalArea = fi.area;
            groups.push_back(grp);
        }
    }

    // Sort by total area descending
    std::sort(groups.begin(), groups.end(),
        [](const TubeFaceGroup& a, const TubeFaceGroup& b) {
            return a.totalArea > b.totalArea;
        });

    return groups;
}
```

**Main tube face group** = `groups[0]` (largest total area, outer radius).

---

## C2. Inner Loop Detection — Tìm Cut Boundaries

### C2.1 BRep Topology: Face → Wire → Edge

```
TopoDS_Face
  ├── OuterWire (boundary ngoài cùng của face)
  │     ├── Edge 1 (circular arc — top rim)
  │     ├── Edge 2 (seam edge)
  │     ├── Edge 3 (circular arc — bottom rim)
  │     └── Edge 4 (seam edge)
  │
  ├── InnerWire 1 (= cut feature boundary #1)
  │     ├── Edge A
  │     └── Edge B
  │
  └── InnerWire 2 (= cut feature boundary #2)
        ├── Edge C
        ├── Edge D
        └── Edge E
```

**Quy tắc:** Trên cylindrical face:
- **Outer wire** = boundary bao ngoài (chứa seam edges + rim circles)
- **Inner wires** = mỗi inner wire = 1 cut feature boundary

### C2.2 Lấy Inner Loops

```cpp
#include <BRepTools.hxx>
#include <TopExp_Explorer.hxx>

std::vector<TopoDS_Wire> GetInnerLoops(const TopoDS_Face& face) {
    TopoDS_Wire outerWire = BRepTools::OuterWire(face);

    std::vector<TopoDS_Wire> innerLoops;

    for (TopExp_Explorer exp(face, TopAbs_WIRE); exp.More(); exp.Next()) {
        TopoDS_Wire wire = TopoDS::Wire(exp.Current());
        if (!wire.IsSame(outerWire)) {
            innerLoops.push_back(wire);
        }
    }

    return innerLoops;
}
```

### C2.3 Verification: IsInnerWire bằng 2D Classifier

Phương pháp backup khi `BRepTools::OuterWire` không đáng tin cậy:

```cpp
#include <BRepTopAdaptor_FClass2d.hxx>

bool IsInnerWire(const TopoDS_Face& face, const TopoDS_Wire& wire) {
    double tol = BRep_Tool::Tolerance(face);

    // Build single-wire face
    BRep_Builder bb;
    TopoDS_Face testFace;
    Handle(Geom_Surface) surf = BRep_Tool::Surface(face);
    bb.MakeFace(testFace, surf, tol);
    bb.Add(testFace, wire);

    BRepTopAdaptor_FClass2d classifier(testFace, tol);
    TopAbs_State state = classifier.PerformInfinitePoint();

    // Inner wire: infinite point nằm BÊN TRONG loop → TopAbs_IN
    return (state == TopAbs_IN);
}
```

### C2.4 Xử lý Multiple Face Fragments

Khi main face bị split, inner loops nằm trên TỪNG fragment:

```cpp
std::vector<TopoDS_Wire> GetAllInnerLoopsOnTube(
    const TubeFaceGroup& tubeGroup) {

    std::vector<TopoDS_Wire> allLoops;

    for (const TopoDS_Face& fragment : tubeGroup.fragments) {
        auto loops = GetInnerLoops(fragment);
        allLoops.insert(allLoops.end(), loops.begin(), loops.end());
    }

    return allLoops;
}
```

### C2.5 Đặc biệt: Outer Wire trên Cylinder

Outer wire trên cylindrical face của ống luôn chứa:
- 2 **circular edges** (rim trên + rim dưới ống)
- 2 **seam edges** (đường nối U=0 với U=2π)

Seam edges có đặc điểm:
- `BRep_Tool::IsClosed(edge, face)` = true
- Có 2 PCurves trên cùng face (1 ở U=0, 1 ở U=2π)

```cpp
bool IsSeamEdge(const TopoDS_Edge& edge, const TopoDS_Face& face) {
    return BRep_Tool::IsClosed(edge, face);
}
```

### C2.6 Full Pipeline: Shape → Cut Feature Boundaries

```cpp
struct CutFeatureBoundary {
    TopoDS_Wire wire;        // inner loop = cut boundary
    TopoDS_Face hostFace;    // face chứa loop này
    int edgeCount;
};

std::vector<CutFeatureBoundary> ExtractAllCutBoundaries(
    const TopoDS_Shape& tubeShape) {

    // 1. Find cylindrical faces, group fragments
    auto cylFaces = FindCylindricalFaces(tubeShape);
    auto groups = GroupFragments(cylFaces);

    if (groups.empty()) return {};

    // 2. Main tube = group[0] (largest area, outer)
    const TubeFaceGroup& mainGroup = groups[0];

    // 3. Extract inner loops from all fragments
    std::vector<CutFeatureBoundary> boundaries;

    for (const TopoDS_Face& face : mainGroup.fragments) {
        auto innerLoops = GetInnerLoops(face);
        for (const TopoDS_Wire& wire : innerLoops) {
            CutFeatureBoundary cb;
            cb.wire = wire;
            cb.hostFace = face;
            cb.edgeCount = 0;

            // Count edges
            for (TopExp_Explorer exp(wire, TopAbs_EDGE);
                 exp.More(); exp.Next()) {
                cb.edgeCount++;
            }

            boundaries.push_back(cb);
        }
    }

    return boundaries;
}
```

---

## Tóm tắt

| Bước | API chính | Output |
|------|-----------|--------|
| Tìm cylindrical faces | `GeomAdaptor_Surface::GetType()` | List of CylFaceInfo |
| Group fragments | Compare radius + axis | TubeFaceGroup |
| Identify outer vs bore | Compare radii | Main group selected |
| Get outer wire | `BRepTools::OuterWire(face)` | Wire to exclude |
| Get inner loops | `TopExp_Explorer(face, TopAbs_WIRE)` | Cut boundaries |
| Verify inner | `BRepTopAdaptor_FClass2d` | Confirm inner |

---

## References

- OCCT Dev Forum: Inner and Outer Wire detection
- BRepTools::OuterWire documentation
- BRepTopAdaptor_FClass2d — 2D point classifier
- Analysis Situs — feature recognition base
