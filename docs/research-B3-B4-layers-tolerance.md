# Research B3-B4: DXF Layer Convention & Tolerance Handling

Date: 2026-06-04
Status: Complete

---

## B3. DXF Layer Convention cho Tube Cutting

### B3.1 Layer Names chuẩn công nghiệp

Không có tiêu chuẩn DXF chính thức cho layer names, nhưng ngành laser cutting có convention phổ biến:

| Layer Name | Operation | Mô tả |
|------------|-----------|--------|
| `Cut` / `CUT` | Through-cut | Cắt xuyên hoàn toàn |
| `Engrave` / `ENGRAVE` | Vector engrave | Khắc sâu (power thấp hơn cut) |
| `Mark` / `MARK` | Surface mark | Đánh dấu bề mặt, không xuyên |
| `Etch` / `ETCH` | Light etch | Xước nhẹ bề mặt |
| `Score` / `Fold` / `FOLD` | Score line | Rạch để gấp (sheet metal) |
| `Drill` / `HOLE` | Drill/pierce | Đâm xuyên tại 1 điểm |
| `Construction` / `Ref` | Ignore | Đường tham chiếu, không gia công |

### B3.2 Color-based Convention (ACI — AutoCAD Color Index)

Một số phần mềm dùng color thay vì layer name để phân loại operation:

| ACI Code | Color | Typical Operation |
|----------|-------|-------------------|
| 1 | Red | Cut (through) |
| 2 | Yellow | Engrave (low power) |
| 3 | Green | Mark (surface only) |
| 4 | Cyan | Score / Fold |
| 5 | Blue | Drill |
| 6 | Magenta | Special (user-defined) |
| 7 | White/Black | Construction (ignore) |

**Phần mềm cụ thể:**
- **LightBurn**: Dùng layer `C00`–`C29` (color-indexed)
- **RDWorks / Ruida**: Phân loại bằng color number
- **Lantek, SigmaNest, ProNest**: Dùng layer name, map qua config

### B3.3 Process Parameters per Layer

Mỗi layer/operation cần parameter set khác nhau:

```cpp
struct LayerProcessParams {
    std::string layerName;
    CutOperation operation;   // CUT, ENGRAVE, MARK, DRILL, IGNORE

    // Laser parameters
    double power;            // % hoặc Watts
    double speed;            // mm/min
    double frequency;        // Hz (cho pulsed mode)
    int passes;              // số lần cắt lặp (thường 1)

    // Process specifics
    bool throughCut;         // cắt xuyên?
    double focusOffset;      // offset focal point (mm)
    GasType assistGas;       // O2, N2, Air
    double gasPressure;      // bar
};

enum CutOperation {
    OP_CUT,          // through-cut, full power
    OP_ENGRAVE,      // vector engrave, reduced power
    OP_MARK,         // surface mark, very low power
    OP_DRILL,        // stationary pierce
    OP_SCORE,        // partial depth cut
    OP_IGNORE        // skip — construction geometry
};
```

### B3.4 Layer Classification Algorithm

Thứ tự kiểm tra khi import DXF:

```cpp
CutOperation ClassifyLayer(const std::string& layerName, int aciColor) {
    // 1. Layer name match (case-insensitive)
    std::string lower = ToLower(layerName);

    if (Contains(lower, "cut"))       return OP_CUT;
    if (Contains(lower, "engrav"))    return OP_ENGRAVE;
    if (Contains(lower, "mark"))      return OP_MARK;
    if (Contains(lower, "etch"))      return OP_MARK;
    if (Contains(lower, "score"))     return OP_SCORE;
    if (Contains(lower, "fold"))      return OP_SCORE;
    if (Contains(lower, "drill"))     return OP_DRILL;
    if (Contains(lower, "hole"))      return OP_DRILL;
    if (Contains(lower, "ref"))       return OP_IGNORE;
    if (Contains(lower, "construct")) return OP_IGNORE;

    // 2. ACI color fallback
    switch (aciColor) {
        case 1: return OP_CUT;      // Red
        case 2: return OP_ENGRAVE;  // Yellow
        case 3: return OP_MARK;     // Green
        case 4: return OP_SCORE;    // Cyan
        case 5: return OP_DRILL;    // Blue
        case 7: return OP_IGNORE;   // White
        default: break;
    }

    // 3. Default: treat as cut (safest for production)
    return OP_CUT;
}
```

