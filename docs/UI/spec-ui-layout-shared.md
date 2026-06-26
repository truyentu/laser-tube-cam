# UI Layout — Shared Components (Chi tiết)

Mô tả chi tiết ① Menu Bar, ② Toolbar, ⑥ Timeline/Status Bar, ⑦ Log Panel.
Các components này tồn tại ở cả CAM và Machine mode.

---

## 1. Menu Bar (①)

### Structure

```
File │ Edit │ View │ Tools │ Machine │ Help
```

### File Menu

```
┌─────────────────────────────┐
│ Open STEP/IGES...   Ctrl+O  │ ← import 3D model
│ Open DXF (2D)...            │ ← import unwrapped 2D
│ Open Project...     Ctrl+P  │ ← open .ltc project file
│ ─────────────────────────── │
│ Save Project        Ctrl+S  │ ← save all state to .ltc
│ Save As...                  │
│ ─────────────────────────── │
│ Export G-code...    Ctrl+E  │ ← run PostProcessor → save .gcode/.nc
│ Export DXF (unwrap)...      │ ← export 2D unwrapped contours
│ Export Report...            │ ← production report (time, length, features)
│ ─────────────────────────── │
│ Recent Files        ►       │ ← submenu with last 10 files
│ ─────────────────────────── │
│ Exit                Alt+F4  │
└─────────────────────────────┘
```

### Edit Menu

```
┌─────────────────────────────┐
│ Undo                Ctrl+Z  │
│ Redo                Ctrl+Y  │
│ ─────────────────────────── │
│ Select All          Ctrl+A  │
│ Deselect All        Ctrl+D  │
│ Invert Selection            │
│ ─────────────────────────── │
│ Delete Feature      Del     │
│ Duplicate Feature           │
│ ─────────────────────────── │
│ Project Settings...         │ ← tube params, material, machine limits
└─────────────────────────────┘
```

### View Menu

```
┌─────────────────────────────┐
│ Fit All             F3      │
│ Reset View          F4      │
│ ─────────────────────────── │
│ Top View            1       │
│ Front View          2       │
│ Right View          3       │
│ Isometric View      4       │
│ Along Tube Axis     5       │
│ ─────────────────────────── │
│ ☑ Feature Boundaries       │
│ ☑ Toolpaths                 │
│ ☐ Travel Paths              │
│ ☑ Start Points              │
│ ☐ Direction Arrows          │
│ ☐ Sequence Numbers          │
│ ☐ Normal Vectors            │
│ ─────────────────────────── │
│ ☑ Left Panel                │ ← toggle visibility
│ ☑ Right Panel               │
│ ☑ Log Panel                 │
│ ☑ Timeline                  │
│ ─────────────────────────── │
│ Display Settings...         │ ← open full display config dialog
└─────────────────────────────┘
```

### Tools Menu

```
┌─────────────────────────────┐
│ Generate Pipeline   Ctrl+G  │ ← run all stages
│ ─────────────────────────── │
│ Measure Distance            │ ← click 2 points → show distance
│ Tube Profile Info           │ ← show perimeter, area, etc.
│ ─────────────────────────── │
│ Batch Apply Lead-in...      │ ← apply lead-in to all features
│ Batch Apply Compensation... │
│ Auto Sort                   │ ← re-run ordering stage
│ ─────────────────────────── │
│ Validate Toolpath           │ ← check self-intersection, limits
│ Estimate Cut Time           │
│ ─────────────────────────── │
│ G-code Preview...           │ ← show generated G-code in editor
│ PostProcessor Settings...   │ ← grbl dialect, M-codes mapping
└─────────────────────────────┘
```

### Machine Menu

