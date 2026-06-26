# UI Function — Settings: Process & Technique

Settings cutting technique, pierce, corner, gas — tương ứng TubePro §4.15 (Technique Parameters).

Truy cập: Right Panel → Process tab (CAM Mode), hoặc Menu → Edit → Project Settings → Process

---

## 1. Cutting Technique (Per-Layer)

Mỗi feature có thể thuộc layer khác nhau → params riêng. Default: tất cả cùng 1 layer.

```
┌────────────────────────────────────────────────────┐
│ Cutting Technique                                   │
├────────────────────────────────────────────────────┤
│                                                    │
│ Layer: [Default    ▼] [+Add] [-Del] [Rename]      │
│ Apply to: ☑ Holes  ☑ Slots  ☑ Cutouts  ☐ EndCut │
│                                                    │
│ ── Speed & Power ──                                │
│ Feedrate:     [2000]  mm/min                      │
│ Power:        [80]    %                           │
│ Frequency:    [1000]  Hz      (PWM pulse freq)    │
│ Duty cycle:   [100]   %      (CW = 100%)         │
│                                                    │
│ ── Gas ──                                          │
│ Gas type:     [O2       ▼]  (O2 / Air / N2 / Off)│
│ Pressure:     [8.0]    bar                        │
│ Keep gas on:  [☐]  (continuous between paths)     │
│                                                    │
│ ── Slow Lead (ramp start) ──                       │
│ Enable:       [☑]                                 │
│ Distance:     [3.0]   mm                          │
│ Speed:        [50]    %  (of feedrate)            │
│ Power:        [80]    %  (of power)               │
│                                                    │
│ ── Slow Stop (ramp end) ──                         │
│ Enable:       [☑]                                 │
│ Distance:     [2.0]   mm                          │
│ Speed:        [50]    %                           │
│ Power:        [80]    %                           │
│                                                    │
│ ── Laser Off Delay ──                              │
│ Delay:        [50]    ms   (laser off → gas off)  │
│                                                    │
│ ── Realtime Power Regulation ──                    │
│ Enable:       [☐]   (use M4 dynamic mode)        │
│ Min speed for full power: [500] mm/min            │
│ (below this → power scales linearly to 0)        │
│                                                    │
│     [Apply to All Layers]  [Save]                 │
└────────────────────────────────────────────────────┘
```

| Setting | TubePro equiv | G-code impact |
|---------|---------------|---------------|
| Feedrate | Cut speed | F-word |
| Power | Peak power | S-word |
| Frequency | Pulse frequency | grblHAL laser freq (if supported) |
| Duty cycle | Duty cycle | S scaling |
| Slow Lead | Slow Lead §4.15.1 | Ramp F/S at path start |
| Slow Stop | Slow Stop §4.15.1 | Ramp F/S at path end |
| Laser off delay | Laser off delay §4.15.1 | G4 dwell after M5 |
| Power regulation | Realtime power §4.15.1 | M4 mode vs M3 |

---

## 2. Pierce Settings

