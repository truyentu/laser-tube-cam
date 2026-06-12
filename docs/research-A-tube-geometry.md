# Research A: Tube Geometry Fundamentals

Date: 2026-06-04
Status: Complete — nền tảng toán học và OCCT API cho tube profiles

---

## A1. Biểu diễn toán học các Tube Profile

### 1.1 Cylinder (Ống tròn)

**Parametric surface equation:**

```
S(u, v) = O + R·cos(u)·X̂ + R·sin(u)·Ŷ + v·Ẑ

Trong đó:
  O = origin (điểm gốc trên trục ống)
  R = bán kính ống
  X̂, Ŷ = unit vectors vuông góc với trục
  Ẑ = unit vector dọc trục ống (tube axis direction)
  u ∈ [0, 2π)  — góc quanh chu vi
  v ∈ [0, L]   — vị trí dọc trục (L = chiều dài ống)
```

**Tính chất quan trọng:**
- **Developable surface** — Gaussian curvature K = 0 tại mọi điểm
- Trải phẳng KHÔNG biến dạng (isometric mapping)
- Chu vi = 2πR
- Arc length trên bề mặt = Euclidean distance trên bản trải phẳng

**OCCT representation:**
```cpp
// Geom_CylindricalSurface parametric equation:
// P(U,V) = Location + Radius·(cos(U)·XAxis + sin(U)·YAxis) + V·ZAxis
// U ∈ [0, 2π], V ∈ (-∞, +∞) — infinite, trimmed bởi face bounds
```

### 1.2 Rectangular Tube (Ống vuông/chữ nhật)

**Kích thước:** Width W × Height H, chiều dài L

**Cross-section (không có corner radius):**

Chu vi P = 2(W + H), gồm 4 đoạn thẳng (flat faces):

```
Face layout (unwrapped, nhìn từ ngoài):

  v = 0          → v = W          : Bottom face (mặt dưới)
  v = W          → v = W+H        : Right face (mặt phải)
  v = W+H        → v = 2W+H       : Top face (mặt trên)
  v = 2W+H       → v = 2W+2H = P  : Left face (mặt trái)
```

**Parametric equation (piecewise):**

```
Cho mỗi cross-section tại vị trí x dọc trục:

Bottom (v ∈ [0, W]):
  P(x,v) = (x, -W/2 + v, -H/2)

Right (v ∈ [W, W+H]):
  P(x,v) = (x, W/2, -H/2 + (v-W))

Top (v ∈ [W+H, 2W+H]):
  P(x,v) = (x, W/2 - (v-W-H), H/2)

Left (v ∈ [2W+H, 2W+2H]):
  P(x,v) = (x, -W/2, H/2 - (v-2W-H))
```

**Tính chất:**
- Mỗi face là developable (planar → K = 0)
- 4 faces = 4 mặt phẳng riêng biệt, mỗi mặt có normal khác nhau
- Transition giữa faces = discontinuity trong normal direction

### 1.3 Square Tube

Trường hợp đặc biệt của Rectangular: W = H = S
- Chu vi P = 4S
- Mỗi face có arc length = S
- Đối xứng 4 lần (C4 symmetry)

### 1.4 Rounded Rectangle (Ống vuông có corner radius)

**Kích thước:** Width W × Height H, corner radius r

**Constraints:**
- r ≤ min(W, H) / 2 (radius không vượt quá nửa cạnh ngắn nhất)
- Khi r = min(W,H)/2 và W = H: thành stadium (oblong)
- Khi r = W/2 = H/2: thành circle

**Chu vi:**
```
P = 2(W - 2r) + 2(H - 2r) + 2πr
  = 2(W + H) - 8r + 2πr
  = 2(W + H) + 2r(π - 4)

Simplified: P = 2(a + b) + 2πr
  với a = W - 2r (chiều dài phần thẳng ngang)
      b = H - 2r (chiều dài phần thẳng dọc)
```

**Diện tích cross-section:**
```
A = W·H - (4 - π)r²
  = a·b + 2r(a + b) + πr²
```

---

## A2. Surface Parameterization cho từng Profile Type