### B3.5 Multi-layer DXF cho Tube Cutting

Trong thực tế tube cutting, DXF thường chứa:

```
Layer "Cut"      → contour ngoài + lỗ xuyên
Layer "Engrave"  → text, logo, serial number
Layer "Mark"     → vạch dấu vị trí hàn, vạch căn chỉnh
Layer "Ref"      → outline ống (unrolled tube boundary) — KHÔNG cắt
```

**Ống unrolled reference:**
- Nhiều phần mềm vẽ DXF cho tube cutting bao gồm 1 rectangle trên layer "Ref"
  đại diện cho bề mặt ống trải phẳng (width = chu vi, height = chiều dài ống)
- Rectangle này dùng để căn chỉnh pattern, KHÔNG được cắt

---

## B4. Tolerance Handling khi Import

### B4.1 Tolerance Values cho Laser Cutting

| Tolerance Type | Giá trị | Mục đích |
|---------------|---------|----------|
| Gap close (standard) | 0.05 mm | Nối endpoint gần nhau thành contour |
| Gap close (tight) | 0.01 mm | Precision laser (kerf ~0.1mm) |
| Gap close (loose) | 0.1 mm | Plasma, file bẩn |
| Point coincidence | 1e-6 mm | Hai điểm coi là trùng nhau |
| Zero-length entity | 0.001 mm | Entity ngắn hơn → xóa |
| Micro-segment | kerf/2 | Feature nhỏ hơn kerf → vô nghĩa |
| Duplicate merge | 1e-4 mm | Phát hiện entity trùng lặp |
| Arc chord error | 0.005–0.01 mm | Sai số khi rời rạc hóa arc |
| Tangency enforcement | 0.5° | Góc nhỏ hơn → coi là tiếp tuyến |

### B4.2 Contour Chain Building (Gap Closing)

**Mục tiêu:** Từ danh sách entities rời rạc → tạo closed contours liên tục.

**Algorithm:**

```cpp
struct Segment {
    int id;
    Point2D pStart, pEnd;
    bool used = false;
    // ... geometry data (line/arc/spline params)
};

struct Contour {
    std::vector<Segment*> segments;
    bool closed;
};

// Spatial index cho endpoint lookup nhanh
class EndpointIndex {
    // Grid-based spatial hash, cell size = 2 × gap_tol
    double cellSize;
    std::unordered_map<GridKey, std::vector<EndpointRef>> grid;

public:
    EndpointRef FindNearest(Point2D pt, double tolerance);
};

std::vector<Contour> BuildContours(std::vector<Segment>& segments,
                                    double gapTol = 0.05) {
    EndpointIndex index;
    for (auto& seg : segments) {
        index.Insert(seg.pStart, {seg.id, START});
        index.Insert(seg.pEnd,   {seg.id, END});
    }

    std::vector<Contour> contours;

    // Seed từ segment dài nhất (ít chance là micro-segment)
    SortByLengthDescending(segments);

    for (auto& seed : segments) {
        if (seed.used) continue;
        seed.used = true;

        Contour chain;
        chain.segments.push_back(&seed);
        Point2D tip = seed.pEnd;

        // Grow forward
        while (true) {
            auto match = index.FindNearest(tip, gapTol);
            if (!match.valid || match.segment->used) break;

            Segment* next = match.segment;
            next->used = true;

            // Orient: matched endpoint nối vào tip
            if (match.whichEnd == END) {
                next->Reverse();  // flip start↔end
            }

            // Nếu gap > point_coincidence → chèn micro-line bridge
            double gap = Distance(tip, next->pStart);
            if (gap > 1e-6 && gap <= gapTol) {
                chain.segments.push_back(MakeBridgeLine(tip, next->pStart));
            }

            chain.segments.push_back(next);
            tip = next->pEnd;
        }

        // Check closure
        double closeDist = Distance(tip, chain.segments[0]->pStart);
        chain.closed = (closeDist <= gapTol);
        if (chain.closed && closeDist > 1e-6) {
            chain.segments.push_back(
                MakeBridgeLine(tip, chain.segments[0]->pStart));
        }

        contours.push_back(chain);
    }

    return contours;
}
```

