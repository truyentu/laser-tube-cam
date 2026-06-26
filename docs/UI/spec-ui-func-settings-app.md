# UI Function — Settings: Application & Production

Settings hiển thị, đơn vị, production, export — tương ứng TubePro §4.14.4 (Regular), §4.8.8 (Cycle/Production).

Truy cập: Menu → Edit → Preferences... (global), hoặc trong Project Settings (per-project)

---

## 1. Units & Display

```
┌────────────────────────────────────────────────────┐
│ Units & Display                                     │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Units ──                                        │
│ System:       [Metric     ▼]  (Metric / Imperial) │
│ Length:       [mm         ▼]  (mm / inch)         │
│ Speed:        [mm/min     ▼]  (mm/min / mm/s / m/min)│
│ Rotary:       [Degrees    ▼]  (Degrees / Radians) │
│ Pressure:     [Bar        ▼]  (Bar / Psi / MPa)  │
│ Temperature:  [°C         ▼]  (°C / °F)          │
│                                                    │
│ ── Decimal Places ──                               │
│ Position:  [3]  (0.001mm)                         │
│ Angle:     [3]  (0.001°)                          │
│ Feed:      [0]  (integer mm/min)                  │
│ Power:     [0]  (integer %)                       │
│                                                    │
│ ── Display ──                                      │
│ Theme:         [System   ▼]  (System / Dark / Light)│
│ Language:      [English  ▼]  (English / 中文)     │
│ Toolbar size:  [Normal   ▼]  (Small / Normal / Large)│
│ Show tooltips: [☑]                                │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

| Setting | TubePro equiv §4.14.4 | Mô tả |
|---------|------------------------|--------|
| System | System unit (Metric/Imperial) | Toàn app |
| Speed | Speed unit (mm/s, m/min...) | Hiển thị feedrate |
| Rotary | Rotary axis coordinate unit | Degrees vs Radians |
| Pressure | Gas pressure unit | Bar/Psi/MPa |

---

## 2. Production Settings

```
┌────────────────────────────────────────────────────┐
│ Production                                          │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Job End Behavior ──                             │
│ After job complete:                                │
│   X-axis: [Return zero   ▼]  (Return zero / Stay) │
│   B-axis: [Return zero   ▼]  (Return zero / Stay / Rotate for unload)│
│   Z-axis: [Lift to safe  ▼]  (Lift safe / Return zero / Stay)│
│                                                    │
│ ── Travel Optimization ──                          │
│ Frog-jump (optimize Z during travel): [☑]        │
│ Frog-jump threshold: [5.0]  mm                    │
│   (travel < threshold → fast jump, no full lift)  │
│ Lift height for face switch: [10.0] mm            │
│   (Z lift when tube rotates >10° during travel)   │
│                                                    │
│ ── Resume Behavior ──                              │
│ Stepback on resume: [2.0] mm                      │
│   (retrace last 2mm when resuming after pause)    │
│ Re-pierce on resume: [☑]                         │
│                                                    │
│ ── Cycle Production ──                             │
│ Enable cycle mode:    [☐]                         │
│ Planned cycles:       [10]                        │
│ Cycle interval:       [5]   s (delay between)     │
│ Count completed:      [0]   [Reset]              │
│ Stop after planned:   [☑]                         │
│                                                    │
│ ── Production Counter ──                           │
│ Count by:  [Parts    ▼]  (Parts / Files / Tubes) │
│ Planned:   [100]                                  │
│ Completed: [0]  [Reset]                          │
│ Auto-stop at planned: [☑]                        │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

| Setting | TubePro equiv §4.14.1, §4.8.8 | Mô tả |
|---------|--------------------------------|--------|
| Job end return | Task End Y/B-axis return | Vị trí sau khi xong |
| Frog-jump | Quick Frog Leap distance | Tối ưu Z lift |
| Lift height rotation | Lift height when >10° | Z lift đổi mặt |
| Stepback resume | Stepback when resume | Lùi lại chút khi resume |
| Cycle production | Cycle Production §4.8.8 | Lặp cho demo/production |
| Production counter | Production Plan §4.8.8 | Đếm số part đã cắt |

---

## 3. Export / PostProcessor Settings

