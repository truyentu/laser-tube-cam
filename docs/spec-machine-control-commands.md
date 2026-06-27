# Spec: Machine Control Commands — LinuxCNC Implementation

**Date:** 2026-06-27
**Reference:** [spec-ui-func-machine-panel-buttons.md](UI/spec-ui-func-machine-panel-buttons.md), [research-linuxcnc-fiber-laser.md](research-linuxcnc-fiber-laser.md)

---

## Overview

Machine Control Panel có 24 buttons/controls. Hiện tại LinuxCncComm đã implement:
- ✓ jog / jogStop (axis, speed)
- ✓ home (joint)
- ✓ runProgram / pause / resume / stop
- ✓ setFeedOverride (percent)
- ✓ setFlood / setMist (gas)
- ✓ sendMdi (generic)

**Cần bổ sung:** 12 commands chuyên biệt cho machine control.

---

## 1. Laser/Gas Section

### 1.1 Shutter (Laser Enable/Arm)

| Property | Value |
|----------|-------|
| Chức năng | Arm/disarm laser source. Phải ON trước khi Aiming/Laser hoạt động |
| Hardware | Digital output P3 → laser enable relay (24V) |
| ON | `M64 P3` (immediate — arm source) |
| OFF | `M65 P3` (immediate — disarm) |
| LinuxCncComm | `sendMdi("M64 P3")` / `sendMdi("M65 P3")` |
| Safety | Khi OFF → Aiming + Laser buttons disabled |
| State tracking | `shutterOn_` bool, emit `shutterStateChanged(bool)` |

### 1.2 Aiming (Pilot Laser)

| Property | Value |
|----------|-------|
| Chức năng | Bật đèn laser đỏ chỉ vị trí (very low power, không cắt) |
| Hardware | Analog out rất thấp (Q=1) + modulation ON |
| ON | `M68 E0 Q1` (immediate power 1%) + `M64 P0` (modulation) |
| OFF | `M65 P0` (modulation OFF) + `M68 E0 Q0` (power 0) |
| LinuxCncComm | `sendMdi("M68 E0 Q1\nM64 P0")` / `sendMdi("M65 P0\nM68 E0 Q0")` |
| Precondition | Shutter ON |
| State tracking | `aimingOn_` bool |

### 1.3 Laser (Burst/Pulse Test)

| Property | Value |
|----------|-------|
| Chức năng | Bắn pulse laser thử. Single click = single burst |
| Hardware | Power set + modulation ON + dwell + modulation OFF |
| Command sequence | `M68 E0 Q{power%}` → `M64 P0` → `G4 P{duration}` → `M65 P0` → `M68 E0 Q0` |
| Parameters | power: 50% default, duration: 100ms default (configurable) |
| LinuxCncComm | `sendMdi("M68 E0 Q50\nM64 P0\nG4 P0.1\nM65 P0\nM68 E0 Q0")` |
| Precondition | Shutter ON |
| Safety | Max duration 500ms (hardcoded limit) |

### 1.4 Follow (Height Controller / THC)

| Property | Value |
|----------|-------|
| Chức năng | Bật/tắt auto Z-height following (capacitance sensor) |
| Hardware | Analog out E1 → THC enable HAL pin |
| ON | `M68 E1 Q1` (immediate — enable THC) |
| OFF | `M68 E1 Q0` (immediate — disable THC) |
| LinuxCncComm | `sendMdi("M68 E1 Q1")` / `sendMdi("M68 E1 Q0")` |
| State tracking | `followOn_` bool |
| Note | Cần HAL config: `motion.analog-out-01` → `thc.enable` |

### 1.5 Blow (Assist Gas — Air)

| Property | Value |
|----------|-------|
| Chức năng | Thổi gas assist (air) thủ công |
| Hardware | Digital output P2 → air solenoid |
| ON | `set mist on` (M8 equivalent) |
| OFF | `set mist off` (M9 equivalent) |
| LinuxCncComm | `setMist(true)` / `setMist(false)` ← **đã implement** |

