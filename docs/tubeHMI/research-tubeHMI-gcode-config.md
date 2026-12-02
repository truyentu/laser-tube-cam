# Research: TubeHMI — G-Code Architecture & Config Details

**Date:** 2026-06-28
**Source:** C:\RayToolSoftWare\TubeHMI\SendNC\ và MachineConfigParamters\

---

## 1. G-Code Execution Hierarchy

```
process_start.ngc              ← Job start (once per tube)
  ├── z_lift.ngc               ← M158 H1 + M159 — Z safe
  ├── backtocenter.ngc         ← G00 X#<$beamcenterpos> U#<UPOS>
  ├── checkpipesize.ngc        ← Sensor pipe dimension check
  ├── weldinspection.ngc       ← Weld seam detection
  ├── autoparalle.ngc          ← Auto-parallelism alignment
  ├── loadcontrol.ngc          ← Bar feeder control
  ├── M231 P1                  ← Enable 4-side bow compensation
  ├── M276 P0                  ← Verify all cuts in range
  ├── M278 P0                  ← Mark process started
  └── M283 P1                  ← Calculate first U rotation

  part_start.ngc               ← Per-part setup
    ├── M276 P1                ← Check part reachable
    ├── M340 P#<_IsLastPart>   ← Notify PLC if last part
    ├── blankingup.ngc         ← Blanking shutter up
    └── dustup.ngc             ← Dust extraction up

    layer_start.ngc            ← Per-feature/contour setup
      ├── M66 P0 L3 Q600      ← Wait PLC ready (600ms timeout)
      ├── M229 P0              ← Microconnect OFF
      ├── M153                 ← Layer begin marker
      ├── F[1.0*#5399]         ← Set feedrate from CAM
      ├── M311                 ← Rotate chuck if needed
      ├── M319 P1 Q0 I0 H1    ← Position chuck supports
      └── M303/M277            ← Nesting mode + clamp check

      [actual G-code motion]   ← G00/G01/G02/G03 + XYZU
      layer_openlaser.ngc      ← M62 P13 (laser fire)
      layer_closelaser.ngc     ← M62 P11 (laser close)
      layer_closefollow.ngc    ← M62 P12 (follow close)

    layer_end.ngc              ← After each feature
      ├── avoidcheck.ngc       ← Chuck collision check
      ├── M105 I J K H         ← Rapid to transit point
      ├── M154 P# Q# I#       ← Feed advance + U rotation
      ├── M63 P11/P12/P13     ← Clear all laser/follow pins
      ├── M319 P0 Q# I# H1   ← Re-seat supports
      ├── M283 P2 K#          ← Update cumulative U angle
      └── M303/M277            ← Mode + clamp checks

  part_end.ngc                 ← Per-part cleanup
    ├── blankingdown.ngc       ← Blanking shutter down
    ├── dustdown.ngc           ← Dust cover down
    └── unloadcontrol.ngc      ← Unload finished segment

process_end.ngc                ← Job finish
  ├── M231 P0                  ← Disable 4-side compensation
  ├── M158 H1 + M159          ← Z lift
  ├── processendbacktoloadpoint.ngc
  ├── M151                     ← Process end signal
  └── M275                     ← Reset for next run
```

---

## 2. HAL Pin Map — Laser & Follow

| Pin | Signal | ON command | OFF command |
|-----|--------|-----------|------------|
| P9 | Follow enable | M62 P9 | M63 P9 |
| P10 | Follow disable | M62 P10 | M63 P10 |
| P11 | Laser close | M62 P11 | M63 P11 |
| P12 | Layer close follow | M62 P12 | M63 P12 |
| P13 | Laser fire | M62 P13 | M63 P13 |
| P15 | Profile follow | M62 P15 | M63 P15 |

**Laser ON sequence:** `M62 P13` (set fire pin HIGH, synchronized to motion)
**Laser OFF sequence:** `M62 P11` (set close pin HIGH)
**Clear all:** `M63 P11` + `M63 P12` + `M63 P13` (at layer_end)

---

## 3. Custom M-Codes — Complete Reference

| M-code | Chức năng | Category |
|--------|-----------|----------|
| **M150** | Process begin — notify HMI/PLC | Job control |
| **M151** | Process end — notify HMI/PLC | Job control |
| **M153** | Layer/shape begin marker | Job control |
| **M154** P Q I | Nesting feed: Y advance P + U rotate Q | Nesting |
| **M158** H1 | Z-axis lift enable (safe height) | Z control |
| **M159** | Z-axis lift disable (release) | Z control |
| **M171** | Air blow ON at start point | Gas |
| **M198** | Z height safety alarm check | Safety |
| **M216** | Release chuck clamp 1 | Chuck |
| **M229** P | Microconnect mode (P1=on, P0=off) | Cutting |
| **M231** P | 4-side bow compensation (P1=on, P0=off) | Compensation |
| **M233** | Chuck avoidance collision check | Safety |
| **M246** P Q I | Feed direction + puller engagement | Nesting |
| **M275** | Reset execution flag for next run | Job control |
| **M276** P | Verify cut within tube range | Safety |
| **M277** P Q | Check external clamp blocking | Safety |
| **M278** P | Log process start(P0)/end(P1) for HMI | Job control |
| **M283** P K | U-axis angle: P0=record, P1=calc, P2=update | Rotation |
| **M303** P Q J K | Nesting motion mode + length check | Nesting |
| **M311** | Rotate chuck (U axis index) | Rotation |
| **M316** P Q H | Tail support back-feed | Support |
| **M319** P Q I H | Position chuck supports for U angle | Support |
| **M329** | Tail grip repositioning | Support |
| **M340** | Flag last part to PLC | Job control |

