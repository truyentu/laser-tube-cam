# Research E1-E3: DXF Point Mapping & Curve Distortion khi Wrap lên Ống

Date: 2026-06-04
Status: Complete

---

## Tổng quan

Section E là **inverse** của Section D (Unwrap). Ở đây ta lấy 2D DXF pattern và **wrap** lên bề mặt ống 3D.

```
DXF 2D Pattern (u, v)
    │
    ├── E1: Wrap lên Cylinder → 3D point
    ├── E2: Wrap lên Rectangular tube → 3D point
    └── E3: Xử lý distortion (arc/circle trên cylinder)
```

**Convention DXF cho tube cutting:**
- X axis (DXF) = u = hướng dọc trục ống (axial, mm)
- Y axis (DXF) = v = hướng quanh chu vi (circumferential, mm arc length)

---

## E1. Point Mapping 2D → 3D cho Cylinder

### E1.1 Core Formula

Cylinder bán kính R, trục dọc X, seam angle θ₀:

```
Input:  (u, v) từ DXF
Output: (x, y, z) trên cylinder

  x = u
  θ = θ₀ + v / R        (radians)
  y = R · cos(θ)
  z = R · sin(θ)
```

### E1.2 Seam Angle Convention

| θ₀ | DXF (0,0) maps to | Mô tả |
|----|-------------------|--------|
| -π/2 | (0, 0, -R) → bottom | Seam ở đáy (phổ biến nhất) |
| 0 | (0, R, 0) → 3 o'clock | Seam ở phải |
| π/2 | (0, 0, +R) → top | Seam ở đỉnh |

**Default:** θ₀ = -π/2 (seam bottom, v tăng CCW nhìn từ +X).

### E1.3 Domain & Wrap-Around

```
u ∈ [0, tube_length]       (axial)
v ∈ [0, 2πR)               (circumference)

Nếu v ≥ 2πR → pattern vượt quá 1 vòng → WARNING
Nếu v < 0   → pattern nằm "trước" seam  → WARNING hoặc wrap
```

### E1.4 Implementation

```cpp
struct CylinderWrapper {
    double R;
    double theta0;     // seam angle, default -π/2
    double circumference;

    CylinderWrapper(double radius, double seamAngle = -M_PI / 2.0)
        : R(radius), theta0(seamAngle), circumference(2.0 * M_PI * radius) {}

    gp_Pnt Wrap(double u, double v) const {
        double theta = theta0 + v / R;
        return {u, R * cos(theta), R * sin(theta)};
    }

    // Validate: point nằm trong phạm vi tube
    bool IsValid(double u, double v, double tubeLength) const {
        return u >= 0 && u <= tubeLength
            && v >= 0 && v < circumference;
    }

    // Machine coordinates
    TubeCLPoint ToMachine(double u, double v) const {
        TubeCLPoint cl;
        cl.X = u;
        cl.A = (v / R) * 180.0 / M_PI;  // degrees from seam
        cl.Y = 0;
        cl.Z = 0;
        return cl;
    }
};
```

### E1.5 Wrap toàn bộ DXF Polyline

```cpp
std::vector<gp_Pnt> WrapPolyline(
    const std::vector<Point2D>& dxfPoints,
    const CylinderWrapper& wrapper) {

    std::vector<gp_Pnt> result;
    result.reserve(dxfPoints.size());
    for (const auto& p : dxfPoints) {
        result.push_back(wrapper.Wrap(p.x, p.y));
    }
    return result;
}
```

---

## E2. Point Mapping 2D → 3D cho Rectangular Tube

### E2.1 Face Selection từ v

Ống vuông W × H (no corner radius):
```
v ∈ [0, W)        → Bottom face
v ∈ [W, W+H)      → Right face
v ∈ [W+H, 2W+H)   → Top face
v ∈ [2W+H, 2W+2H) → Left face
```

### E2.2 3D Mapping per Face

```cpp
gp_Pnt RectWrap(double u, double v, double W, double H) {
    double P = 2.0 * (W + H);
    v = fmod(v, P);
    if (v < 0) v += P;

    if (v < W) {
        // Bottom: y tăng từ -W/2, z = -H/2
        return {u, -W/2.0 + v, -H/2.0};
    } else if (v < W + H) {
        // Right: z tăng từ -H/2, y = +W/2
        return {u, W/2.0, -H/2.0 + (v - W)};
    } else if (v < 2*W + H) {
        // Top: y giảm từ +W/2, z = +H/2
        return {u, W/2.0 - (v - W - H), H/2.0};
    } else {
        // Left: z giảm từ +H/2, y = -W/2
        return {u, -W/2.0, H/2.0 - (v - 2*W - H)};
    }
}
```