### 2.1 Cylinder — UV Mapping

```
Unwrap mapping (3D → 2D):
  u_flat = v (vị trí dọc trục, giữ nguyên)
  v_flat = R·u (arc length = radius × angle)

Inverse (2D → 3D):
  x_3D = u_flat
  angle = v_flat / R
  y_3D = R·cos(angle)
  z_3D = R·sin(angle)
```

**Tính chất isometric:**
- ds² (3D) = dv² + R²du² = du_flat² + dv_flat²  = ds² (2D)
- Mọi khoảng cách được bảo toàn khi trải phẳng
- Arc trên 3D → arc trên 2D (không biến dạng)

### 2.2 Rectangular Tube — Piecewise Planar Mapping

Mỗi face đã là phẳng → mapping trivial (chỉ rotate/translate):

```
Machine coordinate mapping:

Bottom face (v ∈ [0, W]):
  X_machine = x
  A_machine = atan2(0, -1) mapped to rotation → A = 0° convention
  Y_machine = H/2 (head ở trên nhìn xuống)

Right face (v ∈ [W, W+H]):
  X_machine = x
  A_machine = 90°
  Y_machine = W/2

Top face (v ∈ [W+H, 2W+H]):
  X_machine = x
  A_machine = 180°
  Y_machine = H/2

Left face (v ∈ [2W+H, 2W+2H]):
  X_machine = x
  A_machine = 270°
  Y_machine = W/2
```

**Y axis (head height)** thay đổi theo face đang cắt vì khoảng cách từ tâm xoay tới bề mặt khác nhau giữa top/bottom (H/2) và left/right (W/2).

### 2.3 Rounded Rectangle — Blended Mapping

8 segments trong cross-section:

```
Segment layout (arc-length parameterized, v ∈ [0, P]):

Seg 1: Bottom flat      v ∈ [0, a]                    → planar
Seg 2: Corner BR arc    v ∈ [a, a + πr/2]             → cylindrical (R=r)
Seg 3: Right flat       v ∈ [a + πr/2, a + πr/2 + b]  → planar
Seg 4: Corner TR arc    v ∈ [... , ... + πr/2]         → cylindrical
Seg 5: Top flat         v ∈ [... , ... + a]             → planar
Seg 6: Corner TL arc    v ∈ [... , ... + πr/2]         → cylindrical
Seg 7: Left flat        v ∈ [... , ... + b]             → planar
Seg 8: Corner BL arc    v ∈ [... , ... + πr/2]         → cylindrical

Với: a = W - 2r,  b = H - 2r
Total P = 4·(πr/2) + 2a + 2b = 2πr + 2(W-2r) + 2(H-2r)
```

**Mapping tại corner arc (ví dụ corner Bottom-Right):**

```
Corner center: C_BR = (W/2 - r, -H/2 + r)
Corner angle range: θ ∈ [-π/2, 0] (từ bottom sang right)

Tại arc-length offset s từ đầu corner (s ∈ [0, πr/2]):
  θ = -π/2 + s/r
  Cross-section point:
    y = C_BR.y + r·sin(θ) = (-H/2 + r) + r·sin(θ)
    z = C_BR.x + r·cos(θ) = (W/2 - r) + r·cos(θ)
```

**Tính chất quan trọng cho CAM:**
- Corner arc cũng là developable (cylinder radius r)
- Mỗi segment (flat hoặc arc) riêng lẻ đều trải phẳng chính xác
- Transition GIỮA flat↔arc: continuous (C1) trong position, discontinuous trong curvature
- Machine: tại corner phải xoay A-axis VÀ adjust Y-axis đồng thời

---

## A3. Corner Radius Handling — Blended Mapping

### 3.1 Tại sao corner radius quan trọng

| Aspect | Không có corner radius | Có corner radius |
|--------|----------------------|-----------------|
| Geometry | Sharp 90° edge | Smooth arc transition |
| Normal | Discontinuous tại corner | Continuous (nhưng curvature changes) |
| Machine motion | A jumps, Y jumps | A + Y change smoothly |
| Standoff control | Z constant per face | Z varies qua corner |
| Real-world tube | Không tồn tại | Luôn có (manufacturing) |

