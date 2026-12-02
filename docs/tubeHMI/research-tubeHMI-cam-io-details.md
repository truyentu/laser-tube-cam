# Research: TubeHMI — CAM Parameters, I/O & Process Details

**Date:** 2026-06-28
**Source:** C:\RayToolSoftWare\TubeHMI\System\ và MachineConfigParamters\

---

## 1. CreatePartParameter.xml — Part Creation Wizard Defaults

File này lưu **default geometry params** cho part creation UI, organized by feature category:

### Main Tube Profiles (14 loại)

| Profile | Key Params |
|---------|-----------|
| Round (circle) | CircleRadius, PartThickness, PartLength |
| Rectangular | PartWidth, PartHeight, CornorRadius |
| Waist/Oblong | PartWidth, PartHeight |
| Elliptical | LongAxisLength, ShortAxisLength |
| Angle Steel (L) | PartWidth, PartHeight, PartThickness |
| Channel Steel (U) | PartWidth, PartHeight |
| Hot-roll Angle | + HotRollRadius1/2 |
| Hot-roll Channel | + WingEdgeSlope, AverageLegThickness |
| Flat Bar | PartWidth=100, PartHeight=5 |
| C-section | + CurledEdgeLength |
| T-section | dThickness1, dThickness2 |
| H-section (I-beam) | dThickness1, dThickness2, CornorRadius |
| Rounded Triangle | dEdgeLenA/B/C, CornorRadius |
| Smart Draw (custom) | SmartDrawParameter (free sketch) |

### Branch Features (holes/cutouts)

Mỗi branch type có:
- Position: `TranslationCoodX/Y/Z`, `RotateX/Y/Z`
- Depth: `StretchedLength`
- Behavior: `bMarking`, `bRunThrouth`, `bReverse`, `bReverseCut`
- Array: `ArrayOffsetLengthX/Y`, `ArrayOffsetNumX/Y`, `ArrayOffsetAngle`, `ArrayOffsetAngleNum`

### End Cuts (Crops)

- `cropCommon` — translation/rotation + `BLeft` (which end)
- `circlePipeCrop` — pipe-to-pipe cope: `dRadius`, `dCenterToHeadDistance`
- `roundSealingCropPart` — end cap: `Radius`, `BendK=0.62`

### V-Groove Features

- `v_GrooveSharpAngle` — V-groove: `VGrooveAngle=90°`, `LeftAngle/RightAngle=45°`
- `BMaleAndFemale` — interlocking tabs: `MaleSize`, `FemaleSize`
- `v_GrooveBottomRelease` — stress relief: `dReleaseWidth/Length/Chamfer`
- `BendK=0.62` — bend compensation factor (K-factor)

---

## 2. TubeKitSystemParameter.xml — CAM Engine Config (34 KB)

### Import Settings
```xml
LeadInLength = 3 mm
LeadOutLength = 3 mm
IsAnalysisNestedHole = true
IsRecognizeBevel = true
```

### Craft Parameters (core CAM)

**Lead-in/out:**
- Type: `Line` hoặc `Arc`
- Angle: 90° (normal), 180° (board-out/off-material)
- LineLength: 3mm, ArcRadius: 3mm
- StartPointBatchPriority: `Near` (nearest point selection)

**Kerf Offset:**
- OffsetSize: 0 (disabled by default)
- Type: `Auto`
- Corner: `RightAngle`

**Fly-cut (on-the-fly cutting):**
- MaxDistance: 50mm
- CircleFitAcc: 0.001mm
- SubsectionFlyLength: 200mm

**Micro-joints (tabs):**
- Batch: 5 tabs, MicroConnectSize=1mm, Interval=10mm
- Single: Length=2mm, type `Common`
- Option: add lead-in at micro point

**Auto Part Combine:**
- EndCombinePartLength: 500mm
- CombineMinPartLength: 800mm
- Auto micro-connect: 4 tabs, 10mm intervals

### Layer Mapping System

Layers map cut segments to laser process recipes by **geometry zone + bevel angle**:

**H-steel layers (I-beam):**

| Zone | Layer | Chinese |
|------|-------|---------|
| Web mid | 1 | 腹中 |
| Near R-radius | 2 | R角 |
| Web fixed-height | 3 | 腹板定高 |
| Wing edge | 4 | 翼边 |
| Wing mid | 5 | 翼中 |

Variants for 0°/30°/45° bevel angles.

**Common tube layers:**
- Layer 1: general face
- Layer 2: 0° bevel
- Layer 3: 30° bevel
- Layer 4: 45° bevel

**Special layers:**
- MarkingLayerNum = 8
- LineationLayerNum = 9
- BevelLayerNum = 8
- SlagCollectionLayerNum = 9