```
┌────────────────────────────────────────────────────┐
│ Pierce Technique                                    │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Pierce Mode ──                                  │
│ Stages: [1-Stage    ▼]  (1 / 2 / 3 stage)        │
│ Method: [Standard   ▼]  (Standard / Flash / Incr.)│
│                                                    │
│ ── Stage 1 (always) ──                             │
│ Height:    [5.0]   mm   (Z above surface)         │
│ Power:     [100]   %                              │
│ Frequency: [5000]  Hz                             │
│ Duty:      [100]   %                              │
│ Dwell:     [300]   ms   (time at this height)     │
│ Gas:       [O2     ▼]                             │
│ Pressure:  [10.0]  bar                            │
│                                                    │
│ ── Stage 2 (if 2/3-stage) ──                      │
│ Height:    [3.0]   mm                             │
│ Power:     [90]    %                              │
│ Frequency: [3000]  Hz                             │
│ Duty:      [80]    %                              │
│ Dwell:     [200]   ms                             │
│                                                    │
│ ── Stage 3 (if 3-stage) ──                        │
│ Height:    [1.5]   mm                             │
│ Power:     [80]    %                              │
│ Frequency: [1000]  Hz                             │
│ Duty:      [60]    %                              │
│ Dwell:     [150]   ms                             │
│                                                    │
│ ── After Pierce ──                                 │
│ Drop to cutting height: [1.0] mm                  │
│ Stabilize delay:        [50]  ms                  │
│ LaserOff blow:          [100] ms (gas after pierce)│
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

| Setting | TubePro equiv | Mô tả |
|---------|---------------|--------|
| Stages | Pierce §4.15.2 (1/2/3) | Số giai đoạn xuyên |
| Method | Segment/Flash/Incremental | Cách xuyên |
| Height per stage | Nozzle height | Z position |
| Dwell | Dwell time | Thời gian ở mỗi stage |
| LaserOff blow | LaserOff Blow §4.15.2 | Gas thổi sau pierce |

### Pierce Method mô tả

| Method | Behavior | Use case |
|--------|----------|----------|
| Standard | Power ON → dwell → drop | Thin/medium material |
| Flash | Rapid power/freq cycling | Thick, fast pierce |
| Incremental | Slow descent while lasing | Very thick, controlled |

---

## 3. Corner Technique

```
┌────────────────────────────────────────────────────┐
│ Corner Technique                                    │
├────────────────────────────────────────────────────┤
│                                                    │
│ Enable corner processing: [☑]                     │
│                                                    │
│ ── Detection ──                                    │
│ Corner threshold: [120]  °                         │
│   (angle < threshold → is a corner)               │
│ Define by curvature: [1.146] °/mm                 │
│   (TubePro: B-axis rotation per 1mm X travel)    │
│                                                    │
│ ── Speed Reduction ──                              │
│ Corner speed:   [50]   %  (of feedrate)           │
│ Ramp distance:  [1.0]  mm (transition zone)       │
│                                                    │
│ ── Power Reduction ──                              │
│ Corner power:   [60]   %  (of power)              │
│ Corner frequency:[5000] Hz                         │
│ Corner duty:    [80]   %                           │
│                                                    │
│ ── Gas ──                                          │
│ Corner pressure: [5.0]  bar                       │
│   (lower pressure at corner to avoid burn)        │
│                                                    │
│ ── B-axis Limit ──                                 │
│ Limit B-axis speed at corner: [☑]                │
│ Max B speed: [3600] °/min                         │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

| Setting | TubePro equiv §4.15.3 | Mô tả |
|---------|------------------------|--------|
| Threshold | Define corner (°/mm) | Khi nào coi là corner |
| Corner speed | Limit B-axis speed | Giảm tốc |
| Corner power | Peak power | Giảm power tránh cháy |
| Corner pressure | Corner pressure (5 bar) | Gas thấp hơn |
| Ramp distance | — | Vùng transition vào/ra corner |

---

## 4. Lead-in/out Global Defaults

