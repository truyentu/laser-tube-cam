# Research: TubeKit — Standalone CAM Module (Reverse Engineering)

**Date:** 2026-06-28
**Source:** C:\RayToolSoftWare\TubeKit\ (file structure analysis)
**Product:** TubeKit v2.0.0.50511 by Empower (bbao@empower.cn)
**Engine:** AnyCAD "Dragonfly" core

---

## 1. TubeKit là gì?

**TubeKit = Phần mềm CAM offline** cho tube laser cutting. Tương đương:
- TubesT (của FSCUT/Friendess)
- iTubeCAM (companion cho TubeHMI)
- ArTube (của BLM Group)

**Quan hệ với TubeHMI:**
- TubeKit.exe = **standalone CAM app** (chạy trên PC văn phòng)
- TubeKit.dll = **cùng engine, đóng gói thành library** → TubeHMI embed để có CAM tích hợp
- TubeHMI = TubeKit (CAM) + Machine Control + Communication + Hardware

```
┌─────────────────────────────────────────────────────┐
│           TubeKit.exe (Standalone)                    │
│                                                      │
│  Import 3D → Create Parts → Process → Nest → G-code │
│                                                      │
│  AnyCAD + OCCT + DevExpress + OR-Tools               │
└──────────────────────────┬───────────────────────────┘
                           │
                    TubeKit.dll (embedded)
                           │
┌──────────────────────────┴───────────────────────────┐
│           TubeHMI (Machine-side)                      │
│                                                      │
│  TubeKit.dll + EMCommunication + Thrift + OPC-UA     │
│  + Hardware dongle + Web API + FTP/SSH               │
└──────────────────────────────────────────────────────┘
```

---

## 2. Tech Stack

| Component | Technology |
|-----------|-----------|
| Platform | .NET Framework 4.8, WinForms |
| CAD kernel | AnyCAD (codename "Dragonfly") + OCCT |
| 3D rendering | OpenGL 3.3 (via AnyCAD) |
| UI controls | DevExpress v20.1 (grid, ribbon, spreadsheet) |
| Nesting solver | Google OR-Tools + HiGHS |
| File exchange | STEP, IGES, DXF, DWG, IFC, OBJ, FBX (via assimp) |
| G-code output | LinuxCNC dialect (O-word, named params) |
| Fonts | 60+ SHX (AutoCAD-compatible) + TTF |

---

## 3. Executables

| File | Vai trò |
|------|---------|
| `TubeKit.exe` | Main CAM application |
| `AnyCAD.Validator.exe` | Geometry validation |
| `assimp.exe` | 3D format converter CLI |
| `cad2db.exe` | CAD → internal database |
| `cadtool.exe` | CAD utility CLI |
| `ifc2db.exe` | IFC (BIM) → database |
| `pcd2igs.exe` | Point cloud → IGES |

---

## 4. Supported Tube Profiles

| Profile | Vietnamese | Chinese |
|---------|-----------|---------|
| Round tube | Ống tròn | 圆管 |
| Rectangular tube | Ống vuông/chữ nhật | 方管 |
| Waist/Oblong | Ống ovan | 腰型管 |
| Elliptical | Ống elip | 椭圆管 |
| Angle steel (L) | Thép góc | 角钢 |
| Channel steel (U) | Thép U | 槽钢 |
| H-beam / I-beam | Thép H/I | H型钢 |
| T-section | Thép T | T型钢 |
| C-section | Thép C | C型钢 |
| D-tube | Ống D | D型管 |
| Flat bar | Thanh phẳng | 扁钢 |
| Hot-rolled angle | Thép góc cán nóng | 热轧角钢 |
| Hot-rolled channel | Thép U cán nóng | 热轧槽钢 |
| Rounded triangle | Tam giác bo tròn | 圆角三角 |
| Irregular/Custom | Tùy chỉnh (Smart Draw) | 异型管 |

---

## 5. CAM Features (từ Changelog)

### Import & Part Creation
- Import: IGES, STEP, DXF (2D unwrapped)
- Smart Draw: vẽ trực tiếp trên bề mặt ống
- Parametric standard parts: lỗ tròn, vuông, saddle, cope
- Array features: linear + angular arrays
- V-Groove / fold lines: 90°, male/female interlocking tabs
- End cuts (crops): straight, cope (pipe-to-pipe), seal cap

