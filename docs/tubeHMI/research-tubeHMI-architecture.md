# Research: TubeHMI (3DCutAhead) — Kiến trúc Reverse Engineering

**Date:** 2026-06-28
**Source:** C:\RayToolSoftWare\TubeHMI\ (file structure analysis)
**Product:** 3DCutAhead v7.0.0.8418 by AheadTechs (先达)
**Hardware:** Raytools XC4000T2 EtherCAT controller

---

## 1. System Architecture

```
┌─────────────────────────────────────────────────────────────────────┐
│                    Windows HMI PC (.NET 4.8)                         │
│                                                                     │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────────────────┐  │
│  │ 3DCutAhead   │  │ NestMTNG.exe │  │ 3DCutAheadConfig V2.0    │  │
│  │ (Main HMI)   │  │ (Nesting)    │  │ (Machine Config)         │  │
│  └──────┬───────┘  └──────────────┘  └──────────────────────────┘  │
│         │                                                           │
│  ┌──────┴───────────────────────────────────────────────────┐       │
│  │                    Application Layer                       │       │
│  │  TubeCAM.dll | ShapeNest.dll | EMCommunication.dll        │       │
│  │  EMControlWithUnit.dll | EMParameter.dll | SaveData.dll   │       │
│  └──────┬───────────────────────────────────────────────────┘       │
│         │                                                           │
│  ┌──────┴───────────────────────────────────────────────────┐       │
│  │                    CAD/CAM Kernel                          │       │
│  │  AnyCAD (~100 DLLs) + OpenCASCADE (~60 TK*.dlls)         │       │
│  │  AnyCAD.Exchange.STEP/IGES/DXF/DWG                        │       │
│  │  OR-Tools + HiGHS (nesting optimization)                  │       │
│  └──────┬───────────────────────────────────────────────────┘       │
│         │                                                           │
│  ┌──────┴───────────────────────────────────────────────────┐       │
│  │                    UI Layer                                │       │
│  │  DevExpress 20.1 (WinForms) | WPF Controls               │       │
│  │  OpenTK + GLWpfControl (3D Viewport)                      │       │
│  │  ScottPlot (Servo monitoring) | FastReport (Reports)      │       │
│  └──────────────────────────────────────────────────────────┘       │
│                                                                     │
└────────────────────┬──────────────────────┬─────────────────────────┘
                     │                      │
              Thrift RPC              SSH/SFTP
              TCP 9090                (file xfer)
                     │                      │
┌────────────────────┴──────────────────────┴─────────────────────────┐
│                Linux EtherCAT Controller (Realtime)                   │
│                                                                      │
│  XC4000T2 Card → EtherCAT Master → Servo Drives (Delta/Panasonic)   │
│                                   → Digital I/O (EDS3000/2000)       │
│                                   → Laser Source (IPG/MAX/Raycus)    │
│                                                                      │
│  Motion: LinuxCNC-dialect G-code execution (.ngc subroutines)        │
│  IP: 192.168.3.137:9090 (default)                                   │
└──────────────────────────────────────────────────────────────────────┘
```

---

## 2. Executables

| File | Vai trò |
|------|---------|
| `3DCutAhead2.0.exe` | Main HMI (assembly: HMIOverflow) |
| `3DCutAheadConfig V2.0.exe` | Machine configuration tool |
| `NestMTNG.exe` | Nesting/CAM tool (iTubeCAM equivalent) |
| `CustomerMachine.exe` | Customer-specific machine variant |
| `LaserHeadMonitorPLC.exe` | Laser head PLC monitor |
| `LinuxIPConfig.exe` | Network config for Linux controller |
| `OpcUATools.exe` | OPC UA diagnostic |
| `AnyCAD.Validator.exe` | CAD geometry validation |

---

## 3. Communication Stack

| Protocol | Port | Vai trò |
|----------|------|---------|
| **Apache Thrift** | 9090 | HMI ↔ Controller primary RPC |
| **gRPC** | ? | Secondary/newer RPC channel |
| **OPC UA** | 14840 | SCADA/MES integration |
| **Modbus TCP** | 502 | External PLC communication |
| **REST API (OWIN)** | ? | Mobile app control + Swagger UI |
| **SSH/SFTP** | 22 | File transfer to Linux controller |
| **UDP** | 7171 | Live log broadcast |