**Key design decisions:**
- Dùng **nearest match** (không phải first match) — tránh Bug Pattern #2
- Grow cả 2 hướng từ seed nếu cần (forward + backward)
- Bridge gaps bằng micro-line segments (logged cho user review nếu gap > 0.5mm)

### B4.3 Duplicate Entity Removal

```cpp
bool AreDuplicates(const Segment& a, const Segment& b, double tol = 1e-4) {
    if (a.type != b.type) return false;

    switch (a.type) {
    case LINE:
        // Check cả 2 hướng
        return (Dist(a.pStart, b.pStart) < tol && Dist(a.pEnd, b.pEnd) < tol)
            || (Dist(a.pStart, b.pEnd) < tol && Dist(a.pEnd, b.pStart) < tol);

    case ARC:
        return Dist(a.center, b.center) < tol
            && fabs(a.radius - b.radius) < tol
            && fabs(NormalizeAngle(a.startAngle - b.startAngle)) < 1e-4
            && fabs(NormalizeAngle(a.endAngle - b.endAngle)) < 1e-4;

    case CIRCLE:
        return Dist(a.center, b.center) < tol
            && fabs(a.radius - b.radius) < tol;

    default:
        return false;
    }
}

void RemoveDuplicates(std::vector<Segment>& segments) {
    // Bucket by (rounded centroid, type) để tránh O(n²)
    auto buckets = BucketByProximity(segments, 0.01);
    std::vector<int> toRemove;

    for (auto& bucket : buckets) {
        for (int i = 0; i < bucket.size(); ++i) {
            for (int j = i + 1; j < bucket.size(); ++j) {
                if (AreDuplicates(*bucket[i], *bucket[j])) {
                    toRemove.push_back(bucket[j]->id);
                }
            }
        }
    }

    RemoveByIds(segments, toRemove);
}
```

### B4.4 Geometric Healing Pipeline

```
Raw Entities (từ DXF parser)
    │
    ▼
[1] Remove zero-length entities (< 0.001 mm)
    │
    ▼
[2] Remove exact duplicates (tol = 1e-4 mm)
    │
    ▼
[3] Merge overlapping collinear segments
    │
    ▼
[4] Build contour chains (gap_tol = 0.05 mm)
    │
    ▼
[5] Remove micro-segments (< kerf/2)
    │
    ▼
[6] Normalize contour direction (outer=CCW, hole=CW)
    │
    ▼
[7] Self-intersection check (warning only)
    │
    ▼
Clean Contours → ready for Surface Wrap / Toolpath
```

### B4.5 Contour Direction Normalization

Dùng shoelace formula (signed area) để xác định CW/CCW:

```cpp
double SignedArea(const Contour& contour) {
    // Flatten arcs → polyline trước
    auto pts = contour.ToPolyline(/*chordTol=*/ 0.005);
    double area = 0.0;
    int n = pts.size();
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        area += pts[i].x * pts[j].y;
        area -= pts[j].x * pts[i].y;
    }
    return area / 2.0;
}

void NormalizeContourDirections(std::vector<Contour>& contours) {
    // 1. Xác định nesting (ai chứa ai)
    for (auto& c : contours) {
        int depth = 0;
        Point2D sample = c.SampleInteriorPoint();
        for (auto& other : contours) {
            if (&other == &c) continue;
            if (other.Contains(sample)) depth++;
        }
        c.nestingDepth = depth;
        c.isOuter = (depth % 2 == 0);  // even depth = outer
        c.isHole  = (depth % 2 == 1);  // odd depth = hole
    }

    // 2. Normalize direction
    for (auto& c : contours) {
        double area = SignedArea(c);
        if (c.isOuter && area < 0) c.Reverse();  // outer → CCW (area > 0)
        if (c.isHole  && area > 0) c.Reverse();  // hole  → CW  (area < 0)
    }
}
```