### Process / Technique
- Lead-in/out: Line hoặc Arc, configurable per scope
- Kerf compensation: Auto/Manual, corner type (Right angle)
- Micro-joints (微连): batch (count/distance) + single
- Fly-cutting (飞切): circles, straight lines, rectangles
- Male/female splicing (公母拼接): interlocking tab cuts
- Bridging (桥接): connect multiple features
- Corner chamfer/chop
- Bevel angle differentiation: 0°/30°/45° → different process layers

### Nesting (排样)
- 1D tube nesting (multiple parts on 1 tube stock)
- Rotation control (forbid Z/Y rotate)
- Island shared-edge (孤岛共边)
- Tail-insertion strategy
- Common-path optimization
- Material utilization report

### G-Code Output
- LinuxCNC macro style (O-word subroutines)
- 5-axis: X/Y/Z/U/A
- Arc fitting (G02/G03) with tolerance 0.1mm
- Path blending G64 P0.03
- Chuck avoidance subroutines
- Fly-cut mode (M64/M65)
- Corner-in/corner-out hooks

### Simulation
- Static trajectory preview
- Dynamic cutting animation
- Collision detection (cutting head vs tube)
- Cutting head geometry model (frustum segments)

### Structural Steel
- Multi-face centering (auto find-center)
- Per-zone process layers (web/wing/R-radius)
- Bevel angle per face zone
- Weld hole, groove cutting
- Hot-rolled profile correction coefficients

---

## 6. Config Architecture

### System/TubeKitSystemParameter.xml (34 KB)

Master CAM config, sections:
- `ImportFileParameter` — import behavior (preview, profile steel, one-cut)
- `MainViewParameter` — 3D display toggles
- `CraftParameter` — lead-in/out, offset, fly-cut, micro-joint, combine
- `LayerConfigParameter` — zone→layer mapping (H-steel, L-steel, U-steel, common)
- `NestingSaveParameter` — nesting rules
- `ContourVectorParameter` — follow height, deviation
- `BatchAddBevelParameter` — bevel batch operations

### System/GcodeParameter.xml

G-code generation config:
```
Axis mapping: Feed=Y, Beam=X, Height=Z, Rotation=U, Pendulum=A
CodeDecimal = 5
ArcFit = true, Tolerance = 0.1mm
ChuckAvoid = true
Path blending = G64 P0.03 Q0.0001
Subroutine hooks: process_start/end, part_start/end, layer_start/end
```

### System/CuttingHeadConfigParameter.xml

Physical geometry of laser cutting heads as stacked frustum (cone) segments:
- Model BC.BM03E.1002: 5 segments, total height ~170mm
- Model BD08K: similar structure
- Used for collision simulation against tube surface

### MachineConfigParamters/Paramter.ini

Runtime machine config:
```ini
[Nesting] SheetWidth=2400, SheetLength=1200
[LeadLine] Type=1(line), Length=2.0
[WeiLian] MicroJoint distance=6.6, width=2.0
[Compen] Kerf=0.075mm
[Material] MID=1, TID=2, Thickness=2.0
[FlyCutting] SortType=5, PreCutDistance=0.0
[MachineName] D0606
```

---

## 7. DLL Comparison: TubeKit vs TubeHMI

### Chỉ có trong TubeHMI (Machine-specific)

| Category | DLLs |
|----------|------|
| Hardware comm | EMCommunication, NModbus4, Thrift45 |
| OPC-UA | Opc.Ua.*, OpcUaHelper |
| Web API | Microsoft.Owin.*, Swashbuckle, GrpcServer |
| Dongle license | dog_net_windows, dogdnert |
| USB pendant | HidLibrary, UsbHid |
| File transfer | FluentFTP, Renci.SshNet |
| DSP/Motion | api_dsp_windows |
| EM Framework | EMDatabase, EMParameter, EMUtils, EMControlWithUnit... |

### Chỉ có trong TubeKit (CAM-specific)

| DLL | Vai trò |
|-----|---------|
| DevExpress.Spreadsheet | Nesting reports (spreadsheet) |
| DevExpress.Diagram | Diagram/flowchart |
| assimp (exe) | Multi-format 3D import |

