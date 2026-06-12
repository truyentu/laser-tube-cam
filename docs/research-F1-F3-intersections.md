# Research F1-F3: Intersection Curves — Cylinder-Cylinder & Cylinder-Plane

Date: 2026-06-04
Status: Complete

---

## Tổng quan

Intersection curves là đường giao giữa các solid, dùng để tính toolpath cho:
- **Cope/Saddle cut** (T-joint): cắt đầu branch tube khớp vào main tube
- **Miter cut**: cắt vát đầu ống bằng mặt phẳng nghiêng
- **Multi-branch joints**: nhiều ống giao nhau tại 1 điểm

```
Main Tube (cylinder R)
    │
    ├── Branch 90° (F1) → saddle curve
    ├── Branch oblique φ (F2) → asymmetric saddle
    └── Cutting plane (F3) → ellipse / sinusoid
```

---

## F1. Hai Cylinder Vuông Góc (90° T-Joint)

### F1.1 Setup

```
Main tube:   trục X, bán kính R    →  y² + z² = R²
Branch tube: trục Z tại x₀, bán kính r  →  (x-x₀)² + y² = r²
```

### F1.2 Derivation

Parametrize branch surface bằng angle θ:
```
x(θ) = x₀ + r·cos θ
y(θ) = r·sin θ
```

Substitute vào main tube equation y² + z² = R²:
```
r²·sin²θ + z² = R²
z(θ) = ±√(R² - r²·sin²θ)
```

### F1.3 3D Parametric Form (Complete)

```
θ ∈ [0, 2π):

x(θ) = x₀ + r·cos θ
y(θ) = r·sin θ
z(θ) = ±√(R² - r²·sin²θ)
```

Dấu ± cho 2 nhánh: mặt trước (+) và mặt sau (-) của main tube.
Cho T-joint xuyên hoàn toàn: 2 nhánh nối thành 1 closed curve.

### F1.4 Unwrapped Form (2D Template)

Trên main tube unwrapped surface (u = axial, v = arc length):
```
u(θ) = x₀ + r·cos θ
v(θ) = R·arcsin(r·sin θ / R)
```

Đây là **saddle profile** — dạng template cắt cope trên bề mặt trải phẳng.

### F1.5 Special Cases

**r = R (cùng đường kính):**
```
z(θ) = ±R·|cos θ|
v(θ) = R·θ     (for θ ∈ [-π/2, π/2])

Unwrapped: u = x₀ + R·cos(v/R) → pure cosine
Amplitude = R (maximum saddle depth)
```

**r << R (branch nhỏ hơn nhiều):**
```
arcsin(r·sinθ/R) ≈ r·sinθ/R    (small angle approx)

v(θ) ≈ r·sin θ
u(θ) = x₀ + r·cos θ

→ Template ≈ circle radius r (gần như tròn trên unwrap)
```

### F1.6 Curve Properties

```
Z range:    [±√(R²-r²), ±R]       sâu nhất tại θ = ±π/2
X range:    [x₀-r, x₀+r]          rộng nhất tại θ = 0, π
Arc length: ≈ 2π·r·(1 + r²/(4R²))  (xấp xỉ cho r < R)
```

### F1.7 Implementation

```cpp
struct CylCylIntersection90 {
    double R;       // main tube radius
    double r;       // branch radius
    double x0;      // axial position of branch center

    // 3D point tại parameter θ (front branch, z > 0)
    gp_Pnt Eval3D(double theta) const {
        double x = x0 + r * cos(theta);
        double y = r * sin(theta);
        double z = sqrt(std::max(0.0, R*R - r*r*sin(theta)*sin(theta)));
        return {x, y, z};
    }

    // Unwrapped 2D point
    Point2D EvalUnwrapped(double theta) const {
        double u = x0 + r * cos(theta);
        double sinVal = std::clamp(r * sin(theta) / R, -1.0, 1.0);
        double v = R * asin(sinVal);
        return {u, v};
    }

    // Full curve (N sample points, front branch)
    std::vector<gp_Pnt> SampleCurve3D(int N = 360) const {
        std::vector<gp_Pnt> pts;
        for (int i = 0; i <= N; ++i) {
            double theta = 2.0 * M_PI * i / N;
            pts.push_back(Eval3D(theta));
        }
        return pts;
    }

    std::vector<Point2D> SampleTemplate(int N = 360) const {
        std::vector<Point2D> pts;
        for (int i = 0; i <= N; ++i) {
            double theta = 2.0 * M_PI * i / N;
            pts.push_back(EvalUnwrapped(theta));
        }
        return pts;
    }
};
```

