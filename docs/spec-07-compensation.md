# Spec 07: Kerf Compensation, Lead-In/Out & Cut Ordering

---

## 1. Kerf Compensation

### 1.1 Nguyên lý

Laser cắt tạo mạch rộng `kerf_width`. Để part đúng kích thước, offset contour:
- **Hole (inner feature):** offset vào trong slug (phần bỏ) → contour nhỏ hơn
- **External cut:** offset ra ngoài → contour lớn hơn

Offset distance = kerf_width / 2.

### 1.2 Offset trong Unwrapped 2D Space

Thực hiện offset trong 2D unwrapped space — chính xác cho:
- Cylinder (isometric mapping, zero distortion)
- Flat faces của ống vuông (zero distortion)
- Corner arcs (xấp xỉ tốt khi corner radius >> kerf width, luôn đúng trong thực tế)

```cpp
class KerfCompensator {
public:
    struct Params {
        double  kerfWidth;      // mm (thường 0.1 - 0.3)
        bool    autoDirection;  // tự detect inside/outside
    };
    
    // Offset 1 contour
    Contour2D compensate(const Contour2D& contour, const Params& params,
                         bool isInnerFeature);
};
```

### 1.3 Offset Direction Logic

```
Với mỗi feature:
1. autoDirection = true?
   YES:
     - Feature có parent (nằm trong feature khác)? → inner → offset LEFT (vào slug)
     - Feature là top-level closed contour?
       - Contour direction CW → inner feature → offset LEFT
       - Contour direction CCW → outer feature → offset RIGHT
   NO:
     - Dùng params.defaultSide
     
2. Offset distance = kerfWidth / 2
3. Apply offset:
   - LEFT = offset phía trái theo chiều đi (shrink CW contour, expand CCW)
   - RIGHT = offset phía phải theo chiều đi
```

### 1.4 Corner Handling

Khi offset contour gặp sharp corner:

| Corner angle | Strategy |
|-------------|----------|
| > 150° (gần thẳng) | Miter join (kéo dài 2 đoạn giao nhau) |
| 90° - 150° | Arc insert (bo tròn radius = offset distance) |
| < 90° (sharp) | Arc insert + check self-intersection |

```cpp
enum class CornerStrategy { Miter, Arc, Truncate };

CornerStrategy chooseCorner(double angleDeg, double offsetDist) {
    if (angleDeg > 150) return Miter;
    if (angleDeg > 30)  return Arc;
    return Truncate;  // very sharp: truncate to avoid spike
}
```

### 1.5 Self-Intersection Removal

Offset có thể tạo self-intersecting contour (đặc biệt ở features nhỏ hoặc narrow slots):

```
1. Sau offset, check self-intersection
2. Nếu có: clip loops (remove inner loops tạo bởi intersection)
3. Nếu entire contour collapse (offset > feature size / 2):
   → Warning: "Feature quá nhỏ cho kerf width này"
   → Skip compensation cho feature đó
```

---

## 2. Lead-In / Lead-Out

### 2.1 Lead-In Types

```
Pierce point (laser ON) ←── Lead-in path ←── Approach point (trên material)

Arc lead-in:                    Line lead-in:
    ╭─────╮                         /
    │     │ ← cut contour          / ← angle
    │  ╭──╯                       /
    │  │ ← arc (tangent entry)   ● pierce point
    ●  pierce point
```

### 2.2 Arc Lead-In Geometry

```cpp
struct ArcLeadIn {
    Vec2    piercePoint;    // điểm bắt đầu lead-in (pierce occurs here)
    Vec2    entryPoint;     // điểm nối vào contour (tangent)
    double  radius;         // mm (thường 2-5mm)
    double  sweepAngle;     // degrees (thường 90-180°)
    Vec2    center;         // arc center
};

ArcLeadIn generateArcLeadIn(const Contour2D& contour, int startIdx,
                             double radius, double sweepDeg, bool isInnerFeature) {
    // 1. Tangent direction tại start point
    Vec2 tangent = normalize(contour[startIdx + 1] - contour[startIdx]);
    
    // 2. Normal (pointing into waste material)
    Vec2 normal = isInnerFeature ? Vec2{-tangent.y, tangent.x}  // into slug
                                 : Vec2{tangent.y, -tangent.x}; // away from part
    
    // 3. Arc center = start point + normal * radius
    Vec2 center = contour[startIdx] + normal * radius;
    
    // 4. Pierce point = center + rotate(−normal, sweepAngle) * radius
    double sweepRad = sweepDeg * M_PI / 180.0;
    Vec2 pierceDir = rotate(-normal, -sweepRad);
    Vec2 pierce = center + pierceDir * radius;
    
    // 5. Discretize arc: pierce → entry (startIdx) 
    return {pierce, contour[startIdx], radius, sweepDeg, center};
}
```

