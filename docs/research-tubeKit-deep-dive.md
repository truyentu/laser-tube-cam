# Research: TubeKit — Deep Dive Functions & Changelog Analysis

**Date:** 2026-06-28
**Source:** C:\RayToolSoftWare\TubeKit\ (configs + changelog 更新日志.txt)
**Versions analyzed:** 1.0.0.29667 → 2.0.0.50511 (~80 releases)

---

## 1. Complete Feature Map (từ Changelog + Configs)

### A. Import & Recognition

| Feature | Version Added | Details |
|---------|--------------|---------|
| IGS/STEP import | base | Via AnyCAD Exchange |
| DXF/DWG import | base | Layer mapping support |
| D-tube (D型管) recognition | 31109 | Custom profile |
| Irregular tube (异型管) | 34778 | Custom cross-section |
| Hot-rolled angle steel | 35460 | With correction coefficients |
| Hot-rolled channel steel | 35460 | With correction coefficients |
| H-beam (工字钢) | 34778 | Multi-face zone mapping |
| Manual stretch direction | 36002 | For non-XYZ oriented models |
| Wall thickness detection | 33051 | Per-feature thickness |
| Bevel recognition | config | 0°/30°/45° auto-detect |
| Nested hole analysis | config | IsAnalysisNestedHole |

### B. Part Creation (Smart Draw / Quick Model)

| Feature | Version | Details |
|---------|---------|---------|
| Quick model (快速建模) | 31815 | Parametric hole array on tube |
| Quick model hole arrays | 32098 | Linear + angular arrays |
| Quick model text engraving | 35536 | Font, height, rotation |
| V-Groove sharp angle | base | 90° default, male/female |
| V-Groove bottom release hole | 39855 | Arc + rectangular types |
| End crop (裁断) types | base | Straight, cope, seal cap |
| D-tube arc crop | 33685 | Z-axis rotation angle |
| Male/female splicing (公母拼接) | 30945 | Interlocking tab cuts |
| Cladding/wrapping (包覆) | 35207 | Draw wrapping line on tube |
| Railing disassembly (栏杆拆单) | 39498 | Full railing assembly decomposition |
| Mirror function | 38896 | Mirror parts |
| Section rotation | 38896 | Rotate cross-section |
| Curve split (曲线分割) | 36663 | Split contours at points |

### C. Process / Technique (工艺)

| Feature | Version | Details |
|---------|---------|---------|
| Lead-in/out (引入引出) | base | Line/Arc, 3mm default, angle 90° |
| Lead-in Line+Arc combo | 37351 | Combined lead-in type |
| Board-out lead (板外引入) | 29943 | Off-tube lead-in |
| Kerf compensation (补偿) | base | 0.075mm, Auto/Manual, RightAngle corner |
| Micro-joints (微连) | 33051 | Batch by count/distance + single |
| Fly-cut circles (飞切圆) | base | MaxDist=50mm, auto-group |
| Fly-cut straight (飞切直线) | base | DistanceOffset=20mm |
| Fly-cut rectangle (飞切方) | 35207 | DeviationDistance=1mm |
| Fly-cut by face | 39284 | Group fly-cuts per tube face |
| Fly-cut subsection | config | 200mm threshold |
| Bridging (桥接) | 33504 | Connect features, MaxDist=200mm, Width=10mm |
| Island shared-edge (孤岛共边) | 30945 | Shared path between adjacent contours |
| Corner chop (拐角切碎) | base | At corners, by count |
| Grid chop (网格切碎) | base | Grid pattern cut |
| Overcut (过切) | base | 2mm past start |
| Gap cut | base | 2mm gap at close point |
| Normal vector editing | 34778 | Manual control point editing |
| R-corner fine-tune (R角微调) | 38989 | Adjust radius at corners |
| Auto-combine parts | 37208 | Merge short parts with micro-joints |
| Manual combine | 38239 | User-directed combine |
| CW/CCW direction set | 31920 | Per-contour direction control |
| Start point batch setting | 39855 | Near/Angle/Priority options |
| Avoid corner start point | config | Don't start at sharp corners |
| Layer-based process | base | 10 layers × different params |
| Per-zone layer mapping | 34778+ | H-steel: web/wing/R zones |
| Bevel angle → layer | config | 0°/30°/45° → different layer |
| Y-axis floating cut | 40980 | Float mode for Y |
| Retract process (收刀工艺) | 40980 | Layer-level retract |
| Evaporation de-film (蒸发去膜) | 39855 | Surface film removal process |

### D. Nesting (排样)

