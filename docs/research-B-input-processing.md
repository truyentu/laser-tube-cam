# Research B: Input Processing cho Laser Tube Cutting

Date: 2026-06-04
Status: Complete research — đủ cơ sở cho architecture design

---

## Tổng quan

Input Processing là layer đầu tiên của CAM pipeline. Nhận file từ user (STEP 3D hoặc DXF 2D),
parse → validate → heal → output clean geometry sẵn sàng cho Feature Recognition (Section C)
hoặc Surface Wrapping (Section E).

```
User File
  │
  ├── STEP (3D) ──→ [B1] STEP Reader ──→ [B6] Assembly Resolver ──→ TopoDS_Shape (tubes)
  │                                                                        │
  │                                                                        ▼
  │                                                          [B4] Tolerance Healing
  │                                                                        │
  │                                                                        ▼
  │                                                              Clean BRep Geometry
  │
  └── DXF (2D) ──→ [B2] DXF Parser ──→ [B3] Layer Classification
                                              │
                                              ▼
                                    [B5] Units Detection
                                              │
                                              ▼
                                    [B4] Gap Closing + Healing
                                              │
                                              ▼
                                    Closed Contours (ready for wrap)
```

---

## B1. STEP Import — Phân biệt ống vs solid khác

### B1.1 Hai cách đọc STEP trong OCCT

**Cách 1: STEPControl_Reader (đơn giản, flat)**

Đọc tất cả shapes thành 1 compound. Mất thông tin assembly hierarchy.

```cpp
#include <STEPControl_Reader.hxx>

STEPControl_Reader reader;
IFSelect_ReturnStatus stat = reader.ReadFile("tube_assembly.step");

if (stat == IFSelect_RetDone) {
    reader.TransferRoots();  // transfer tất cả root entities
    TopoDS_Shape compound = reader.OneShape();
    // compound chứa tất cả solids — cần tự phân loại
}
```

**Cách 2: XDE Framework (đầy đủ, có hierarchy)**

Giữ nguyên assembly tree, colors, names, materials. Cần cho file có nhiều ống + fixtures.

```cpp
#include <XCAFApp_Application.hxx>
#include <XCAFDoc_DocumentTool.hxx>
#include <XCAFDoc_ShapeTool.hxx>
#include <STEPCAFControl_Reader.hxx>
#include <TDF_LabelSequence.hxx>

// 1. Tạo XDE document
Handle(XCAFApp_Application) app = XCAFApp_Application::GetApplication();
Handle(TDocStd_Document) doc;
app->NewDocument("MDTV-XCAF", doc);

// 2. Đọc STEP vào XDE document
STEPCAFControl_Reader cafReader;
cafReader.SetColorMode(true);
cafReader.SetNameMode(true);
cafReader.ReadFile("tube_assembly.step");
cafReader.Transfer(doc);

// 3. Truy cập ShapeTool — quản lý assembly tree
Handle(XCAFDoc_ShapeTool) shapeTool =
    XCAFDoc_DocumentTool::ShapeTool(doc->Main());

// 4. Lấy tất cả free shapes (top-level)
TDF_LabelSequence freeShapes;
shapeTool->GetFreeShapes(freeShapes);

// 5. Duyệt assembly tree
for (int i = 1; i <= freeShapes.Length(); ++i) {
    TDF_Label label = freeShapes.Value(i);

    if (shapeTool->IsAssembly(label)) {
        // Duyệt components
        TDF_LabelSequence components;
        shapeTool->GetComponents(label, components);
        for (int j = 1; j <= components.Length(); ++j) {
            TDF_Label comp = components.Value(j);
            TDF_Label refShape;
            shapeTool->GetReferredShape(comp, refShape);
            // refShape = shape thực, comp chứa location (transform)
            TopLoc_Location loc = shapeTool->GetLocation(comp);
            TopoDS_Shape shape = shapeTool->GetShape(refShape);
        }
    } else if (shapeTool->IsSimpleShape(label)) {
        TopoDS_Shape shape = shapeTool->GetShape(label);
        // Phân tích shape này
    }
}
```

### B1.2 Algorithm: Xác định shape nào là ống

Sau khi có danh sách shapes, cần phân loại: **tube** vs **fixture** vs **other**.

