# UI Function — Machine Control

Chức năng điều khiển máy: Jog, Homing, Start/Stop/Pause, Centering, Feed Override.
Target: **LinuxCNC** via linuxcncrsh (TCP).

Tham khảo: TubePro §4.2 (Machining Control), §4.5 (Manual Debug), §4.9 (Center/Position)

---

## 1. Jog Control

### 1.1 UI Layout (Right Panel → Machine Mode)

```
┌──────────────────────────┐
│ ── Jog ──                │
│                          │
│       [ ↑ Y+ ]           │
│  [← X-][ ⊙ ][→ X+]     │
│       [ ↓ Y- ]           │
│                          │
│  B: [ ↶ CCW ][ ↷ CW ]  │
│  Z: [  ▲  ] [  ▼  ]    │
│                          │
│  Step: (0.1)(1)(10)(100) │
│  Speed:[Low ][High]      │
│  Continuous: [☐]        │
│                          │
└──────────────────────────┘
```

### 1.2 Step Sizes

| Button | Distance | Use case |
|--------|----------|----------|
| 0.1 mm | 0.1mm / 0.1° | Edge finding, fine align |
| 1 mm | 1mm / 1° | Normal positioning |
| 10 mm | 10mm / 10° | Coarse move |
| 100 mm | 100mm / 100° | Rapid traverse to area |

### 1.3 Speed Presets

| Preset | Feed (linear) | Feed (rotary) |
|--------|---------------|---------------|
| Low | 500 mm/min (8.33 mm/s) | 360 °/min (6 °/s) |
| High | 5000 mm/min (83.3 mm/s) | 3600 °/min (60 °/s) |

### 1.4 Continuous Mode

```
☑ Continuous checked:
  Hold button → send: set jog <axis> <speed>
  Release → send: set jog_stop <axis>
  
☐ Continuous unchecked (default):
  Click button → send: set jog_incr <axis> <speed> <step>
  Motion stops automatically after step distance
```

### 1.5 LinuxCNC Jog Commands

```
Prerequisites (auto-handled by app):
  set mode manual
  set teleop_enable on

Step jog (click):
  set jog_incr 0 83.3 10.0    → axis 0 (X), 83.3mm/s, 10mm distance

Continuous jog (hold):
  set jog 0 83.3              → axis 0 (X), 83.3mm/s continuous
  set jog_stop 0              → stop (on button release)

Axis mapping:
  Axis 0 = X (axial)
  Axis 1 = Y (chuck feed)
  Axis 2 = Z (height)
  Axis 3 = A (rotary, speed in °/s)
```

### 1.5 Keyboard Jog

| Key | Axis | Direction |
|-----|------|-----------|
| ← → | X | -/+ |
| ↑ ↓ | Y | +/- |
| PgUp PgDn | Z | +/- |
| [ ] | B (A-axis) | CCW/CW |
| Shift+key | High speed |
| Ctrl+key | Fine step (0.1) |

### 1.6 Safety

```
Before every jog command:
  ✓ State != ESTOP
  ✓ Machine ON (get machine → ON)
  ✓ Homing completed (get joint_homed → YES)
  ✓ Mode = MANUAL (auto-switch if needed)
  ✗ Block + message if any fail
```

---

## 2. Homing

### 2.1 UI

```
Toolbar: [🏠 Home All] [Home X] [Home Y] [Home Z] [Home B]
```

### 2.2 Home All Sequence

```
User clicks [Home All]:
1. Ensure: set mode manual
2. Send: set home -1           → home ALL joints
3. Wait: set joint_wait_homed -1 30   → wait max 30s
4. Verify: get joint_homed -1  → "YES YES YES YES"
5. UI position resets to machine zero
6. Log: "✓ Homing complete — all axes"
```

### 2.3 Single Axis Home

```
User clicks [Home X]:
  set mode manual
  set home 0                    → home joint 0 (X)
  set joint_wait_homed 0 15     → wait max 15s
  
User clicks [Home Z]:
  set home 2                    → home joint 2 (Z)
```

### 2.4 Homing Required State

```
Khi app connects + joints NOT homed (get joint_homed → NO):
  → Block tất cả motion commands (jog, run)
  → Show: "⚠ Homing required. [Home All]"
  → Chỉ cho phép: Home, Estop release, Disconnect
```

---

## 3. Start / Pause / Resume / Stop

### 3.1 UI Layout

```
┌──────────────────────────┐
│  ┌────────────────────┐  │
│  │   ▶  S T A R T    │  │  ← large green button
│  └────────────────────┘  │
│                          │
│  [ ⏸ Pause ] [ ■ Stop ] │
│  [ ▶ Resume]             │
│                          │
│  ☐ Sample Cut            │
│  ☐ Dry Run               │
└──────────────────────────┘
```

