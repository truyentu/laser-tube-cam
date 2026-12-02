# Research: Raytools XC4000T / TubeCut — Controller với 3D Cut Path Display

**Date:** 2026-06-28
**Query:** Raytools tube cutting controller có import 3D và hiển thị cut path không? So sánh với FSCUT
**Sources:** ManualsLib, BLM Group, BOCHU, Scribd, product pages

---

## 1. Hệ sinh thái Raytools cho Tube Cutting

| Product | Vai trò | Tương đương FSCUT |
|---------|---------|-------------------|
| **XC4000T** | Motion control card (PCI/EtherCAT) | FSCUT3000 |
| **TubeCut** | Controller software chạy trên máy | TubePro |
| **iTubeCAM** | CAM/Nesting offline (tùy chọn) | TubesT |
| **ArTube** (BLM Group) | CAM cao cấp cho BLM Lasertube | TubesT Pro |

---

## 2. Raytools XC4000T + TubeCut — Tính năng

### Từ screenshot user cung cấp:

```
┌────────────────────────────────────────────────────────────────────────┐
│ FormMain                                                               │
├────────────────────────────────────────────────────────────────────────┤
│ Toolbar: Motor Enable | Return Origin | Edge Detect | Arc Detect |     │
│          Assist Functions | Calibrate | Height Sensor | Forced Reset   │
│          Overview | Setting                                            │
├────────────────────────────────────────────────────────────────────────┤
│                                                                        │
│  ┌──────────────────────────────────┐  ┌──────────────────────────┐   │
│  │                                  │  │ Shutter  Aiming  Laser   │   │
│  │   3D TUBE VIEW                   │  │ Follow   Blow    Oxygen  │   │
│  │   - Purple tube (rectangular)    │  │                          │   │
│  │   - GREEN CUT PATHS overlaid     │  │ Back  Forward ReturnZero │   │
│  │   - Numbers (8,9,10,11) label    │  │                          │   │
│  │     each cut feature             │  │     Jog Pad (circle)     │   │
│  │   - Lead-in/out visible (xanh)   │  │   U+/U-  Y+/Y-  Z+/Z-  │   │
│  │                                  │  │       X-/X+  F           │   │
│  │                                  │  │                          │   │
│  │                                  │  │ □ Step                   │   │
│  │                                  │  │                          │   │
│  │                                  │  │ Start   Pause   Stop     │   │
│  │                                  │  │ Center  ManualDebug DryRun│   │
│  │                                  │  │ Loop    Pt LOC   Pt CONT │   │
│  └──────────────────────────────────┘  └──────────────────────────┘   │
│                                                                        │
│  ┌─────────────────────────────────────────────────────────────────┐  │
│  │ [Draw] [System] [Alarm]                                          │  │
│  │ Log: "Cutting file:Unnamed Cutting time:0:00:08 s"              │  │
│  │ Log: "Shutter Close"                                            │  │
│  └─────────────────────────────────────────────────────────────────┘  │
├────────────────────────────────────────────────────────────────────────┤
│ Status: Cap:240/616 Height:39.99mm Stability[Good] Quality[Go...]     │
│ Coords: [X]0 [Y]1012.27 [U]6120 [Z]-1 [F]-3                         │
└────────────────────────────────────────────────────────────────────────┘
```

### Tính năng chính:

| Feature | Mô tả |
|---------|--------|
| **3D Tube View + Cut Path** | Hiển thị ống 3D với đường cắt xanh lá overlay. Mỗi feature đánh số thứ tự |
| **Import 3D** | Hỗ trợ STEP, SJ format. Auto-recognize features |
| **Built-in CAM** | Generate toolpath NGAY TRÊN controller (không cần software riêng) |
| **Nesting info** | Hiển thị "Nest1" — có thể nest nhiều part |
| **Tube info** | "Rec Wide76.65 × high25.8 × R5.5 Thickness3.2" — tự detect profile |
| **Multiple axes** | X, Y, Z, U, F — 5+ axes for tube cutting |
| **Auto-Center** | Dò tâm ống tự động |
| **Edge/Arc Detect** | Dò cạnh và cung bằng sensor |
| **Height Sensor** | Capacitance sensing cho Z follow |
| **Shutter/Aiming/Laser** | Giống FSCUT TubePro |
| **Processing Control** | Forward/Back distance, speed settings |
| **Loop** | Cắt lặp lại (production mode) |
| **Pt LOC / Pt CONT** | Breakpoint locate / continue |