---

## 4. Axis Configuration (CncConfig.ini)

| Axis | Index | Role | Max Travel | G00 Speed |
|------|-------|------|-----------|-----------|
| X | 0 | Transverse (cutting) | 1500 mm | 500 mm/min |
| Y | 1 | Feed (chuck advance) | 3000 mm | 500 mm/min |
| Z | 2 | Height (follow) | ±1500 mm | 500 mm/min |
| A | 3 | Chuck/rotary feed | 1500 mm | 500 mm/min |
| B | 4 | Rear chuck/support | 1500 mm | 500 mm/min |
| C | 5 | Rotation axis | 1500 mm | 500 mm/min |
| U | 6 | Main feed axis | unlimited | 500 mm/min |

Trajectory: `ARC_BLEND_ENABLE=1`, `BLEND_CORNER=0.03mm`, `DEFAULT_VELOCITY=3500`, `AXES=7`, `COORDINATES=XYZABCU`

---

## 5. Key Config Parameters (SystemParam.xml)

### Network
```xml
strLinuxIP = 192.168.3.137
nSocketPort = 9090
strLocalIP = 192.168.3.88
nOpcuaPort = 14840
```

### Machine Identity
```xml
nHmiVersion = X3
strCompletVersion = 7.0.0.8418
nLaserType = 0
nPipeType = 12
nCAMType = 1
```

### Dot Marking
```xml
nDotTime = 100 ms
nDotPower = 200 W
nDotHz = 3000 Hz
nDotDuty = 60%
```

### CAM Parameters (Paramter.ini)
```ini
[LeadLine]
Type=1 (arc)
Length=2.0 mm
Angle=45°

[WeiLian] (Micro-joint)
Count=2
Distance=10 mm
Length=0.5 mm

[Compen] (Kerf compensation)
Distance=0.075 mm

[Material]
MID=1, TID=2
Thickness=2.0 mm
Density=7.85 g/cm³ (steel)
```

---

## 6. UI Structure

```
┌─────────────────────────────────────────────────────┐
│ [Ribbon Toolbar]  File | CNC | Simulate | Function | Machine │
├────────────┬────────────────────────────────────────┤
│ Left Panel │         3D Viewport (OpenTK/OpenGL)    │  Right Panel
│ - Alarm    │         - Tube 3D view                 │  - Shutter
│ - AxisParam│         - Cut path overlay (green)     │  - Aiming
│ - Config   │         - Feature numbers              │  - Laser
│ - LayerData│                                        │  - Follow
│ - Listen   │                                        │  - Blow
│ - User     │                                        │  - Oxygen
│ - Work     │                                        │  - Jog Pad
│            │                                        │  - Start/Pause/Stop
├────────────┴────────────────────────────────────────┤
│ [Bottom: Draw | System | Alarm]                      │
│ Log messages, cutting progress                       │
├──────────────────────────────────────────────────────┤
│ Status: Cap | Height | Stability | Quality | Coords  │
└──────────────────────────────────────────────────────┘
```

Images: PNG-based (no CSS/skin), 130+ state icons in Images/ICONS/

---

## 7. Translation System

Single file: `TranslationResource/LanguageTranslations.xml`
- 15 languages: zh-CN, en-US, vi-VI, ru-RU, ko-KR, es-ES, de-DE, pt-PT, fr-FR, ja-JP, tr-TR, nl-NL, it-IT, cs-CZ, pl-PL
- Key = Chinese string, values = translations per locale
- Separate files for CAM module (`CamLanguageTranslation.xml`) and Nesting (`NestLanguageTranslations.xml`)

---

## 8. So sánh G-Code Pattern: TubeHMI vs laser_asking

| Aspect | TubeHMI | laser_asking (PostProcessor) |
|--------|---------|---------------------------|
| Subroutine hierarchy | ✅ process/part/layer start/end | ⚠️ Flat (no subroutine calls) |
| Laser ON/OFF | M62 P13 / M62 P11 (separate fire/close pins) | M62 P0 / M63 P0 (single gate pin) |
| Z-axis follow | M62 P9/P10 (follow on/off pins) | M68 E1 Q1/Q0 (analog) |
| Chuck rotation | M283 P0/P1/P2 (record/calc/update) | Inline G0 A moves |
| Nesting advance | M154 P Q (Y feed + U rotate) | N/A (no nesting) |
| 4-side compensation | M231 P1/P0 | N/A |
| Safety checks | M276 (range), M198 (Z height), M233 (collision) | N/A |
| Microconnect | M229 P1/P0 | MicroJointStart/End point types |

### Implications cho laser_asking PostProcessor:
1. **Subroutine pattern** — nên adopt process_start/end, layer_start/end structure
2. **Separate laser pins** — TubeHMI dùng 2 pins riêng (fire + close) thay vì 1 toggle. Cân nhắc nếu hardware cần
3. **M283 pattern** — U-axis angle management phức tạp hơn cho multi-part nesting. Hiện tại laser_asking chỉ cắt 1 part
4. **Safety M-codes** — M276 (range check), M198 (Z safety) rất hữu ích cho production