**Tiêu chí nhận diện ống:**

| Tiêu chí | Ống tròn | Ống vuông/chữ nhật | Fixture/other |
|-----------|----------|-------------------|---------------|
| Cylindrical face lớn | ✓ (>50% tổng area) | Không | Có thể có nhưng nhỏ |
| Aspect ratio | Length >> Diameter | Length >> Width | Thường compact |
| Planar faces song song | 2 end caps | 4 faces dọc + 2 caps | Random |
| Hollow (rỗng bên trong) | ✓ | ✓ | Thường solid |
| Symmetry quanh 1 trục | ✓ | ✓ | Không nhất thiết |

**Algorithm (MVP — đủ cho ống tròn + vuông):**

```cpp
struct TubeCandidate {
    TopoDS_Shape shape;
    gp_Ax1 axis;           // trục ống
    double radius;         // bán kính (cho ống tròn)
    double width, height;  // kích thước (cho ống vuông)
    double length;         // chiều dài
    TubeProfile profile;   // ROUND, SQUARE, RECTANGULAR
    double confidence;     // 0.0 - 1.0
};

enum TubeProfile { ROUND, SQUARE, RECTANGULAR, UNKNOWN };

TubeCandidate AnalyzeAsTube(const TopoDS_Shape& shape) {
    TubeCandidate result;
    result.shape = shape;
    result.confidence = 0.0;

    // Bước 1: Tìm cylindrical face lớn nhất
    TopoDS_Face maxCylFace;
    double maxCylArea = 0.0;
    double totalArea = 0.0;
    int cylFaceCount = 0;

    for (TopExp_Explorer ex(shape, TopAbs_FACE); ex.More(); ex.Next()) {
        TopoDS_Face face = TopoDS::Face(ex.Current());
        BRepAdaptor_Surface adaptor(face);

        GProp_GProps props;
        BRepGProp::SurfaceProperties(face, props);
        double area = props.Mass();
        totalArea += area;

        if (adaptor.GetType() == GeomAbs_Cylinder) {
            cylFaceCount++;
            if (area > maxCylArea) {
                maxCylArea = area;
                maxCylFace = face;
            }
        }
    }

    // Bước 2: Kiểm tra tiêu chí ống tròn
    if (maxCylArea / totalArea > 0.4) {
        BRepAdaptor_Surface surf(maxCylFace);
        gp_Cylinder cyl = surf.Cylinder();
        result.axis = cyl.Axis();
        result.radius = cyl.Radius();
        result.profile = ROUND;
        result.confidence = maxCylArea / totalArea;  // ~0.7-0.9 cho ống

        // Tính length từ bounding box dọc trục
        Bnd_Box bbox;
        BRepBndLib::Add(shape, bbox);
        // Project bbox lên trục → length
        result.length = ComputeLengthAlongAxis(bbox, result.axis);

        // Verify aspect ratio
        if (result.length > result.radius * 3.0) {
            result.confidence += 0.1;  // dài hơn 3x bán kính → chắc chắn hơn
        }
        return result;
    }

    // Bước 3: Kiểm tra tiêu chí ống vuông
    // Tìm nhóm planar faces song song
    std::vector<TopoDS_Face> planarFaces;
    for (TopExp_Explorer ex(shape, TopAbs_FACE); ex.More(); ex.Next()) {
        TopoDS_Face face = TopoDS::Face(ex.Current());
        BRepAdaptor_Surface adaptor(face);
        if (adaptor.GetType() == GeomAbs_Plane) {
            planarFaces.push_back(face);
        }
    }

    // Nhóm các planar face có normal song song
    // Nếu có 2 cặp (hoặc 3 cặp) → ống vuông/chữ nhật
    auto parallelGroups = GroupByParallelNormal(planarFaces, 1e-3);
    if (parallelGroups.size() >= 2) {
        // Kiểm tra aspect ratio
        // ... (xác định width, height, length)
        result.profile = RECTANGULAR;
        result.confidence = 0.7;
    }

    return result;
}
```

### B1.3 STEP Entity Structure (hiểu file format)

Trong STEP file (AP214/AP242), ống thường xuất hiện dưới dạng:

```
#100 = MANIFOLD_SOLID_BREP('TubeBody', #101);
#101 = CLOSED_SHELL('', (#102, #103, #104, ...));
#102 = ADVANCED_FACE('', (#wire1), #CylindricalSurface, .T.);
#103 = ADVANCED_FACE('', (#wire2), #Plane1, .T.);  -- end cap
```

- `MANIFOLD_SOLID_BREP` = 1 solid body
- `CLOSED_SHELL` = bao kín (watertight)
- `ADVANCED_FACE` = 1 mặt với surface geometry và boundary wires
- Surface types: `CYLINDRICAL_SURFACE`, `PLANE`, `CONICAL_SURFACE`, `B_SPLINE_SURFACE_WITH_KNOTS`

**Unit trong STEP:**

```
#1 = (LENGTH_UNIT() NAMED_UNIT(*) SI_UNIT(.MILLI., .METRE.));
```

OCCT tự động chuyển đổi unit khi import — output luôn ở mm (default).
Verify bằng: `Interface_Static::RVal("xstep.cascade.unit")` → 1.0 = mm.

---

## B2. DXF Import — Parsing Entities

### B2.1 Cấu trúc file DXF

DXF là text format (hoặc binary) gồm cặp group-code / value:

```
SECTION → HEADER   (biến hệ thống: units, limits...)
SECTION → TABLES   (layers, linetypes, styles...)
SECTION → BLOCKS   (block definitions)
SECTION → ENTITIES (geometry thực tế)
EOF
```

Mỗi entity có các group codes chung:
- Code 0: Entity type (LINE, ARC, ...)
- Code 8: Layer name
- Code 62: Color number (ACI 1-255)
- Code 6: Linetype

### B2.2 Entity Types — Chi tiết parsing

#### LINE

```
Group codes:
  10, 20, 30 = Start point (X, Y, Z)
  11, 21, 31 = End point (X, Y, Z)
```

Đơn giản nhất. Z luôn = 0 cho 2D tube pattern.

#### ARC

```
Group codes:
  10, 20, 30 = Center (X, Y, Z)
  40 = Radius
  50 = Start angle (degrees, CCW from +X)
  51 = End angle (degrees, CCW from +X)
```

**Lưu ý quan trọng:**
- Angles tính CCW
- Nếu end_angle < start_angle → arc đi qua 0° (wrap around)
- Arc length = radius × |end_angle - start_angle| (convert to radians)

```cpp
// Sampling arc → polyline points
void SampleArc(double cx, double cy, double r,
               double startDeg, double endDeg, int N,
               std::vector<Point2D>& pts) {
    double sa = startDeg * M_PI / 180.0;
    double ea = endDeg * M_PI / 180.0;
    if (ea < sa) ea += 2.0 * M_PI;  // wrap-around

    for (int i = 0; i <= N; ++i) {
        double t = sa + (ea - sa) * i / N;
        pts.push_back({cx + r * cos(t), cy + r * sin(t)});
    }
}
```

#### CIRCLE

```
Group codes:
  10, 20, 30 = Center
  40 = Radius
```

Circle = closed contour. Trong tube cutting: thường là lỗ tròn (cut feature).

#### LWPOLYLINE (Lightweight Polyline)

Entity phổ biến nhất trong DXF cho laser cutting. Chứa nhiều đoạn line + arc.

```
Group codes:
  90 = Number of vertices
  70 = Flags (bit 0 = closed)
  10, 20 = Vertex X, Y (lặp lại cho mỗi vertex)
  42 = Bulge factor (sau mỗi vertex, mặc định = 0)
```

**Bulge factor — chuyển đổi thành arc:**

```
bulge = tan(θ/4)

Trong đó θ = included angle (có dấu):
  bulge > 0 → arc CCW
  bulge < 0 → arc CW
  bulge = 0 → đoạn thẳng
  |bulge| = 1 → semicircle (180°)
```

**Công thức chuyển bulge → arc parameters:**

