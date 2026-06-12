# Spec 06: Toolpath Generation

---

## 1. Mục tiêu

Chuyển feature boundaries (edge chains) thành chuỗi CL points — discrete polyline trên bề mặt ống, sẵn sàng cho kerf compensation và machine coordinate conversion.

```
CutFeature.boundary3D (edge chain)
    │
    ├── [1] Discretize: edges → dense point sequence
    ├── [2] Adaptive sampling (theo curvature)
    ├── [3] Direction assignment (CW/CCW)
    ├── [4] Start point selection
    └── [5] Output: Toolpath (vector<CLPoint>)
```

---

## 2. Discretization Strategy

### 2.1 Chord Error Based (Adaptive)

Không sample uniform — sample dày ở chỗ cong, thưa ở chỗ thẳng.

```
Chord error = khoảng cách max giữa curve thật và line segment xấp xỉ.

Target chord error cho laser tube cutting:
  - Cutting:  0.01 mm (10 micron) — production quality
  - Engrave:  0.05 mm (50 micron) — đủ cho visual
  - Preview:  0.1  mm (100 micron) — cho 3D viewer (nhanh)
```

### 2.2 Algorithm

```cpp
// Recursive subdivision until chord error < tolerance
void discretize(const Edge& edge, double tolerance, std::vector<Vec3>& output) {
    double uStart = edge.firstParam();
    double uEnd   = edge.lastParam();
    
    subdivide(edge, uStart, uEnd, tolerance, output);
}

void subdivide(const Edge& edge, double u0, double u1, double tol, 
               std::vector<Vec3>& output) {
    Vec3 p0 = edge.evaluate(u0);
    Vec3 p1 = edge.evaluate(u1);
    double uMid = (u0 + u1) / 2.0;
    Vec3 pMid = edge.evaluate(uMid);
    
    // Chord error = distance from pMid to line(p0, p1)
    double error = distancePointToLine(pMid, p0, p1);
    
    if (error > tol) {
        subdivide(edge, u0, uMid, tol, output);
        subdivide(edge, uMid, u1, tol, output);
    } else {
        output.push_back(p1);
    }
}
```

### 2.3 Minimum/Maximum Segment Length

Constraints bổ sung:
- **Min segment:** 0.05mm — tránh quá nhiều points ở sharp corners
- **Max segment:** 2.0mm — đảm bảo smooth motion ngay cả trên đường thẳng
- **Max points per contour:** 50,000 — safety cap cho memory

---

## 3. Direction Assignment

### 3.1 Rules

| Contour type | Direction | Lý do |
|-------------|-----------|-------|
| Outer contour (external cut) | CCW | Kerf offset bên phải = bỏ material bên ngoài |
| Inner contour (hole/slot) | CW | Kerf offset bên phải = bỏ slug bên trong |
| Engrave | Không quan trọng | Không có kerf offset |
| End cut | Tùy geometry | Phần giữ = phía chuck |

### 3.2 Detection

```cpp
ContourDirection detectDirection(const Contour2D& contour) {
    // Signed area (shoelace formula) trong unwrapped 2D space
    double area = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        area += (contour[j].x - contour[i].x) * (contour[j].y + contour[i].y);
    }
    // area > 0 → CW, area < 0 → CCW
    return area > 0 ? CW : CCW;
}
```

### 3.3 Correction

```cpp
void ensureCorrectDirection(Toolpath& path, const CutFeature& feature) {
    ContourDirection desired = feature.isThrough ? 
        (isInnerFeature(feature) ? CW : CCW) : CW;
    
    ContourDirection actual = detectDirection(path.as2DContour());
    
    if (actual != desired) {
        std::reverse(path.points.begin(), path.points.end());
    }
}
```

---

## 4. Start Point Selection

### 4.1 Criteria (Priority Order)

1. **Trên đoạn thẳng** — không ở corner hay inflection point (tránh mark tại điểm critical)
2. **Xa edge nhất** — maximize material xung quanh pierce point
3. **Phía "waste"** — nếu cắt hole → pierce inside slug area
4. **Tránh seam** — không ở 0°/360° position
5. **Flat segment preferred** — trên ống vuông, ưu tiên pierce trên mặt phẳng (không trên corner arc)

