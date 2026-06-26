# UI Layout — CAM Mode (Chi tiết)

Mô tả chi tiết ③ Left Panel và ⑤ Right Panel khi ở CAM Mode.

---

## 1. Left Panel — Feature Tree (③)

### Layout

```
┌──────────────────────┐
│ ⊙ Round R30 × L200   │ ← Tube info (icon + dimensions)
│ t: 2.0mm             │
├──────────────────────┤
│ Features         [+] │ ← header + add button
│                      │
│ ▼ Holes              │ ← grouped by type
│   ☑ 1. Circle ø8    │
│   ☑ 2. Circle ø8    │
│   ☑ 3. Oval 12×6    │
│                      │
│ ▼ Slots              │
│   ☑ 4. Rect 20×10   │
│   ☑ 5. Rect 20×10   │
│                      │
│ ▼ Cutouts            │
│   ☑ 6. Cope R30     │
│   ☑ 7. Freeform     │
│                      │
│ ▼ End Cuts           │
│   ☑ 8. Straight     │
│   ☐ 9. Angled 45°   │ ← unchecked = skip
│                      │
├──────────────────────┤
│ Summary              │
│ Total: 9 features    │
│ Enabled: 8           │
│ Est. time: 01:24     │
│ Total length: 892mm  │
└──────────────────────┘
```

### Behavior

| Action | Kết quả |
|--------|---------|
| Click feature | Select → highlight trong viewport + show params ở right panel |
| Double-click | Zoom-to-fit feature trong viewport |
| Checkbox toggle | Enable/Disable feature (disabled = không generate toolpath) |
| Drag & drop | Reorder cutting sequence (manual override ordering) |
| Right-click | Context menu: Delete, Duplicate, Properties, Set as Inner/Outer |
| Multi-select (Ctrl+click) | Batch operations (apply technique cho nhiều features) |

### Grouping modes (dropdown ở header)

- **By Type** (default): Holes, Slots, Cutouts, End Cuts
- **By Cutting Order**: Flat list theo sequence ordering đã compute
- **By Priority**: EngraveMark → SmallHole → MediumFeature → LargeFeature → EndCut

### Tube Info section

```
┌──────────────────────┐
│ [icon]  Round Tube    │  ← icon thay đổi theo type (round/rect/oval)
│ Diameter: 60mm       │
│ Length: 200mm        │
│ Wall: 2.0mm          │
│ Seam: 0° (top)       │  ← seam angle setting
│ Material: Steel      │
└──────────────────────┘
```

Click vào Tube Info → mở dialog chỉnh tube parameters.

---

## 2. Right Panel — Parameters (⑤)

### Tab structure

```
┌──────────────────────────┐
│ [Cutting] [Process] [Tube] │ ← 3 tabs chính
├──────────────────────────┤
│ (tab content)            │
└──────────────────────────┘
```

---

### Tab 1: Cutting (per-feature technique)

Hiển thị params cho feature đang selected. Nếu multi-select → apply cho tất cả.

```
┌──────────────────────────┐
│ Feature: Circle ø8 (#1)  │ ← tên feature đang select
│ Type: CircularHole       │
├──────────────────────────┤
│                          │
│ ── Feedrate & Power ──   │
│ Feedrate: [2000] mm/min  │
│ Power:    [80]   %       │
│ Frequency:[1000] Hz      │
│ Gas:      [O2      ▼]   │
│ Pressure: [8]    bar     │
│                          │
│ ── Lead-in ──            │
│ Type:   [Line      ▼]   │  ← Line / Arc / None
│ Side:   [Auto      ▼]   │  ← Auto / Inner / Outer
│ Length: [3.0]    mm      │
│ Angle:  [90]     °      │  ← angle với tangent (cho line)
│                          │
│ ── Lead-out ──           │
│ Overcut: [2.0]   mm     │
│                          │
│ ── Kerf ──               │
│ Width:    [0.15]  mm    │
│ Side:     [Auto    ▼]   │  ← Auto / Left / Right / None
│                          │
│ ── Start Point ──        │
│ Mode: [Auto       ▼]    │  ← Auto / Manual (click viewport)
│ Thermal: [☑]            │
│ Min corner dist: [2.0]mm│
│                          │
│ ── Micro-joint ──        │
│ Enable: [☐]             │
│ Width:  [0.3]    mm     │
│ Count:  [2]              │
│                          │
│ ── Cooling Point ──      │
│ Enable: [☐]             │
│ Position: [corners ▼]   │  ← corners / midpoints / manual
│ Dwell:   [0.5]   s      │
│                          │
└──────────────────────────┘
```

### Tab 2: Process (global pipeline settings)

Params áp dụng cho toàn bộ pipeline, không theo feature.