| Feature | Version | Details |
|---------|---------|---------|
| Auto nesting | base | 1D tube, OR-Tools optimization |
| Manual nesting | base | Drag-drop arrangement |
| Tail insertion (尾部放入) | 31920 | Optimize tail utilization |
| Forbid Z/Y rotation | 33423 | Lock rotation |
| Island shared-edge nesting | 30945 | Shared cuts between parts |
| Nesting report | 31815 | Material utilization stats |
| Part distance setting | config | Gap between parts |
| Nesting quantity limit | 37208 | Max 9999 per type |
| Export task package (加工任务包) | 38239 | Bundle for controller |
| Lock nesting result | 38239 | Prevent changes |
| Sort by utilization (descending) | 38239 | Best-use-first order |
| Quick model nesting | 36002 | With tail insertion |
| Same-part congruent path | config | Share identical toolpaths |

### E. G-Code Generation

| Feature | Version | Details |
|---------|---------|---------|
| LinuxCNC O-word subroutines | base | process/part/layer hooks |
| G64 path blending | base | P0.065 Q0.00001 |
| Arc fitting (G02/G03) | base | FitArcAcc=0.1mm |
| Curvature output | 35536 | G-code D-word curvature |
| Chuck avoidance subroutine | 31815 | `o<avoidcontrol> call` |
| 4-face centering (四面分中) | base | M231 P1 |
| NestingTowShapeAngleDis variable | 38263 | U-angle between shapes |
| U-axis rotation limit | 38896 | Max rotation constraint |
| Fly-cut M-codes (M62-M65) | base | Pin-based laser control |
| Combined part start/end markers | 40090 | `o<combinpartstart> call` |
| Merged part G-code structure | 38263 | Restructured contour output |
| Corner in/out subroutines | base | `o<corner_in/out> call` |
| Profile follow subroutines | base | `o<profile_start/end> call` |
| Find center subroutines | 39498 | 2-face, 3-face centering |

### F. Simulation & Verification

| Feature | Version | Details |
|---------|---------|---------|
| Static simulation (静态模拟) | 35102 | Path preview with sort |
| Dynamic trajectory (动态轨迹) | 35460 | Animated cutting playback |
| Dynamic sim current point (red) | 35536 | Highlight active position |
| Collision detection | 34851 | Head vs tube (temporarily disabled) |
| Cutting head config | 39114 | Physical head geometry (frustum) |
| Verify lead-in crossings | 32098 | Auto-check + undo |
| Range check (最远点) | 29667 | Max travel verification |
| Open contour highlight (red) | config | ShowUnclosedShapeRed |

### G. UI / UX

| Feature | Version | Details |
|---------|---------|---------|
| Multi-language (15 languages) | 36002+ | zh/en/vi/ru/ko/es/de/pt/fr/ja/nl/it/cs/tr/pl |
| Metric/Imperial toggle | 38896 | System unit selection |
| Shape numbers on view | config | ShowShapeNum=true |
| Start point indicators | config | ShowShapeStart=true |
| Part name/length labels | config | Configurable |
| Measurement tool + snap | 32309 | Distance measurement |
| Right-click context menus | 31109 | Per-selection actions |
| Shift multi-select/deselect | 30945 | Standard selection behavior |
| Export selected parts to folder | 37917 | File management |
| Pricing/quote report | 32148 | Cost estimation |
| Desktop shortcut installer | base | SetDestop.bat |

---

## 2. File Formats

| Extension | Vai trò | Readable? |
|-----------|---------|-----------|
| `.epf` | Project/job file (TubeKit native) | Binary/structured |
| `.eedf` | Part exchange file (import/export) | Binary |
| `.ngc` | G-code output (LinuxCNC) | Text |
| `.Modepart` | Quick-model part file | Proprietary |
| `.igs` / `.step` | 3D CAD import | Standard |
| `.dxf` / `.dwg` | 2D drawing import | Standard |

---

## 3. G-Code Config Deep Dive (GcodeParameter.xml)

### Program Structure
```gcode
; Header
G21                              ; metric
G90                              ; absolute
G64 P0.065 Q0.00001              ; path blending (tighter than TubeHMI!)
o<process_start> call
G92 X0 Y0 U0 Z0                 ; zero all
M180 P0                          ; init

; Per part
o<part_start> call
  ; Per shape/contour
  o<layer_start> call
    G01 X... Y... U... F...      ; linear
    G02 X... Y... I... J...      ; CW arc
    G03 X... Y... I... J...      ; CCW arc
  o<layer_end> call
o<part_end> call

; Combined parts (auto-merged short parts)
o<combinpartstart> call
  [shapes]
o<combinpartend> call

; Footer
o<process_end> call
M02
```

### Arc Fitting
```
IsEnableArcFit = true
FitArcAcc = 0.1 mm              ; polyline → arc tolerance
```

### Follow/Profile Hooks
```
TurnOnFollowDistance = 3 mm      ; enable follow 3mm before contour
TurnOffFollowDistance = 3 mm     ; disable follow 3mm after contour
TurnOnFollowFirstDistance = 3 mm ; first feature distance

o<profile_start> call            ; plane-in, follow OFF
o<profile_cutting> call          ; plane-out, start cutting
o<profile_follow> call           ; plane-in, follow ON
o<profile_end> call              ; plane-out, follow OFF
```

