# Research H: Kerf Compensation cho Laser Tube Cutting

Date: 2026-06-05
Status: Complete

---

## Tổng quan

Kerf = bề rộng mạch cắt do laser tạo ra (0.1–0.5mm tùy công suất/vật liệu).
Kerf compensation = offset toolpath để part dimension chính xác sau khi cắt.

```
Design contour (part boundary)
    │
    ├── Outer: offset OUTWARD (+kerf/2)  → laser cắt NGOÀI design line
    └── Hole:  offset INWARD  (-kerf/2)  → laser cắt TRONG design line
    │
    ▼
Part dimension = Design dimension (exact)
```

---

## H1. Offset Direction Logic

### H1.1 Rules

| Contour type | Direction | Offset | Kerf side |
|-------------|-----------|--------|-----------|
| Outer (part boundary) | CCW | +kerf/2 (outward) | Scrap side |
| Hole | CW | -kerf/2 (inward) | Slug side |
| Island (inside hole) | CCW | +kerf/2 (outward) | Scrap side |

**Pattern:** Even nesting level → outward, Odd → inward.

### H1.2 Controller-Based vs CAM-Based

| Approach | Mechanism | Ưu | Nhược |
|----------|-----------|-----|-------|
| Controller (G41/G42) | Controller offset real-time | Flexible, change kerf on-the-fly | Requires controller support |
| CAM-based (pre-computed) | Output already-offset contour | Works on ANY controller | G-code tied to specific kerf |

**Đề xuất cho project này: CAM-based** (custom controller, không cần G41/G42).

### H1.3 CAM-Based Workflow

```cpp
// CAM pre-computes offset → output clean G1/G2/G3 (no G41/G42)
std::vector<Point2D> CompensateKerf(
    const std::vector<Point2D>& contour,
    double kerfWidth,
    bool isHole) {

    double offset = kerfWidth / 2.0;
    if (isHole) offset = -offset;  // inward for holes

    return OffsetContour(contour, offset);
}
```

---

## H2. Offset trong Unwrapped 2D Space

### H2.1 Key Insight: Exact cho Cylinder

```
Cylinder (K=0, developable):
  2D Euclidean offset in (u,v) space = exact geodesic offset on 3D surface

Proof:
  Isometric mapping preserves distances
  → perpendicular distance d in 2D = perpendicular distance d on surface
  → offset contour in 2D wraps to correct offset contour on cylinder
```

**Kết luận:** Offset TRƯỚC khi wrap (trong 2D) → kết quả chính xác 100%.

### H2.2 Per Profile Type

| Profile | 2D offset accuracy | Ghi chú |
|---------|-------------------|---------|
| Round cylinder | Exact | Isometric mapping |
| Rectangular (flat faces) | Exact per face | Mỗi face = plane |
| Corner radius zone | ~Exact | Error << kerf for small r |
| Elliptical cylinder | Exact | K=0, developable |
| Stadium (oval) | Exact (piecewise) | Flat + semi-circular = both developable |

### H2.3 Offset Algorithm (Per-Segment)

```cpp
// Offset 1 line segment by distance d (perpendicular)
std::pair<Point2D, Point2D> OffsetLineSegment(
    const Point2D& p1, const Point2D& p2, double d) {

    // Normal vector (perpendicular, pointing left of travel)
    double dx = p2.x - p1.x;
    double dy = p2.y - p1.y;
    double len = hypot(dx, dy);
    double nx = -dy / len;  // left normal
    double ny = dx / len;

    return {
        {p1.x + nx * d, p1.y + ny * d},
        {p2.x + nx * d, p2.y + ny * d}
    };
}

// Offset 1 arc segment by distance d
ArcSegment OffsetArc(const ArcSegment& arc, double d) {
    // Arc offset = same center, radius ± d
    // CW arc: offset left = radius + d (expand)
    // CCW arc: offset left = radius + d (expand)
    // Actually: "left of travel" depends on arc direction

    double newRadius;
    if (arc.ccw) {
        newRadius = arc.radius + d;  // CCW, left = outward
    } else {
        newRadius = arc.radius - d;  // CW, left = inward
    }

    // If newRadius < 0: arc collapses (feature too small for kerf)
    if (newRadius < 0) {
        // WARNING: feature smaller than kerf — cannot compensate
        newRadius = 0.001;  // degenerate
    }

    return {arc.center, newRadius, arc.startAngle, arc.endAngle, arc.ccw};
}
```

---

## H3. Corner Handling

### H3.1 Problem