### Shared (cả hai dùng)

- AnyCAD.* (~100 DLLs) — CAD kernel
- TK*.dll (~60) — OCCT
- Google.OrTools.dll — nesting optimization
- DevExpress v20.1 — UI
- TubeKit.dll — CAM engine core
- TubeCAM.dll — toolpath generation
- ShapeNest.dll — nesting geometry
- SinoCAMTVLib.dll — CAM library

---

## 8. Khác biệt TubeKit vs TubesT (FSCUT)

| Aspect | TubeKit (Raytools/Empower) | TubesT (FSCUT/Friendess) |
|--------|---------------------------|--------------------------|
| Platform | .NET WinForms | .NET WinForms |
| CAD kernel | AnyCAD + OCCT | Custom + OCCT |
| Import formats | STEP, IGES, DXF, DWG, IFC, FBX | IGS, SAT, JHB |
| Smart Draw | ✅ | ✅ |
| Nesting | ✅ OR-Tools + HiGHS | ✅ Custom solver |
| Fly-cutting | ✅ (circle + straight + rect) | ✅ |
| Bevel processing | ✅ (0°/30°/45° layers) | ✅ |
| Structural steel (H/U/L) | ✅ Extensive | ✅ |
| Simulation | ✅ + collision detect | ✅ |
| Output format | .ngc (LinuxCNC) | .lxd (proprietary) |
| Companion controller | TubeHMI (TubeCut) | TubePro |

---

## 9. So sánh với laser_asking

| Feature | TubeKit | laser_asking |
|---------|---------|--------------|
| Platform | .NET WinForms | C++ Qt6 |
| CAD kernel | AnyCAD (commercial) + OCCT | OCCT trực tiếp |
| Import | STEP/IGES/DXF/DWG/IFC/FBX | STEP (DXF planned) |
| Tube profiles | 15 types | Round + Rectangular |
| Smart Draw | ✅ | ❌ |
| Feature recognition | ✅ Auto | ✅ Auto |
| Lead-in/out | ✅ Line/Arc, per scope | ✅ Line/Arc |
| Kerf compensation | ✅ Auto/Manual | ✅ |
| Micro-joints | ✅ Batch + single | ✅ |
| Fly-cutting | ✅ | ❌ |
| Bevel recognition | ✅ 0°/30°/45° | ❌ |
| Nesting | ✅ OR-Tools | ❌ |
| Arc fitting | ✅ G02/G03 | ❌ (G01 only) |
| G-code structure | ✅ Subroutines | ❌ Flat |
| Collision simulation | ✅ Head geometry | ❌ |
| Layer→Process mapping | ✅ Per zone/bevel | ❌ |
| 3D cut path display | ✅ Green overlay | ✅ (vừa implement) |
| Auto-generate on import | ✅ | ✅ (vừa implement) |
| Machine control | ❌ (TubeHMI handles) | ✅ Tích hợp |
| Open source | ❌ Commercial | ✅ |

---

## 10. Key Takeaways cho laser_asking

### Đã ngang bằng TubeKit:
- ✅ STEP import + auto recognition
- ✅ Toolpath generation
- ✅ 3D cut path display (green)
- ✅ Auto-generate on import
- ✅ Machine control tích hợp (TubeKit KHÔNG có — cần TubeHMI)

### Cần bổ sung (theo priority):

**P1 — Giá trị cao, effort vừa:**
- Arc fitting (G02/G03 output) → smooth + nhỏ file
- G-code subroutine structure → customizable
- More tube profiles (angle, channel, H-beam)

**P2 — Production-ready:**
- Process library (material/thickness → params)
- Layer mapping (zone → different power/speed)
- Basic nesting (linear 1D)
- Fly-cutting (small holes)

**P3 — Advanced:**
- Bevel recognition
- Collision simulation (head geometry)
- Smart Draw (sketch on tube surface)
- Full nesting (OR-Tools)

### Architecture insight:
TubeKit dùng **AnyCAD** — commercial CAD platform wrap OCCT. Laser_asking dùng OCCT trực tiếp → nhiều code hơn nhưng **không dependency license, không lock-in**. Đây là advantage cho open-source project.