```
┌────────────────────────────────────────────────────┐
│ Lead-in/out Defaults                                │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Lead-in ──                                      │
│ Default type: [Line      ▼]  (Line / Arc / None)  │
│ Default side: [Auto      ▼]  (Auto / Inner / Outer)│
│ Length:       [3.0]      mm                        │
│ Angle:        [90]       °  (with tangent)        │
│ Arc radius:   [3.0]     mm  (for Arc type)        │
│ Lead-in feed: [50]       %  (of cutting feed)     │
│                                                    │
│ ── Lead-out ──                                     │
│ Default type: [Overcut   ▼]  (Overcut / Line / None)│
│ Overcut dist: [2.0]     mm                        │
│                                                    │
│ ── Auto-apply ──                                   │
│ Auto-apply on import: [☑]                         │
│ Apply to: ☑Holes ☑Slots ☑Cutouts ☐EndCuts ☐Engrave│
│                                                    │
│ ── Position Preference ──                          │
│ Preferred position: [Long edge  ▼]               │
│   (Long edge / Near-end / Far-end / Auto)         │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

---

## 5. Gas Control

```
┌────────────────────────────────────────────────────┐
│ Gas Control                                         │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Gas Types Available ──                          │
│ Gas 1: [O2  ] M-code ON: [M7 ]  Pressure: DA/manual│
│ Gas 2: [Air ] M-code ON: [M8 ]                    │
│ Gas 3: [N2  ] M-code ON: [M10]  (custom)          │
│ Gas OFF: [M9]                                     │
│                                                    │
│ ── Timing ──                                       │
│ Gas ON delay:     [200]  ms  (stabilize pressure) │
│ Gas switch delay: [500]  ms  (purge old gas)      │
│ Gas OFF delay:    [100]  ms  (blow after cut end) │
│                                                    │
│ ── Early Gas ──                                    │
│ Enable early gas ON: [☑]                          │
│   (start gas during travel, save time per path)   │
│ Early gas distance:  [10]  mm before pierce       │
│                                                    │
│ ── Cooling Point Gas ──                            │
│ Cooling gas:     [Same as cutting ▼]             │
│   (Same / Air / N2)                               │
│ Cooling dwell:   [500]   ms                       │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

| Setting | TubePro equiv §4.14.1 | Mô tả |
|---------|------------------------|--------|
| Gas ON delay | GasOn delay | Ổn áp trước khi cắt |
| Gas switch delay | GasSwitch Delay | Purge khi đổi gas |
| Gas OFF delay | GasOff Delay | Giữ gas sau khi tắt laser |
| Early gas | Early GasOn | Bật gas sớm trong travel → tối ưu cycle |
| Cooling dwell | Cooling point Delay | Thời gian thổi nguội |

---

## 6. Kerf Compensation Defaults

```
┌────────────────────────────────────────────────────┐
│ Kerf Compensation                                   │
├────────────────────────────────────────────────────┤
│                                                    │
│ Default kerf width: [0.15]  mm                    │
│ Auto direction:     [☑]                           │
│   (holes=shrink, endcuts=expand)                  │
│ Default side:       [Left   ▼]  (Left/Right/None) │
│                                                    │
│ ── Extended Style ──                               │
│ Intersect hole compensation: [Outer contour ▼]   │
│   (Outer / Inner / Maximum outline / Minimum)    │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

---

## 7. Start Point Defaults

```
┌────────────────────────────────────────────────────┐
│ Start Point Selection                               │
├────────────────────────────────────────────────────┤
│                                                    │
│ Mode:              [Auto       ▼]                 │
│ Thermal aware:     [☑]                            │
│ Thermal min dist:  [8.0]    mm                    │
│ Min corner dist:   [2.0]    mm  (hard constraint) │
│ Seam avoidance:    [☑]                            │
│ Flat face prefer:  [☑]   (for rect tube)         │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

---

## 8. Micro-joint Defaults

```
┌────────────────────────────────────────────────────┐
│ Micro-joint                                         │
├────────────────────────────────────────────────────┤
│                                                    │
│ Default width:   [0.3]   mm                       │
│ Default count:   [2]     per feature              │
│ Placement:       [Auto   ▼]                       │
│ Avoid corners:   [☑]                              │
│ Avoid seam:      [☑]                              │
│ Min from start:  [5.0]   mm                       │
│ Traverse speed:  [4000]  mm/min (over joint)      │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

---

## 9. Ordering Defaults

```
┌────────────────────────────────────────────────────┐
│ Ordering / Sort                                     │
├────────────────────────────────────────────────────┤
│                                                    │
│ Strategy:         [Axial Bins ▼]                  │
│   (Axial Bins / Sort by Face / Y-axis only)       │
│ Optimize travel:  [☑]  (NN + 2-opt)              │
│ Thermal aware:    [☑]                             │
│ Thermal min dist: [8.0]  mm                       │
│ Thermal weight:   [50]                            │
│ Travel weight:    [100]                           │
│ Axial group threshold: [20] mm                    │
│ Clamp zone defer: [☑]  (cut near chuck last)     │
│ Small hole threshold: [5.0] mm                    │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```
