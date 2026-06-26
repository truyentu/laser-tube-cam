# UI Function — Export & PostProcessor

Mô tả chi tiết chức năng Export G-code: PostProcessor converts CLPoints → G-code cho grblHAL/LinuxCNC.

Tham khảo: TubesT §2.8 (Export File — .zx format), TubePro cutting techniques (pierce, corner, slow lead/stop)

---

## 1. Overview

```
Pipeline output (CLPoints per feature, ordered)
      │
      ▼
┌─────────────────────────────────────────────────────┐
│ PostProcessor                                        │
│                                                      │
│ Input:  Ordered ToolpathSet (CLPoints)               │
│         ProcessParams (feedrate, power, pierce, etc) │
│         MachineConfig (axes, limits, G-code dialect) │
│                                                      │
│ Output: G-code file (.gcode / .nc)                  │
│         Compatible with grblHAL or LinuxCNC          │
└─────────────────────────────────────────────────────┘
      │
      ▼
File saved → ready to send to machine
```

---

## 2. Export Workflow

### User triggers Export

```
User: File → Export G-code... (Ctrl+E)
  HOẶC: Toolbar [Export] button
  │
  ▼
┌────────────────────────────────────────────────────┐
│ Export G-code                                       │
├────────────────────────────────────────────────────┤
│                                                    │
│ Output: [________________________] [Browse...]     │
│         Default: <project_name>.gcode             │
│                                                    │
│ ── Controller ──                                   │
│ Target:   [grblHAL     ▼]  (grblHAL / LinuxCNC)  │
│ Dialect:  [Standard    ▼]  (Standard / Custom)    │
│                                                    │
│ ── Axes Mapping ──                                 │
│ Axial (X):    → G-code X                         │
│ Rotary (B):   → G-code A  (grblHAL A-axis)      │
│ Height (Z):   → G-code Z                         │
│ Feed (Y):     → G-code Y  (chuck feed axis)     │
│                                                    │
│ ── Options ──                                      │
│ ☑ Include comments (feature names, timestamps)    │
│ ☑ Include line numbers (N0010, N0020...)          │
│ ☐ Include tool change (M6)                        │
│ ☑ Include program end (M2)                        │
│ ☐ Separate file per feature                       │
│                                                    │
│ ── Preview ──                                      │
│ Lines: ~1247 │ Est. size: 42KB │ Time: 01:24     │
│                                                    │
│           [Export]  [Preview...]  [Cancel]         │
└────────────────────────────────────────────────────┘
```

### Nếu chưa Generate

```
"Toolpaths not generated. Generate now?"
[Generate & Export]  [Cancel]
```

---

## 3. G-code Structure

### File layout

```gcode
; ============================================
; laser_asking - Tube Cutting G-code
; Generated: 2025-06-24 14:32:05
; ============================================
; Tube: Round ø60 × L200, wall 2.0mm
; Features: 9, Total length: 892mm
; Estimated time: 01:24
; Controller: grblHAL
; ============================================

; --- Initialization ---
G90 G21 G94          ; absolute, metric, feed/min
M5                   ; laser OFF
G0 X0 A0 Z0         ; home position

; --- Feature 1/9: CircularHole ø8 ---
; Priority: SmallHole, Length: 25.1mm, Time: 0.75s
G0 X50.000 A88.500                ; rapid to pierce position
<pierce sequence>
<slow lead>
<cut path>
<slow stop>
M5                                ; laser OFF

; --- Feature 2/9: CircularHole ø8 ---
G0 X50.000 A268.500              ; rapid to next feature
...

; --- Feature 9/9: StraightEndCut ---
...
M5                                ; laser OFF
G0 X0 A0                         ; return to start
M2                                ; program end
```

---

## 4. PostProcessor Logic — Per CLPoint

### CLPoint → G-code mapping

| CLPoint.pointType | G-code output |
|-------------------|---------------|
| Rapid | `G0 X___ A___` (no laser) |
| Pierce | Pierce sequence (see §5) |
| LeadIn | `G1 X___ A___ F___ M3 S___` (slow feed) |
| Cut | `G1 X___ A___ F___` (normal cutting) |
| LeadOut | `G1 X___ A___ F___` (normal, then M5) |
| Engrave | `G1 X___ A___ F___ S___` (lower power) |