**Tại sao quan trọng:**
- Kerf compensation: offset INSIDE cho hole (CW), offset OUTSIDE cho outer (CCW)
- Lead-in direction: phụ thuộc vào CW/CCW
- G-code: G2 (CW) vs G3 (CCW) tùy convention

### B4.6 Self-Intersection Detection

Chạy sau healing, mục đích warning (không tự sửa):

```cpp
bool HasSelfIntersection(const Contour& contour) {
    // Flatten → polyline segments
    auto segments = contour.ToLineSegments(/*chordTol=*/ 0.005);

    // Sweep-line algorithm (Shamos-Hoey test: O(n log n))
    // Hoặc brute-force O(n²) cho contours nhỏ (< 1000 segments)
    for (int i = 0; i < segments.size(); ++i) {
        for (int j = i + 2; j < segments.size(); ++j) {
            if (j == (i + segments.size() - 1) % segments.size())
                continue;  // adjacent segments share endpoint
            if (SegmentsIntersect(segments[i], segments[j])) {
                return true;
            }
        }
    }
    return false;
}
```

Nếu phát hiện self-intersection → cảnh báo user, KHÔNG tự động sửa (có thể là design intent).

### B4.7 OCCT Shape Healing (cho STEP import)

OCCT có sẵn healing toolkit cho BRep shapes:

```cpp
#include <ShapeFix_Shape.hxx>
#include <ShapeFix_Wire.hxx>
#include <ShapeAnalysis_FreeBounds.hxx>

// 1. Connect loose edges → wires
Handle(TopTools_HSequenceOfShape) edges = /* extracted edges */;
Handle(TopTools_HSequenceOfShape) wires;

ShapeAnalysis_FreeBounds::ConnectEdgesToWires(
    edges,
    /*tolerance=*/ 0.05,         // gap close tolerance (mm)
    /*shared=*/    Standard_False,
    wires);

// 2. Full shape healing
ShapeFix_Shape fixer;
fixer.Init(importedShape);
fixer.SetPrecision(0.05);       // working precision
fixer.SetMinTolerance(1e-6);    // floor
fixer.SetMaxTolerance(0.1);     // ceiling
fixer.Perform();
TopoDS_Shape healed = fixer.Shape();

// 3. Wire-level fixes
ShapeFix_Wire wireFixer;
wireFixer.Load(wire);
wireFixer.SetPrecision(0.05);
wireFixer.FixReorder();          // sort edges into connected order
wireFixer.FixConnected();        // snap near-coincident vertices
wireFixer.FixClosed();           // ensure start == end
```

### B4.8 Default Parameters (Recommended)

```cpp
struct ImportConfig {
    // Gap closing
    double gapCloseTol        = 0.05;    // mm
    double pointCoincidenceTol = 1e-6;   // mm

    // Entity filtering
    double zeroLengthTol      = 0.001;   // mm
    double microSegmentFactor = 0.5;     // × kerf_width

    // Arc handling
    double chordHeightTol     = 0.005;   // mm (for tessellation)
    double tangencyAngleTol   = 0.5;     // degrees

    // Duplicate detection
    double duplicateTol       = 1e-4;    // mm

    // Kerf (material-dependent)
    double kerfWidth          = 0.15;    // mm (fiber laser, thin metal)
};
```

---

## References

- Almacam DXF/DWG Import — improved algorithms for gap closing
- KerfAdjuster — stitch gap default 0.05mm
- OMAX GlobalMax — zero-length threshold 0.0001"
- OCCT Shape Healing Guide — ShapeFix, ShapeAnalysis
- Rivcut — laser kerf width by process type
- Xometry — minimum feature size guidelines