### 3.2 Machine Behavior tại Corner

Khi cắt qua corner radius trên ống vuông:
```
Corner arc radius = r, center distance from tube center = D

Tại góc θ trên corner arc:
  Surface normal direction thay đổi liên tục
  → A-axis phải xoay liên tục
  → Y-axis (head height) = distance from rotation center to surface
    Y(θ) = sqrt((C_x + r·cos(θ))² + (C_y + r·sin(θ))²)
  → Z-axis giữ standoff = constant (nozzle gap)
```

### 3.3 Coordinate Transform tại Corner

```
Tube center (rotation axis) tại origin.
Corner center tại (cx, cy) trong cross-section plane.

Surface point trên corner: P = (cx + r·cos(θ), cy + r·sin(θ))
Distance from center: d = |P| = sqrt(px² + py²)
Angle from reference: α = atan2(py, px)

Machine coords:
  A = α (rotation angle)
  Y = d (radial distance = head height)
  Z = standoff (constant)
```

### 3.4 Sampling Density tại Corner

Corner arc ngắn (πr/2 ≈ 1.57r) nhưng curvature = 1/r → cần sampling dense hơn flat:

```
Chord error ε cho arc radius r, step angle Δθ:
  ε = r·(1 - cos(Δθ/2))

Cho ε_max = 0.01mm, r = 3mm:
  Δθ = 2·arccos(1 - ε/r) = 2·arccos(1 - 0.01/3) ≈ 0.163 rad ≈ 9.3°
  Số points trên 1 corner (90°) ≈ 90°/9.3° ≈ 10 points

Cho r = 1mm:
  Δθ ≈ 0.283 rad ≈ 16.2°
  Số points ≈ 6 points
```

---

## A4. Tube Axis Extraction từ BRep (STEP file)

### 4.1 Strategy: Tìm cylindrical face lớn nhất

```
Algorithm:
1. Import STEP → TopoDS_Shape
2. TopExp_Explorer duyệt tất cả faces
3. Với mỗi face:
   a. BRepAdaptor_Surface adaptor(face)
   b. Kiểm tra adaptor.GetType() == GeomAbs_Cylinder
   c. Nếu cylinder: tính diện tích (GProp_GProps)
4. Face cylinder có diện tích lớn nhất = THÂN ỐNG CHÍNH
5. Extract axis: adaptor.Cylinder().Axis()
```

### 4.2 OCCT Code Pattern

```cpp
#include <TopExp_Explorer.hxx>
#include <BRepAdaptor_Surface.hxx>
#include <GProp_GProps.hxx>
#include <BRepGProp.hxx>

TopoDS_Face FindMainTubeFace(const TopoDS_Shape& shape) {
    TopoDS_Face mainFace;
    double maxArea = 0.0;

    for (TopExp_Explorer ex(shape, TopAbs_FACE); ex.More(); ex.Next()) {
        TopoDS_Face face = TopoDS::Face(ex.Current());
        BRepAdaptor_Surface adaptor(face);

        if (adaptor.GetType() == GeomAbs_Cylinder) {
            GProp_GProps props;
            BRepGProp::SurfaceProperties(face, props);
            double area = props.Mass();

            if (area > maxArea) {
                maxArea = area;
                mainFace = face;
            }
        }
    }
    return mainFace;
}

// Extract tube parameters:
gp_Cylinder GetTubeParams(const TopoDS_Face& mainFace) {
    BRepAdaptor_Surface adaptor(mainFace);
    return adaptor.Cylinder();
    // .Axis()     → gp_Ax1 (direction + origin)
    // .Radius()   → double
    // .Location() → gp_Pnt
}
```

### 4.3 Rectangular Tube Detection

Ống vuông/chữ nhật trong STEP = solid có 6+ planar faces:

```
Algorithm:
1. Duyệt faces, phân loại theo GeomAbs_Plane
2. Group planar faces theo normal direction (4 nhóm cho rectangular)
3. Tìm 4 nhóm lớn nhất có normals vuông góc với tube axis
4. Tube axis = direction không thuộc 4 nhóm trên
   (hoặc: tìm bằng edge direction phổ biến nhất)
5. Cross-section = W × H từ face dimensions
```

```cpp
// Phân loại surface type:
switch (adaptor.GetType()) {
    case GeomAbs_Plane:     // Mặt phẳng → face ống vuông
    case GeomAbs_Cylinder:  // Mặt trụ → thân ống tròn hoặc corner radius
    case GeomAbs_Cone:      // Mặt nón → ống tapered (hiếm)
    case GeomAbs_Torus:     // Mặt xuyến → corner phức tạp (hiếm)
    case GeomAbs_BSplineSurface: // Freeform → profile đặc biệt
}
```

### 4.4 UV Bounds trên Face thực tế

OCCT face = trimmed surface (cắt bởi wire boundary):

```cpp
// Lấy UV bounds thực tế của face (không phải infinite surface):
Standard_Real uMin, uMax, vMin, vMax;
BRepTools::UVBounds(face, uMin, uMax, vMin, vMax);

// Với cylinder face:
// U bounds → phần góc được sử dụng (có thể < 2π nếu ống bị cắt)
// V bounds → chiều dài ống (vị trí dọc trục)

// Tube length:
double tubeLength = vMax - vMin;
// Angular span:
double angularSpan = uMax - uMin;  // = 2π cho ống nguyên, < 2π nếu có seam
```

---

## A5. Multi-Section Tube (Profile thay đổi dọc chiều dài)

### 5.1 Phân loại

| Type | Mô tả | Ứng dụng |
|------|--------|-----------|
| Constant | Profile giống nhau suốt chiều dài | 95%+ ống thông thường |
| Tapered | Profile thay đổi kích thước linear | Ống côn, giảm chấn |
| Stepped | Profile đổi đột ngột tại 1 điểm | Ống bậc, adapter |
| Swaged | Đầu ống bị ép nhỏ lại | Khớp nối, hydraulic |

### 5.2 MVP Scope

**MVP chỉ cần support Constant profile** — đây là >95% use case trong laser tube cutting công nghiệp.

Lý do:
- Máy laser tube cutting thương mại (Trumpf, BLM, HSG) chủ yếu cắt ống constant
- Tapered/stepped tube thường dùng 5-axis robot cutting, không phải tube laser
- Controller XA/XYA đủ cho constant profile

### 5.3 Tapered Tube (Phase sau)

```
Cone surface: S(u,v) = O + (R₁ + (R₂-R₁)·v/L)·(cos(u)·X̂ + sin(u)·Ŷ) + v·Ẑ

Với:
  R₁ = radius đầu nhỏ
  R₂ = radius đầu lớn
  L = chiều dài

Lưu ý: Cone KHÔNG phải developable theo nghĩa giống cylinder
  → Unwrap bị biến dạng (stretch factor tùy vị trí v)
  → Cần geodesic correction cho toolpath
```

### 5.4 Detection trong STEP

```
- Constant cylinder: 1 cylindrical face lớn, same radius
- Tapered: GeomAbs_Cone face (hoặc BSpline xấp xỉ)
- Stepped: Nhiều cylindrical faces cùng axis, khác radius
  → detect bằng: shared axis direction + different radii
```

---

## A6. Coordinate Systems

### 6.1 Ba hệ tọa độ chính

```
┌─────────────────┐     ┌─────────────────┐     ┌─────────────────┐
│  CAD World (W)  │     │ Tube-Local (T)   │     │  Machine (M)    │
│                 │     │                  │     │                 │
│  Từ STEP file   │────▶│  Gốc = tube end  │────▶│  Gốc = chuck    │
│  Arbitrary      │     │  Z = tube axis   │     │  X = feed dir   │
│  orientation    │     │  X,Y = cross-sec │     │  A = rotation   │
└─────────────────┘     └─────────────────┘     └─────────────────┘
```

### 6.2 CAD World → Tube-Local Transform