### Coordinate formatting

```
X: 3 decimal places (0.001mm precision) → X50.123
A: 3 decimal places (0.001° precision) → A135.456
F: integer (mm/min) → F2000
S: integer (power 0-1000 scale for grblHAL) → S800
```

### Power mapping

```
User sets: Power = 80%
grblHAL S-value: S = power% × 10 = 800 (S0-S1000 range)
LinuxCNC: configurable (S0-S100 or S0-S1000 or analog voltage)
```

---

## 5. Pierce Sequence

### 1-Stage Pierce (default)

```gcode
; Pierce at current position
G0 Z5.000                  ; lift to pierce height
M3 S1000                   ; laser ON, full power
G4 P0.3                    ; dwell 0.3s (burn through)
G0 Z1.000                  ; drop to cutting height
; → continue with lead-in at slow speed
```

### 2-Stage Pierce (thick material)

```gcode
; Stage 1: pre-pierce (high power, defocused)
G0 Z8.000                  ; high position
M3 S1000                   ; full power
G4 P0.5                    ; dwell stage 1
; Stage 2: through-pierce (normal power, focused)
G0 Z5.000                  ; pierce height
S800                       ; reduce power
G4 P0.3                    ; dwell stage 2
G0 Z1.000                  ; cutting height
```

### 3-Stage Pierce (very thick, >6mm)

```gcode
; Stage 1: surface melting
G0 Z10.000
M3 S1000 F5000             ; high power, pulsed
G4 P0.8
; Stage 2: deepening
G0 Z6.000
S900
G4 P0.5
; Stage 3: breakthrough
G0 Z3.000
S800
G4 P0.3
; Drop to cut height
G0 Z1.000
```

### Pierce parameters (from ProcessParams)

```
┌──────────────────────────┐
│ ── Pierce ──             │
│ Stages:     [1     ▼]   │  ← 1 / 2 / 3
│ Dwell S1:   [0.3]  s    │
│ Dwell S2:   [0.5]  s    │  (disabled if 1-stage)
│ Dwell S3:   [0.8]  s    │  (disabled if 1/2-stage)
│ Pierce height:[5.0] mm  │
│ Power S1:   [100]  %    │
│ Power S2:   [90]   %    │
│ Power S3:   [80]   %    │
│ Gas:        [O2    ▼]   │
└──────────────────────────┘
```

---

## 6. Slow Lead / Slow Stop (Ramp)

### Slow Lead (đầu mỗi contour)

Sau pierce, feedrate tăng dần từ 50% → 100% trong khoảng distance đầu:

```gcode
; Slow lead: 3mm at 50% speed
G1 X50.100 A89.200 F1000 S800    ; 50% feed
G1 X50.200 A89.500 F1200         ; 60% feed
G1 X50.300 A89.800 F1500         ; 75% feed
G1 X50.500 A90.100 F1800         ; 90% feed
G1 X50.700 A90.500 F2000         ; full speed → continue
```

### Slow Stop (cuối mỗi contour)

Feedrate giảm dần 100% → 50% trong khoảng distance cuối:

```gcode
; Slow stop: 2mm before end
G1 X50.700 A90.500 F2000         ; full speed
G1 X50.800 A90.300 F1800         ; 90% feed
G1 X50.900 A90.100 F1500         ; 75% feed
G1 X50.950 A90.000 F1000         ; 50% feed → end
M5                                ; laser OFF
```

### Ramp implementation

```
Slow lead:
  distance = params.slowLead.distance (default 3mm)
  startFeed = feedrate × params.slowLead.speedPercent / 100 (default 50%)
  Interpolate linearly from startFeed → feedrate over distance
  Subdivide into N points (N = ceil(distance / 0.5mm))

Slow stop:
  distance = params.slowStop.distance (default 2mm)  
  endFeed = feedrate × params.slowStop.speedPercent / 100
  Interpolate from feedrate → endFeed over last distance
```

