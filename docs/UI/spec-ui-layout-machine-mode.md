# UI Layout — Machine Mode (Chi tiết)

Mô tả chi tiết ③ Left Panel, ⑤ Right Panel, và ⑥ Status Bar khi ở Machine Mode.
Machine Mode active khi app connect thành công đến LinuxCNC via linuxcncrsh.

---

## 1. Left Panel — Vertical Icon Toolbar (③)

Machine Mode: Left panel thu hẹp thành toolbar dọc (32px), giống TubePro.

### Layout

```
┌──┐
│🖱│ Select
│✋│ Drag
│🔄│ 3D View
│🔍│ Zoom
│──│ ─────
│⇔│ Compensation
│↔│ In/Out
│↗│ Lead-in
│◉│ Start Point
│╫│ Micro-joint
│⇄│ Reverse
│❄│ Cooling
│──│ ─────
│📏│ Measure
│↕│ Nudge
│✖│ Clear
│──│ ─────
│👁│ Display
│📐│ View
│──│ ─────
│⚙│ Settings
│🔗│ Connect info
└──┘
```

### Behavior

| Property | Value |
|----------|-------|
| Width | Fixed 32px |
| Background | Panel gray (var(--bg-panel)) |
| Icons | 26×26px buttons, tooltip on hover |
| Separator | Thin horizontal line giữa groups |
| Purpose | Quick access CAM tools vẫn dùng được khi ở Machine Mode |

### So sánh với CAM Mode left panel

| CAM Mode | Machine Mode |
|----------|-------------|
| Feature Tree (180px) | Vertical icons (32px) |
| Tube info, feature list, summary | Tools only — status moved to ⑥ |

---

## 2. Right Panel — TubePro-style Control (⑤)

### Full Layout (top to bottom)

```
┌────────────────────────────────┐
│  [Shutter] [Aiming]  [Laser]  │ ← manual laser control
│  ───────── ─────────  ──────  │   (indicator bars below each)
│  [Follow]  [Blow]     [O2]   │ ← gas/height control
│  ───────── ─────────  ──────  │
├────────────────────────────────┤
│ Feedrate ═══════●═══════ 100% │ ← override slider
├────────────────────────────────┤
│                                │
│     [↻]    [▲]    [↻]        │ ← rotation + Y+
│     [◄] [LOW/HIGH] [►]       │ ← X- / speed / X+
│     [↻]    [▼]    [↻]        │ ← rotation + Y-
│                                │
│  Focus: [0.000]        ☐ Step │
│                                │
├────────────────────────────────┤
│ [Frame]  [DryRun*] [Return   ]│
│                     [Zero    ]│
│ [Pt LOC] [◄◄Back ] [Forward►]│
│ [Return] [Manual ] [Auto    ]│
│ [Mid   ] [Center ] [Center  ]│
├────────────────────────────────┤
│ [▶ Start*]     [⏸ Pause  ]   │
│ [▷ Continue]   [■ Stop   ]   │
│ ☐ SampleCut                   │
└────────────────────────────────┘
```

### Section 1: Laser & Gas Manual Control

```
┌──────────┬──────────┬──────────┐
│ Shutter  │ Aiming   │ Laser    │ ← 3 buttons
│ ────     │ ────     │ ────     │ ← indicator bars (on/off)
├──────────┼──────────┼──────────┤
│ Follow   │ Blow     │ O2       │ ← 3 buttons
│ ────     │ ────     │ ────     │ ← indicator bars
└──────────┴──────────┴──────────┘
```

| Button | LinuxCNC command | Mô tả |
|--------|-----------------|--------|
| Shutter | — (hardware interlock) | Manual shutter control |
| Aiming | `set mdi M3 S1` (pilot laser) | Red dot pointer for alignment |
| Laser | `set mdi M3 S{power}` | Single pulse / burst |
| Follow | Height controller on/off | Z-axis follow mode |
| Blow | `set mist on/off` | Gas blow without laser |
| O2 | `set flood on/off` | Assist gas select |

### Section 2: Feedrate Override

```
Feedrate ══════════●══════════ 100%
```

- Slider: 50% — 200%
- LinuxCNC: `set feed_override {percent}`
- Label shows current value, updates realtime

### Section 3: Jog Pad

```
     [↻]   [▲]   [↻]
     [◄] [LOW/HI] [►]
     [↻]   [▼]   [↻]

Focus: [0.000]     ☐ Step
```

| Element | Mô tả |
|---------|--------|
| ▲▼◄► | X/Y jog (linear axes) |
| ↻ (corners) | B-axis rotation (CW/CCW) |
| LOW/HIGH (center) | Speed toggle — green border on active |
| Focus | Z-axis fine position |
| Step checkbox | Checked = incremental jog, unchecked = continuous |

**Jog commands:**
- Step mode: `set jog_incr <axis> <speed> <distance>`
- Continuous: `set jog <axis> <speed>` → release → `set jog_stop <axis>`

### Section 4: Actions Grid (3×3)

```
┌──────────┬──────────┬──────────┐
│  Frame   │ DryRun*  │ Return   │
│          │          │ Zero     │
├──────────┼──────────┼──────────┤
│ Pt LOC   │ ◄◄ Back  │ Forward► │
├──────────┼──────────┼──────────┤
│ Return   │ Manual   │ Auto     │
│ Mid      │ Center   │ Center   │
└──────────┴──────────┴──────────┘
```

