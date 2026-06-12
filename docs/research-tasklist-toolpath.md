# Deep Research Task List: Toolpath Recognition

## Mục tiêu
Nghiên cứu đầy đủ mọi khía cạnh của việc nhận dạng và sinh toolpath cho laser tube cutting,
đủ cơ sở để thiết kế kiến trúc phần mềm sạch từ đầu.

---

## A. Tube Geometry Fundamentals (Hiểu ống)

- [ ] A1. Biểu diễn toán học các tube profile (cylinder, rectangular, square)
- [ ] A2. Surface parameterization cho từng profile type (u,v mapping)
- [ ] A3. Corner radius handling — blended mapping giữa flat face và arc
- [ ] A4. Tube axis extraction từ BRep (cách xác định ống trong STEP file)
- [ ] A5. Multi-section tube (ống có profile thay đổi dọc chiều dài — tapered, stepped)
- [ ] A6. Coordinate systems: tube-local vs machine vs world

## B. Input Processing (Đọc dữ liệu đầu vào)

- [ ] B1. STEP import — cách phân biệt ống vs các solid khác trong assembly
- [ ] B2. DXF import — parsing entities (LINE, ARC, CIRCLE, LWPOLYLINE, SPLINE, ELLIPSE)
- [ ] B3. DXF layer convention cho tube cutting (cut layer, engrave layer, mark layer)
- [ ] B4. Tolerance handling khi import (gap closing, duplicate removal)
- [ ] B5. Units detection và conversion (mm vs inch)
- [ ] B6. Xử lý file STEP chứa assembly (multiple tubes, fixtures)

## C. Feature Recognition trên ống (Từ 3D STEP)

- [ ] C1. Xác định main tube face (cylindrical face lớn nhất)
- [ ] C2. Inner loop detection — tìm tất cả cut boundaries trên tube face
- [ ] C3. Feature classification: hole, slot, notch, cope, miter, text/engrave
- [ ] C4. Through-feature vs blind-feature (cắt xuyên vs khắc/engrave)
- [ ] C5. Compound features (lỗ oval = 2 arcs + 2 lines, keyhole = circle + slot)
- [ ] C6. Pattern recognition (array of holes, bolt hole pattern)
- [ ] C7. End-cut detection (cắt đầu ống: straight, miter, cope, compound)
- [ ] C8. Feature on feature (lỗ nằm trong slot, notch ở edge...)
- [ ] C9. Edge chain extraction và ordering (wire → continuous toolpath)
- [ ] C10. Xử lý split edges / seam edges trên cylinder

## D. Surface Unwrapping (Trải phẳng bề mặt)

- [ ] D1. Cylinder unwrap — isometric mapping (toán học chi tiết)
- [ ] D2. Rectangular tube unwrap — multi-face stitching
- [ ] D3. Corner radius transition zone — blending strategy
- [ ] D4. Seam line placement (đường ghép khi trải — chọn vị trí nào?)
- [ ] D5. Unwrap cho oval/elliptical profile
- [ ] D6. Unwrap accuracy verification (đo distortion nếu có)
- [ ] D7. Bi-directional mapping: 3D → 2D và 2D → 3D (cả 2 chiều)

## E. DXF Wrapping lên ống (Từ 2D → 3D)

- [ ] E1. Point mapping 2D → 3D cho cylinder
- [ ] E2. Point mapping 2D → 3D cho rectangular (face selection logic)
- [ ] E3. Arc/curve distortion khi wrap lên cylinder (2D arc → 3D helix?)
- [ ] E4. Scale và alignment: DXF origin vs tube reference point
- [ ] E5. Tiling/repeat pattern dọc ống
- [ ] E6. Multi-contour DXF: nesting detection, inside vs outside contour
- [ ] E7. Open contour vs closed contour handling (cut vs engrave)

## F. Intersection Curves (Đường giao giữa các solid)

- [ ] F1. 2 cylinder vuông góc (90° T-joint) — analytical formula
- [ ] F2. 2 cylinder góc nghiêng (oblique) — parametric solution
- [ ] F3. Cylinder vs plane (miter cut) — ellipse
- [ ] F4. Cylinder vs rectangular tube (mixed profile intersection)
- [ ] F5. Multiple branch intersections trên cùng 1 ống
- [ ] F6. Offset intersection (branch tube nhỏ hơn, lệch tâm)
- [ ] F7. Numerical vs analytical approach — khi nào dùng OCCT vs tự tính
- [ ] F8. Intersection curve discretization — sampling density, chord error control

## G. Toolpath Generation (Sinh đường chạy dao)

- [ ] G1. Từ edge chain → CL points (discretization strategy)
- [ ] G2. Sampling density: uniform vs adaptive (theo curvature)
- [ ] G3. Chord error tolerance — bao nhiêu là đủ cho laser cutting?
- [ ] G4. Smoothing / fitting: polyline vs spline interpolation
- [ ] G5. Direction assignment: CW vs CCW cho từng contour
- [ ] G6. Start point selection trên contour (ở đâu bắt đầu cắt?)
- [ ] G7. Multi-pass cutting (thick material: multiple passes cùng contour)
- [ ] G8. Rapid moves giữa các contours (retract → travel → approach)