```cpp
struct ArcParams {
    double cx, cy;      // center
    double radius;
    double startAngle;  // radians
    double endAngle;    // radians
    bool ccw;
};

ArcParams BulgeToArc(double x1, double y1,
                     double x2, double y2, double bulge) {
    double theta = 4.0 * atan(bulge);           // included angle (signed)
    double dx = x2 - x1, dy = y2 - y1;
    double chord = hypot(dx, dy);
    double r = chord / (2.0 * sin(theta / 2.0)); // signed radius

    double alpha = atan2(dy, dx);               // chord direction
    double beta = alpha + (M_PI / 2.0 - theta / 2.0);

    double cx = x1 + r * cos(beta);
    double cy = y1 + r * sin(beta);

    return {cx, cy, fabs(r),
            atan2(y1 - cy, x1 - cx),
            atan2(y2 - cy, x2 - cx),
            bulge > 0};
}
```

**Ví dụ: Rounded rectangle (ống vuông có corner radius)**

Một rounded rectangle 100×50mm, corner radius 5mm sẽ encode như:

```
LWPOLYLINE, closed=1, 8 vertices:
  (5, 0)    bulge=0       → line to (95, 0)
  (95, 0)   bulge=0.4142  → arc (quarter circle, r=5) to (100, 5)
  (100, 5)  bulge=0       → line to (100, 45)
  (100, 45) bulge=0.4142  → arc to (95, 50)
  (95, 50)  bulge=0       → line to (5, 50)
  (5, 50)   bulge=0.4142  → arc to (0, 45)
  (0, 45)   bulge=0       → line to (0, 5)
  (0, 5)    bulge=0.4142  → arc to (5, 0) [closure]
```

(bulge = tan(90°/4) = tan(22.5°) ≈ 0.4142 cho quarter circle)

#### SPLINE (NURBS)

```
Group codes:
  70 = Flags (1=closed, 2=periodic, 4=rational, 8=planar)
  71 = Degree (thường = 3 cho cubic)
  72 = Number of knots
  73 = Number of control points
  74 = Number of fit points (optional)
  40 = Knot values (lặp lại)
  41 = Weights (lặp lại, nếu rational)
  10, 20, 30 = Control points (lặp lại)
  11, 21, 31 = Fit points (lặp lại, optional)
```

**Constraint:** num_knots = num_control_points + degree + 1

**Evaluation — De Boor's Algorithm:**

```cpp
// Find knot span: T[k] <= t < T[k+1]
int FindSpan(int n, int degree, double t, const double* knots) {
    if (t >= knots[n + 1]) return n;
    int lo = degree, hi = n + 1;
    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        (t < knots[mid]) ? hi = mid : lo = mid;
    }
    return lo;
}

// De Boor recursion
Point2D EvalSpline(double t, int degree,
                   const std::vector<double>& knots,
                   const std::vector<Point2D>& ctrlPts) {
    int n = ctrlPts.size() - 1;
    int k = FindSpan(n, degree, t, knots.data());

    std::vector<Point2D> d(degree + 1);
    for (int j = 0; j <= degree; ++j)
        d[j] = ctrlPts[k - degree + j];

    for (int r = 1; r <= degree; ++r) {
        for (int j = degree; j >= r; --j) {
            int i = k - degree + j;
            double alpha = (t - knots[i]) / (knots[i + degree - r + 1] - knots[i]);
            d[j].x = (1.0 - alpha) * d[j-1].x + alpha * d[j].x;
            d[j].y = (1.0 - alpha) * d[j-1].y + alpha * d[j].y;
        }
    }
    return d[degree];
}

// Tessellate spline → polyline
std::vector<Point2D> TessellateSpline(
    const std::vector<double>& knots,
    const std::vector<Point2D>& ctrlPts,
    int degree, double chordTol) {

    double tMin = knots[degree];
    double tMax = knots[ctrlPts.size()];

    // Adaptive subdivision (recursive bisection)
    std::vector<Point2D> result;
    AdaptiveSample(tMin, tMax, degree, knots, ctrlPts, chordTol, result);
    return result;
}
```

**Cho rational NURBS (weights ≠ 1):** Tính trong homogeneous space:
- Pw[i] = (w[i]·x[i], w[i]·y[i], w[i])
- Chạy De Boor trên Pw
- Chia x/w, y/w cuối cùng

#### ELLIPSE