### Nesting Rules
```
MaterialLength = 6000 mm
PartDistance = 2 mm (gap between parts)
Rotation constraints: IsForbidZRotate, IsForbidYRotate
Common-path options: IsCongruentSamePath, IsletSamePath
```

### Contour Vector (Follow) Parameters
```
FollowHeight = 1 mm
CuttingHeadAllowance = 1 mm
DeviationDistance = 20 mm
SmoothMaxAngle = 30°
```

---

## 3. GcodeParameter — G-Code Generation Config

### Axis Mapping
| Logical | Physical | Direction |
|---------|----------|-----------|
| Feed | Y | Forward (0) |
| Beam | X | Forward (0) |
| Z (height) | Z | — |
| Rotation | U | — |
| Pendulum | A | Reversed (1) |

### Program Structure Template
```gcode
; --- CodeStart ---
G21                              ; metric
G90                              ; absolute
G64 P0.03 Q0.0001               ; path blending
o<process_start> call            ; job init subroutine
G92 X0 Y0 U0                    ; zero work coords
#<AvoidCheck>=0                  ; init collision flags
#<AvoidLeft>=0
#<AvoidRight>=0

; --- Per Part ---
o<part_start> call
  ; --- Per Shape/Layer ---
  o<layer_start> call
    G01 X... Y... U... F...      ; cutting moves
    G02/G03 X... Y... I... J...  ; arcs
  o<layer_end> call
o<part_end> call

; --- CodeEnd ---
o<process_end> call
M02
```

### G-Code Generation Parameters
```
CodeDecimal = 5                  ; 5 decimal places
ArcPointCount = 100              ; arc approximation
AngleLimit = 3°                  ; corner threshold
IsEnableArcFit = true            ; fit segments to arcs
FitArcAcc = 0.1 mm              ; arc fit tolerance
ArcAcc = 0.002 mm               ; arc accuracy
SamePathAcc = 0.1 mm            ; path merge tolerance
ChuckAvoid = true                ; collision avoidance
```

### Special Hooks
| Hook | G-code |
|------|--------|
| MicroConnectionStart | `o<layer_end> call` |
| MicroConnectionEnd | `o<layer_start> call` |
| FlyCutStart | `M64 P1` |
| FlyCutEnd | `M65 P1` |
| FlyCutTurnOnLaser | `M62 P0` |
| InRecConner | `o<corner_in> call` |
| OutRecConner | `o<corner_out> call` |
| FindTubeCenter | `o<sidecenter> call` |
| FindTubeLevel | `o<partback> call` |
| HeadCut | `o<headpart> call` |

---

## 4. IOVar.xml — Hardware I/O Pin Map

### EDS2000 Controller Pins

**Digital Inputs (24 pins):**

| Pin | Signal |
|-----|--------|
| DI_201 | X-axis negative hard limit |
| DI_202 | X-axis home |
| DI_203 | X-axis positive hard limit |
| DI_204 | Y-axis negative hard limit |
| DI_205 | Y-axis home |
| DI_206 | Y-axis positive hard limit |
| DI_207 | Z-axis negative hard limit |
| DI_208 | Z-axis home |
| DI_209 | Z-axis positive hard limit |
| DI_210 | F-axis positive hard limit |
| DI_211 | F-axis negative hard limit |
| DI_213 | **Emergency stop** |
| DI_214 | **Panel Start button** |
| DI_215 | Oil pump low-level alarm |
| DI_217 | **Panel Pause button** |
| DI_218 | Oxygen pressure alarm |
| DI_219 | Nitrogen pressure alarm |
| DI_220 | Laser machine alarm |
| DI_221 | Chiller alarm |
| DI_222 | Safety door alarm |
| DI_223-224 | Custom alarm 01/02 |

**Digital Outputs (16 pins):**

| Pin | Signal |
|-----|--------|
| DO_601 | Oxygen valve |
| DO_602 | Nitrogen valve |
| DO_603 | Program-end output (300ms delayed) |
| DO_604 | **Laser enable** |
| DO_605-608 | Dedusting zone 1-4 |
| DO_609 | **Laser shutter (光闸)** |
| DO_610 | Laser reset |
| DO_612 | Oil pump |
| DO_613 | **Laser red-dot pointer** |
| DO_614 | Yellow signal tower |
| DO_615 | Green signal tower |
| DO_616 | Red signal tower |

**Analog Outputs:**

| Pin | Signal |
|-----|--------|
| AOut_602 | Oxygen proportional valve (pressure) |
| AOut_603 | **Laser power output** |

**PWM (Laser pulse control):**