---

## 7. Corner Processing

### Detection

```
Tại mỗi CLPoint, kiểm tra góc giữa 2 segments liền kề:
  angle = acos(dot(segment_in, segment_out))
  Nếu angle < params.corner.threshold (default 120°) → corner detected
```

### G-code output tại corner

```gcode
; Corner detected: reduce speed + power
G1 X80.000 A90.000 F2000 S800    ; approaching corner
G1 X80.100 A90.500 F1000 S480    ; corner: 50% speed, 60% power
G1 X80.200 A91.000 F1000 S480    ; still in corner zone
G1 X80.400 A91.500 F2000 S800    ; exit corner: restore
```

### Corner parameters

```
┌──────────────────────────┐
│ ── Corner ──             │
│ Enable:       [☑]       │
│ Detect angle: [120] °    │  ← angles sharper than this
│ Slow speed:   [50]  %   │  ← % of feedrate at corner
│ Slow power:   [60]  %   │  ← % of power at corner
│ Distance:     [1.0] mm  │  ← ramp distance in/out of corner
└──────────────────────────┘
```

---

## 8. Micro-joint in G-code

```gcode
; Approaching micro-joint
G1 X50.200 A120.500 F2000 S800   ; cutting
; --- Micro-joint start ---
M5                                ; laser OFF
G1 X50.500 A121.000 F4000        ; traverse through joint (fast, no laser)
; --- Micro-joint end ---
M3 S800                           ; laser ON
G4 P0.1                           ; brief stabilize
G1 X50.800 A121.500 F2000        ; continue cutting
```

---

## 9. Cooling Point in G-code

```gcode
; Approaching cooling point (at corner)
G1 X80.000 A90.000 F2000 S800    ; cutting
; --- Cooling point ---
M5                                ; laser OFF (gas still on via M7/M8)
G4 P0.5                           ; dwell 0.5s — gas cools material
M3 S800                           ; laser ON
G1 X80.100 A90.500 F2000         ; continue cutting
```

---

## 10. Gas Control (M-codes)

### grblHAL M-code mapping

| Function | M-code | Mô tả |
|----------|--------|--------|
| Laser ON | M3 S___ | Spindle CW = laser, S = power |
| Laser OFF | M5 | Spindle stop |
| Coolant 1 (O2) | M7 | Mist coolant = assist gas O2 |
| Coolant 2 (Air) | M8 | Flood coolant = air |
| Coolant OFF | M9 | Gas off |
| Laser mode | M4 S___ | Dynamic power (power scales with speed) |

### Gas switching in G-code

```gcode
; Feature 1: O2 cutting
M7                          ; O2 gas ON
M3 S800                     ; laser ON
G1 ...                      ; cutting
M5                          ; laser OFF
M9                          ; gas OFF

; Feature 5: Air cutting (thin material)
M8                          ; Air ON
M3 S600                     ; laser ON, lower power
G1 ...
M5
M9
```

### Dynamic power mode (M4)

```gcode
; With M4: power auto-scales with actual speed
; At corners where speed drops, power drops proportionally
; Prevents over-burn at corners without explicit corner logic
M4 S800                     ; dynamic laser mode
G1 X... F2000               ; full speed = S800
; At corner, machine slows to F1000 → laser auto-reduces to ~S400
```

---

## 11. Axis Mapping

### grblHAL (4-axis)

```
Physical    →  G-code axis  →  grblHAL config
─────────────────────────────────────────────
Axial (X)   →  X            →  $100 (steps/mm)
Feed (Y)    →  Y            →  $101 (steps/mm, chuck feed)
Height (Z)  →  Z            →  $102 (steps/mm, cutting head)
Rotary (B)  →  A            →  $103 (steps/degree)
```

### LinuxCNC (4+ axis)

```
Physical    →  INI axis     →  HAL pin
─────────────────────────────────────────────
Axial (X)   →  [AXIS_X]    →  joint.0
Feed (Y)    →  [AXIS_Y]    →  joint.1
Height (Z)  →  [AXIS_Z]    →  joint.2
Rotary (B)  →  [AXIS_A]    →  joint.3  (hoặc [AXIS_B])
```

