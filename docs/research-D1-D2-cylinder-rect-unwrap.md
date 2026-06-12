# Research D1-D2: Cylinder & Rectangular Tube Unwrap

Date: 2026-06-04
Status: Complete

---

## D1. Cylinder Unwrap — Isometric Mapping

### D1.1 Tại sao Cylinder Unwrap chính xác (K = 0)

**Gaussian Curvature = 0 → Developable Surface → Isometric (không biến dạng)**

Cylinder bán kính R, trục X:
```
r(x, θ) = (x, R·cos θ, R·sin θ)
```

First Fundamental Form:
```
E = 1,  F = 0,  G = R²
ds² = dx² + R²dθ²
```

Second Fundamental Form:
```
L = 0,  M = 0,  N = R
```

Gaussian curvature:
```
K = (L·N - M²) / (E·G - F²) = (0·R - 0) / (R²) = 0
```

K = 0 → surface phẳng được mà KHÔNG méo → isometric mapping tồn tại.

### D1.2 Công thức Unwrap

**Forward (3D → 2D):**
```
Input:  Point P trên cylinder, params (x, θ)
Output: Point Q trên mặt phẳng (u, v)

  u = x           (vị trí dọc trục)
  v = R · θ       (arc length quanh chu vi)

Với θ = atan2(y, z) khi axis = X
```

**Inverse (2D → 3D):**
```
Input:  Point Q = (u, v)
Output: Point P trên cylinder

  x = u
  y = R · cos(v / R)
  z = R · sin(v / R)
```

**Domain:**
```
u ∈ [0, tube_length]
v ∈ [0, 2πR)          (circumference)
```

### D1.3 Proof of Isometry (bảo toàn khoảng cách)

```
du = dx,  dv = R·dθ

ds²_plane = du² + dv² = dx² + R²dθ² = ds²_cylinder  ✓
```

Mọi khoảng cách, góc, diện tích đều bảo toàn chính xác.

### D1.4 Biến đổi Curves

| Curve trên Cylinder | Curve trong Unwrap |
|---------------------|-------------------|
| Axial line (θ = const) | Đường ngang (v = const) |
| Circle quanh chu vi (x = const) | Đường dọc (u = const) |
| Helix (pitch p) | Đường chéo thẳng, slope = p/(2πR) |
| Oblique plane cut | **Sinusoid**: u = u₀ + A·cos(v/R + φ) |

### D1.5 Miter Cut → Sinusoid

Mặt phẳng cắt nghiêng góc β so với trục:
```
u(v) = u₀ + R·tan(β) · cos(v/R + φ)

Amplitude = R·tan(β)
Period    = 2πR (full circumference)
```

Với β = 45° (miter thường gặp): Amplitude = R.

### D1.6 Implementation (C++)

```cpp
struct CylinderUnwrapper {
    double radius;
    gp_Ax1 tubeAxis;
    gp_Dir refDir;     // zero-angle reference direction

    // 3D → 2D
    Point2D Forward(const gp_Pnt& pt3d) const {
        gp_Vec toPoint(tubeAxis.Location(), pt3d);
        gp_Dir axDir = tubeAxis.Direction();

        // u = projection lên axis
        double u = toPoint.Dot(gp_Vec(axDir));

        // Tính radial vector
        gp_Pnt axialPt = tubeAxis.Location().Translated(gp_Vec(axDir) * u);
        gp_Vec radial(axialPt, pt3d);

        // θ = angle từ refDir
        double theta = atan2(radial.Dot(gp_Vec(refDir.Crossed(axDir))),
                             radial.Dot(gp_Vec(refDir)));
        if (theta < 0) theta += 2.0 * M_PI;

        double v = radius * theta;
        return {u, v};
    }

    // 2D → 3D
    gp_Pnt Inverse(double u, double v) const {
        double theta = v / radius;
        gp_Dir axDir = tubeAxis.Direction();
        gp_Dir perpDir = refDir.Crossed(axDir);

        gp_Pnt axialPt = tubeAxis.Location().Translated(gp_Vec(axDir) * u);
        gp_Vec offset = gp_Vec(refDir) * (radius * cos(theta))
                      + gp_Vec(perpDir) * (radius * sin(theta));

        return axialPt.Translated(offset);
    }

    // Machine coordinates
    TubeCLPoint ToMachine(double u, double v) const {
        TubeCLPoint cl;
        cl.X = u;
        cl.A = (v / radius) * 180.0 / M_PI;  // degrees
        cl.Y = 0;       // ống tròn: Y = 0
        cl.Z = 0;       // standoff set by post-processor
        return cl;
    }
};
```

### D1.7 Convention cho Machine

```
u → X_machine (feed axis, mm)
v → A_machine (rotation axis, degrees)

A = v / R × (180/π)     [degrees]
A ∈ [0°, 360°)          hoặc unwrapped liên tục

Seam line: v = 0 (= v = 2πR)
```

---

## D2. Rectangular Tube Unwrap — Multi-Face Stitching

### D2.1 Geometry

Ống vuông/chữ nhật: width W, height H, trục X.
Cross-section gồm 4 mặt phẳng:

```
        W
    ┌─────────┐
    │  Top    │ H
    │         │
    └─────────┘
  Left       Right
    ┌─────────┐
    │ Bottom  │
    └─────────┘
```