```
┌──────────────────────────┐
│ ── Ordering ──           │
│ Strategy: [Axial Bins▼]  │  ← Axial Bins / Sort by Face / Y-axis
│ Optimize travel: [☑]    │
│ Thermal aware:   [☑]    │
│ Thermal min dist:[8.0]mm│
│ 2-opt improve:   [☑]    │
│                          │
│ ── Pierce ──             │
│ Dwell time: [0.3]  s    │
│ Pierce power:[100]  %   │
│ Pierce freq: [5000] Hz  │
│ Stage: [1-stage    ▼]   │  ← 1/2/3 stage
│                          │
│ ── Corner ──             │
│ Enable:     [☐]         │
│ Slow speed: [50]   %    │  ← % of feedrate tại corner
│ Slow power: [60]   %    │
│ Detect angle:[90]  °    │  ← threshold
│                          │
│ ── Slow Lead/Stop ──     │
│ Lead distance:[3.0] mm  │
│ Lead speed:   [50]  %   │  ← % of feedrate
│ Stop distance:[2.0] mm  │
│ Stop speed:   [50]  %   │
│                          │
│ ── Machine Limits ──     │
│ Max feedrate:[6000]mm/min│
│ Max rapid:  [10000]mm/min│
│ Chuck grip:  [50]  mm   │  ← dead zone
│                          │
└──────────────────────────┘
```

### Tab 3: Tube (geometry + profile)

```
┌──────────────────────────┐
│ ── Profile ──            │
│ Type: [Round       ▼]   │  ← Round / Rectangular / Oval
│                          │
│ [Round params:]          │
│ Outer diameter:[60] mm  │
│ Wall thickness:[2.0]mm  │
│                          │
│ [Rect params:]           │
│ Width:    [50]  mm      │
│ Height:   [30]  mm      │
│ Corner R: [3.0] mm     │
│ Wall:     [2.0] mm      │
│                          │
│ ── Dimensions ──         │
│ Length:   [200] mm       │
│                          │
│ ── Orientation ──        │
│ Seam angle: [0]   °     │  ← vị trí mối hàn
│ Tube axis:  X (fixed)   │
│                          │
│ ── Material ──           │
│ Material: [Steel   ▼]   │
│ Thickness category:      │
│   [Thin <3mm       ▼]   │
│                          │
│         [Apply]          │  ← re-generate nếu thay đổi
└──────────────────────────┘
```

---

## 3. Toolbar — CAM Mode (②)

```
┌─────────────────────────────────────────────────────────────────────────────┐
│ [Open][Save] │ [Generate][Simulate][Export] │ [Comp][In/Out][Lead][Start][MJ][Cool][Rev] │ [Connect] │
│   File       │      Pipeline               │           Quick Tools                      │  Machine  │
└─────────────────────────────────────────────────────────────────────────────┘
```

### Toolbar buttons chi tiết

| Group | Button | Icon | Action |
|-------|--------|------|--------|
| File | Open | 📂 | Open STEP/DXF file |
| File | Save | 💾 | Save project (.ltc) |
| Pipeline | Generate | ⚙️ | Run full pipeline (all stages) |
| Pipeline | Simulate | ▶ | Start animation playback |
| Pipeline | Export | 📤 | Export G-code file |
| Quick Tools | Comp | ⇔ | Toggle kerf compensation on selected |
| Quick Tools | In/Out | ↔ | Toggle cut inner/outer |
| Quick Tools | Lead | ↗ | Set lead-in type/params on selected |
| Quick Tools | Start | ◉ | Set/move start point on selected |
| Quick Tools | MJ | ╫ | Add micro-joint on selected |
| Quick Tools | Cool | ❄ | Add cooling point on selected |
| Quick Tools | Rev | ⇄ | Reverse cutting direction |
| Machine | Connect | 🔌 | Connect to grblHAL/LinuxCNC → switch Machine Mode |

### Quick Tools behavior

Click Quick Tool button → cursor changes to "apply" mode:
- Click trên feature trong viewport → apply technique
- Shift+click → remove technique
- Right-click hoặc Esc → exit apply mode

---

## 4. Actions / Workflow

### Generate Pipeline

```
User clicks [Generate]:
1. ToolpathStage (direction, start point, CLPoints)
2. CompensationStage (kerf offset, lead-in/out)
3. OrderingStage (priority, axial bins, NN, 2-opt)
4. Update viewport (display toolpaths)
5. Update Feature Tree (sequence numbers)
6. Update Timeline (estimated time)
7. Log: "Generated N features, total Xmm, est Y sec"
```

### Simulate (Animation)

```
User clicks [Simulate]:
- Timeline activates: play/pause/stop, speed control, progress
- Cone marker moves along toolpath
- Cone color: red (cutting), green (air move)
- Feature Tree highlights current feature
- Status: "Cutting feature 3/9 — Oval hole"
```

### Export G-code

```
User clicks [Export]:
- Dialog: choose output path
- PostProcessor runs: CLPoints → G-code
- Preview in Log panel (G-code tab)
- File saved
- Log: "Exported output.gcode (1247 lines, est 01:24)"
```

---

## 5. Keyboard Shortcuts (CAM Mode)

| Shortcut | Action |
|----------|--------|
| Ctrl+O | Open file |
| Ctrl+S | Save project |
| Ctrl+G | Generate (run pipeline) |
| Ctrl+E | Export G-code |
| Space | Play/Pause simulation |
| F3 | Fit viewport to window |
| F4 | Reset view (default angle) |
| Del | Delete selected feature |
| Ctrl+A | Select all features |
| Ctrl+Z | Undo |
| Ctrl+Y | Redo |
| 1-9 | Switch view (Top/Front/Right/Iso...) |
