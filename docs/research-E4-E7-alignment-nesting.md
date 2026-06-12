# Research E4-E7: Alignment, Tiling, Nesting & Open/Closed Contours

Date: 2026-06-04
Status: Complete

---

## E4. Scale và Alignment: DXF Origin vs Tube Reference

### E4.1 Coordinate Convention

```
DXF space:
  X (horizontal) = u = vị trí dọc trục ống (mm)
  Y (vertical)   = v = arc length quanh chu vi (mm)

Tube reference:
  X=0 → mặt đầu ống (phía chuck)
  Y=0 → seam line (vị trí v=0 trên unwrap)
```

### E4.2 Alignment Parameters

```cpp
struct DxfAlignParams {
    double xOffset;         // mm from tube front (sau chuck grip zone)
    double angularOffset;   // degrees from seam → convert to v_mm
    bool mirrorX;           // lật theo trục X (dọc)
    bool mirrorY;           // lật theo trục Y (ngang)
    bool autoAlignFromRef;  // tự detect reference rectangle
};
```

### E4.3 Reference Rectangle Detection

Nhiều phần mềm CAD xuất DXF cho tube cutting kèm 1 rectangle trên layer "Ref":
- Width = tube cuttable length
- Height = tube circumference (hoặc perimeter)

```cpp
struct RefRect {
    double minX, minY, maxX, maxY;
    double width() const { return maxX - minX; }
    double height() const { return maxY - minY; }
};

std::optional<RefRect> DetectRefRectangle(
    const std::vector<DxfEntity>& entities) {

    // Tìm trên layer "Ref", "BOUNDARY", "OUTLINE", "REF"
    std::vector<DxfEntity> refEntities;
    for (const auto& e : entities) {
        std::string layer = ToLower(e.layer);
        if (layer == "ref" || layer == "boundary" || layer == "outline") {
            refEntities.push_back(e);
        }
    }

    if (refEntities.empty()) return std::nullopt;

    // Tìm closed rectangle (4 lines hoặc 1 LWPOLYLINE closed 4 vertices)
    auto rect = TryExtractRectangle(refEntities);
    return rect;
}
```

### E4.4 Auto-Alignment Pipeline

```cpp
void AlignDxfOnTube(std::vector<DxfEntity>& entities,
                     const TubeParams& tube,
                     const DxfAlignParams& params) {

    // 1. Detect reference rectangle
    auto refRect = DetectRefRectangle(entities);

    if (refRect && params.autoAlignFromRef) {
        // Translate: refRect origin → (0, 0)
        double dx = -refRect->minX;
        double dy = -refRect->minY;
        TranslateAll(entities, dx, dy);

        // Scale check
        double scaleX = tube.cuttableLength / refRect->width();
        double scaleY = tube.circumference / refRect->height();

        if (fabs(scaleX - 1.0) > 0.005 || fabs(scaleY - 1.0) > 0.005) {
            // WARNING: DXF scale mismatch
            // Option: auto-scale hoặc warn user
        }

        // Remove ref layer entities (không cắt)
        RemoveLayer(entities, "Ref");
    } else {
        // Manual alignment
        double yOffset = params.angularOffset * (tube.circumference / 360.0);
        TranslateAll(entities, params.xOffset, yOffset);
    }

    // 2. Mirror nếu cần
    if (params.mirrorX) MirrorX(entities);
    if (params.mirrorY) MirrorY(entities);

    // 3. Bounds verification
    auto bbox = ComputeBBox(entities);

    if (bbox.minX < tube.chuckGripLength) {
        WARN("Pattern starts inside chuck grip zone");
    }
    if (bbox.maxX > tube.cuttableLength) {
        WARN("Pattern exceeds tube length");
    }
    if (bbox.Height() > tube.circumference) {
        ERROR("Pattern height > circumference — overlaps itself");
    }
}
```

### E4.5 Bounds Verification

```
Required checks:
  [✓] bbox.minX ≥ chuckGripLength (20-50mm typical)
  [✓] bbox.maxX ≤ cuttableLength
  [✓] bbox.height ≤ circumference
  [✓] bbox.minY ≥ 0 (không vượt quá seam trái)
  [✓] bbox.maxY ≤ circumference (không vượt quá seam phải)
```

---

## E5. Tiling / Repeat Pattern dọc ống

### E5.1 Parameters

