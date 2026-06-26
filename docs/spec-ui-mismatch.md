# Spec: UI Mismatch — Actual vs Mock Design

## Purpose
So sánh UI hiện tại (Phase 1-8 implementation) với mock design (TubePro-inspired). Mục tiêu: fix từng mismatch để UI khớp mock.

---

## Mismatch Summary

| # | Area | Mock Design | Current Impl | Priority |
|---|------|-------------|--------------|----------|
| 1 | Menu Bar | Full menu (File/Edit/View/Tools/Machine/Help) | MISSING — chỉ có toolbar | HIGH |
| 2 | Alarm Bar | Yellow bar top, blinking text | MISSING | MEDIUM |
| 3 | Toolbar Style | Icon+Label (56px), large icons | Text-only flat buttons | HIGH |
| 4 | Mode Badge | "MACHINE ▼" badge top-right, colored | Text button "CAM Mode" | MEDIUM |
| 5 | Left Panel (Machine) | Vertical icon toolbar (32px narrow) | Features dock visible | HIGH |
| 6 | Tube Info Badge | "Round ⌀60 × L200" below toolbar | MISSING | LOW |
| 7 | Right Panel (Machine) | Shutter/Aiming/Laser + Follow/Blow/O2 + Feedrate slider% + 3×3 Jog + Focus/Step + 3×3 Actions + Start/Pause/Continue/Stop + SampleCut | Simplified GroupBox layout | HIGH |
| 8 | Status Bar (Machine) | 5 groups horizontal: Position/Speed/Laser/Schedule/CommonAxis, detailed values | Simple 4-group QGroupBox | MEDIUM |
| 9 | Viewport BG | Dark/Black background | Light gray | LOW |
| 10 | Log Panel | Colored entries with timestamp + icons (✓/⚠/✗) | Implemented ✓ | DONE |

---

## Mismatch Detail

### 1. Menu Bar (MISSING)
Mock: `File | Edit | View | Tools | Machine | Help`
- File: Open, Save, Save As, Recent Files, Export, Exit
- Edit: Undo, Redo, Preferences
- View: Display Toggles, Fit All, Reset View, Top/Front/Iso
- Tools: PostProcessor Settings
- Machine: Connect, Disconnect, Machine Config, Home All, Set Work Zero
- Help: About, Documentation

### 2. Alarm Bar (MISSING)
- Yellow background (#FFC107), full width below menu
- Text: warning messages from machine ("Z axis has to return origin")
- Blinking animation on active alarm
- Click to dismiss or auto-clear

### 3. Toolbar — Icon+Label Style
Mock: Each button = icon (32×32) + label below, total height ~56px
- File group: Open, Save
- CAM group: Select Graphic, Home All, Set Work Zero, Touch Off
- Machine group: MDI Console, Status Monitor, Machine Config, PM Settings
Current: Just text strings "Open DXF", "Generate" etc — no icons, no grouping

### 4. Mode Badge
Mock: Colored badge in toolbar area top-right, "● MACHINE ▼" (green dot)
- Click → dropdown to switch CAM ↔ Machine
- CAM = blue badge, Machine = green badge

### 5. Left Panel — Machine Mode
Mock: Very narrow vertical icon strip (32px wide), icons only:
- Cursor, Zoom, Pan, Measure, Grid, Layers, etc.
Current: Features dock stays visible (CAM mode panel shown in Machine mode)

### 6. Tube Info Badge
Mock: Rounded badge below toolbar: "● Round ⌀60 × L200"
- Shows current tube profile info at a glance
- Updates after import

### 7. Right Panel — Machine Mode (Major Rework)
Mock layout top-to-bottom:
```
┌─ Shutter ─ Aiming ─ Laser ─┐  (toggle buttons, tab-like)
├─ Follow ─ Blow ─── O2 ─────┤  (toggle buttons row)
├─ Feedrate [====●====] 100% ─┤  (slider + percentage)
├─────────────────────────────┤
│   ↺    ▲    ↻              │  (3×3 jog pad)
│   ◄  [LOW]  ►              │  (with speed toggle center)
│   ↺    ▼    ↻              │
├─ Focus: [0.000] □ Step ────┤
├─────────────────────────────┤
│  Frame   │ DryRun │ReturnZero│ (3×3 actions grid)
│  PtLOC   │  Back  │ Forward  │
│ ReturnMid│ManCenter│AutoCenter│
├─────────────────────────────┤
│ ▶ Start*  │ ‖ Pause         │ (2×2 process buttons)
│ ▷ Continue│ ■ Stop          │
├─────────────────────────────┤
│ □ SampleCut                 │
└─────────────────────────────┘
```

### 8. Status Bar — Machine Mode (Richer)
Mock: Horizontal bar below viewport, 5 distinct groups with borders:
```
┌ Current Position ┬ Real-Time Speed ┬── Laser ──┬─ Schedule ──┬ Common ┐
│ X  +0118.624 mm  │ Trace +0000 mm/s│Power 100% │Progress 9/9 │Axis    │
│ Y  +1652.345 mm  │ X     +0000 mm/s│Ratio 100% │Total 12:24  │Post-6  │
│ Z  +0000.000 mm  │ Y     +0000 mm/s│Freq 1000Hz│Done   30    │        │
│ B  +0012.566 rad │ B     +0000 r/s │Focus None │Work   30    │        │
└──────────────────┴─────────────────┴───────────┴─────────────┴────────┘
```

### 9. Viewport Background
Mock: Dark/Black (#1a1a1a or similar)
Current: Light gray (Quantity_NOC_GRAY85)
Fix: Change to dark background, white/colored wireframes stand out better

---

## Implementation Priority

### Phase A — Critical (Look & Feel)
1. Add Menu Bar
2. Restyle toolbar → icon+label
3. Rework Right Panel (Machine Mode) to match mock layout

### Phase B — Important (Functionality)
4. Add Alarm Bar widget
5. Rework MachineStatusBar to 5-group layout
6. Add Mode Badge (styled toggle)
7. Viewport dark background

### Phase C — Polish
8. Tube Info Badge
9. Left vertical icon toolbar (Machine mode)
10. Toolbar icon assets (SVG/PNG)