### 1.6 O2 (Cutting Gas — Oxygen)

| Property | Value |
|----------|-------|
| Chức năng | Bật/tắt oxygen cho cutting |
| Hardware | Digital output P1 → O2 solenoid |
| ON | `set flood on` (M7 equivalent) |
| OFF | `set flood off` (M9 equivalent) |
| LinuxCncComm | `setFlood(true)` / `setFlood(false)` ← **đã implement** |

---

## 2. Actions Grid

### 2.1 Frame (Trace Bounding Box)

| Property | Value |
|----------|-------|
| Chức năng | Trace bounding box của toolpath KHÔNG laser, KHÔNG gas. Verify vị trí ống. |
| Algorithm | Tính 4 góc bbox từ toolpath → G0 sequence |
| Command sequence | Cần biết bbox trước (từ doc.toolpaths) |
| LinuxCncComm method | `frame(double xMin, double xMax, double aMin, double aMax)` |
| Implementation | |

```cpp
void LinuxCncComm::frame(double xMin, double xMax, double aMin, double aMax) {
    ensureMode("mdi");
    // Lift Z to safe height first
    sendCommand("set mdi G53 G0 Z20");
    // Trace 4 corners
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin).arg(aMin));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMax).arg(aMin));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMax).arg(aMax));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin).arg(aMax));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin).arg(aMin));
}
```

| Precondition | Homed + Machine ON + Toolpaths generated |
| Safety | Z lift first, no M62/M67 |

### 2.2 DryRun (Full Motion, No Laser)

| Property | Value |
|----------|-------|
| Chức năng | Chạy đầy đủ toolpath motion nhưng KHÔNG bật laser, KHÔNG gas |
| Algorithm | Export G-code stripped (remove M62/M63/M67/M64/M65) → load → run |
| LinuxCncComm method | `dryRun(const QString& strippedFilePath)` |
| Implementation | |

```cpp
void LinuxCncComm::dryRun(const QString& strippedFilePath) {
    ensureMode("auto");
    sendCommand("set open " + strippedFilePath);
    sendCommand("set run 0");
}
```

| Caller responsibility | DocumentController exports stripped .ngc file trước khi gọi |
| Stripped file | Remove: M62, M63, M64, M65, M67, M68 lines. Keep: G0, G1, G4 |
| Safety | Verify no laser commands in file before run |

### 2.3 Return Zero (Machine Home Position)

| Property | Value |
|----------|-------|
| Chức năng | Tất cả trục về machine zero (G53 origin) |
| Command sequence | Z first (an toàn) → X/A về 0 |
| LinuxCncComm method | `returnZero()` |
| Implementation | |

```cpp
void LinuxCncComm::returnZero() {
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z0");    // Z first (safe)
    sendCommand("set mdi G53 G0 X0 A0"); // then X + A
}
```

| Precondition | Homed |
| Safety | Z lifts first to avoid collision |

### 2.4 PtLOC (Breakpoint Location — Return to Pause Position)

| Property | Value |
|----------|-------|
| Chức năng | Quay lại vị trí chính xác nơi bị pause/alarm/stop |
| Algorithm | Save position khi pause → recall khi PtLOC |
| LinuxCncComm method | `ptLoc()` |
| State | `savedBreakpointX_`, `savedBreakpointA_` (saved on pause/abort) |
| Implementation | |

```cpp
// Save on pause/abort:
void LinuxCncComm::onProgramPaused() {
    savedBreakpointX_ = status_.posX;
    savedBreakpointA_ = status_.posA;
    hasBreakpoint_ = true;
}

// Recall:
void LinuxCncComm::ptLoc() {
    if (!hasBreakpoint_) return;
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");  // safe Z first
    sendCommand(QString("set mdi G0 X%1 A%2")
        .arg(savedBreakpointX_, 0, 'f', 3)
        .arg(savedBreakpointA_, 0, 'f', 3));
}
```