### 2.3 Line Lead-In Geometry

```cpp
struct LineLeadIn {
    Vec2    piercePoint;
    Vec2    entryPoint;     // = contour start point
    double  length;         // mm
    double  angle;          // degrees from tangent (15-45°)
};

LineLeadIn generateLineLeadIn(const Contour2D& contour, int startIdx,
                              double length, double angleDeg, bool isInnerFeature) {
    Vec2 tangent = normalize(contour[startIdx + 1] - contour[startIdx]);
    
    // Rotate tangent by -(180 - angle) to get lead-in direction (approaching)
    double approachAngle = (180.0 - angleDeg) * M_PI / 180.0;
    Vec2 leadDir = rotate(-tangent, isInnerFeature ? approachAngle : -approachAngle);
    
    Vec2 pierce = contour[startIdx] + leadDir * length;
    return {pierce, contour[startIdx], length, angleDeg};
}
```

### 2.4 Lead-Out (Overcut)

Để đảm bảo contour đóng kín hoàn toàn:

```
Sau khi cắt hết contour (quay về start point):
  → Tiếp tục cắt thêm 1 đoạn ngắn dọc contour = overcut distance
  → Overlap với lead-in path tại entry point
  → Laser OFF

overcut distance: 0.5 - 2.0mm (thường = kerf width × 2-3)
```

```cpp
void addLeadOut(Toolpath& path, double overcutDist) {
    // Path đã là closed contour (last point ≈ first point)
    // Thêm points tiếp theo dọc contour direction
    double accumulated = 0;
    int idx = 1;  // start from second point (first = close point)
    while (accumulated < overcutDist && idx < path.points.size()) {
        CLPoint pt = path.points[idx];
        pt.pointType = CLPoint::LeadOut;
        path.points.push_back(pt);
        accumulated += distance(path.points[path.points.size()-2], pt);
        idx++;
    }
}
```

### 2.5 Lead-In cho Features Nhỏ

Khi feature quá nhỏ (diameter < 2 × lead-in radius):

```
Priority fallback:
1. Giảm radius (min = 1mm)
2. Chuyển sang line lead-in (cần ít space hơn)
3. Giảm line length (min = 0.5mm)
4. Pierce on contour (last resort — sẽ để mark trên part)
   → Warning cho user
```

### 2.6 Collision Detection

Lead-in path KHÔNG được cắt vào feature khác:

```cpp
bool leadInCollides(const Vec2& pierce, const Vec2& entry,
                    const std::vector<Contour2D>& allContours, int skipIdx) {
    // Check if lead-in line/arc intersects any other contour
    for (int i = 0; i < allContours.size(); i++) {
        if (i == skipIdx) continue;
        if (intersects(LineSegment{pierce, entry}, allContours[i]))
            return true;
    }
    return false;
}

// If collides: rotate start point hoặc try other lead-in type
```

---

## 3. Cut Ordering

### 3.1 Rules (Priority High → Low)

1. **Inside-first:** Features nằm bên trong feature khác → cắt trước
2. **Children before parent:** Hole inside slot → hole first, slot second
3. **Engrave before cut:** Engrave trên material chưa cắt → engrave trước
4. **End cut last:** Tách ống = mất reference → luôn cuối cùng
5. **Minimize travel:** Trong cùng priority group → nearest neighbor ordering
6. **Thermal spacing:** Tránh 2 features liền nhau (< 5mm) cắt liên tiếp

### 3.2 Algorithm

```cpp
class CutOrderer {
public:
    struct Params {
        bool    insideFirst;        // default true
        bool    optimizeTravel;     // default true
        bool    endCutLast;         // default true
        double  thermalMinDist;     // mm, 0 = disable thermal spacing
    };
    
    std::vector<int> computeOrder(const FeatureList& features, const Params& params);
    
private:
    // Step 1: Assign priority layers
    std::map<int, int> assignPriority(const FeatureList& features);
    
    // Step 2: Within each layer, optimize travel (nearest neighbor TSP)
    std::vector<int> optimizeWithinLayer(
        const std::vector<int>& featureIds,
        const FeatureList& features);
    
    // Step 3: Apply thermal spacing (swap adjacent if too close)
    void applyThermalSpacing(std::vector<int>& order, 
                             const FeatureList& features, double minDist);
};
```