| Button | LinuxCNC command | Mô tả |
|--------|-----------------|--------|
| Frame | MDI: trace bounding box G0 | Verify alignment (no laser) |
| DryRun* | `set run` with M3/M4 stripped | Full path, no laser |
| Return Zero | `set mdi G53 G0 X0 Y0 Z0 A0` | Go to machine origin |
| Pt LOC | MDI: go to saved breakpoint | Return to pause position |
| Back | `set step` (reverse planned) | Step backward |
| Forward | `set step` | Step forward one line |
| Return Mid | MDI: go to tube center | Mid-position |
| Manual Center | Dialog: enter offset | User inputs deviation |
| Auto Center | Probe routine | Automatic measurement |

### Section 5: Start/Pause/Continue/Stop (2×2)

```
┌──────────────┬──────────────┐
│  ▶ Start*    │  ⏸ Pause     │
├──────────────┼──────────────┤
│  ▷ Continue  │  ■ Stop      │
└──────────────┴──────────────┘
☐ SampleCut
```

| Button | LinuxCNC command | Style |
|--------|-----------------|-------|
| Start* | `set mode auto` → `set open` → `set run` | Green text |
| Pause | `set pause` | Normal |
| Continue | `set resume` | Normal |
| Stop | `set abort` | Red text |

---

## 3. Status Bar — Horizontal (⑥, Machine Mode only)

Thay thế Timeline khi ở Machine Mode. Nằm dưới viewport, full width.
Giống TubePro bottom status bar.

### Layout

```
┌────────────┬────────────────┬──────────────┬───────────────┬────────────────┐
│ Current    │ Real-Time      │ Laser        │ Schedule      │ Common Axis    │
│ Position   │ Speed          │              │               │ Pos1-6         │
├────────────┼────────────────┼──────────────┼───────────────┤                │
│ X +0118.624│ Trace +0000.00 │ Power  100.0%│ Progress 0/0  │                │
│ Y +1652.345│ X     +0000.00 │ Ratio  100.0%│ Total 0:12:24 │                │
│ Z +0000.000│ Y     +0000.00 │ Freq   1000Hz│ Done      30  │                │
│ B +0012.566│ B     +0000.00 │ Focus  None  │ Work Time  30 │                │
└────────────┴────────────────┴──────────────┴───────────────┴────────────────┘
```

### Data source (LinuxCNC polling)

| Column | GET commands | Update rate |
|--------|------------|-------------|
| Position | `get abs_act_pos` | 10 Hz |
| Speed | computed from position delta / dt | 10 Hz |
| Laser | `get spindle` + INI spindle config | 10 Hz |
| Schedule | `get program_line` + `get program_status` | 5 Hz |

### Height

- Fixed ~90px (4 rows of data + header)
- Font: monospace (Consolas) for alignment
- Background: light gray (var(--status-bar-bg))
- Borders between groups

---

## 4. Toolbar — Machine Mode (②)

### Layout (icon + label below, TubePro-style)

```
┌──────────────────────────────────────────────────────────────────────────────────────────────┐
│ [📂]   [💾]  │ [🖱]      │ [🏠]   [⊕]      [📍]     │ [⌨]    [📊]     │ [⚙]      [📋]    │ [🔧 MACHINE ●] │
│ Open   Save  │ Select    │ Home   Set Work  Touch   │ MDI    Status   │ Machine  INI     │               │
│              │ Graphic   │ All    Zero      Off     │ Console Monitor │ Config   Settings│               │
└──────────────────────────────────────────────────────────────────────────────────────────────┘
```

| Button | Mô tả | LinuxCNC |
|--------|--------|----------|
| Open | Load G-code file | UI action |
| Save | Save project | UI action |
| Select Graphic | Chọn features viewport | UI action |
| Home All | Home tất cả joints | `set home -1` |
| Set Work Zero | Set G54 tại current pos | `set mdi G10 L20 P1 X0 Y0 A0` |
| Touch Off | Probe / manual offset | Probe routine |
| MDI Console | Gửi G-code trực tiếp | `set mdi <cmd>` |
| Status Monitor | Chi tiết LinuxCNC state | `get` commands display |
| Machine Config | Connection settings | Settings dialog |
| INI Settings | Đọc LinuxCNC INI | `get ini` commands |

---

## 5. Alarm Bar (⓪)

```
┌─────────────────────────────────────────────────────────────────┐
│          Warning: Z axis has to return origin                    │  ← yellow, blinking
└─────────────────────────────────────────────────────────────────┘
```

- Vị trí: trên cùng, trên Menu Bar
- Background: #e6c619 (yellow), blinking animation
- Chỉ hiện khi Machine Mode + alarm/warning active
- Text: centered, bold, dark color
- Source: `get error` polling → nếu != "OK" → show alarm bar

---

## 6. Keyboard Shortcuts (Machine Mode)

| Shortcut | Action |
|----------|--------|
| F1 | Start |
| F2 | Pause/Resume toggle |
| Esc | Stop (with confirm) |
| Ctrl+H | Home all |
| Arrows | Jog X/Y |
| PgUp/PgDn | Jog Z |
| [ ] | Jog B |
| Ctrl+0 | Go work zero |
| F5 | Refresh status |
| Ctrl+D | Disconnect → CAM mode |
| + / - | Feed override ±10% |