### Coordinate output

```gcode
; grblHAL: X=axial, A=rotary (degrees, continuous)
G0 X50.000 A135.000         ; move to position

; A-axis continuous (không wrap 0-360):
G1 A350.000 F2000           ; approaching 360°
G1 A370.000 F2000           ; continues past 360° (= 10°), NO reset
G1 A380.000 F2000           ; continuous rotation
; grblHAL handles unwrap internally
```

---

## 12. PostProcessor Settings

### Dialog: Tools → PostProcessor Settings...

```
┌────────────────────────────────────────────────────┐
│ PostProcessor Configuration                         │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── G-code Format ──                                │
│ Controller:  [grblHAL    ▼]                       │
│ Line ending: [LF (Unix)  ▼]  (LF / CRLF / CR)   │
│ Decimals:    [3]                                  │
│ Line numbers:[☑] Step: [10]                       │
│                                                    │
│ ── Axis Letters ──                                 │
│ Axial:   [X]  Rotary: [A]  Height: [Z]  Feed: [Y]│
│                                                    │
│ ── Laser Control ──                                │
│ Laser ON:    [M3 ▼]  (M3 / M4 / Custom)         │
│ Laser OFF:   [M5 ▼]                              │
│ Power range: [0] to [1000]  (S-value range)      │
│ Dynamic mode:[☐] (use M4 for auto power scaling) │
│                                                    │
│ ── Gas Control ──                                  │
│ Gas 1 (O2):  [M7 ▼]                              │
│ Gas 2 (Air): [M8 ▼]                              │
│ Gas OFF:     [M9 ▼]                              │
│                                                    │
│ ── Z-axis Behavior ──                              │
│ Cutting height:  [1.0] mm                         │
│ Pierce height:   [5.0] mm                         │
│ Rapid height:    [10.0] mm                        │
│ Frog-jump:       [☑] (optimize Z lift per travel) │
│                                                    │
│ ── Program Structure ──                            │
│ Header:  [☑] Include tube info comment           │
│ Footer:  [☑] Return to origin after finish       │
│ End:     [M2 ▼] (M2 / M30 / %)                  │
│                                                    │
│               [Save]  [Reset Defaults]  [Cancel]  │
└────────────────────────────────────────────────────┘
```

---

## 13. G-code Preview Tab

### Trong Log Panel → [G-code] tab

```
Sau Export, G-code hiện trong preview tab:
- Syntax highlighted (G0=blue, G1=green, M-codes=red, comments=gray)
- Line numbers
- Click line → viewport highlights corresponding segment
- Search: Ctrl+F trong G-code text
```

### Quick stats bar

```
Lines: 1247 │ Size: 42KB │ Rapids: 8 │ Pierces: 8 │ Cooling: 12 │ MJ: 6
```

---

## 14. Export Formats

| Format | Extension | Target |
|--------|-----------|--------|
| G-code (grblHAL) | .gcode, .gc, .nc | grblHAL controller |
| G-code (LinuxCNC) | .ngc | LinuxCNC |
| DXF (2D unwrap) | .dxf | Import vào phần mềm khác |
| CSV (points) | .csv | Debug / external analysis |
| Report | .txt, .pdf | Production report |

### Production Report

```
┌──────────────────────────────────────────────────┐
│ Cutting Report                                    │
│ Date: 2025-06-24                                 │
│ File: model.step                                 │
│ Tube: Round ø60 × L200, Steel 2.0mm             │
│                                                  │
│ Features: 9                                      │
│ Total cut length: 756mm                          │
│ Total travel: 136mm                              │
│ Estimated time: 01:24                            │
│ Pierce count: 8                                  │
│ Gas usage: O2 ~85s, Air ~12s                    │
│                                                  │
│ Feature breakdown:                               │
│ #  Type          Size    Length  Time            │
│ 1  CircularHole  ø8      25mm   0:45            │
│ 2  CircularHole  ø8      25mm   0:45            │
│ ...                                              │
└──────────────────────────────────────────────────┘
```