| Channel | Signal |
|---------|--------|
| PWM_Duty_1 | Laser duty cycle |
| PWM_Freq_1 | Laser frequency |
| PWM_Duty_3 | Laser duty cycle (2nd channel) |
| PWM_Freq_3 | Laser frequency (2nd channel) |

---

## 5. UserDefineNodes.xml — Drag-Drop Action Library

100+ M-code actions organized as palette nodes cho custom process building:

| Category | Sample Commands |
|----------|----------------|
| Logic control | `o110 if`, `o10 while`, `o10 break` |
| Delay | `M308 P0.1` (100ms) |
| Height follower | `o<z_lift> call` |
| Chuck control | `M197 P1 Q1 H1` (front clamp) |
| Support brackets | `M177 P1 H1` (all up), `M177 P0 H1` (all down) |
| Support cylinders 1-8 | `M264 Pn Q0/1 H1` |
| Feed-in cylinders 1-11 | `M183 Pn Q1/0 I0 J0 H1` |
| Centering cylinders | `M270 P1 H1` (all), `M269 Pn Q1 H1` (individual) |
| Unload cylinders 1-5 | `M206 P1 Qn I0 J1/0 K0 H1` |
| Axis moves (X/Y/U) | `G00 X10`, `G00 Y10`, `G00 U10` |
| Digital output | `M304 Pn Q0/1` (open/close) |
| VFD control | `M301 P1 Q0/1 I0 Jn Kn H1` (forward/reverse/stop) |

Pattern: `H1` = wait completion, `H0` = non-blocking.

Currently all commented out (`<Root/>` empty) — available as template library.

---

## 6. UserCustomBtn.xml — 16 Spare Buttons

| Slots | CmdID range | Status |
|-------|-------------|--------|
| 1-16 | 401-416 | All unused (`Used=false`) |

- `BaoChi=true` → latch (toggle), `false` → momentary
- User/integrator configures via HMI settings

---

## 7. So sánh với laser_asking — Actionable Insights

### CAM Parameters (TubeKitSystemParameter vs laser_asking)

| Feature | TubeHMI | laser_asking |
|---------|---------|--------------|
| Lead-in/out defaults | 3mm Line/Arc, configurable per scope | ✅ Có (LeadInOutParams) |
| Kerf offset | Auto/Manual, corner type | ✅ Có (CompensationStage) |
| Micro-joints | Batch (count/distance) + single | ✅ Có (MicroJointStart/End) |
| Fly-cut | MaxDist=50, subsection, fit acc | ❌ Chưa có |
| Layer mapping | Zone + bevel angle → process recipe | ❌ Chưa có (flat params) |
| Nesting | MaterialLength, PartDistance, rotation | ❌ Chưa có |
| Arc fitting | ArcAcc=0.002mm, FitArcAcc=0.1mm | ⚠️ Basic (chordCut tolerance) |
| Bevel recognition | 30°/45° breakpoints | ❌ Chưa có |

### G-Code Generation (GcodeParameter vs PostProcessor)

| Feature | TubeHMI | laser_asking |
|---------|---------|--------------|
| Subroutine hooks | process/part/layer start/end | ❌ Flat output |
| Path blending | G64 P0.03 Q0.0001 | ❌ Chưa có |
| Arc fitting output | G02/G03 with IsEnableArcFit | ❌ Chỉ G01 lines |
| Corner processing | o<corner_in>/o<corner_out> hooks | ✅ Corner slow-down |
| Fly-cut mode | M64 P1 / M65 P1 | ❌ |
| Chuck avoidance | ChuckAvoid=true, M233 | ❌ |

### I/O (IOVar vs LinuxCNC HAL)

| Signal | TubeHMI (EDS2000) | laser_asking (LinuxCNC) |
|--------|-------------------|------------------------|
| Laser gate | DO_604 (enable) + DO_609 (shutter) | M64/M65 P0 (single pin) |
| Laser power | AOut_603 (analog) + PWM duty/freq | M67 E0 Qxx (analog) |
| Gas O2 | DO_601 + AOut_602 (proportional) | M64/M65 P1 (digital only) |
| Gas N2 | DO_602 | M64/M65 P2 |
| Red dot | DO_613 | M64/M65 P3 (shutter pin) |
| Follow Z | Capacitance sensor + PLC logic | M68 E1 Q1/Q0 |

### Priorities cho laser_asking nếu muốn production-ready:

1. **G-code subroutine structure** — adopt process/part/layer hooks
2. **G64 path blending** — already supported by LinuxCNC, just add to header
3. **Arc fitting** (G02/G03 output thay vì chỉ G01) — giảm file size, smoother
4. **Layer→Process mapping** — different power/speed per zone/bevel
5. **Chuck avoidance** — khi có physical multi-chuck machine