---

## F2. Hai Cylinder Góc Nghiêng (Oblique Angle φ)

### F2.1 Setup

```
Main tube:   trục X, bán kính R
Branch tube: trục nghiêng góc φ so với main axis (trong mặt phẳng XZ)
             bán kính r, giao main axis tại x₀

φ = 90° → vuông góc (F1)
φ < 90° → nghiêng (F2)
```

### F2.2 General Parametric Form

```
θ ∈ [0, 2π):

x(θ) = x₀ + [r·cos θ ∓ cos φ · √(R² - r²·sin²θ)] / sin φ
y(θ) = r·sin θ
z(θ) = ±√(R² - r²·sin²θ)
```

**Key insight:** z(θ) GIỐNG F1! Góc nghiêng CHỈ ảnh hưởng x(θ).

### F2.3 Verification: φ = 90° → F1

```
cos 90° = 0, sin 90° = 1

x(θ) = x₀ + [r·cos θ - 0] / 1 = x₀ + r·cos θ  ✓
```

### F2.4 Unwrapped Form

```
u(θ) = x₀ + [r·cos θ ∓ cos φ · √(R² - r²·sin²θ)] / sin φ
v(θ) = R·arcsin(r·sin θ / R)
```

v(θ) giống F1 — chỉ u(θ) bị stretch bởi góc φ.

### F2.5 Effect of Angle φ

```
Axial extent ≈ 2r / sin φ + 2R·cos φ / sin φ

φ = 90°: extent = 2r
φ = 60°: extent ≈ 2.31r + 1.15R
φ = 45°: extent ≈ 2.83r + 1.41R
φ = 30°: extent ≈ 4r + 3.46R
```

Góc càng nhỏ → cut càng dài theo trục → cần nhiều material → giới hạn thực tế ≈ 20-25°.

### F2.6 Implementation

```cpp
struct CylCylIntersectionOblique {
    double R, r, x0;
    double phi;      // angle in radians (90° = π/2 for perpendicular)

    gp_Pnt Eval3D(double theta, bool frontBranch = true) const {
        double sinT = sin(theta);
        double sq = sqrt(std::max(0.0, R*R - r*r*sinT*sinT));

        double sign = frontBranch ? 1.0 : -1.0;
        double x = x0 + (r*cos(theta) - cos(phi)*sign*sq) / sin(phi);
        double y = r * sinT;
        double z = sign * sq;
        return {x, y, z};
    }

    Point2D EvalUnwrapped(double theta, bool frontBranch = true) const {
        double sinT = sin(theta);
        double sq = sqrt(std::max(0.0, R*R - r*r*sinT*sinT));

        double sign = frontBranch ? 1.0 : -1.0;
        double u = x0 + (r*cos(theta) - cos(phi)*sign*sq) / sin(phi);
        double v = R * asin(std::clamp(r*sinT/R, -1.0, 1.0));
        return {u, v};
    }
};
```

---

## F3. Cylinder vs Plane (Miter Cut)

### F3.1 Setup

```
Main tube:    trục X, bán kính R → y² + z² = R²
Cutting plane: a·x + b·y + c·z = d
```

### F3.2 3D Parametric Form

Parametrize tube surface:
```
y(θ) = R·cos θ
z(θ) = R·sin θ

Substitute vào plane equation:
a·x + b·R·cos θ + c·R·sin θ = d

x(θ) = [d - R·(b·cos θ + c·sin θ)] / a
```

**Complete form:**
```
x(θ) = [d - R·(b·cos θ + c·sin θ)] / a
y(θ) = R·cos θ
z(θ) = R·sin θ
```

### F3.3 Simplification — Single Sinusoid

```
b·cos θ + c·sin θ = A·cos(θ - ψ)

A = √(b² + c²)
ψ = atan2(c, b)

x(θ) = d/a - (R·A/a)·cos(θ - ψ)
```

→ x biến thiên sinusoidal với amplitude = R·√(b²+c²)/a

### F3.4 Unwrapped Form (Pure Sinusoid)

```
u(v) = d/a - (R/a)·√(b²+c²) · cos(v/R - ψ)

Với v = R·θ
```