| Workflow | Run → Pause → Jog away (inspect) → PtLOC (return) → Continue |
| Precondition | hasBreakpoint_ = true (từ pause/stop event) |

### 2.5 Back (Step Backward)

| Property | Value |
|----------|-------|
| Chức năng | Lùi position 1 step (re-cut đoạn vừa cắt) |
| Algorithm | Giảm program line counter → set run from earlier line |
| LinuxCncComm method | `stepBack(int lines = 1)` |
| Implementation | |

```cpp
void LinuxCncComm::stepBack(int lines) {
    int targetLine = status_.programLine - lines;
    if (targetLine < 0) targetLine = 0;
    ensureMode("auto");
    sendCommand(QString("set run %1").arg(targetLine));
    sendCommand("set pause");  // pause immediately at new position
}
```

| Precondition | Program loaded + paused/stopped |
| Note | LinuxCNC không native backward; workaround = re-run from earlier line + pause |
| Distance | Configurable: default 1 G-code line, hoặc N lines |

### 2.6 Forward (Step Forward)

| Property | Value |
|----------|-------|
| Chức năng | Tiến 1 step (execute 1 line then pause) |
| LinuxCncComm method | `stepForward()` |
| Implementation | |

```cpp
void LinuxCncComm::stepForward() {
    ensureMode("auto");
    sendCommand("set step");  // execute 1 line, auto-pause
}
```

| Precondition | Program loaded + paused |
| Note | `set step` = native LinuxCNC single-step |

### 2.7 Return Mid (Program Zero — Tube Center)

| Property | Value |
|----------|-------|
| Chức năng | Di chuyển về giữa ống (program zero point) |
| Algorithm | X = tube_length / 2, A = 0 |
| LinuxCncComm method | `returnMid(double tubeLength)` |
| Implementation | |

```cpp
void LinuxCncComm::returnMid(double tubeLength) {
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");  // safe Z
    sendCommand(QString("set mdi G0 X%1 A0")
        .arg(tubeLength / 2.0, 0, 'f', 3));
}
```

| Precondition | Homed + tube length known |

### 2.8 Manual Center (Set Work Offset)

| Property | Value |
|----------|-------|
| Chức năng | User nhập X/Z offset thủ công cho ống dị hình |
| UI | Dialog: nhập offsetX, offsetZ |
| LinuxCncComm method | `setWorkOffset(double offX, double offZ)` |
| Implementation | |

```cpp
void LinuxCncComm::setWorkOffset(double offX, double offZ) {
    ensureMode("mdi");
    sendCommand(QString("set mdi G10 L2 P1 X%1 Z%2")
        .arg(offX, 0, 'f', 3)
        .arg(offZ, 0, 'f', 3));
}
```

| Precondition | Machine homed |
| Note | G10 L2 P1 = set G54 work coordinate offset |

### 2.9 Auto Center (Probe Sequence)

| Property | Value |
|----------|-------|
| Chức năng | Tự động đo deviation ống bằng probe sensor |
| Algorithm | 4-point probe: +Y, -Y, +Z, -Z → compute center offset |
| LinuxCncComm method | `autoCenter()` |
| Implementation | |

```cpp
void LinuxCncComm::autoCenter() {
    ensureMode("mdi");
    // 4-point probe sequence
    // Point 1: probe +Z (top of tube)
    sendCommand("set mdi G38.2 Z-50 F100");
    // Read probed position from status
    // Point 2: retract + probe from other side
    // ... (complex sequence — requires probe result parsing)
    // Compute offset = (p1 + p2) / 2
    // Apply: G10 L2 P1 X{off} Z{off}
}
```

| Precondition | Probe hardware configured in HAL |
| Complexity | HIGH — requires probe result parsing from `get probed_position` |
| Future | Implement as separate ProbeRoutine class |