```
Sau khi extract tube axis (A4):
  Tube axis direction → Ẑ_tube
  Tube start point → Origin_tube
  Reference direction (seam line) → X̂_tube
  Ŷ_tube = Ẑ_tube × X̂_tube

Transform matrix T_world_to_tube:
  [X̂_tube]       [tx]
  [Ŷ_tube] · P + [ty]  = P_tube_local
  [Ẑ_tube]       [tz]
```

### 6.3 Tube-Local → Machine Transform

**Ống tròn (XA machine):**
```
X_machine = z_tube      (vị trí dọc trục = feed position)
A_machine = atan2(y_tube, x_tube) × 180/π    (degrees)

Inverse:
x_tube = R·cos(A × π/180)
y_tube = R·sin(A × π/180)
z_tube = X_machine
```

**Ống vuông (XYA machine):**
```
X_machine = z_tube
A_machine = rotation angle to face surface toward head
Y_machine = distance from rotation center to surface (varies per face)

A xác định face nào đang hướng lên:
  A = 0°   → bottom face up → Y = H/2
  A = 90°  → right face up  → Y = W/2
  A = 180° → top face up    → Y = H/2
  A = 270° → left face up   → Y = W/2
```

### 6.4 Seam Line (Đường tham chiếu A=0°)

```
Seam line = đường trên ống tương ứng với A = 0° (góc xoay gốc)

Quy ước phổ biến:
- Ống tròn: seam = weld seam thực tế (đường hàn) hoặc user-defined
- Ống vuông: seam = giữa bottom face (mặt dưới)

Quan trọng cho:
- DXF wrapping alignment (v=0 trên DXF ↔ seam trên ống)
- Feature position repeatability
- Weld seam avoidance (tránh cắt qua đường hàn)
```

### 6.5 Full Transform Chain (cho toolpath generation)

```
3D Point trong STEP file
    │
    ▼ T_world_to_tube (rotation + translation)
Tube-Local coordinates (x_t, y_t, z_t)
    │
    ▼ Cylindrical conversion
(axial_pos, radius, angle)
    │
    ▼ Machine mapping
Machine coordinates (X, A, Y, Z, F, P) = TubeCLPoint
```

---

## Tổng kết Section A

| Item | Nội dung | Status |
|------|---------|--------|
| A1 | Toán học: cylinder, rectangular, rounded rect | ✅ |
| A2 | UV mapping chi tiết cho 3 profile types | ✅ |
| A3 | Corner radius: machine behavior, sampling | ✅ |
| A4 | OCCT tube detection + axis extraction | ✅ |
| A5 | Multi-section: phân loại, MVP = constant only | ✅ |
| A6 | 3 coordinate systems + transform chain | ✅ |

### Key Takeaways cho Architecture Design:

1. **Cylinder là base case** — isometric mapping, đơn giản nhất
2. **Rectangular = piecewise cylinder** — 4 flat faces + 4 corner arcs (nếu có radius)
3. **Corner radius luôn tồn tại** trên ống thật → phải handle từ MVP
4. **OCCT cho phân loại tự động** — GeomAbs_Cylinder/Plane để detect tube type
5. **3 coordinate transforms** là pipeline bắt buộc: World → Tube-Local → Machine
6. **Seam line** = reference point cho A=0°, quan trọng cho DXF alignment

---

## References

- [Wolfram MathWorld — Rounded Rectangle](https://mathworld.wolfram.com/RoundedRectangle.html)
- [OCCT Geom_CylindricalSurface](https://dev.opencascade.org/doc/dev/refman/html/class_geom___cylindrical_surface.html)
- [OCCT Modeling Data](https://documentation.help/open-cascade/occt_user_guides__modeling_data.html)
- [Math StackExchange — Parametric Equation for Rectangular Tubing](https://math.stackexchange.com/questions/1958939/parametric-equation-for-rectangular-tubing-with-corner-radius)
- [pythonocc — Extract geometrical entities from STEP](https://github.com/tpaviot/pythonocc-core/issues/470)
- [BLM Group — 3D laser cutting tubular profiles](https://blog.blmgroup.com/3d-laser-cutting-machines-for-tubular-profiles)
