# Research: Toolpath Recognition cho Laser Tube Cutting

Date: 2026-06-03
Status: Initial research — cần deep dive thêm từng phần

---

## Tổng quan

Có 2 luồng chính để nhận diện toolpath:
1. **3D STEP → Feature Recognition → Toolpath** (nhận diện topology)
2. **2D DXF → Surface Wrap → Toolpath** (mapping toán học)

Cả hai đều output cùng format: chuỗi `TubeCLPoint` (X, A, Y, Z, F, P).

---

## 1. Luồng 3D STEP → Toolpath

### 1.1 Nguyên lý: Feature Recognition qua BRep Topology

File STEP chứa ống đã có cut features (lỗ, rãnh, cope...) dưới dạng BRep. CAM nhận diện đường cắt bằng cách phân tích topology.

**Approach chính: Attributed Adjacency Graph (AAG)**
- Mỗi face = 1 node
- Mỗi shared edge = 1 arc (label: concave/convex)
- Feature = subgraph pattern matching

Reference: Analysis Situs (open-source, OCCT-based) implement AAG + recognizers.

### 1.2 Pipeline nhận diện

```
STEP file
  │
  ▼
[1] STEPControl_Reader → TopoDS_Shape
  │
  ▼
[2] Duyệt faces (TopExp_Explorer)
    → Phân loại: GeomAdaptor_Surface::GetType()
    → Tìm face trụ lớn nhất = THÂN ỐNG CHÍNH
    → Extract: axis direction, radius, length
  │
  ▼
[3] Tìm INNER LOOPS trên face thân ống
    → Mỗi inner loop = 1 CUT FEATURE BOUNDARY
  │
  ▼
[4] Phân loại feature theo loop shape + adjacent face types
  │
  ▼
[5] Extract edge chain → discretize → toolpath points
```

### 1.3 Phân loại Feature trên ống

| Feature | Dấu hiệu topology |
|---|---|
| Lỗ tròn (through) | Loop circular/elliptical trên main cyl face. Adjacent = cylindrical face (thành lỗ) |
| Slot chữ nhật | Loop 4 edges. Adjacent = 2 planar + 2 cylindrical |
| Cope / saddle cut | Loop phức tạp (intersection curve). Adjacent = non-planar face |
| Miter (cắt vát đầu) | End cap boundary = ellipse thay vì circle |
| Notch | Concave loop, adjacent faces = exclusively planar |

### 1.4 Tube-to-Tube Intersection (Cope/Saddle)

Khi cần tính đường giao giữa 2 ống (T-joint, saddle cut):

```cpp
BRepAlgoAPI_Section section(mainTube, branchTube, Standard_False);
section.ComputePCurveOn1(Standard_True);
section.Approximation(Standard_True);
section.Build();
// Result: compound of edges = intersection curve
```

Sau đó connect edges:
```cpp
ShapeAnalysis_FreeBounds::ConnectEdgesToWires(
    edges, tolerance, Standard_False, wires);
```

### 1.5 Analytical Formula — 2 Cylinder giao vuông góc

Main tube: trục X, bán kính R
Branch tube: trục Z tại (x₀, 0), bán kính r

```
Intersection curve, parameterized by θ ∈ [0, 2π]:

  x(θ) = x₀ + r·cos(θ)
  y(θ) = r·sin(θ)
  z(θ) = ±√(R² - r²·sin²(θ))

Unwrapped onto main tube (flat template):
  α(θ) = arcsin(r·sin(θ) / R)
  u_flat(θ) = x₀ + r·cos(θ)           [axial position]
  v_flat(θ) = R·arcsin(r·sin(θ)/R)    [arc length]
```

Khi r = R (cùng đường kính): amplitude = πR/2 (saddle wave lớn nhất)
Khi r << R: curve xấp xỉ sine wave

---

## 2. Luồng 2D DXF → Surface Wrap → Toolpath

### 2.1 Ống tròn (Cylinder — Developable Surface)

Cylinder trải phẳng KHÔNG biến dạng (isometric mapping). Đây là tính chất then chốt.

**Inverse mapping (2D → 3D → Machine coords):**

```
Ống bán kính R, trục dọc X:

DXF point (u, v):
  α = v / R                    (góc quay, radian)
  X_3d = u                     (vị trí dọc trục)

Machine coordinates:
  X_machine = u                (mm, feed axis)
  A_machine = α × (180/π)     (degrees, rotation axis)
```

- Trục ngang DXF = chiều dài ống (X)
- Trục đứng DXF = arc length quanh chu vi (tổng = 2πR)

### 2.2 Ống vuông / chữ nhật (W × H)

Chu vi = 2(W + H), trải thành 4 mặt phẳng liên tiếp:

```
v = 0 .. W           → mặt dưới (bottom)
v = W .. W+H         → mặt phải (right)
v = W+H .. 2W+H      → mặt trên (top)
v = 2W+H .. 2W+2H    → mặt trái (left)
```

**Mapping:**
1. Từ v xác định nằm trên face nào
2. Tính local 2D position trên face đó
3. Apply face plane equation → 3D coords

**Machine axis thêm:**
- Y axis (head height) thay đổi theo face đang cắt
- Controller biết: A=0° → bottom, A=90° → right side, v.v.

### 2.3 Corner Radius

Ống thật có corner radius r. Arc mỗi góc = π·r/2 arc length.
Trong unwrapped 2D: corner arcs = đoạn phẳng.
Machine: phải xoay ống + adjust Y (head height) đồng thời để giữ standoff.

---