---

## 3. Điểm KHÁC BIỆT quan trọng vs FSCUT TubePro

| Aspect | FSCUT TubePro | Raytools XC4000T/TubeCut |
|--------|---------------|--------------------------|
| **3D view + cut path** | ❌ Không có 3D view trên controller | ✅ Hiển thị 3D tube + green cut paths |
| **Import 3D trực tiếp** | ⚠️ Rất basic (cần TubesT) | ✅ Import STEP ngay trên controller |
| **Built-in CAM** | ❌ Chỉ load file .lxd từ TubesT | ✅ Generate toolpath trên controller |
| **Feature numbering** | ❌ | ✅ Số thứ tự trên 3D view |
| **Lead-in visible** | ❌ Trên TubesT thôi | ✅ Hiện trên 3D view controller |
| **Nesting trên controller** | ❌ | ⚠️ Basic (full nesting = iTubeCAM) |

### Kết luận: Raytools XC4000T = "TubesT + TubePro gộp" (giống laser_asking!)

Controller Raytools tích hợp CAM + Control trong 1 app:
- Import STEP → auto recognize → generate cut path → hiển thị 3D → cắt luôn
- Đây CHÍNH XÁC là workflow mà laser_asking đang hướng đến

---

## 4. 3D Cut Path Display — Phân tích từ Screenshot

### Cách hiển thị:

1. **Tube body** = màu tím/xanh nhạt (semi-transparent hoặc solid)
2. **Cut paths** = đường xanh lá (GREEN polyline) overlay trên bề mặt ống
3. **Lead-in/lead-out** = đoạn thẳng/cung nhỏ tại start/end mỗi feature
4. **Feature numbers** = text label (8, 9, 10, 11...) gần mỗi feature
5. **Rapid moves** = không hiển thị (chỉ hiện cutting moves)
6. **Active/selected** = highlight khác màu (có thể vàng)

### Thông tin trên display:
- Tube dimensions: "Rec Wide76.65 × high25.8 × R5.5 Thickness3.2"
- Part info: "矩形管 Width76.65 × Height25.8 × R5.5 L50 X1"
- Nest info: "Nest1"
- Cutting stats: time, file name

### So sánh với laser_asking hiện tại:

| | Raytools XC4000T | laser_asking |
|--|--|--|
| 3D tube display | ✅ Purple/blue solid | ✅ Grey semi-transparent |
| Cut path overlay | ✅ Green lines on 3D | ❌ Chưa có (chỉ có 2D unwrap) |
| Feature numbers | ✅ On 3D view | ❌ Chỉ trong tree |
| Lead-in visible | ✅ On 3D view | ❌ |
| Feature highlight | ✅ Click → highlight | ✅ Click → highlight |
| Tube dimensions | ✅ Text overlay | ✅ Status bar |

---

## 5. iTubeCAM — CAM/Nesting Companion

iTubeCAM là phần mềm CAM/Nesting offline đi kèm Raytools (tùy chọn qua dongle):

| Feature | Mô tả |
|---------|--------|
| Import | STEP, IGS, DXF |
| 3D Nesting | Auto-nest nhiều parts lên 1 ống |
| Part Design | Vẽ features trực tiếp |
| Toolpath | Generate + optimize |
| Export | File cho TubeCut controller |
| Simulation | Preview cutting animation |

**Quan hệ:** iTubeCAM → export → TubeCut (giống TubesT → TubePro)
Nhưng TubeCut CÓ THỂ tự import + generate mà KHÔNG cần iTubeCAM cho simple jobs.

---

## 6. BLM ArTube — Tham khảo thêm (High-end)

BLM Group (Ý) — máy laser tube cao cấp (LT6, LT7, LT14, LT24):