### E2.3 Với Corner Radius

Khi có corner radius r, thêm 4 arc zones giữa các flat faces:

```cpp
gp_Pnt RoundedRectWrap(double u, double v,
                        double W, double H, double r) {
    // Perimeter: P = 2(W+H) + 2r(π-4)
    // 8 segments: flat, arc, flat, arc, flat, arc, flat, arc
    // (xem chi tiết tại research-D3-D4)

    auto seg = EvaluateSegment(v, W, H, r);  // từ D3

    if (seg.type == FLAT) {
        // Direct planar mapping
        return ComputeFlatPoint(u, seg);
    } else {
        // Arc zone: corner circle mapping
        double theta = seg.phiStart + seg.localS / r;
        double y = seg.cy + r * cos(theta);
        double z = seg.cz + r * sin(theta);
        return {u, y, z};
    }
}
```

### E2.4 Features Crossing Fold Lines

DXF line/arc vượt qua ranh giới face → phải subdivide tại fold:

```cpp
std::vector<gp_Pnt> WrapLineOnRect(
    double u1, double v1, double u2, double v2,
    double W, double H, double r, double chordTol = 0.01) {

    // Tìm tất cả v boundaries giữa v1 và v2
    auto foldPositions = GetFoldPositions(W, H, r);
    std::vector<double> tSplits = {0.0, 1.0};

    double vMin = std::min(v1, v2);
    double vMax = std::max(v1, v2);

    for (double fv : foldPositions) {
        if (fv > vMin && fv < vMax) {
            double t = (fv - v1) / (v2 - v1);
            tSplits.push_back(t);
        }
    }
    std::sort(tSplits.begin(), tSplits.end());

    // Sample tại mỗi split + between
    std::vector<gp_Pnt> result;
    for (double t : tSplits) {
        double u = u1 + t * (u2 - u1);
        double v = v1 + t * (v2 - v1);
        result.push_back(RoundedRectWrap(u, v, W, H, r));
    }
    return result;
}
```

---

## E3. Arc/Curve Distortion khi Wrap lên Cylinder

### E3.1 Key Insight: Cylinder là Developable → KHÔNG có metric distortion

Cylinder có K = 0 → isometric mapping → **mọi khoảng cách được bảo toàn**.
Arc lengths, angles đều giữ nguyên. KHÔNG có "distortion" theo nghĩa metric.

**Nhưng:** Hình dạng 3D KHÁC hình dạng 2D visually:

| DXF (2D) | Trên Cylinder (3D) | Giải thích |
|-----------|-------------------|------------|
| Horizontal line | Axial line | Không thay đổi |
| Vertical line | Vòng tròn (cross-section) | Không thay đổi |
| Diagonal line | **Helix** | Thẳng → xoắn |
| Circle | **Non-planar 3D curve** | Phẳng → cong trong space |
| Arc | Non-planar arc | Tương tự circle |

### E3.2 Distortion of Circle trên Cylinder

Circle DXF: center (cu, cv), radius ρ. Khi wrap:

```
x(t) = cu + ρ·cos(t)
θ(t) = θ₀ + (cv + ρ·sin(t)) / R
y(t) = R·cos(θ(t))
z(t) = R·sin(θ(t))
```

**Planarity error** (ra khỏi mặt phẳng):
```
ε_planarity ≈ ρ² / (2R)     khi ρ << R
```

| ρ/R | Error/ρ | Ý nghĩa |
|-----|---------|---------|
| < 0.1 | < 0.5% | Bỏ qua, coi như flat circle |
| 0.1–0.3 | 0.5–4.5% | Nhỏ, subdivide 32+ points |
| > 0.3 | > 4.5% | Đáng kể, phải xử lý 3D curve |
| ≈ 1.0 | ~50% | Extreme |

### E3.3 Design Intent: 2 Cases

**Case A — Surface Circle (phổ biến nhất):**
- DXF vẽ hole "trên bề mặt trải phẳng"
- Circle trong DXF → cut path trên surface → non-planar 3D
- Đây là workflow tiêu chuẩn: khách hàng vẽ pattern đã unrolled

**Case B — Physical Round Hole (lỗ tròn thật trong 3D):**
- Lỗ phải chấp nhận pin tròn (intersection cylinder-cylinder)
- Lỗ tròn thật trên cylinder = intersection curve (KHÔNG phải circle trong DXF)
- Trong DXF: shape hơi elongated (correction nhỏ khi d << 2R)
- Thường do designer xử lý, KHÔNG phải CAM