```cpp
struct TileParams {
    // Axial (X) array
    int countX = 1;         // số lần lặp dọc trục
    double stepX = 0;       // khoảng cách center-to-center (mm)
    double gapX = 0;        // gap giữa instances (alternative to stepX)

    // Circumferential (Y) array
    int countY = 1;         // số lần lặp quanh chu vi
    double stepY = 0;       // khoảng cách center-to-center (mm)
    double gapY = 0;        // gap giữa instances

    // Starting position
    double startX = 0;      // mm from tube front
    double startAngle = 0;  // degrees from seam

    // Safety
    double minClearance = 0.5;  // mm minimum gap giữa features
    bool allowSeamCrossing = false;
};
```

### E5.2 Algorithm

```cpp
struct PatternInstance {
    int indexX, indexY;     // grid position
    double offsetX, offsetY;  // actual offset from origin
    std::vector<DxfEntity> entities;
};

std::vector<PatternInstance> GenerateTiledInstances(
    const std::vector<DxfEntity>& pattern,
    const TubeParams& tube,
    const TileParams& params) {

    auto bbox = ComputeBBox(pattern);
    double patW = bbox.Width();
    double patH = bbox.Height();

    // Resolve spacing
    double stepX = params.stepX > 0 ? params.stepX : (patW + params.gapX);
    double stepY = params.stepY > 0 ? params.stepY : (patH + params.gapY);

    double startY = params.startAngle * (tube.circumference / 360.0);

    std::vector<PatternInstance> instances;

    for (int i = 0; i < params.countX; ++i) {
        double xPos = params.startX + i * stepX;

        // Bounds check axial
        if (xPos + patW > tube.cuttableLength) {
            // Warn: tile exceeds tube length
            break;
        }

        for (int j = 0; j < params.countY; ++j) {
            double yPos = startY + j * stepY;

            // Wrap circumferential
            double yWrapped = fmod(yPos, tube.circumference);
            if (yWrapped < 0) yWrapped += tube.circumference;

            // Check seam crossing
            bool crossesSeam = (yWrapped + patH) > tube.circumference;
            if (crossesSeam && !params.allowSeamCrossing) {
                continue;  // skip
            }

            // Clone pattern + translate
            PatternInstance inst;
            inst.indexX = i;
            inst.indexY = j;
            inst.offsetX = xPos;
            inst.offsetY = yWrapped;
            inst.entities = CloneAndTranslate(pattern,
                xPos - bbox.minX, yWrapped - bbox.minY);

            // Collision check with existing instances
            if (!HasCollision(inst, instances, params.minClearance)) {
                instances.push_back(inst);
            }
        }
    }

    return instances;
}
```

### E5.3 Collision Detection

```cpp
bool HasCollision(const PatternInstance& newInst,
                   const std::vector<PatternInstance>& existing,
                   double minGap) {
    auto newBbox = ComputeBBox(newInst.entities).Expand(minGap / 2.0);

    for (const auto& inst : existing) {
        auto bbox = ComputeBBox(inst.entities).Expand(minGap / 2.0);
        if (newBbox.Intersects(bbox)) {
            return true;  // collision (AABB level, sufficient for grid patterns)
        }
    }
    return false;
}
```

### E5.4 Auto-Fit Count

```cpp
// Tính số instances tối đa fit vào tube
int AutoFitCountX(double patternWidth, double cuttableLength,
                   double startX, double gap) {
    double available = cuttableLength - startX;
    double step = patternWidth + gap;
    return std::max(1, (int)floor((available + gap) / step));
}

int AutoFitCountY(double patternHeight, double circumference,
                   double gap) {
    double step = patternHeight + gap;
    return std::max(1, (int)floor(circumference / step));
}
```

### E5.5 Use Cases

| Application | countX | countY | Typical gap |
|-------------|--------|--------|-------------|
| Fence rail (holes) | 10-50 | 1 | 100-200mm |
| Handrail (bolt pattern) | 20+ | 4 | axial: 150mm, angular: 90° |
| Decorative tube | 5-10 | 6-12 | 5-20mm |
| Structural (access holes) | 3-5 | 2-4 | 200-500mm |

---

## E6. Multi-Contour DXF: Nesting Detection

### E6.1 Vấn đề

DXF có thể chứa nhiều closed contours lồng nhau:
- **Outer** contour = boundary ngoài (cut from outside)
- **Inner** contour = hole (cut from inside)
- Kerf compensation hướng NGƯỢC nhau

### E6.2 Signed Area (Shoelace Formula)