## H. Kerf Compensation (Bù bề rộng mạch cắt)

- [ ] H1. Offset direction logic: inside (hole) vs outside (external cut)
- [ ] H2. Offset trong unwrapped 2D space — chính xác cho cylinder
- [ ] H3. Offset tại corner (sharp corner → arc transition? loop? truncate?)
- [ ] H4. Variable kerf (kerf thay đổi theo góc cắt trên ống vuông)
- [ ] H5. Kerf on curved surface — geodesic vs Euclidean offset
- [ ] H6. Tự động detect inside/outside dựa trên contour orientation

## I. Lead-in / Lead-out (Đường vào/ra)

- [ ] I1. Arc lead-in geometry (tangent arc, bán kính, góc)
- [ ] I2. Line lead-in geometry (angle, distance)
- [ ] I3. Pierce point selection algorithm
- [ ] I4. Lead-in cho features nhỏ (không đủ chỗ cho arc)
- [ ] I5. Lead-out: overcut amount để đảm bảo closed contour
- [ ] I6. Lead-in/out trên ống vuông tại corner — đặc biệt
- [ ] I7. Collision detection: lead-in không được cắt vào feature khác

## J. Cut Ordering (Thứ tự cắt)

- [ ] J1. Inside-first rule (lỗ cắt trước, contour ngoài cắt sau)
- [ ] J2. Nearest-neighbor ordering (minimize rapid travel)
- [ ] J3. Thermal management (tránh cắt liền 2 features gần nhau → quá nhiệt)
- [ ] J4. Gravity / slug drop direction (phôi rơi không cản laser)
- [ ] J5. End-cut phải cắt cuối cùng (ống tách ra → mất reference)
- [ ] J6. Grouping by X position (minimize tube feed back-and-forth)
- [ ] J7. Priority system: user override thứ tự

## K. Machine Kinematics (Động học máy)

- [ ] K1. XA machine (2-axis: feed + rotation) — coordinate transform
- [ ] K2. XYA machine (3-axis: thêm head height cho ống vuông)
- [ ] K3. XYZA machine (4-axis: thêm standoff)
- [ ] K4. 5-axis: thêm bevel tilt (B axis)
- [ ] K5. Velocity limit: max rotation speed vs linear speed → feedrate scaling
- [ ] K6. Acceleration constraints: corner slowdown
- [ ] K7. Singularity handling: khi contour đi qua 0°/360° wrap-around
- [ ] K8. Chuck/jaw avoidance zone

## L. Laser Process Parameters

- [ ] L1. Pierce sequence: pre-pierce, ramp, pulse
- [ ] L2. Power modulation along contour (corner, small radius)
- [ ] L3. Gas pressure control (assist gas: O2, N2, air)
- [ ] L4. Focal point position (focus shift cho material thickness)
- [ ] L5. Standoff distance control (nozzle gap)
- [ ] L6. Material database: thickness → power/speed/gas lookup
- [ ] L7. Engrave vs cut parameters (reduced power, different focus)

## M. Special Cases & Edge Cases

- [ ] M1. Very small features (< 2mm) — pierce = cut, no lead-in possible
- [ ] M2. Feature tại seam line của ống (wrap-around 0°/360°)
- [ ] M3. Feature gần end of tube (< chuck grip zone)
- [ ] M4. Overlapping features (2 lỗ chồng nhau)
- [ ] M5. Feature trên corner radius của ống vuông
- [ ] M6. Very large opening (> 50% chu vi) — stability concern
- [ ] M7. Thin wall tube — heat affected zone overlap
- [ ] M8. Weld seam position trên ống — tránh cắt qua

## N. Verification & Simulation

- [ ] N1. Toolpath validation (closed contour check, self-intersection)
- [ ] N2. Collision check (head vs tube, head vs chuck)
- [ ] N3. Material removal simulation (visualize kết quả cắt)
- [ ] N4. Time estimation (total cut time, rapid time)
- [ ] N5. G-code backplot (vẽ lại toolpath từ G-code để verify)

---

## Thứ tự research đề xuất

### Phase 1: Core (bắt buộc cho MVP)
A1-A4, B1-B4, C1-C4, C9, D1-D4, E1-E3, F1-F3, G1-G5, H1-H3, I1-I5, J1-J2, K1-K2

### Phase 2: Robust (production quality)
A5-A6, B5-B6, C5-C8, C10, D5-D7, E4-E7, F4-F8, G6-G8, H4-H6, I6-I7, J3-J7, K3-K7, L1-L6

### Phase 3: Advanced (competitive features)
K8, L7, M1-M8, N1-N5, 5-axis bevel, pattern recognition

---

## Tracking

| Phase | Total | Done | % |
|-------|-------|------|---|
| Phase 1 | ~40 items | 0 | 0% |
| Phase 2 | ~35 items | 0 | 0% |
| Phase 3 | ~15 items | 0 | 0% |