**Recommendation:** Default = Case A. Cung cấp flag cho user chọn Case B nếu cần.

### E3.4 Adaptive Subdivision cho Accurate Wrapping

```cpp
// Recursive adaptive: chia nhỏ arc/line đến khi chord error < tolerance
void SubdivideAndWrap(
    double u0, double v0,
    double u1, double v1,
    const CylinderWrapper& wrapper,
    double tolerance,
    std::vector<gp_Pnt>& output) {

    gp_Pnt p0 = wrapper.Wrap(u0, v0);
    gp_Pnt p1 = wrapper.Wrap(u1, v1);

    // Midpoint trong DXF
    double um = (u0 + u1) * 0.5;
    double vm = (v0 + v1) * 0.5;
    gp_Pnt pm = wrapper.Wrap(um, vm);

    // Midpoint trên chord 3D
    gp_Pnt chordMid = {(p0.X()+p1.X())*0.5,
                       (p0.Y()+p1.Y())*0.5,
                       (p0.Z()+p1.Z())*0.5};

    double deviation = pm.Distance(chordMid);

    if (deviation < tolerance) {
        output.push_back(p1);
    } else {
        SubdivideAndWrap(u0, v0, um, vm, wrapper, tolerance, output);
        SubdivideAndWrap(um, vm, u1, v1, wrapper, tolerance, output);
    }
}
```

### E3.5 Tessellate DXF Arc → 3D Points

```cpp
std::vector<gp_Pnt> WrapDxfArc(
    double centerU, double centerV,   // arc center trong DXF
    double radius,                     // arc radius
    double startAngle, double endAngle, // radians
    const CylinderWrapper& wrapper,
    double tolerance = 0.01) {

    std::vector<gp_Pnt> result;

    // Quick check: negligible distortion?
    double planError = radius * radius / (2.0 * wrapper.R);
    int N = (planError < tolerance * 0.1) ? 16 : 64;  // initial segments

    double u0 = centerU + radius * cos(startAngle);
    double v0 = centerV + radius * sin(startAngle);
    result.push_back(wrapper.Wrap(u0, v0));

    double dAngle = (endAngle - startAngle) / N;
    for (int i = 0; i < N; ++i) {
        double a0 = startAngle + i * dAngle;
        double a1 = startAngle + (i + 1) * dAngle;

        double us = centerU + radius * cos(a0);
        double vs = centerV + radius * sin(a0);
        double ue = centerU + radius * cos(a1);
        double ve = centerV + radius * sin(a1);

        SubdivideAndWrap(us, vs, ue, ve, wrapper, tolerance, result);
    }

    return result;
}
```

### E3.6 Special Case: Line trên Cylinder

Đường thẳng trong DXF → geodesic trên cylinder → **KHÔNG cần subdivision cho accuracy**.
Chỉ cần 2 endpoints (wrap start + end). Machine sẽ interpolate bằng G1 move.

**Tuy nhiên:** Cho visualization/simulation, cần subdivide helix thành nhiều points.

```cpp
std::vector<gp_Pnt> WrapDxfLine(
    double u1, double v1, double u2, double v2,
    const CylinderWrapper& wrapper,
    bool forVisualization = false) {

    std::vector<gp_Pnt> result;
    result.push_back(wrapper.Wrap(u1, v1));

    if (forVisualization) {
        // Subdivide cho smooth display
        int N = std::max(2, (int)(fabs(v2-v1) / wrapper.R * 20));
        for (int i = 1; i < N; ++i) {
            double t = (double)i / N;
            double u = u1 + t * (u2 - u1);
            double v = v1 + t * (v2 - v1);
            result.push_back(wrapper.Wrap(u, v));
        }
    }

    result.push_back(wrapper.Wrap(u2, v2));
    return result;
}
```

### E3.7 Summary — Khi nào cần subdivide

| Entity | ρ/R < 0.1 | ρ/R ≥ 0.1 |
|--------|-----------|-----------|
| LINE | 2 points đủ | 2 points đủ (geodesic exact) |
| ARC | 16 points | Adaptive subdivision |
| CIRCLE | 32 points | Adaptive subdivision |
| SPLINE | Sample theo De Boor, rồi wrap | Adaptive |

---

## References

- Developable surface isometric mapping — zero metric distortion
- Helix as geodesic on cylinder
- Adaptive curve tessellation for CNC chord error control