```cpp
double SignedArea(const std::vector<Point2D>& pts) {
    double area = 0;
    int n = pts.size();
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        area += pts[i].x * pts[j].y;
        area -= pts[j].x * pts[i].y;
    }
    return area / 2.0;
    // > 0 → CCW, < 0 → CW
}
```

**Lưu ý:** Winding order KHÔNG reliable cho nesting detection (DXF không enforce). Dùng containment test.

### E6.3 Point-in-Polygon (Ray Casting)

```cpp
bool PointInPolygon(const Point2D& p,
                     const std::vector<Point2D>& polygon) {
    int crossings = 0;
    int n = polygon.size();

    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        double yi = polygon[i].y, yj = polygon[j].y;
        double xi = polygon[i].x, xj = polygon[j].x;

        if ((yi > p.y) != (yj > p.y)) {
            double xIntersect = xi + (p.y - yi) / (yj - yi) * (xj - xi);
            if (p.x < xIntersect) {
                crossings++;
            }
        }
    }
    return (crossings % 2) == 1;  // odd = inside
}
```

### E6.4 Build Containment Hierarchy

```cpp
struct ContourInfo {
    int id;
    std::vector<Point2D> polygon;  // flattened contour
    double area;
    int parentId = -1;             // direct parent (-1 = root)
    int nestingLevel = 0;          // 0=outer, 1=hole, 2=island...
    bool isHole;                   // odd level = hole
};

void BuildHierarchy(std::vector<ContourInfo>& contours) {
    // Sort by area descending (largest first = most likely parent)
    std::sort(contours.begin(), contours.end(),
        [](const ContourInfo& a, const ContourInfo& b) {
            return fabs(a.area) > fabs(b.area);
        });

    // For each contour, find smallest containing parent
    for (int i = 0; i < contours.size(); ++i) {
        Point2D testPt = contours[i].polygon[0];

        for (int j = 0; j < i; ++j) {  // j < i → larger area
            if (PointInPolygon(testPt, contours[j].polygon)) {
                // j contains i — update if smaller than current parent
                if (contours[i].parentId == -1 ||
                    fabs(contours[j].area) <
                    fabs(contours[contours[i].parentId].area)) {
                    contours[i].parentId = j;
                }
            }
        }
    }

    // Compute nesting levels
    for (auto& c : contours) {
        int level = 0;
        int p = c.parentId;
        while (p >= 0) {
            level++;
            p = contours[p].parentId;
        }
        c.nestingLevel = level;
        c.isHole = (level % 2 == 1);
    }
}
```

### E6.5 Kerf Compensation Direction

```
Nesting Level | Type   | Kerf Offset
0             | Outer  | OUTWARD (+kerf/2)
1             | Hole   | INWARD  (-kerf/2)
2             | Island | OUTWARD (+kerf/2)
3             | Hole²  | INWARD  (-kerf/2)

Rule: even level → outward, odd level → inward
```

```cpp
double GetKerfOffset(const ContourInfo& c, double kerfWidth) {
    double halfKerf = kerfWidth / 2.0;
    return (c.nestingLevel % 2 == 0) ? +halfKerf : -halfKerf;
}
```

### E6.6 Cut Order

```
Rule: Inner before Outer (deeper nesting first)
Reason: cắt outer trước → material rơi → inner holes lệch vị trí
```

```cpp
std::vector<int> SortCutOrder(const std::vector<ContourInfo>& contours) {
    std::vector<int> indices(contours.size());
    std::iota(indices.begin(), indices.end(), 0);

    std::sort(indices.begin(), indices.end(),
        [&](int a, int b) {
            return contours[a].nestingLevel > contours[b].nestingLevel;
        });

    return indices;  // deepest level first
}
```

---

## E7. Open Contour vs Closed Contour

### E7.1 Detection

```cpp
bool IsContourClosed(const Contour& chain, double tolerance = 0.01) {
    if (chain.segments.empty()) return false;

    Point2D startPt = chain.segments.front().startPoint();
    Point2D endPt = chain.segments.back().endPoint();

    return Distance(startPt, endPt) <= tolerance;
}
```

**Intrinsically closed entities:**
- CIRCLE → always closed
- LWPOLYLINE with closed flag → closed
- SPLINE with closed flag → closed
- Mọi thứ khác → check start/end distance

### E7.2 Impact trên Toolpath