### D2.2 Perimeter & Face Layout

Total perimeter: P = 2(W + H)

Unwrap thành 4 faces liền nhau theo v:

```
v = 0     → W       : Bottom face
v = W     → W+H     : Right face
v = W+H   → 2W+H    : Top face
v = 2W+H  → 2W+2H   : Left face
```

### D2.3 Face Selection

```cpp
struct FaceInfo {
    int faceId;        // 0=Bottom, 1=Right, 2=Top, 3=Left
    double localV;     // offset within face
    double faceWidth;  // W or H
    double A_deg;      // machine A angle
    double Y_head;     // machine head height
};

FaceInfo SelectFace(double v, double W, double H) {
    double P = 2.0 * (W + H);
    v = fmod(v, P);
    if (v < 0) v += P;

    if (v < W) {
        return {0, v, W, 0.0, H / 2.0};          // Bottom
    } else if (v < W + H) {
        return {1, v - W, H, 90.0, W / 2.0};     // Right
    } else if (v < 2 * W + H) {
        return {2, v - W - H, W, 180.0, H / 2.0}; // Top
    } else {
        return {3, v - 2*W - H, H, 270.0, W / 2.0}; // Left
    }
}
```

### D2.4 Forward Map (2D → 3D)

```cpp
gp_Pnt RectUnwrapTo3D(double u, double v, double W, double H) {
    FaceInfo fi = SelectFace(v, W, H);

    switch (fi.faceId) {
        case 0:  // Bottom: y = -W/2 + s, z = -H/2
            return {u, -W/2.0 + fi.localV, -H/2.0};
        case 1:  // Right: y = +W/2, z = -H/2 + s
            return {u, +W/2.0, -H/2.0 + fi.localV};
        case 2:  // Top: y = +W/2 - s, z = +H/2
            return {u, +W/2.0 - fi.localV, +H/2.0};
        case 3:  // Left: y = -W/2, z = +H/2 - s
            return {u, -W/2.0, +H/2.0 - fi.localV};
    }
}
```

### D2.5 Inverse Map (3D → 2D)

```cpp
Point2D RectPointToUnwrap(const gp_Pnt& pt, double W, double H) {
    double u = pt.X();
    double y = pt.Y(), z = pt.Z();
    double v = 0;
    double tol = 0.01;

    if (fabs(z + H/2) < tol) {
        // Bottom face (z ≈ -H/2)
        v = y + W/2.0;
    } else if (fabs(y - W/2) < tol) {
        // Right face (y ≈ +W/2)
        v = W + (z + H/2.0);
    } else if (fabs(z - H/2) < tol) {
        // Top face (z ≈ +H/2)
        v = W + H + (W/2.0 - y);
    } else {
        // Left face (y ≈ -W/2)
        v = 2*W + H + (H/2.0 - z);
    }

    return {u, v};
}
```

### D2.6 Machine Coordinates

| Face | A (°) | Y_head (mm) | Mô tả |
|------|--------|-------------|--------|
| Bottom | 0° | H/2 | Laser chiếu từ dưới lên |
| Right | 90° | W/2 | Laser chiếu từ phải |
| Top | 180° | H/2 | Laser chiếu từ trên |
| Left | 270° | W/2 | Laser chiếu từ trái |

**Square tube (W = H):** Y_head = const → đơn giản hơn, không cần thay đổi Y.

### D2.7 Features Crossing Fold Lines

Feature vượt qua ranh giới 2 faces (v = W, W+H, 2W+H, 2W+2H):

```cpp
bool CrossesFold(double vStart, double vEnd, double W, double H) {
    double folds[] = {W, W+H, 2*W+H, 2*W+2*H};
    for (double f : folds) {
        if (vStart < f && f < vEnd) return true;
    }
    return false;
}
```

**Xử lý:** Máy phải:
1. Cắt phần trên face hiện tại
2. Retract head
3. Xoay A-axis 90°, adjust Y_head
4. Tiếp tục cắt trên face mới

### D2.8 Plane Cut → Piecewise Linear trong Unwrap

Mặt phẳng cắt ống vuông → trên mỗi face tạo đường thẳng:

```
Face 0 (Bottom, z = -H/2):  u = C₀ - (b/a)·v_local
Face 1 (Right,  y = +W/2):  u = C₁ - (c/a)·v_local
Face 2 (Top,    z = +H/2):  u = C₂ + (b/a)·v_local
Face 3 (Left,   y = -W/2):  u = C₃ + (c/a)·v_local
```

→ Miter cut trên ống vuông = **zigzag piecewise linear** (không phải sinusoid).

### D2.9 So sánh Cylinder vs Rectangular

| Property | Cylinder | Rectangular |
|----------|----------|-------------|
| Surface type | Smooth developable | Piecewise flat |
| K | 0 everywhere | 0 on faces, undefined at edges |
| Isometry | Exact, global | Exact per face |
| A-axis | Continuous rotation | Discrete: 0°, 90°, 180°, 270° |
| Y-axis | Constant (= R) | Steps at fold lines |
| Miter boundary | Sinusoid | Piecewise linear (zigzag) |

---

## References

- Developable surface (K=0) — differential geometry fundamentals
- Isometric mapping for cylinder — CAD/CAM standard
- Rectangular tube unfolding — sheet metal CAM conventions