### Thrift RPC — Primary communication

HMI gọi controller qua Thrift (binary protocol, high performance):
- Motion commands (jog, home, run program)
- SDO read/write (EtherCAT slave parameters)
- Status polling (position, I/O state)
- File operations (upload G-code)

Log evidence:
```
"ethercat Thrift StartConnect ... Connect timed out"
"Sdo Client ... Connect timed out"
```

---

## 4. CAD/CAM Stack

### AnyCAD Platform (core)
- Full parametric 3D CAD kernel
- Built on top of OpenCASCADE (OCCT)
- ~100 DLLs: geometry, sketching, assembly, drawing, simulation, nesting, sheet metal, rendering
- File exchange: STEP, IGES, DXF, DWG via `AnyCAD.Exchange.*`

### Key CAM DLLs

| DLL | Vai trò |
|-----|---------|
| `TubeCAM.dll` | Tube-specific toolpath generation |
| `TubeCamOperationHelper.dll` | CAM operation helpers |
| `TubeKit.dll` | Tube data/geometry SDK |
| `SinoCAMTVLib.dll` | CAM toolpath library |
| `emcam2.dll` + `emD.dll` | EM-series CAM engine |
| `ShapeNest.dll` | 2D nesting |
| `AtNESTCore.dll` | Advanced nesting core |
| `Google.OrTools.dll` | Optimization (OR-Tools) |
| `ReadWriteShapes.dll` | Shape I/O |

### 3D Viewport Rendering
- OpenTK (OpenGL binding for .NET)
- GLWpfControl (WPF OpenGL host)
- SkiaSharp (2D overlay rendering)
- AnyViz* DLLs (AnyCAD visualization)

---

## 5. Machine Configuration

### Config File Formats

| Extension | Encoding | Vai trò |
|-----------|----------|---------|
| `.TubeLaserConfig` | XML (WCF DataContract) | Hardware system config (EtherCAT topology, servo drives, axis mapping, PLC variables) |
| `.3DLaserConfig` | XML (WCF DataContract) | Work/job project config |
| `.TubePlcvar` | XML | PLC variable definitions per module |
| `.of` | Binary (opaque) | Runtime config blobs (CNC, laser head, Z-follow, simulation) |
| `.xml` | XML | Machine parameters (SystemParam, GlobalPara, HMIConfig, IOVar, EdgeParams) |
| `.ini` | INI | Legacy flat parameters (CncConfig, compensation tables) |
| `.ngc` / `.nc` | Text (G-code) | LinuxCNC subroutines |

### Supported Hardware

**Servo Drives:**
- Delta (台达/ASDA)
- CDHD (高创)
- Panasonic
- Inovance (汇川)
- Yaskawa (安川)
- Schneider
- Omron
- Fuji

**Laser Sources:**
- IPG
- MAX (创鑫)
- nLight (恩耐)
- Raycus (锐科)
- Trumpf (通快)
- GW, RECI, HAN'S, LeiJie

**Cutting Heads:**
- 88C1, PLST (Prester), C300, Others

**I/O Modules:**
- EDS3000, EDS2000, EDS2010 (AheadTechs)

**Axes:** X (transverse), Y (feed/chuck), Z (follow/height), U (rotation), A/B (optional)

---

## 6. G-Code Architecture

LinuxCNC-dialect với O-word subroutines và named parameters (`#<varname>`).

### Execution Hierarchy

```
process_start.ngc              ← Job start (once)
  ├── z_lift.ngc               ← Lift Z safe
  ├── backtocenter.ngc         ← Center tube in chuck
  ├── checkpipesize.ngc        ← Sensor dimension check
  ├── discernheightlowsurface.ngc
  ├── weldinspection.ngc       ← Weld seam detection
  ├── autoparalle.ngc          ← Auto-parallelism alignment
  └── loadcontrol.ngc          ← Bar feeder control

  part_start.ngc               ← Per-part setup
    ├── blankingup.ngc         ← Blanking plate up
    └── dustup.ngc             ← Dust extraction up

    layer_start.ngc            ← Per-feature setup
      [actual cutting G-code]  ← G0/G1/G2/G3 moves
    layer_end.ngc              ← Inter-feature travel

  part_end.ngc                 ← Blanking down, unload

process_end.ngc                ← Return to load, cycle repeat
```