```
Convex corner (outside turn):
  Offset segments DON'T MEET → gap → need INSERT (arc/miter/square)

Concave corner (inside turn):
  Offset segments OVERLAP → intersection → need TRIM
```

### H3.2 Three Strategies

**1. Arc Insert (Recommended cho laser):**
```
Insert circular arc at convex corner:
  Center = original vertex
  Radius = |offset| = kerf/2
  Tangent to both offset segments

Pro: smooth path, no velocity discontinuity
Con: slightly longer path
```

**2. Miter (extend to intersection):**
```
Extend both segments until they meet at a point

Pro: sharp corner preserved
Con: spike at acute angles → miter limit needed
     Velocity discontinuity at sharp point
```

**3. Square/Truncate:**
```
Flat cap perpendicular to angle bisector

Pro: bounded extension
Con: rarely used for laser cutting
```

### H3.3 Implementation — Arc Insert at Convex Corners

```cpp
struct OffsetCorner {
    Point2D center;         // original vertex
    double radius;          // = |offset|
    double startAngle;      // tangent to segment before
    double endAngle;        // tangent to segment after
    bool ccw;               // arc direction
};

OffsetCorner ComputeArcInsert(
    const Point2D& prevEnd,      // end of offset segment i
    const Point2D& nextStart,    // start of offset segment i+1
    const Point2D& originalVtx,  // original corner vertex
    double offset) {

    OffsetCorner corner;
    corner.center = originalVtx;
    corner.radius = fabs(offset);

    // Angles from center to segment endpoints
    corner.startAngle = atan2(prevEnd.y - originalVtx.y,
                              prevEnd.x - originalVtx.x);
    corner.endAngle = atan2(nextStart.y - originalVtx.y,
                            nextStart.x - originalVtx.x);

    // Direction: same as contour direction (CCW for outer)
    corner.ccw = (offset > 0);  // outward offset → CCW arcs at corners

    return corner;
}
```

### H3.4 Concave Corner — Trim to Intersection

```cpp
// At concave corner: find intersection of 2 offset segments
std::optional<Point2D> TrimConcaveCorner(
    const Point2D& seg1Start, const Point2D& seg1End,
    const Point2D& seg2Start, const Point2D& seg2End) {

    // Line-line intersection
    double x1 = seg1Start.x, y1 = seg1Start.y;
    double x2 = seg1End.x, y2 = seg1End.y;
    double x3 = seg2Start.x, y3 = seg2Start.y;
    double x4 = seg2End.x, y4 = seg2End.y;

    double denom = (x1-x2)*(y3-y4) - (y1-y2)*(x3-x4);
    if (fabs(denom) < 1e-10) return std::nullopt;  // parallel

    double t = ((x1-x3)*(y3-y4) - (y1-y3)*(x3-x4)) / denom;

    return Point2D{x1 + t*(x2-x1), y1 + t*(y2-y1)};
}
```

### H3.5 Self-Intersection Removal

Offset phức tạp có thể tạo loops tự giao:

```cpp
// Dùng Clipper2 library (recommended)
#include <clipper2/clipper.h>

std::vector<Point2D> OffsetContourClean(
    const std::vector<Point2D>& contour,
    double offset) {

    using namespace Clipper2Lib;

    // Convert to Clipper paths (scale to integer: ×1000 for μm precision)
    Path64 path;
    for (const auto& p : contour) {
        path.push_back(Point64(
            (int64_t)(p.x * 1000),
            (int64_t)(p.y * 1000)));
    }

    ClipperOffset co;
    co.AddPath(path, JoinType::Round, EndType::Polygon);

    Paths64 result;
    co.Execute(offset * 1000, result);  // offset in scaled units

    // Convert back
    if (result.empty()) return {};

    std::vector<Point2D> output;
    for (const auto& pt : result[0]) {
        output.push_back({pt.x / 1000.0, pt.y / 1000.0});
    }
    return output;
}
```

**Clipper2 handles automatically:**
- Arc insert at convex corners (JoinType::Round)
- Trim at concave corners
- Self-intersection removal
- Degenerate contour handling (feature smaller than offset)

---

## H4. Variable Kerf

### H4.1 Factors Affecting Kerf Width

| Factor | Effect | Magnitude |
|--------|--------|-----------|
| Material thickness | Thicker → wider kerf | 0.1mm (thin) → 0.5mm (thick) |
| Cutting speed | Slower → wider kerf | ±10-20% |
| Laser power | Higher → wider kerf | ±5-10% |
| Focus position | Off-focus → wider kerf | ±15% |
| Beam angle to surface | Oblique → wider effective kerf | cos(angle) factor |
| Assist gas type | O2 wider than N2 | ±10% |