```
┌─────────────────────────────┐
│ Connect...                  │ ← open connection dialog (LinuxCNC TCP)
│ Disconnect                  │
│ ─────────────────────────── │
│ Connection Settings...      │ ← IP, port, passwords, file transfer
│ Machine Configuration...    │ ← axes, limits, laser, chuck config
│ ─────────────────────────── │
│ Home All            Ctrl+H  │
│ Home X / Home Y / Home Z    │
│ ─────────────────────────── │
│ Set Work Zero               │ ← G10 L20 P1 X0 Y0 A0
│ Touch Off...                │ ← probe / manual offset dialog
│ ─────────────────────────── │
│ MDI Console                 │ ← send command via set mdi
│ Read INI Settings           │ ← get ini queries
│ LinuxCNC Status             │ ← version, state, joints info
└─────────────────────────────┘
```

### Help Menu

```
┌─────────────────────────────┐
│ Documentation       F1      │
│ Keyboard Shortcuts          │
│ ─────────────────────────── │
│ About laser_asking...       │
└─────────────────────────────┘
```

---

## 2. Toolbar (②) — Dual Mode

### Toolbar style: TubePro-inspired — icon (18px) + label text below. Height 56px.

### CAM Mode Toolbar

```
┌───────────────────────────────────────────────────────────────────────────────────────┐
│ [📂]  [💾]  │ [🖱]     │ [⚙]      [▶]       [📤]    │ [🔧]     [⚙]     │ [📐 CAM] │
│ Open  Save  │ Select   │ Generate Simulate  Export  │ Machine  Global  │           │
│             │ Graphic  │                            │ Config   Setting │           │
└───────────────────────────────────────────────────────────────────────────────────────┘
  File          View       Pipeline                     Settings           Mode badge
```

### Machine Mode Toolbar (LinuxCNC-adapted)

```
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│ [📂]  [💾]  │ [🖱]     │ [🏠]    [⊕]      [📍]    │ [⌨]    [📊]     │ [⚙]     [📋]    │ [🔧 MACHINE●] │
│ Open  Save  │ Select   │ Home   Set Work  Touch  │ MDI    Status   │ Machine  INI    │               │
│             │ Graphic  │ All    Zero      Off    │ Console Monitor │ Config  Settings│               │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
  File          View       Homing & Zero               Debug             Config          Mode badge
```

### Toolbar button style

| Property | Value |
|----------|-------|
| Size | 48×48px per button (icon + label area) |
| Icon size | 18-20px |
| Label | 9px, muted color, centered below icon |
| Background | Transparent (hover: bg-hover) |
| Group separator | 1px solid border-light |
| Mode badge | Right-aligned, colored border (CAM=blue, Machine=green) |
 Connect      Homing                           Debug                          Mode
```

### Toolbar icon style

- Size: 24×24px (standard) hoặc 32×32px (large mode)
- Style: Flat, monochrome with accent color on hover/active
- Tooltip: tên đầy đủ + shortcut (ví dụ: "Generate Pipeline (Ctrl+G)")
- Disabled state: grayed out 50% opacity

---

## 3. Timeline / Status Bar (⑥)

Nằm dưới viewport, full width của viewport area.

### CAM Mode — Animation Timeline

```
┌──────────────────────────────────────────────────────────────────────────┐
│ [|◄] [►/⏸] [■] [1x▼] │ ═══════════════●══════════════════ │ 0:32/1:24 │
│ prev play  stop speed  │        progress slider            │  time     │
│                        │                                    │           │
│ Feature 3/9: Oval hole │                                    │ F:2000    │
└──────────────────────────────────────────────────────────────────────────┘
```

| Element | Chức năng |
|---------|-----------|
| [⏮] | Jump to previous feature start |
| [▶/⏸] | Play/Pause animation (toggle) |
| [■] | Stop animation, reset to start |
| [1x▼] | Speed dropdown: 0.25x, 0.5x, 1x, 2x, 4x, 10x |
| Slider | Drag to scrub through animation |
| Time | Current time / Total estimated time |
| Feature info | Currently playing feature name + index |
| F:2000 | Current feedrate at playhead position |

### Machine Mode — Progress Bar

```
┌──────────────────────────────────────────────────────────────────────────┐
│ [Feed: ══●══ 100%] │ ████████████░░░░░░░░░░░░░ 47% │ ETA: 0:42        │
│  override slider   │        progress bar            │                   │
│                    │                                 │                   │
│ State: Run ●       │ Feature 2/9: Oval │ Line 342   │ 420/892mm        │
└──────────────────────────────────────────────────────────────────────────┘
```

| Element | Chức năng |
|---------|-----------|
| Feed override slider | 50%—200%, sends realtime override to grblHAL |
| Progress bar | Visual progress (by length or by line count) |
| ETA | Estimated time remaining |
| State indicator | Idle/Run/Hold/Alarm + color dot |
| Feature info | Current cutting feature |
| Line | Current G-code line number |
| Length | mm completed / total mm |

### Timeline widget class

```cpp
class TimelineWidget : public QWidget {
    // CAM mode:
    QSlider* progressSlider_;
    QPushButton* playBtn_, *stopBtn_, *prevBtn_;
    QComboBox* speedCombo_;
    QLabel* timeLabel_, *featureLabel_, *feedLabel_;