### Custom M-Codes

| M-code | Chức năng |
|--------|-----------|
| M150 | Laser on/off sequence |
| M154 | Nesting feed advance |
| M198 | Z height alarm check |
| M231 | 4-side compensation |
| M233 | Chuck avoid |
| M276 | Cut range check |
| M278 | Program start/end flag |
| M283 | U-axis angle calculation |
| M311/M316/M317/M319/M329 | Axis control |
| M340 | Last-part flag |

### SendNC Directory
- ~200 subroutine files (`.ngc`)
- Mỗi file có `_templet` variant (template user customize vs active copy)

---

## 7. UI Framework

| Component | Vai trò |
|-----------|---------|
| DevExpress v20.1 | Grid, charts, editors, docking, bars |
| DevComponents DotNetBar | Supplementary UI |
| ComponentFactory Krypton | Docking/workspace |
| CommunityToolkit.Mvvm | MVVM architecture |
| OpenTK + GLWpfControl | 3D viewport (OpenGL) |
| SkiaSharp | 2D overlay |
| ScottPlot | Servo oscilloscope |
| FastReport | Production reports |
| ZedGraph | Additional charting |

---

## 8. Security & Licensing

- **Dongle:** WIBU/SafeNet hardware key (`dog_net_windows.dll`, `dogdnert.dll`)
- **No activation server** — pure hardware dongle
- **Machine-specific:** config files tied to hardware topology

---

## 9. External Integration

| Integration | Method |
|-------------|--------|
| Factory MES/SCADA | OPC UA (port 14840) |
| Mobile App | REST API + OWIN + Swagger |
| Barcode Scanner | ZXing library |
| USB Panel/Pendant | HID library (HidLibrary.dll, UsbHid.dll) |
| Remote File Transfer | SSH/SFTP to Linux controller |
| Modbus Devices | NModbus4 TCP client |

---

## 10. So sánh với laser_asking

| Aspect | TubeHMI (AheadTechs) | laser_asking |
|--------|---------------------|--------------|
| **Platform** | .NET 4.8, WPF/WinForms | C++/Qt6 |
| **CAD kernel** | AnyCAD + OCCT | OCCT trực tiếp |
| **3D viewport** | OpenTK + OpenGL | OCCT AIS Viewer |
| **Communication** | Thrift RPC → EtherCAT controller | TCP text → linuxcncrsh |
| **Controller** | Custom Linux + XC4000T2 card | Standard LinuxCNC |
| **G-code** | LinuxCNC dialect + custom M-codes | LinuxCNC + M62/M63/M67 |
| **Nesting** | OR-Tools + HiGHS | Chưa có |
| **Licensing** | Hardware dongle | Open source |
| **File format** | .TubeLaserConfig / .3DLaserConfig | .ltc (planned) |
| **3D cut path** | ✅ Green overlay (AnyCAD) | ✅ Vừa implement (OCCT) |
| **Auto-generate** | ✅ Built-in CAM | ✅ Vừa implement |

---

## 11. Key Takeaways

1. **Split architecture** — HMI (Windows, rich UI) + Controller (Linux, realtime) là pattern chuẩn công nghiệp. Laser_asking cũng theo pattern này.

2. **Thrift vs linuxcncrsh** — TubeHMI dùng Thrift (binary, fast, typed) vs laser_asking dùng text protocol. Thrift mạnh hơn nhưng phức tạp hơn. Linuxcncrsh đơn giản, đủ dùng cho scope hiện tại.

3. **AnyCAD là key** — Họ mua/dùng AnyCAD platform thay vì code OCCT trực tiếp. Đây là commercial shortcut. Laser_asking dùng OCCT trực tiếp = nhiều code hơn nhưng không dependency license.

4. **G-code subroutine pattern** — `process_start → part_start → layer_start → [cuts] → layer_end → part_end → process_end`. Laser_asking nên follow pattern tương tự cho PostProcessor.

5. **Nesting = OR-Tools** — Nếu cần nesting sau này, Google OR-Tools (MIT license) là lựa chọn tốt cho C++ project.