---

## 3. Process Control

### 3.1 Start

| Property | Value |
|----------|-------|
| Chức năng | Bắt đầu chạy G-code file |
| Preconditions | Homed + Machine ON + No alarm + File loaded |
| LinuxCncComm | `loadProgram(path)` → `runProgram(0)` ← **đã implement** |
| Dirty indicator | * hiện khi params changed since last Generate |

### 3.2 Pause → Quick Resume

| Property | Value |
|----------|-------|
| Chức năng | Tạm dừng motion. Laser auto OFF. |
| LinuxCncComm | `pause()` ← **đã implement** |
| After pause | Save breakpoint position |
| Quick Resume | `resume()` — skip re-pierce (vì material vẫn nóng) |

### 3.3 Continue (with Re-pierce)

| Property | Value |
|----------|-------|
| Chức năng | Tiếp tục SAU stop/alarm. Include re-pierce nếu cần |
| LinuxCncComm | `resume()` (after pause) hoặc `runProgram(savedLine)` (after abort) |
| Re-pierce logic | Nếu `status_.state` was Idle (sau abort) → cần pierce trước khi cut |
| Implementation | Controller logic decides: pause → resume, abort → re-pierce + run |

### 3.4 Stop

| Property | Value |
|----------|-------|
| Chức năng | Abort job hoàn toàn. Laser OFF, Gas OFF, motion decelerate. |
| LinuxCncComm | `stop()` ← **đã implement** (`set abort`) |
| After stop | Save breakpoint, state = Idle |

### 3.5 SampleCut (Checkbox)

| Property | Value |
|----------|-------|
| Chức năng | Cắt 1 feature thử, không return home sau khi xong |
| Algorithm | Export G-code chỉ chứa 1 feature (hoặc N features đầu) |
| Implementation | PostProcessor export với `returnToOrigin = false` + chỉ selected features |
| UI | Checkbox state → PostProcessor config |

---

## 4. Summary: Methods cần thêm vào LinuxCncComm

| Method | Priority | Complexity |
|--------|----------|------------|
| `shutter(bool on)` | HIGH | LOW — 1 MDI command |
| `aiming(bool on)` | HIGH | LOW — 2 MDI commands |
| `laserPulse(int power, int durationMs)` | HIGH | LOW — MDI sequence |
| `follow(bool on)` | MEDIUM | LOW — 1 MDI command |
| `frame(xMin, xMax, aMin, aMax)` | HIGH | MEDIUM — MDI sequence |
| `dryRun(filePath)` | HIGH | MEDIUM — needs stripped file |
| `returnZero()` | HIGH | LOW — 2 MDI commands |
| `ptLoc()` | HIGH | MEDIUM — needs saved state |
| `stepBack(lines)` | MEDIUM | LOW — set run + pause |
| `stepForward()` | MEDIUM | LOW — set step |
| `returnMid(tubeLength)` | MEDIUM | LOW — 1 MDI command |
| `setWorkOffset(offX, offZ)` | LOW | LOW — 1 MDI command |
| `autoCenter()` | LOW | HIGH — probe sequence + parsing |

---

## 5. HAL Pin Assignment (Reference)

| Pin | Type | Chức năng |
|-----|------|-----------|
| `motion.digital-out-00` | DO | Laser Modulation (gate ON/OFF) |
| `motion.digital-out-01` | DO | Gas O2 valve |
| `motion.digital-out-02` | DO | Gas Air valve |
| `motion.digital-out-03` | DO | Laser Enable (shutter/arm) |
| `motion.analog-out-00` | AO | Laser Power (0-100%) |
| `motion.analog-out-01` | AO | THC Enable (follow mode) |
| `iocontrol.0.coolant-flood` | DO | O2 (via M7) |
| `iocontrol.0.coolant-mist` | DO | Air (via M8) |