### H4.2 On Rectangular Tube

```
Flat faces:   kerf = constant (laser perpendicular)
Corner zones: kerf may increase slightly (speed reduction)

Practical:
  Speed at corner = 30-50% of flat speed (see D3 research)
  → kerf at corner ≈ 1.2-1.5× kerf on flat
  → For kerf = 0.2mm: corner kerf ≈ 0.24-0.30mm
  → Difference = 0.04-0.1mm ≈ within typical tolerance
```

### H4.3 Implementation (Variable Kerf)

```cpp
// Kerf as function of v-position (for rect tube with corners)
double GetKerfAtPosition(double v, const TubeGeometry& tube,
                          double baseKerf) {
    // Check if v is in corner arc zone
    if (IsInCornerArc(v, tube)) {
        // Corner speed is lower → kerf slightly wider
        double cornerFactor = 1.2;  // empirical, calibrate per machine
        return baseKerf * cornerFactor;
    }
    return baseKerf;
}

// Variable offset: different offset at each point
std::vector<Point2D> VariableKerfOffset(
    const std::vector<Point2D>& contour,
    const TubeGeometry& tube,
    double baseKerf,
    bool isHole) {

    // For MVP: just use constant kerf (error < 0.05mm typically)
    // For production: interpolate per-point kerf
    std::vector<Point2D> result;

    for (int i = 0; i < contour.size(); ++i) {
        double localKerf = GetKerfAtPosition(contour[i].y, tube, baseKerf);
        double offset = localKerf / 2.0;
        if (isHole) offset = -offset;

        // Compute local normal
        int prev = (i - 1 + contour.size()) % contour.size();
        int next = (i + 1) % contour.size();
        Vec2D tangent = Normalize(contour[next] - contour[prev]);
        Vec2D normal = {-tangent.y, tangent.x};  // left normal

        result.push_back({
            contour[i].x + normal.x * offset,
            contour[i].y + normal.y * offset
        });
    }

    // Clean self-intersections
    return RemoveSelfIntersections(result);
}
```

### H4.4 MVP Recommendation

```
Phase 1: Constant kerf (single value from material database)
  → Sufficient for 95% of tube cutting applications
  → Error ≈ 0.02-0.05mm (within laser cutting tolerance)

Phase 2: Variable kerf (per-zone correction)
  → Only needed for precision work on thick rectangular tubes
  → Requires calibration cuts per machine/material combination
```

---

## H5. Geodesic vs Euclidean Offset

### H5.1 Mathematical Justification

**On developable surface (K=0):**
```
Isometric mapping φ: Surface → Plane preserves:
  - Distances: d_surface(P, Q) = d_plane(φ(P), φ(Q))
  - Angles: angle on surface = angle on plane
  - Areas: area on surface = area on plane

Therefore:
  Perpendicular distance d on plane = perpendicular distance d on surface
  → 2D Euclidean offset = geodesic offset on surface
  → EXACT for all developable tubes (cylinder, elliptic, stadium, rect faces)
```

### H5.2 Proof for Cylinder

```
Cylinder unwrap: (x, θ) → (u=x, v=Rθ)

Metric: ds² = dx² + R²dθ² = du² + dv²  (flat metric!)

Normal vector to contour in (u,v) = normal vector to contour on surface
Offset by d in (u,v) = move perpendicular by d on surface

QED: 2D offset is exact.
```

### H5.3 When 2D Offset is NOT Exact

| Surface | K | 2D offset exact? |
|---------|---|-----------------|
| Cylinder (round) | 0 | ✓ Yes |
| Elliptic cylinder | 0 | ✓ Yes |
| Flat face (rect) | 0 | ✓ Yes |
| Corner radius arc | 0 | ✓ Yes |
| Sphere / Ellipsoid | > 0 | ✗ No |
| Saddle / Hyperboloid | < 0 | ✗ No |

**For all tube profiles in scope (round, rect, elliptic, oval): 2D offset IS exact.**

---

## H6. Auto-Detect Inside/Outside

### H6.1 Algorithm Pipeline