### 3.2 Start

```
Preconditions:
  ✓ Connected (TCP alive)
  ✓ Machine ON, ESTOP OFF
  ✓ All joints homed
  ✓ G-code file exported + transferred to LinuxCNC machine
  ✓ Program status = IDLE

Flow:
1. Pre-flight check (all above)
2. Confirm dialog: "Start cutting 9 features? Est: 01:24"
   (☐ Don't ask again)
3. If Dry Run checked → export modified G-code (M3/M4 removed)
4. Transfer file to LinuxCNC machine (shared folder / SCP)
5. Send: set mode auto
6. Send: set open /path/to/output.ngc
7. Send: set run
8. UI: State = Running (blue), Start grays out, Pause/Stop enable
9. Viewport: cone starts moving with realtime position
10. Progress: program_line counter, feature tracker, ETA
```

### 3.3 Pause

```
User clicks [Pause]:
1. Send: set pause
2. LinuxCNC decelerates to stop
3. State: Running → Paused (yellow)
4. Laser off (LinuxCNC pauses spindle automatically)
5. Available actions:
   - Resume: continue from pause
   - Stop: abort job
   - Jog: switch to MANUAL, jog, then return
   - Forward/Backward: step through program
   - Feed override: change speed for next segment
```

### 3.4 Resume

```
User clicks [Resume]:
1. Send: set resume
2. LinuxCNC resumes execution from pause point
3. State: Paused → Running
4. Laser re-activates as program dictates
```

### 3.5 Stop

```
User clicks [Stop]:
1. Confirm: "Abort cutting? Cannot resume." [Abort][Cancel]
2. Send: set abort
3. LinuxCNC immediately stops motion + laser off
4. State → IDLE
5. Log: "■ Job aborted at line {N}, feature {M}"
```

### 3.6 Sample Cut Mode

```
☑ Sample Cut checked:
  → Export G-code chỉ chứa feature đầu tiên (hoặc selected feature)
  → Run as normal but shorter file
  → Purpose: test 1 feature, verify quality, then run full job
  
After sample cut completes:
  → State = Idle
  → Dialog: "Sample complete. [Run Full Job][Done]"
```

### 3.7 Dry Run Mode

```
☑ Dry Run checked:
  → Export G-code với M3/M4/S lines replaced by comments
  → Full path executed (motion + gas) nhưng laser OFF
  → Purpose: verify path without cutting material
  → Viewport: cone = gray (indicates dry run)
```

---

## 4. Debug Actions

### 4.1 Frame (Bounding Box Trace)

```
User clicks [Frame]:
1. Compute bounding box of all toolpaths (min/max X, min/max A)
2. Switch to MDI mode: set mode mdi
3. Send sequence via MDI:
   set mdi G0 X{min} A{min}
   set mdi G0 X{max} A{min}
   set mdi G0 X{max} A{max}
   set mdi G0 X{min} A{max}
   set mdi G0 X{min} A{min}
4. No laser, no gas
5. Purpose: verify tube position + alignment
```

### 4.2 Return Zero

```
User clicks [Return Zero]:
1. set mode mdi
2. set mdi G53 G0 Z0       → Z to machine zero first (safety)
3. set mdi G53 G0 X0 A0    → X and A to machine zero
4. Purpose: reset to home position
```

### 4.3 Go Work Zero

```
User clicks [Go Work Zero]:
1. set mode mdi
2. set mdi G0 X0 Y0 A0     → in work coordinate (G54)
3. Purpose: go to programmed origin
```

### 4.4 Point Locate (Breakpoint)

```
User clicks [Pt. Locate]:
1. set mode mdi
2. set mdi G0 X{saved} A{saved}    → saved pause position
3. Purpose: return to break position after jog
```

### 4.5 Forward / Backward (Step)

```
Khi state = Paused:
[Forward]:
  set step                  → execute 1 G-code line, then pause again

[Backward]:
  LinuxCNC không hỗ trợ backward native
  → Workaround: set run {line-1} sau set abort
  → Hoặc: disable, show "Backward not supported — use Pt.Locate"
```

---

## 5. Centering (Tube Alignment)

### 5.1 Purpose

Tube không bao giờ kẹp hoàn hảo centered trong chuck. Centering đo deviation và bù vào coordinate system.

### 5.2 Manual Center