| Property | Closed Contour | Open Contour |
|----------|---------------|--------------|
| Operation | Cut (through) or Engrave | Engrave / Mark only |
| Pierce | Yes (pierce point selection) | At start point |
| Lead-in/out | Yes (arc or line) | No |
| Kerf compensation | Yes (inside/outside) | **No** (no concept of inside) |
| Direction | CW/CCW matters | Start-to-end |
| Nesting | Participates in hierarchy | Independent |
| Closure | Overcut at end to ensure closed | No closure needed |

### E7.3 Toolpath cho Closed Contour

```cpp
struct ClosedContourToolpath {
    Point2D piercePoint;       // điểm xuyên
    std::vector<Point2D> leadIn;   // đường vào
    std::vector<Point2D> contour;  // main cut path (rotated to start at pierce)
    std::vector<Point2D> leadOut;  // đường ra (overcut)
};

ClosedContourToolpath GenerateClosedToolpath(
    const Contour& contour,
    const CutParams& params) {

    ClosedContourToolpath tp;

    // 1. Pierce point: giữa đoạn thẳng dài nhất (tránh corner)
    int pierceIdx = FindLongestStraightSegment(contour);
    tp.piercePoint = contour.segments[pierceIdx].midpoint();

    // 2. Rotate contour để bắt đầu từ pierce point
    tp.contour = RotateToStartAt(contour, tp.piercePoint);

    // 3. Lead-in (arc tangent vào contour)
    tp.leadIn = GenerateArcLeadIn(tp.piercePoint, tp.contour,
                                   params.leadInRadius,
                                   params.leadInAngle);

    // 4. Lead-out (overcut ngắn qua pierce point)
    tp.leadOut = GenerateOvercut(tp.piercePoint, tp.contour,
                                  params.overcut_mm);  // typically 0.5-2mm

    return tp;
}
```

### E7.4 Toolpath cho Open Contour

```cpp
struct OpenContourToolpath {
    Point2D startPoint;
    Point2D endPoint;
    std::vector<Point2D> path;
};

OpenContourToolpath GenerateOpenToolpath(const Contour& contour) {
    OpenContourToolpath tp;
    tp.startPoint = contour.segments.front().startPoint();
    tp.endPoint = contour.segments.back().endPoint();
    tp.path = contour.ToPolyline(0.01);  // tessellate
    // No lead-in, no kerf comp, no closure
    return tp;
}
```

### E7.5 Classification Pipeline

```cpp
struct ProcessedDxf {
    std::vector<Contour> closedContours;   // → cut + kerf comp
    std::vector<Contour> openContours;     // → engrave only
};

ProcessedDxf ClassifyContours(const std::vector<Contour>& chains) {
    ProcessedDxf result;

    for (const auto& chain : chains) {
        if (IsContourClosed(chain)) {
            result.closedContours.push_back(chain);
        } else {
            result.openContours.push_back(chain);
        }
    }

    // Build hierarchy cho closed contours only
    BuildHierarchy(result.closedContours);

    return result;
}
```

### E7.6 Edge Cases

| Case | Handling |
|------|----------|
| Near-closed (gap 0.001-0.05mm) | Auto-close + bridge segment |
| Intentionally open (living hinge) | Respect DXF flags, do NOT auto-close |
| Self-intersecting closed | WARN user, skip kerf comp |
| Full-wrap contour (height = circumference) | Treat as closed, pierce NOT at seam |
| Arc entity 360° (full circle) | Treat as closed CIRCLE |
| Duplicate contours (same area+bbox) | WARN, remove one |

---

## Full Pipeline Summary

```
DXF File
  │
  ├── [B2] Parse entities
  ├── [B3] Classify layers (Cut/Engrave/Mark)
  ├── [B4] Gap closing → build contour chains
  ├── [B5] Units detection
  │
  ├── [E4] Align on tube (offset, mirror, ref rect)
  ├── [E5] Tile/repeat (if requested)
  │
  ├── [E7] Classify: closed vs open
  ├── [E6] Nesting hierarchy (closed only)
  │
  ├── [E1/E2] Wrap 2D → 3D (per tube profile)
  ├── [E3] Adaptive subdivision (if needed)
  │
  └── → Ready for:
        ├── Kerf compensation (Section H)
        ├── Lead-in/lead-out (Section I)
        └── Cut ordering (Section J)
```

---

## References

- LightBurn documentation — open/closed shapes, grid array
- KerfAdjuster — kerf compensation inside/outside detection
- Shoelace formula — signed area for winding direction
- Ray-casting algorithm — point-in-polygon standard
- ArGo CAM (BLM Group) — tube DXF alignment workflow