| Feature | ArTube |
|---------|--------|
| Import | STEP, IGES, X_T, IFC |
| 3D→Native | Convert 3D model → native editable |
| Smart features | Bends, constraints, variables, joints |
| Weld positioning | Define seam → minimize waste |
| Auto micro-joint | Tự đặt micro-joint trên path |
| Frame assembly | Lập trình cả khung (nhiều ống) |
| Digital twin | ArGo — mô phỏng 5-axis real-time |

ArTube là CAM **offline** (như TubesT) — chạy trên PC văn phòng, export ra machine code cho BLM Lasertube.

---

## 7. Các competitor khác có 3D cut path display

| Software | Hãng | Import 3D | 3D Cut Path | Integrated controller |
|----------|------|-----------|-------------|----------------------|
| **TubeCut (XC4000T)** | Raytools | ✅ STEP | ✅ Green overlay | ✅ All-in-one |
| **TubePro** | FSCUT/BOCHU | ⚠️ Basic | ❌ | ✅ Controller only |
| **TubesT** | FSCUT/BOCHU | ✅ IGS/SAT | ✅ (CAM only) | ❌ Offline |
| **ArTube** | BLM Group | ✅ STEP/IGS | ✅ (CAM only) | ❌ Offline |
| **Lantek Flex3d Tubes** | Lantek | ✅ STEP/IGS | ✅ (CAM only) | ❌ Offline |
| **BySoft 7** | Bystronic | ✅ STEP/DXF | ✅ (CAM only) | ❌ Offline |
| **laser_asking** | Ours | ✅ STEP | ⚠️ Cần thêm | ✅ All-in-one |

---

## 8. Implications cho laser_asking

### Feature cần thêm: **3D Cut Path Display**

Hiện tại laser_asking hiển thị:
- ✅ 3D tube (TubeViewerWidget)
- ✅ Feature boundaries highlight
- ❌ Cut path (toolpath) overlay trên 3D view
- ❌ Feature order numbers trên 3D
- ❌ Lead-in/lead-out visible trên 3D

### Cách implement (conceptual):

```
Sau khi Generate xong:
1. Lấy CLPoints/machinePaths (đã có)
2. Project ngược lên 3D surface:
   - CLPoints có (U,V) coords → map lên tube surface
   - Hoặc: dùng machine coords (X, A) → cylindrical → 3D Cartesian
3. Render như polyline trên 3D viewer (OpenGL/VTK overlay)
4. Màu: green (cutting), cyan (rapid), red (lead-in)
5. Text labels: feature order number
```

### Priority:
- **HIGH** — Đây là tính năng visual quan trọng nhất mà Raytools có
- Giúp operator verify toolpath TRƯỚC khi cắt
- Tăng confidence khi bấm Start

---

## Sources

- [Raytools XC4000T User Manual (ManualsLib)](http://www.manualslib.com/manual/3603400/Raytools-Xc4000t-Series.html)
- [Raytools XC3000 User Manual (ManualsLib)](https://www.manualslib.com/manual/3472122/Raytools-Xc3000-Series.html)
- [ArTube - BLM LT24 Programming](https://www.blmgroup.com/lasertube/lt14-lt24/programming)
- [ArTube - BLM LT7 Programming](https://www.blmgroup.com/en-us/lasertube/lt7/programming)
- [BLM Blog - Software importance for Lasertube](https://blog.blmgroup.com/the-importance-of-software-when-working-on-lasertube)
- [iTubeCAM 3D Nesting (Scribd)](https://www.scribd.com/document/992493932/ITubeCAM-3D-Autonesting-Software-V3-1)
- [Lantek Flex3d Tubes](https://www.lantek.com/us/blog/flex3d-tubes)
- [BySoft 7](https://bysoft-7.software.informer.com/)
- [BOCHU TubesT Import Tutorial](https://www.bochu.com/tutorials/how-to-import-files-correctly/)
- [TubeCut v3.11 Manual (Scribd)](https://fr.scribd.com/document/931310072/22-Software-manual-2-0-23-7-7)