```
Group codes:
  10, 20, 30 = Center
  11, 21, 31 = Major axis endpoint (relative to center!)
  40 = Ratio minor/major (0 < ratio ≤ 1.0)
  41 = Start parameter (0 for full)
  42 = End parameter (2π for full)
```

**Point on ellipse at parameter t:**

```cpp
Point2D EvalEllipse(double t,
                    Point2D center, Vec2D majorAxis, double ratio) {
    Vec2D minorAxis = {-majorAxis.y * ratio, majorAxis.x * ratio};
    return {
        center.x + cos(t) * majorAxis.x + sin(t) * minorAxis.x,
        center.y + cos(t) * majorAxis.y + sin(t) * minorAxis.y
    };
}
```

### B2.3 C++ DXF Libraries — So sánh

| Library | License | Ưu điểm | Nhược điểm |
|---------|---------|----------|------------|
| **dxflib** (QCAD) | GPL2/Commercial | Callback API đơn giản, battle-tested | SPLINE chỉ trả polyline approx |
| **libdxfrw** | GPL2 | Full entity support, dùng trong LibreCAD | Unmaintained upstream |
| **ezdxf** (Python) | MIT | Full NURBS, rất active | Python only |

**Đề xuất cho project này: dxflib** với commercial license (hoặc fork libdxfrw).

**dxflib usage pattern:**

```cpp
#include <dxflib/dl_dxf.h>
#include <dxflib/dl_creationadapter.h>

class TubeDxfFilter : public DL_CreationAdapter {
    std::string currentLayer;
    std::vector<DxfEntity> entities;

public:
    void addLine(const DL_LineData& d) override {
        entities.push_back(LineEntity{
            currentLayer, {d.x1, d.y1}, {d.x2, d.y2}});
    }

    void addArc(const DL_ArcData& d) override {
        entities.push_back(ArcEntity{
            currentLayer, {d.cx, d.cy}, d.radius,
            d.angle1, d.angle2});
    }

    void addCircle(const DL_CircleData& d) override {
        entities.push_back(CircleEntity{
            currentLayer, {d.cx, d.cy}, d.radius});
    }

    // LWPOLYLINE: nhận header trước, rồi từng vertex
    void addPolyline(const DL_PolylineData& d) override {
        currentPolyline = {d.number, d.flags & 1}; // closed?
    }
    void addVertex(const DL_VertexData& d) override {
        currentPolyline.vertices.push_back({d.x, d.y, d.bulge});
    }
    void endSequence() override {
        entities.push_back(currentPolyline);
    }

    void addSpline(const DL_SplineData& d) override {
        currentSpline = {d.degree, d.nKnots, d.nControl, d.flags};
    }
    void addKnot(const DL_KnotData& d) override {
        currentSpline.knots.push_back(d.k);
    }
    void addControlPoint(const DL_ControlPointData& d) override {
        currentSpline.ctrlPts.push_back({d.x, d.y, d.w});
    }

    void setAttributes(const DL_Attributes& attr) override {
        currentLayer = attr.getLayer();
    }
};

// Usage
DL_Dxf dxf;
TubeDxfFilter filter;
dxf.in("tube_pattern.dxf", &filter);
```

### B2.4 Block References (INSERT entity)

Nhiều CAD export đặt geometry trong BLOCK definitions, reference qua INSERT.

```
BLOCK "HOLE_PATTERN"
  CIRCLE center=(0,0) r=5
  CIRCLE center=(0,0) r=3
ENDBLK

INSERT "HOLE_PATTERN" at (100, 50) rotation=0 scale=1
INSERT "HOLE_PATTERN" at (200, 50) rotation=0 scale=1
```

**Phải resolve INSERT → explode thành actual geometry:**

```cpp
// Khi gặp INSERT entity:
// 1. Tìm BLOCK definition bằng block name
// 2. Clone tất cả entities trong block
// 3. Apply transform: translate + rotate + scale
// 4. Add vào entity list chính

Point2D TransformBlockEntity(Point2D local,
                             Point2D insertPt, double rotation, double scale) {
    double c = cos(rotation * M_PI / 180.0);
    double s = sin(rotation * M_PI / 180.0);
    return {
        insertPt.x + scale * (c * local.x - s * local.y),
        insertPt.y + scale * (s * local.x + c * local.y)
    };
}
```