```
┌────────────────────────────────────────────────────┐
│ PostProcessor                                       │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── G-code Format ──                                │
│ Target:       [grblHAL     ▼]  (grblHAL / LinuxCNC)│
│ File ext:     [.gcode       ]                     │
│ Line ending:  [LF           ▼]  (LF / CRLF)      │
│ Line numbers: [☑]  Step: [10]                     │
│                                                    │
│ ── Axis Letters ──                                 │
│ Axial → [X]   Feed → [Y]   Height → [Z]          │
│ Rotary → [A]                                      │
│                                                    │
│ ── Laser M-codes ──                                │
│ Laser ON:     [M3   ]   (M3=CW / M4=dynamic)     │
│ Laser OFF:    [M5   ]                             │
│ S-value max:  [1000 ]                             │
│                                                    │
│ ── Gas M-codes ──                                  │
│ Gas 1 ON:     [M7   ]  (O2)                      │
│ Gas 2 ON:     [M8   ]  (Air)                     │
│ Gas OFF:      [M9   ]                             │
│                                                    │
│ ── Z-axis Heights ──                               │
│ Cutting height:  [1.0]  mm                        │
│ Pierce height:   [5.0]  mm                        │
│ Safe height:     [20.0] mm                        │
│ Rapid height:    [10.0] mm                        │
│                                                    │
│ ── Program Structure ──                            │
│ Include header comments: [☑]                      │
│ Include feature comments:[☑]                      │
│ Return to origin at end: [☑]                      │
│ Program end:  [M2    ▼]  (M2 / M30 / %)         │
│                                                    │
│ ── Output Options ──                               │
│ Default output folder: [________] [Browse]        │
│ Auto-increment filename: [☐]                      │
│   (file_001.gcode, file_002.gcode...)             │
│ Separate file per tube: [☐]                       │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

---

## 4. Viewport Preferences

```
┌────────────────────────────────────────────────────┐
│ Viewport Preferences                                │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Default Display (after import) ──               │
│ ☑ Tube body                                       │
│ ☑ Feature boundaries                              │
│ ☐ Toolpath (shown after Generate)                 │
│ ☐ Travel paths                                    │
│ ☑ Start points                                    │
│ ☐ Direction arrows                                │
│ ☐ Sequence numbers                                │
│ ☐ Normal vectors                                  │
│                                                    │
│ ── Rendering ──                                    │
│ Background:     [Black    ▼]  (Black / Dark gray / Gradient)│
│ Tube opacity:   [40]    %                         │
│ Anti-aliasing:  [MSAA 4x ▼]  (Off / 2x / 4x / 8x)│
│ Surface render: [☑]  (vs wireframe only)         │
│                                                    │
│ ── Animation ──                                    │
│ Default speed:   [1x    ▼]                        │
│ Auto-follow cam: [☐]                              │
│ Trail effect:    [☐]   (hot glow behind cone)    │
│ Show cone model: [☑]                              │
│ Cone style:      [Cone  ▼]  (Cone / Crosshair / None)│
│                                                    │
│ ── Interaction ──                                  │
│ Scroll sensitivity: [══●══] (1-10)                │
│ Middle button:  [Rotate   ▼]  (Rotate / Pan)     │
│ Double-click:   [Fit feature ▼]  (Fit feature / Properties)│
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

---

## 5. File Associations & Defaults

```
┌────────────────────────────────────────────────────┐
│ File Defaults                                       │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Default Import Settings ──                      │
│ Tube axis detection: [Auto  ▼]  (Auto / X / Y / Z)│
│ Contour:             [Outer ▼]  (Outer / Inner)   │
│ Auto-recognize features: [☑]                      │
│ Auto-apply lead-in on import: [☐]                 │
│                                                    │
│ ── Default Tube (when no file loaded) ──           │
│ Type:      [Round     ▼]                          │
│ Diameter:  [60]   mm                              │
│ Length:    [200]  mm                               │
│ Wall:      [2.0]  mm                              │
│ Material:  [Steel ▼]                              │
│                                                    │
│ ── Project Auto-save ──                            │
│ Auto-save interval: [5]  min (0 = disabled)       │
│ Auto-save location: [Same as project ▼]          │
│ Keep backups:        [3]  versions                 │
│                                                    │
│ ── Recent Files ──                                 │
│ Max recent: [10]                                  │
│ [Clear Recent Files]                              │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

---

## 6. Keyboard Shortcuts (Customizable)

```
┌────────────────────────────────────────────────────┐
│ Keyboard Shortcuts                                  │
├────────────────────────────────────────────────────┤
│                                                    │
│ Filter: [___________]                              │
│                                                    │
│ Action              Shortcut      Default          │
│ ─────────────────────────────────────────────      │
│ Open file           Ctrl+O       Ctrl+O           │
│ Save project        Ctrl+S       Ctrl+S           │
│ Generate            Ctrl+G       Ctrl+G           │
│ Export G-code       Ctrl+E       Ctrl+E           │
│ Simulate            Space        Space            │
│ Connect machine     Ctrl+M       Ctrl+M           │
│ Fit view            F3           F3               │
│ Reset view          F4           F4               │
│ Home all            Ctrl+H       Ctrl+H           │
│ Start cutting       F1           F1               │
│ Pause               F2           F2               │
│ Stop                Escape       Escape           │
│ ...                                               │
│                                                    │
│   [Reset All to Default]  [Save]                  │
└────────────────────────────────────────────────────┘
```

---

## 7. Settings Scope Summary

| Scope | Storage | When to use |
|-------|---------|-------------|
| **Global** (app-wide) | `~/.laser_asking/config.json` | Units, display, shortcuts, viewport prefs |
| **Machine** (per-machine) | `~/.laser_asking/machine.json` | Connection, axes, limits, homing, laser |
| **Project** (per-file) | `<name>.ltc` | Tube profile, process params, features, technique |
| **Session** (temporary) | Memory only | Window layout, current selection, undo stack |

### Settings priority (override order)

```
Project settings > Machine settings > Global defaults
(per-feature overrides > per-layer > global)
```