### Fly-Cut Signals
```
Start: M64 P1
End:   M65 P1
Laser ON:  M62 P0
Laser OFF: M63 P0
```

### Micro-Joint (common type)
```
Start: o<layer_end> call         ; close current layer
End:   o<layer_start> call       ; reopen next layer
```

---

## 4. CuttingHeadConfigParameter.xml — Head Collision Model

Cutting head modeled as **stacked frustum segments** (truncated cones):

### Model: BC.BM03E.1002
```
Segment 1: Top R=15mm, Bottom R=20mm, Height=30mm
Segment 2: Top R=20mm, Bottom R=25mm, Height=40mm
Segment 3: Top R=25mm, Bottom R=30mm, Height=50mm
Segment 4: Top R=30mm, Bottom R=22mm, Height=35mm
Segment 5: Top R=22mm, Bottom R=8mm,  Height=15mm (nozzle tip)
```

Used for collision simulation: system checks if any frustum segment intersects tube geometry during simulated motion.

---

## 5. ReportSettingParameter.xml — Pricing & Reports

```xml
Currency = ¥ (RMB)
PricePerMeter = 10.0             ; cutting cost per meter
PricePerPierce = 1.0             ; cost per pierce point
PricePerMaterial = 100.0         ; material cost per tube
TimeEstimation: density=7.85 g/cm³, acceleration based
Report includes: material usage %, cutting length, time, pierce count
```

---

## 6. Key Insights từ Changelog cho laser_asking

### Bugs từng gặp (valuable patterns):

1. **Island shared-edge crash** (30945→31109) — when shared cuts between adjacent contours cause empty toolpath
2. **Fly-cut empty rotation** (32790, 33423) — circle fly-cut does full empty revolution  
3. **Compensation + lead-out conflict** (31109) — compensation distorts lead-out geometry
4. **Wall thickness detection fail** (34543) — recognition gets wrong thickness
5. **4-face centering G-code gaps** (31515) — empty angle too large between centering moves
6. **Nesting memory leak** (32309) — irregular tube nesting leaks RAM
7. **Arc fitting precision** (39284) — fly-cut circle cutting point incorrect
8. **R-corner adjust not updating wall** (39284) — geometry update cascade issue
9. **Mirror + selection** (38896) — mirrored parts can't be frame-selected

### Architecture decisions (revealed by refactoring entries):

- **38263**: "重构轮廓G代码结构" — G-code contour structure was refactored (added `#<_NestingTowShapeAngleDis>` variable)
- **37917**: "重构鼠标点击功能" — mouse click/selection was refactored (separate from rendering)
- **32504**: "重构快速建模功能" — quick-model was refactored
- **31920**: "重构排样算法尾部放入功能" — nesting tail-insertion refactored

### Feature evolution pattern:
```
base → add feature → bugs found → fix → optimize → refactor → add related features
                                                              ↑
                                                     usually 3-5 versions later
```

---

## 7. So sánh Feature Completeness

| Feature Category | TubeKit | laser_asking | Gap |
|-----------------|---------|--------------|-----|
| **Import** | STEP/IGES/DXF/DWG | STEP | Need IGES/DXF |
| **Tube profiles** | 15 types | 2 (round/rect) | Need angle/channel/H |
| **Smart Draw** | ✅ Full | ❌ | Large effort |
| **Recognition** | ✅ Auto + bevel | ✅ Auto (no bevel) | Need bevel |
| **Lead-in/out** | ✅ Line/Arc/Combo | ✅ Line/Arc | ≈ Parity |
| **Compensation** | ✅ Auto + corner types | ✅ | ≈ Parity |
| **Micro-joints** | ✅ Batch + single | ✅ | ≈ Parity |
| **Fly-cutting** | ✅ Circle/Straight/Rect | ❌ | Medium effort |
| **Bridging** | ✅ | ❌ | Low-medium |
| **Island shared-edge** | ✅ | ❌ | High effort |
| **Nesting** | ✅ Full (OR-Tools) | ❌ | Medium-high |
| **Arc fitting** | ✅ G02/G03 | ❌ (G01 only) | **Priority!** |
| **G-code structure** | ✅ Subroutines | ❌ Flat | **Priority!** |
| **Simulation** | ✅ Static + Dynamic | ✅ Animation | ≈ Parity |
| **Collision detect** | ✅ (disabled) | ❌ | Future |
| **Multi-language** | ✅ 15 langs | ❌ | Future |
| **Machine control** | ❌ (separate TubeHMI) | ✅ Integrated | **Our advantage** |
| **3D cut path** | ✅ | ✅ (just added) | ≈ Parity |
| **Auto-generate** | ✅ | ✅ (just added) | ≈ Parity |