### 4.2 Algorithm

```cpp
int selectStartPoint(const Contour2D& contour, const TubeProfile& tube) {
    struct Candidate {
        int index;
        double score;
    };
    std::vector<Candidate> candidates;
    
    for (int i = 0; i < contour.size(); i++) {
        double score = 0;
        
        // Straightness: prefer low curvature
        double curvature = localCurvature(contour, i);
        score += (1.0 / (1.0 + curvature * 100)) * 40;  // max 40 points
        
        // Distance from edges of contour bbox
        double edgeDist = distToContourBBox(contour, i);
        score += std::min(edgeDist / 5.0, 1.0) * 30;  // max 30 points
        
        // Away from seam
        double seamDist = std::min(
            std::abs(contour[i].y),
            std::abs(contour[i].y - tube.perimeter())
        );
        score += std::min(seamDist / 10.0, 1.0) * 15;  // max 15 points
        
        // On flat face (rect tube)
        if (tube.isRectangular() && isOnFlatFace(contour[i].y, tube))
            score += 15;  // max 15 points
        
        candidates.push_back({i, score});
    }
    
    // Return highest score
    return std::max_element(candidates.begin(), candidates.end(),
        [](auto& a, auto& b) { return a.score < b.score; })->index;
}
```

### 4.3 Reorder Points

Sau khi chọn start point index `s`:
```cpp
// Rotate vector để start point ở đầu
std::rotate(path.points.begin(), path.points.begin() + s, path.points.end());
// Đảm bảo closed: last point = first point
if (path.isClosed) {
    path.points.push_back(path.points.front());
}
```

---

## 5. Multi-Pass Cutting

Cho material dày cần nhiều lần cắt cùng contour:

```cpp
struct MultiPassParams {
    bool    enabled;
    int     numPasses;      // 2-5
    double  powerReduction; // % giảm power mỗi pass (thường 0 — full power mỗi pass)
    double  zStepDown;      // mm focal shift mỗi pass (deeper focus)
};
```

MVP: single pass (wallThickness ≤ 3mm thường 1 pass đủ). Multi-pass là config option, logic = repeat cùng toolpath N lần với Z shift.

---

## 6. Rapid Moves

### 6.1 Giữa các features

```
Finish feature A (lead-out done)
    │
    ├── Retract: Z += safeHeight (5-10mm)
    ├── Rapid move to start of feature B (laser OFF, max velocity)
    ├── Approach: Z back to standoff distance
    └── Pierce + begin cut feature B
```

### 6.2 Rapid CLPoint

```cpp
// Rapid moves generated in SURFACE coordinates (x, a = arc-length-based angle)
// Kinematics stage (spec-08) converts to actual machine axis values

CLPoint makeRapid(const Vec2& target, const TubeProfile& tube) {
    CLPoint pt;
    pt.x = target.x;                       // axial position (mm)
    pt.a = target.y / tube.perimeter() * 360.0;  // arc length → degrees (works for ALL profiles)
    pt.feedrate = 0;  // 0 = rapid (max speed)
    pt.power = 0;     // laser off
    pt.pointType = CLPoint::Rapid;
    return pt;
}
```

---

## 7. Toolpath Generation Stage

```cpp
class ToolpathStage {
public:
    struct Input {
        FeatureList&        features;
        TubeProfile         profile;
        ISurfaceMapper&     mapper;
        double              chordError;     // mm
        // Direction/start point handled internally
    };
    
    struct Output {
        ToolpathSet         toolpaths;      // one per feature, raw (no kerf, no lead-in yet)
        std::vector<std::string> warnings;
    };
    
    Output execute(const Input& input);
};
```

---

## 8. Performance Budget

| Tube | Features | Points estimate | Target time |
|------|----------|----------------|-------------|
| Round, 1m, 20 holes | 20 circles | ~20 × 200 = 4,000 pts | < 50ms |
| Round, 6m, 200 features | Mixed | ~200 × 500 = 100,000 pts | < 500ms |
| Rect, 3m, cope cuts | Complex curves | ~50 × 2000 = 100,000 pts | < 1s |

Target: toolpath generation (discretize + direction + start point) < 1 second cho worst case MVP.