**Miter cut trên unwrapped surface = PURE SINUSOID.**

### F3.5 Standard Miter (plane nghiêng trong XZ)

Plane: x·sin α + z·cos α = d (nghiêng góc α so với tube cross-section):
```
a = sin α, b = 0, c = cos α

x(θ) = [d - R·cos α · sin θ] / sin α
     = d/sin α - R·(cos α / sin α)·sin θ
     = d/sin α - R·cot α · sin θ

Amplitude = R·cot α = R·cos α / sin α = R / tan α
```

### F3.6 Special Cases

| Angle α | Amplitude | Mô tả |
|---------|-----------|--------|
| 90° (vuông góc) | 0 | Straight cut (circle → line) |
| 45° | R | Standard miter |
| 30° | R·√3 ≈ 1.73R | Steep miter |
| 60° | R/√3 ≈ 0.58R | Shallow miter |
| < 25° | > 2.14R | Practical limit (knife-edge warning) |

### F3.7 Ellipse Parameters (3D curve)

Intersection curve là spatial ellipse:
```
Semi-minor axis: b = R            (tube radius)
Semi-major axis: a = R / sin α    (stretched by angle)
Eccentricity:    e = cos α
```

### F3.8 Implementation

```cpp
struct CylinderPlaneIntersection {
    double R;           // tube radius
    double alpha;       // miter angle (rad), 90° = π/2 for straight

    // Standard XZ-plane miter
    double amplitude() const { return R / tan(alpha); }

    gp_Pnt Eval3D(double theta, double x_offset = 0) const {
        double x = x_offset + amplitude() * sin(theta);
        double y = R * cos(theta);
        double z = R * sin(theta);
        return {x, y, z};
    }

    Point2D EvalUnwrapped(double theta, double x_offset = 0) const {
        double u = x_offset + amplitude() * sin(theta);
        double v = R * theta;
        return {u, v};
    }

    // Full template
    std::vector<Point2D> GenerateTemplate(int N = 360,
                                           double x_offset = 0) const {
        std::vector<Point2D> pts;
        for (int i = 0; i <= N; ++i) {
            double theta = 2.0 * M_PI * i / N;
            pts.push_back(EvalUnwrapped(theta, x_offset));
        }
        return pts;
    }
};

// General plane (a,b,c,d)
struct GeneralPlaneIntersection {
    double R;
    double a, b, c, d;  // plane coefficients

    gp_Pnt Eval3D(double theta) const {
        double x = (d - R*(b*cos(theta) + c*sin(theta))) / a;
        double y = R * cos(theta);
        double z = R * sin(theta);
        return {x, y, z};
    }

    Point2D EvalUnwrapped(double theta) const {
        double u = (d - R*(b*cos(theta) + c*sin(theta))) / a;
        double v = R * theta;
        return {u, v};
    }
};
```

### F3.9 OCCT: Exact Ellipse Construction

```cpp
#include <Geom_Ellipse.hxx>
#include <BRepBuilderAPI_MakeEdge.hxx>

TopoDS_Edge CreateMiterEllipse(double R, double alpha, double x0) {
    double semiMajor = R / sin(alpha);
    double semiMinor = R;

    gp_Pnt center(x0, 0.0, 0.0);
    gp_Dir normal(cos(alpha), 0.0, -sin(alpha));
    gp_Dir xDir(sin(alpha), 0.0, cos(alpha));
    gp_Ax2 ax(center, normal, xDir);

    Handle(Geom_Ellipse) ellipse = new Geom_Ellipse(ax, semiMajor, semiMinor);
    return BRepBuilderAPI_MakeEdge(ellipse).Edge();
}
```

---

## Summary Table

| Case | z(θ) | Unwrapped shape | Key parameter |
|------|------|-----------------|---------------|
| F1 (90° T-joint) | ±√(R²-r²sin²θ) | Saddle arch | r/R ratio |
| F2 (oblique φ) | ±√(R²-r²sin²θ) | Asymmetric saddle | φ angle |
| F3 (miter plane) | R·sinθ (on surface) | Pure sinusoid | α angle |

**Key insight:** F1 và F2 share CÙNG z(θ). Góc nghiêng chỉ shift x distribution.

---

## References

- Stockie (SFU) — parametric pipe intersection curves
- Wolfram MathWorld — cylinder-cylinder intersection
- Differential geometry of spatial curves on cylinders