    // Machine mode:
    QSlider* feedOverrideSlider_;
    QProgressBar* progressBar_;
    QLabel* etaLabel_, *stateLabel_, *lineLabel_;
};
```

---

## 4. Log / Output Panel (⑦)

### Layout

```
┌────────────────────────────────────────────────────────────────┐
│ [Log] [Alarm] [G-code] [Console]                    [▼Collapse]│
├──────────┬─────────────────────────────────────────────────────┤
│ 14:32:01 │ ✓ Generated 9 features, total 892mm, est 01:24     │
│ 14:32:05 │ ✓ Exported: output.gcode (1247 lines)              │
│ 14:33:10 │ ● Connected to grblHAL v1.1f on COM3               │
│ 14:33:12 │ ⚠ Warning: Homing required ($H)                   │
│ 14:34:01 │ ✓ Homing complete                                  │
│ 14:34:15 │ ▶ Start cutting — 9 features, est 01:24            │
│ 14:34:47 │ ✓ Feature 1/9 complete (Straight cut)              │
│ 14:35:02 │ ✗ ALARM: Hard limit X+ triggered                   │
└──────────┴─────────────────────────────────────────────────────┘
```

### Tabs

#### [Log] — General application log

- Pipeline events (generate, export)
- Connection events
- Feature processing events
- Warnings and errors
- Color-coded by severity:
  - ✓ Green: success
  - ● Blue: info
  - ⚠ Yellow: warning
  - ✗ Red: error/alarm

#### [Alarm] — Machine alarms only (Machine Mode)

```
┌──────────┬──────────────────────────────────────────┐
│ Time     │ Alarm Info                               │
├──────────┼──────────────────────────────────────────┤
│ 14:35:02 │ ALARM:2 — Hard limit X+ triggered        │
│          │ Action: Clear alarm ($X) then re-home    │
├──────────┼──────────────────────────────────────────┤
│ 14:28:15 │ ALARM:1 — Homing required                │
│          │ Action: Run $H to home all axes          │
└──────────┴──────────────────────────────────────────┘
[Clear Alarm] [View grblHAL Error Codes]
```

#### [G-code] — Generated G-code preview

```
┌────┬────────────────────────────────────────┐
│  1 │ ; laser_asking generated G-code        │ ← syntax highlighted
│  2 │ ; Tube: Round R30 × L200              │
│  3 │ ; Features: 9, Est: 01:24             │
│  4 │ G90 G21 G94                            │
│  5 │ ; --- Feature 1: Straight cut ---      │
│  6 │ G0 X10.000 A45.200                    │
│  7 │ M3 S800                                │ ← laser on (red highlight)
│  8 │ G1 X10.000 A47.500 F2000              │
│  9 │ G1 X12.300 A49.100 F2000              │
│ .. │ ...                                    │
│1247│ M2                                     │ ← program end
└────┴────────────────────────────────────────┘
Line: 1247 │ Size: 42KB │ [Copy All] [Save As...] [Send to Machine]
```

#### [Console] — Manual command I/O (Machine Mode)

```
┌─────────────────────────────────────────────────────┐
│ > $$                                                 │ ← user typed
│ $0=10 (Step pulse time, microseconds)               │ ← grblHAL response
│ $1=25 (Step idle delay, milliseconds)               │
│ $2=0 (Step port invert, mask)                       │
│ ...                                                  │
│ > ?                                                  │
│ <Idle|MPos:0.000,0.000,0.000,0.000|FS:0,0>         │
│                                                      │
│ > G0 X10                                            │
│ ok                                                   │
├─────────────────────────────────────────────────────┤
│ [___________________________________] [Send]  [⏎]   │ ← input field
└─────────────────────────────────────────────────────┘
```

### Panel behavior

| Property | Value |
|----------|-------|
| Default height | 100px |
| Min height | 60px (collapsed header only) |
| Max height | 40% of window |
| Collapse | Click [▼] button hoặc double-click tab bar |
| Auto-show | Khi alarm xảy ra → auto expand + switch to Alarm tab |
| Max lines | 10000 (circular buffer, oldest removed) |
| Filter | Right-click → Filter: Show only errors/warnings |
| Copy | Select text → Ctrl+C, hoặc right-click → Copy line |
| Clear | Right-click → Clear log |
| Export | Right-click → Export log to file |

---

## 5. Mode Indicator

### Vị trí: góc phải toolbar hoặc status bar

```
CAM Mode:    [📐 CAM]          (blue badge)
Machine Mode:[🔧 MACHINE ●]    (green badge, ● = connected)
```

Click badge → toggle mode (nếu connected, có thể switch qua lại).

---

## 6. Notifications / Toasts

Popup nhỏ góc dưới-phải cho events không cần user action:

```
┌──────────────────────────────┐
│ ✓ G-code exported            │ ← auto-dismiss after 3s
│   output.gcode (1247 lines)  │
└──────────────────────────────┘
```

```
┌──────────────────────────────┐
│ ⚠ Connection lost            │ ← stays until dismissed
│   Reconnecting...            │
│            [Dismiss] [Retry] │
└──────────────────────────────┘
```

| Type | Auto-dismiss | Color |
|------|-------------|-------|
| Success | 3s | Green left border |
| Info | 5s | Blue left border |
| Warning | Manual | Yellow left border |
| Error | Manual | Red left border |

---

## 7. Window State Persistence

Lưu vào QSettings khi close, restore khi open:

| Setting | Key | Default |
|---------|-----|---------|
| Window size | `window/size` | 1400×900 |
| Window position | `window/pos` | Centered |
| Window maximized | `window/maximized` | false |
| Left panel width | `layout/leftWidth` | 180 |
| Right panel width | `layout/rightWidth` | 240 |
| Log panel height | `layout/logHeight` | 100 |
| Log panel collapsed | `layout/logCollapsed` | false |
| Active log tab | `layout/logTab` | "Log" |
| Last directory | `file/lastDir` | Documents |
| Recent files | `file/recent` | [] (max 10) |
| Display toggles | `display/*` | (per toggle) |
| Last mode | `mode/last` | "CAM" |
| Connection settings | `machine/*` | (port, baud, etc.) |

---

## 8. Responsive Behavior

### Minimum window size: 1024 × 680

### Breakpoints

| Window width | Layout change |
|-------------|---------------|
| > 1400px | Full layout, all panels visible |
| 1200-1400px | Right panel slightly narrower (200px) |
| 1024-1200px | Left panel auto-collapse to icons only |
| < 1024px | Not supported (show warning) |

### Panel auto-hide (optional)

- User có thể toggle panels qua View menu
- Double-click splitter → collapse panel
- F11 → fullscreen viewport (hide all panels)