```cpp
struct CompensatedContour {
    std::vector<Point2D> offsetContour;
    bool isHole;
    int nestingLevel;
    double kerfUsed;
};

std::vector<CompensatedContour> AutoKerfCompensate(
    std::vector<Contour>& contours,
    double kerfWidth) {

    // 1. Compute signed area → determine winding
    for (auto& c : contours) {
        c.signedArea = SignedArea(c.points);
    }

    // 2. Build nesting hierarchy
    BuildNestingHierarchy(contours);  // assigns nestingLevel, parent

    // 3. Normalize winding direction
    for (auto& c : contours) {
        bool wantCCW = (c.nestingLevel % 2 == 0);  // outer=CCW, hole=CW
        if (wantCCW && c.signedArea < 0) {
            std::reverse(c.points.begin(), c.points.end());
            c.signedArea = -c.signedArea;
        } else if (!wantCCW && c.signedArea > 0) {
            std::reverse(c.points.begin(), c.points.end());
            c.signedArea = -c.signedArea;
        }
    }

    // 4. Apply offset
    std::vector<CompensatedContour> results;
    for (const auto& c : contours) {
        double offset = kerfWidth / 2.0;
        if (c.nestingLevel % 2 == 1) offset = -offset;  // hole = inward

        CompensatedContour cc;
        cc.offsetContour = OffsetContourClean(c.points, offset);
        cc.isHole = (c.nestingLevel % 2 == 1);
        cc.nestingLevel = c.nestingLevel;
        cc.kerfUsed = kerfWidth;

        // 5. Validate: offset contour should not collapse
        if (cc.offsetContour.size() < 3) {
            // WARNING: feature too small for kerf compensation
            // Use original contour without offset
            cc.offsetContour = c.points;
        }

        results.push_back(cc);
    }

    return results;
}
```

### H6.2 Edge Cases

| Case | Handling |
|------|----------|
| Open contour | NO kerf compensation (no inside/outside) |
| Self-intersecting | WARNING, skip kerf comp |
| Feature < kerf width | WARNING "feature too small", use original |
| Nested level > 2 | Alternate offset direction per level |
| Contours touching | Separate handling per contour |
| Shared edge (2 contours) | Offset only outer boundary |

### H6.3 Validation After Offset

```cpp
bool ValidateOffset(const std::vector<Point2D>& original,
                     const std::vector<Point2D>& offset,
                     double kerfWidth) {
    // Check 1: offset contour should exist (not collapsed)
    if (offset.size() < 3) return false;

    // Check 2: offset contour area should be reasonable
    double origArea = fabs(SignedArea(original));
    double offArea = fabs(SignedArea(offset));

    // Outer: offset area > original (expanded)
    // Hole: offset area < original (shrunk)
    // Difference ≈ perimeter × kerf/2

    double perim = ComputePerimeter(original);
    double expectedDiff = perim * kerfWidth / 2.0;
    double actualDiff = fabs(offArea - origArea);

    // Allow 20% tolerance
    return fabs(actualDiff - expectedDiff) < expectedDiff * 0.2;
}
```

---

## Recommended Implementation Stack

```
1. Signed area → detect hole vs outer           O(n)
2. Nesting hierarchy (point-in-polygon)          O(n²)
3. Normalize winding (CCW outer, CW hole)        O(n)
4. Clipper2 ClipperOffset                        offset + arc corners + self-intersect removal
   - JoinType::Round (arc insert)
   - delta = ±kerf/2
5. Validate offset contour                       O(n)
6. Wrap to 3D (Section E)                        per-point mapping
```

**Library:** [Clipper2](https://github.com/AngusJohnson/Clipper2) (Boost License, C++/C#)
- Handles ALL corner cases automatically
- JoinType::Round = arc insert (preferred for laser)
- JoinType::Miter = extend to intersection (optional)
- Built-in self-intersection cleanup

---

## Kerf Width Reference

| Material | Thickness | Fiber Laser Kerf | CO2 Laser Kerf |
|----------|-----------|-----------------|----------------|
| Mild steel | 1mm | 0.10–0.12mm | 0.15–0.20mm |
| Mild steel | 3mm | 0.12–0.15mm | 0.20–0.30mm |
| Mild steel | 6mm | 0.15–0.20mm | 0.30–0.40mm |
| Stainless | 1mm | 0.08–0.10mm | 0.12–0.15mm |
| Stainless | 3mm | 0.10–0.15mm | 0.20–0.25mm |
| Aluminum | 1mm | 0.10–0.12mm | 0.15–0.20mm |
| Aluminum | 3mm | 0.15–0.20mm | 0.25–0.35mm |

---

## References

- Clipper2 library — polygon offset with JoinType::Round
- Autodesk Fabrication — kerf left/right convention
- Developable surface isometric property — geodesic offset proof
- Laser kerf width tables — Rivcut, Trumpf documentation