```
User clicks [Manual Center]:
1. Dialog mở:
   ┌────────────────────────────────────┐
   │ Manual Center Offset               │
   │                                    │
   │ Z offset: [0.000] mm              │
   │ (deviation from chuck center)      │
   │                                    │
   │ Measure: jog Z down until touch   │
   │ then note position → enter here   │
   │                                    │
   │       [Apply]  [Cancel]           │
   └────────────────────────────────────┘
2. Offset applied via: set mdi G10 L2 P1 Z{offset}
```

### 5.3 Auto Center (if probe equipped)

```
User clicks [Auto Center]:
1. set mode mdi
2. Probe sequence: set mdi G38.2 Z-10 F100  (probe down)
3. Read position: get abs_act_pos
4. Repeat for multiple points
5. Compute center offset
6. Apply: set mdi G10 L2 P1 Z{computed_offset}
7. Log: "✓ Auto center: Z offset = +0.32mm"
```

### 5.4 Set Work Zero

```
User clicks [Set Work Zero]:
1. set mode mdi
2. set mdi G10 L20 P1 X0 Y0 A0    → set G54 to current pos
3. Purpose: define tube start position
```

---

## 6. Feed Override (Realtime)

### 6.1 UI

```
┌──────────────────────────┐
│ ── Feed Override ──       │
│                          │
│ [50][75][100][125][150]  │ ← preset buttons
│ ══════════●══════ 100%   │ ← slider (50-200%)
│                          │
│ Current: 100%            │
│ Effective: 2000 mm/min   │ ← feedrate × override%
└──────────────────────────┘
```

### 6.2 Behavior

```
Slider change:
  send: set feed_override {percent}
  Effect: instantaneous speed change during cutting
  Range: 50% — 200%
  Reset: double-click slider → set feed_override 100
```

### 6.3 Spindle/Laser Override

```
┌──────────────────────────┐
│ ── Laser Override ──      │
│ ══════════●══════ 100%   │
│                          │
└──────────────────────────┘

send: set spindle_override {percent}
Effect: scale laser power during cutting
Range: 50% — 150%
```

---

## 7. Laser Test

### 7.1 UI

```
┌──────────────────────────┐
│ ── Laser Test ──         │
│                          │
│ [Pulse]       [Blow]     │
│ Power: [50]  %           │
│ Duration:[100] ms        │
│                          │
└──────────────────────────┘
```

### 7.2 Pulse

```
User clicks [Pulse]:
1. set mode mdi
2. set mdi M3 S{power_scaled}        → laser ON
3. set mdi G4 P{duration/1000.0}     → dwell
4. set mdi M5                         → laser OFF
5. Purpose: verify laser fires, check spot position
6. Safety: max 500ms, max 50% power for test
```

### 7.3 Blow

```
User clicks [Blow]:
1. set mode mdi
2. set mdi M7                 → gas ON (O2)
   hoặc set mdi M8           → gas ON (Air)
3. Toggle: click again →
   set mdi M9                 → gas OFF
4. Purpose: purge gas lines, check nozzle
```

---

## 8. Mode Switching (LinuxCNC specific)

LinuxCNC yêu cầu explicit mode switching. App tự động handle:

```cpp
void LinuxCncComm::ensureMode(const QString& requiredMode) {
    QString current = sendAndWait("get mode");  // "MANUAL"/"MDI"/"AUTO"
    if (current != requiredMode) {
        // Cannot switch while running
        if (current == "AUTO" && programRunning_) {
            emit error("Cannot switch mode while program running");
            return;
        }
        sendAndWait("set mode " + requiredMode.toLower());
    }
}
```

| User action | Required mode | Auto-switch |
|-------------|---------------|-------------|
| Jog | MANUAL | Yes |
| Home | MANUAL | Yes |
| Frame / MDI commands | MDI | Yes |
| Start program | AUTO | Yes |
| Pause/Resume/Stop | AUTO (already) | No switch needed |
| Feed override | Any | No switch needed |

---

## 9. Safety Interlocks Summary

| Check | When | LinuxCNC query | Fail action |
|-------|------|---------------|-------------|
| ESTOP off | Before any action | `get estop` → OFF | Block + "Release ESTOP" |
| Machine ON | Before motion | `get machine` → ON | Block + "Power ON machine" |
| Joints homed | Before Start, Jog | `get joint_homed -1` → all YES | Block + "Home required" |
| Program loaded | Before Start | `get program` → not NONE | Block + "Export G-code first" |
| Connection alive | Always | TCP socket connected | Auto-pause + reconnect |
| Soft limits | Before Jog | Check vs `get ini` limits | Block + message |
| No active fault | Before motion | `get joint_fault -1` → OK | Block + show fault |

---

## 10. Keyboard Shortcuts (Machine Mode)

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
| Ctrl+D | Disconnect |
| + / - | Feed override ±10% |
