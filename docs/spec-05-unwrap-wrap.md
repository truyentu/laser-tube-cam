# Spec 05: Surface Unwrap & DXF Wrapping

---

## 1. Tổng quan

Hai chiều mapping:
- **Unwrap (3D → 2D):** Feature boundaries từ STEP → unwrapped 2D space (cho kerf offset, visualization)
- **Wrap (2D → 3D):** DXF contours → 3D surface points → machine coordinates

Cả hai dùng cùng `ISurfaceMapper` interface, chỉ khác chiều gọi.

---

## 2. Cylinder Unwrap (Round Tube)

### 2.1 Toán học

Cylinder là developable surface → trải phẳng KHÔNG biến dạng (isometric).

```
Tube: radius R, axis along X, origin O

3D point P trên bề mặt:
  P = O + v·X̂ + R·cos(u)·Ŷ + R·sin(u)·Ẑ
  
  u = angle (radian), v = axial position (mm)

3D → 2D unwrap:
  x_2d = v                  (axial position, mm)
  y_2d = u · R              (arc length, mm)

2D → 3D wrap:
  u = y_2d / R              (angle, radian)
  v = x_2d                  (axial position)
  P.x = v
  P.y = R · cos(u)
  P.z = R · sin(u)
```

### 2.2 Seam Handling

Unwrapped space: y ∈ [0, 2πR). Seam tại y=0 và y=2πR (cùng vị trí vật lý).

Khi feature CROSS seam:
```
Feature boundary points có y values:
  [..., 6.1, 6.2, 6.28, 0.05, 0.1, ...]  (với 2πR ≈ 6.28)

Detect: nếu |y[i+1] - y[i]| > πR → wrap-around
Solution: shift points phía nhỏ lên +2πR khi visualize/offset
  [..., 6.1, 6.2, 6.28, 6.33, 6.38, ...]

Sau khi process (offset, lead-in...) → normalize lại về [0, 2πR)
```

---

## 3. Rectangular Tube Unwrap

### 3.1 Face Layout

Ống vuông/chữ nhật W×H với corner radius r:

```
Chu vi = 2(W + H) - 8r + 2πr  (4 flat faces + 4 corner arcs)

Simplified (nếu r nhỏ): chu vi ≈ 2(W + H)

Unwrapped layout (y = arc length from seam):
┌──────────────────────────────────────────────────────┐
│ y=0        face 0 (bottom, W)         y=W            │
│ y=W        corner 0→1 (πr/2)         y=W+πr/2       │
│            face 1 (right, H)          y=W+πr/2+H    │
│            corner 1→2 (πr/2)                         │
│            face 2 (top, W)                           │
│            corner 2→3 (πr/2)                         │
│            face 3 (left, H)                          │
│            corner 3→0 (πr/2)         y=perimeter     │
└──────────────────────────────────────────────────────┘
```

### 3.2 Mapping Logic

```cpp
Vec2 RectUnwrap::to2D(const Vec3& point3D) {
    // 1. Determine which face/corner the point is on
    int segment = classifyPoint(point3D);  // 0-7 (4 faces + 4 corners)
    
    // 2. Compute local position on that segment
    double localArc = computeLocalArc(point3D, segment);
    
    // 3. Add cumulative arc length of previous segments
    double y_2d = cumulativeArc[segment] + localArc;
    
    // 4. Axial position is always X
    double x_2d = point3D.x;  // along tube axis
    
    return {x_2d, y_2d};
}

Vec3 RectUnwrap::to3D(const Vec2& point2D) {
    // 1. From y_2d, determine segment (binary search in cumulativeArc)
    int segment = findSegment(point2D.y);
    
    // 2. Compute local arc within segment
    double localArc = point2D.y - cumulativeArc[segment];
    
    // 3. Map to 3D based on segment type:
    //    - Flat face: linear mapping on plane
    //    - Corner: circular arc mapping
    return segmentTo3D(segment, localArc, point2D.x);
}
```

### 3.3 Corner Arc Mapping

Corner radius r tạo smooth transition giữa 2 flat faces:

```
Corner center tại khoảng cách r từ cả 2 mặt.
Arc length = πr/2 (quarter circle)

Tại local arc s ∈ [0, πr/2]:
  angle = s / r  (0 → π/2)
  
  3D position = corner_center + r·cos(angle)·N1 + r·sin(angle)·N2
  
  N1, N2 = normals của 2 mặt kề
```

---

## 4. DXF Wrapping Pipeline

### 4.1 Overview

```
DXF contours (2D)
    │
    ├── [1] Scale & alignment (origin, rotation)
    ├── [2] Validate fit (contours nằm trong tube unwrap bounds?)
    ├── [3] Map mỗi point: 2D → 3D (qua ISurfaceMapper)
    ├── [4] Handle arc distortion (2D arc → 3D helix trên cylinder)
    └── [5] Output: CutFeatures với boundary3D + boundary2D
```