## 3. Toolpath Representation

### 3.1 Machine Coordinate System

| Axis | Ý nghĩa | Ghi chú |
|---|---|---|
| X | Tube feed (dọc trục ống) | Primary linear axis |
| A (hoặc C) | Chuck rotation | Primary rotary axis |
| Y | Head lateral offset | Cho ống vuông — điều chỉnh height theo face |
| Z | Focal distance / standoff | Giữ vuông góc bề mặt |
| B (optional) | Head bevel tilt | Cho 5-axis bevel cut |

### 3.2 CL Point Structure

```cpp
struct TubeCLPoint {
    double X;       // vị trí dọc trục ống (mm)
    double A;       // góc xoay chuck (degrees)
    double Y;       // offset ngang head (mm, cho ống vuông)
    double Z;       // standoff distance (mm)
    double F;       // feedrate (mm/min)
    double P;       // laser power (W hoặc %)
    bool   pierce;  // điểm xuyên thủng (bắt đầu cắt)?
};
```

### 3.3 Ví dụ: Lỗ tròn trên ống tròn

Lỗ bán kính R_hole tại vị trí (x_center, y_center) trên unwrapped surface:

```
Parameterized by θ ∈ [0, 2π]:
  X(θ) = x_center + R_hole·sin(θ)
  A(θ) = (y_center + R_hole·cos(θ)) / R_tube × (180/π)
```

Trên ống: lỗ "tròn" trong unwrapped space thực ra là ellipse trên 3D surface.

---

## 4. Post-processing: Từ Toolpath thô → G-code ready

### 4.1 Kerf Compensation

- Offset contour trong 2D UNWRAPPED space
- Chính xác cho cylinder (isometric mapping, không biến dạng)
- Chính xác cho mỗi flat face của ống vuông
- Chỉ xấp xỉ tại corner radius (nhỏ, chấp nhận được)
- Hướng offset: inside/outside tùy cắt lỗ (inside) hay cắt ngoài (outside)

### 4.2 Lead-in / Lead-out

**Strategies (theo thứ tự ưu tiên):**

1. **Arc lead-in**: Tiếp tuyến, bán kính 2-5mm, từ ngoài contour vào
2. **Line lead-in**: Đường thẳng, góc 15-45° với tangent, khoảng cách d_lead
3. **Pierce on contour**: Cho features nhỏ không đủ chỗ lead-in

**Pierce point selection rules:**
- Không ở corner hoặc inflection point
- Không ở cực trị của saddle cut
- Chọn phía "nhiều material nhất" (xa edge nhất)
- Through-hole: pierce trong phần slug (bỏ đi), không trên cut line

### 4.3 Normal Vector (Hướng laser head)

Cho cylindrical face:
```cpp
// Surface normal luôn hướng radial ra ngoài:
// normal = (0, cos(α), sin(α)) tại góc α trên cylinder
// → Laser head luôn vuông góc với bề mặt ống tròn

// Cho bevel cut (5-axis): tilt head góc β quanh tangent của cut curve
```

### 4.4 Cut Ordering

Thứ tự cắt các features trên ống:
- Trong → ngoài (cắt lỗ nhỏ trước, contour ngoài cuối)
- Tránh cắt qua phần đã cắt (phôi có thể rơi/dịch)
- Nhóm features gần nhau để giảm rapid move
- End cut (cắt đầu ống) luôn cuối cùng

---

## 5. OCCT APIs chính

| Mục đích | API |
|---|---|
| Import STEP | `STEPControl_Reader` |
| Duyệt faces/edges | `TopExp_Explorer`, `TopExp::MapShapesAndAncestors` |
| Phân loại surface type | `GeomAdaptor_Surface::GetType()` → `GeomAbs_Cylinder`, `GeomAbs_Plane`... |
| Lấy cylinder params | `BRepAdaptor_Surface` → `Cylinder()` → axis, radius |
| Tìm wire loops trên face | `BRepTools::OuterWire(face)` so sánh với `TopExp_Explorer(face, TopAbs_WIRE)` |
| Intersection curve | `BRepAlgoAPI_Section` |
| Connect edges → wire | `ShapeAnalysis_FreeBounds::ConnectEdgesToWires` |
| Discretize curve | `GCPnts_UniformAbscissa`, `BRepAdaptor_CompCurve` |
| Surface normal | `BRepAdaptor_Surface::D1()` → dU × dV |
| 2D offset (kerf) | `BRepOffsetAPI_MakeOffset` hoặc tự tính trong unwrapped space |
| Point trên surface | `ShapeAnalysis_Surface::ValueOfUV()` |

---

## 6. Cần research sâu thêm

- [ ] Analytical intersection formulas cho oblique angle (φ ≠ 90°)
- [ ] Surface unwrap cho profile có corner radius (blended mapping)
- [ ] Lead-in/lead-out generation chi tiết (collision avoidance trên ống)
- [ ] Toolpath ordering algorithm (TSP-like optimization)
- [ ] Adaptive feedrate (giảm speed ở vùng curvature cao)
- [ ] Support cho 5-axis bevel cut
- [ ] Kiến trúc pipeline code (modules, interfaces, data flow)
- [ ] G-code post-processor structure

---

## References

- Joshi & Chang (1988) — Attributed Adjacency Graph for feature recognition
- Analysis Situs — open-source OCCT-based feature recognition (dev.opencascade.org)
- Stockie (SFU) — parametric pipe intersection curves
- OCCT 8.x documentation — BRepAlgoAPI, ShapeAnalysis, GCPnts