### 3.3 Priority Assignment

```cpp
int assignPriority(const CutFeature& feature, const FeatureList& all) {
    // Lower number = cut first
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark)
        return 0;  // engrave/mark first
    
    if (hasChildren(feature, all))
        return 10; // parent — after children
    
    if (feature.parentId >= 0)
        return 1;  // child inside another feature
    
    if (isEndCut(feature))
        return 100; // end cut last
    
    return 5;  // normal through-cut
}
```

### 3.4 Nearest Neighbor Travel Optimization

```cpp
std::vector<int> nearestNeighborOrder(const std::vector<int>& ids,
                                       const FeatureList& features,
                                       Vec2 startPos) {
    std::vector<int> result;
    std::set<int> remaining(ids.begin(), ids.end());
    Vec2 current = startPos;  // thường = (0, 0) = chuck position
    
    while (!remaining.empty()) {
        // Tìm feature gần nhất (theo khoảng cách start point)
        int nearest = -1;
        double minDist = DBL_MAX;
        for (int id : remaining) {
            double d = distance(current, features[id].startPoint2D());
            if (d < minDist) { minDist = d; nearest = id; }
        }
        result.push_back(nearest);
        current = features[nearest].endPoint2D();  // sau khi cắt xong, ở end point
        remaining.erase(nearest);
    }
    return result;
}
```

### 3.5 End Cut Special Handling

```
Nếu tube có 2 end cuts (đầu + cuối):
  - Far end cut (xa chuck) → cắt trước
  - Near end cut (gần chuck) → cắt cuối cùng tuyệt đối
  
Lý do: cắt far end → ống vẫn được giữ bởi chuck
       cắt near end → phần ống phía xa rơi ra (cần chống tâm hoặc support)
```

---

## 4. Compensation Stage

```cpp
class CompensationStage {
public:
    struct Input {
        ToolpathSet&        rawToolpaths;   // from toolpath stage
        FeatureList&        features;
        ProcessParams       params;
        TubeProfile         profile;
        ICurveOperations&   curveOps;
    };
    
    struct Output {
        ToolpathSet         compensatedPaths;   // kerf applied
        // Lead-in/out points integrated into each path
        // Order applied
        std::vector<std::string> warnings;
    };
    
    Output execute(const Input& input);
    
private:
    // Sub-steps in order:
    void applyKerf(Toolpath& path, const CutFeature& feature);
    void addLeadIn(Toolpath& path, const CutFeature& feature);
    void addLeadOut(Toolpath& path);
};
```

---

## 4. Ordering Stage (SEPARATE from Compensation)

**Quan trọng:** Compensation (stage 4) và Ordering (stage 5) là 2 stage RIÊNG BIỆT trong pipeline.
- Thay đổi kerf/lead-in params → invalidate từ Compensate (stage 4) → cũng rebuild Ordering
- Thay đổi ordering params (insideFirst, optimizeTravel) → invalidate từ Ordering (stage 5) CHỈ re-order, KHÔNG recalc kerf

```cpp
class OrderingStage {
public:
    struct Input {
        ToolpathSet&        compensatedPaths;   // from compensation stage
        FeatureList&        features;
        ProcessParams       params;
    };
    
    struct Output {
        bool                success;
        std::string         errorMessage;
        ToolpathSet         orderedPaths;       // reordered + rapids inserted
        std::vector<std::string> warnings;
    };
    
    Output execute(const Input& input);
    
private:
    std::vector<int> computeOrder(const FeatureList& features, const ProcessParams& params);
    void reorderPaths(ToolpathSet& set, const std::vector<int>& order);
    void insertRapids(ToolpathSet& set);
};
```

---

## 5. Stage Outputs — Error Handling Convention

Tất cả pipeline stage outputs theo pattern thống nhất:

```cpp
struct StageOutput {
    bool                    success;        // false = fatal error, pipeline stops
    std::string             errorMessage;   // non-empty khi success = false
    std::vector<std::string> warnings;      // non-fatal issues, pipeline continues
};
```

**CompensationStage::Output** và **OrderingStage::Output** đều có `success` + `errorMessage`.
Fatal errors ví dụ:
- Tất cả contours collapse sau kerf offset → không có gì để cắt
- Feature list empty

---

## 6. Summary Output

Sau ordering stage, ToolpathSet chứa:
- Paths đã ordered (theo cut priority + travel optimization)
- Mỗi path: lead-in → compensated contour → lead-out
- Rapid moves giữa các paths (laser OFF)
- Metadata: total cut length, total rapid length, estimated time