### 4.2 Alignment

User cần specify:
- **X origin:** DXF x=0 tương ứng vị trí nào trên ống (mm from chuck)
- **Y origin:** DXF y=0 tương ứng góc nào (default: 0° = seam = bottom)
- **Rotation:** DXF có bị xoay so với tube axis không (thường 0°)

```cpp
struct WrapAlignment {
    double xOffset;     // mm — shift dọc trục
    double yOffset;     // mm — shift quanh chu vi (= angle × R)
    double rotation;    // degrees — xoay toàn bộ DXF pattern
    double scale;       // thường 1.0, trừ khi unit mismatch
};
```

### 4.3 Arc Distortion

Trên cylinder: 2D straight line → 3D straight line (geodesic = helix portion).
Nhưng 2D circular arc → 3D curve KHÔNG phải circular arc trên bề mặt.

**MVP approach:**
- Discretize 2D arcs thành polyline TRƯỚC KHI wrap (sampling density theo chord error)
- Wrap từng point riêng lẻ
- Kết quả: polyline xấp xỉ 3D curve trên surface

**Lý do acceptable:** Laser CNC cũng interpolate bằng linear segments (G1). Chord error 0.01mm đủ chính xác.

### 4.4 Bounds Validation

```
Kiểm tra trước khi wrap:
1. Tất cả DXF points có x ∈ [0, tube_length]? 
   (trừ xOffset → actual range = [xOffset, xOffset + dxf_width])
2. Tất cả DXF points có y ∈ [0, perimeter]?
   Nếu y > perimeter → wrap-around (OK cho cylinder, cần handle)
3. Feature không nằm trong chuck grip zone?
   (x < chuckGripLength → warning)
```

### 4.5 Tiling / Repeat

Nếu user muốn repeat pattern dọc ống:

```cpp
struct TilingParams {
    bool    enabled;
    double  repeatSpacing;  // mm giữa các lần repeat
    int     repeatCount;    // số lần (0 = auto-fill tube length)
};

// Khi tiling:
// Copy contours N lần, mỗi lần shift x += repeatSpacing
// Validate: cuối cùng không vượt tube length - chuck zone
```

---

## 5. Bidirectional Mapping Accuracy

### 5.1 Round Trip Test

Để verify mapper hoạt động đúng:
```
point3D → to2D() → to3D() → phải ≈ point3D (within tolerance)
point2D → to3D() → to2D() → phải ≈ point2D (within tolerance)

Tolerance: 0.001mm (1 micron) cho production quality
```

### 5.2 Distortion Metrics (cho non-developable surfaces)

Cylinder + flat faces: zero distortion (isometric).
Corner radius arcs: negligible distortion (arc ≈ flat khi r nhỏ so với feature size).

Nếu tương lai support oval/elliptical profile → cần distortion compensation (stretch mapping). Không cần cho MVP.

---

## 6. Implementation Classes

```cpp
// unwrap/CylinderMapper.h
class CylinderMapper : public ISurfaceMapper {
    double radius_;
    double length_;
    double seamAngle_;  // radian — seam position
public:
    void setTubeProfile(const TubeProfile& profile) override;
    Vec2 to2D(const Vec3& point3D) override;
    Vec3 to3D(const Vec2& point2D) override;
    // ... 
};

// unwrap/RectMapper.h
class RectMapper : public ISurfaceMapper {
    double width_, height_, cornerRadius_;
    double length_;
    std::array<double, 8> cumulativeArc_;  // precomputed
public:
    void setTubeProfile(const TubeProfile& profile) override;
    Vec2 to2D(const Vec3& point3D) override;
    Vec3 to3D(const Vec2& point2D) override;
    int classifyPoint(const Vec3& p) const;
    // ...
};

// wrapping/DxfWrapper.h
class DxfWrapper {
public:
    struct Input {
        std::vector<Contour2D>  dxfContours;
        TubeProfile             profile;
        WrapAlignment           alignment;
        TilingParams            tiling;
        ISurfaceMapper&         mapper;
    };
    
    struct Output {
        std::vector<CutFeature> features;   // wrapped features
        std::vector<std::string> warnings;
    };
    
    Output execute(const Input& input);
};
```

---

## 7. Edge Cases

| Case | Handling |
|------|----------|
| Feature crosses seam (0°/360°) | Shift + normalize (section 2.2) |
| Feature crosses corner (rect tube) | Contour spans multiple segments — OK, mapper handles per-point |
| Feature larger than tube circumference | Error — physically impossible, reject |
| Feature at tube end (near cut-off) | Warning — may interfere with end cut |
| DXF extends beyond tube length | Error — trim or reject, user must fix |
| Very small feature (< 1mm) | Warning — may cause pierce issues (see spec-07) |
