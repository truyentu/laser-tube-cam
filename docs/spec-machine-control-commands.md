# Spec: Machine Control Commands — LinuxCNC Implementation

**Date:** 2026-06-27 (updated)
**Reference:** [spec-ui-func-machine-panel-buttons.md](UI/spec-ui-func-machine-panel-buttons.md), [research-linuxcnc-fiber-laser.md](research-linuxcnc-fiber-laser.md)

---

## Overview

Machine Control Panel có 24 buttons/controls. Hiện tại LinuxCncComm đã implement:
- ✓ jog / jogStop (axis, speed)
- ✓ home (joint)
- ✓ runProgram / pause / resume / stop
- ✓ setFeedOverride (percent)
- ✓ sendMdi (generic)

**Cần bổ sung:** 12 commands chuyên biệt cho machine control.

**⚠ Design Decision: Gas Control**

KHÔNG dùng M7/M8/M9 (coolant) cho gas control vì:
- `M9` tắt TẤT CẢ coolant → bật O2 rồi tắt Air → O2 cũng bị tắt
- Không independent control per valve

→ Dùng **M62/M63 digital outputs** cho tất cả:
- P0 = Laser modulation
- P1 = Gas O2
- P2 = Gas Air
- P3 = Laser Enable (shutter)

Immediate variants (M64/M65) cho manual toggle từ UI.
Motion-synchronized (M62/M63) chỉ trong G-code file.

---

## 1. Laser/Gas Section

### 1.1 Shutter (Laser Enable/Arm)

| Property | Value |
|----------|-------|
| Chức năng | Arm/disarm laser source. Phải ON trước khi Aiming/Laser hoạt động |
| Hardware | Digital output P3 → laser enable relay (24V) |
| ON | `M64 P3` (immediate — arm source) |
| OFF | `M65 P3` (immediate — disarm) |
| Safety | Khi OFF → Aiming + Laser buttons disabled trên UI |
| State tracking | `shutterOn_` bool, emit `shutterStateChanged(bool)` |

```cpp
void LinuxCncComm::shutter(bool on) {
    ensureMode("mdi");
    if (on)
        sendCommand("set mdi M64 P3");
    else
        sendCommand("set mdi M65 P3");
    shutterOn_ = on;
    emit shutterStateChanged(on);
}
```

### 1.2 Aiming (Pilot Laser)

| Property | Value |
|----------|-------|
| Chức năng | Bật đèn laser đỏ chỉ vị trí (very low power, không cắt) |
| Hardware | Analog power rất thấp (1%) + modulation ON |
| ON | 2 lệnh riêng: set power → gate ON |
| OFF | 2 lệnh riêng: gate OFF → power 0 |
| Precondition | Shutter ON |

```cpp
void LinuxCncComm::aiming(bool on) {
    if (!shutterOn_) return;  // shutter phải ON
    ensureMode("mdi");
    if (on) {
        sendCommand("set mdi M68 E0 Q1");  // power 1% (immediate)
        sendCommand("set mdi M64 P0");     // modulation ON (immediate)
    } else {
        sendCommand("set mdi M65 P0");     // modulation OFF
        sendCommand("set mdi M68 E0 Q0");  // power 0
    }
    aimingOn_ = on;
}
```

**Note:** Mỗi MDI command gửi riêng biệt — linuxcncrsh KHÔNG support multi-line MDI.

### 1.3 Laser (Burst/Pulse Test)

| Property | Value |
|----------|-------|
| Chức năng | Bắn pulse laser thử. Single click = single burst |
| Parameters | power: 50% default, duration: 100ms default (configurable) |
| Precondition | Shutter ON |
| Safety | Max duration 500ms (hardcoded limit) |

```cpp
void LinuxCncComm::laserPulse(int powerPercent, int durationMs) {
    if (!shutterOn_) return;
    if (durationMs > 500) durationMs = 500;  // safety cap
    ensureMode("mdi");
    sendCommand(QString("set mdi M68 E0 Q%1").arg(powerPercent));
    sendCommand("set mdi M64 P0");  // gate ON
    sendCommand(QString("set mdi G4 P%1").arg(durationMs / 1000.0, 0, 'f', 3));
    sendCommand("set mdi M65 P0");  // gate OFF
    sendCommand("set mdi M68 E0 Q0");  // power 0
}
```

### 1.4 Follow (Height Controller / THC)

| Property | Value |
|----------|-------|
| Chức năng | Bật/tắt auto Z-height following (capacitance sensor) |
| Hardware | Analog out E1 → THC enable HAL pin |
| Note | Tube laser THC khác flat sheet: nozzle phải follow tube surface normal. Z thay đổi liên tục khi A xoay (tube profile). HAL component `thc-tube` cần handle geometry. |

```cpp
void LinuxCncComm::follow(bool on) {
    ensureMode("mdi");
    sendCommand(on ? "set mdi M68 E1 Q1" : "set mdi M68 E1 Q0");
    followOn_ = on;
}
```

| HAL | `motion.analog-out-01` → `thc-tube.enable` (custom component) |

### 1.5 Blow (Assist Gas — Air)

| Property | Value |
|----------|-------|
| Chức năng | Thổi gas assist (air) thủ công |
| Hardware | Digital output P2 → air solenoid (24V) |

```cpp
void LinuxCncComm::blow(bool on) {
    ensureMode("mdi");
    sendCommand(on ? "set mdi M64 P2" : "set mdi M65 P2");
}
```

### 1.6 O2 (Cutting Gas — Oxygen)

| Property | Value |
|----------|-------|
| Chức năng | Bật/tắt oxygen cho cutting thủ công |
| Hardware | Digital output P1 → O2 solenoid (24V) |

```cpp
void LinuxCncComm::o2(bool on) {
    ensureMode("mdi");
    sendCommand(on ? "set mdi M64 P1" : "set mdi M65 P1");
}
```

**⚠ Note:** Không dùng M7/M8/M9 (coolant) — dùng M64/M65 Pn (digital output immediate) để independent control per valve.

---

## 2. Actions Grid

### 2.1 Frame (Trace Bounding Box)

| Property | Value |
|----------|-------|
| Chức năng | Trace bounding box của toolpath KHÔNG laser, KHÔNG gas. Verify vị trí ống. |
| Precondition | Homed + Machine ON + Toolpaths generated |
| Safety | Z lift first, no laser commands |

```cpp
void LinuxCncComm::frame(double xMin, double xMax, double aMin, double aMax) {
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");  // safe Z first
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin, 0, 'f', 3).arg(aMin, 0, 'f', 3));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMax, 0, 'f', 3).arg(aMin, 0, 'f', 3));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMax, 0, 'f', 3).arg(aMax, 0, 'f', 3));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin, 0, 'f', 3).arg(aMax, 0, 'f', 3));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin, 0, 'f', 3).arg(aMin, 0, 'f', 3));
}
```

| Caller | DocumentController tính bbox từ `doc.toolpaths` rồi pass vào |

### 2.2 DryRun (Full Motion, No Laser)

| Property | Value |
|----------|-------|
| Chức năng | Chạy đầy đủ toolpath motion nhưng KHÔNG bật laser, KHÔNG gas |
| Algorithm | DocumentController export stripped .ngc → LinuxCncComm load + run |
| Stripped file | Remove lines containing: M62, M63, M64, M65, M67, M68. Keep: G0, G1, G4, G-codes |

```cpp
void LinuxCncComm::dryRun(const QString& strippedFilePath) {
    ensureMode("auto");
    sendCommand("set open " + strippedFilePath);
    sendCommand("set run 0");
}
```

| Caller | DocumentController::exportDryRun() → tạo file → gọi dryRun(path) |

### 2.3 Return Zero (Machine Home Position)

| Property | Value |
|----------|-------|
| Chức năng | Tất cả trục về machine zero (G53 origin) |
| Safety | Z first (lên cao tránh va), sau đó X + A |

```cpp
void LinuxCncComm::returnZero() {
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z0");     // Z to machine zero first
    sendCommand("set mdi G53 G0 X0 A0");  // then X + A
}
```

| Precondition | Homed |

### 2.4 PtLOC (Breakpoint Location — Return to Pause Position)

| Property | Value |
|----------|-------|
| Chức năng | Quay lại vị trí chính xác nơi bị pause/alarm/stop |
| Algorithm | Save ALL axis positions khi pause → recall khi PtLOC |
| Workflow | Run → Pause → Jog away (inspect) → PtLOC (return) → Continue |

```cpp
// State:
struct Breakpoint {
    double x = 0, y = 0, z = 0, a = 0;
    bool valid = false;
};
Breakpoint breakpoint_;

// Save on pause/abort (called from pollStatus when state changes):
void LinuxCncComm::saveBreakpoint() {
    breakpoint_.x = status_.posX;
    breakpoint_.y = status_.posY;
    breakpoint_.z = status_.posZ;
    breakpoint_.a = status_.posA;
    breakpoint_.valid = true;
}

// Recall:
void LinuxCncComm::ptLoc() {
    if (!breakpoint_.valid) return;
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");  // safe Z first
    sendCommand(QString("set mdi G0 X%1 A%2")
        .arg(breakpoint_.x, 0, 'f', 3)
        .arg(breakpoint_.a, 0, 'f', 3));
    // Lower Z back to breakpoint Z
    sendCommand(QString("set mdi G0 Z%1").arg(breakpoint_.z, 0, 'f', 3));
}
```

| Precondition | breakpoint_.valid = true (saved từ pause/stop event) |
| Note | Save Y, Z cùng vì tube laser có thể dùng Z height / Y offset |

### 2.5 Back (Step Backward)

| Property | Value |
|----------|-------|
| Chức năng | Lùi position N lines (re-cut đoạn vừa cắt) |
| Limitation | LinuxCNC không có native backward. Workaround: abort → run from earlier line |
| Race condition | Tránh `set run` + `set pause` liên tiếp → dùng single-step mode |

```cpp
void LinuxCncComm::stepBack(int lines) {
    int targetLine = status_.programLine - lines;
    if (targetLine < 0) targetLine = 0;
    ensureMode("auto");
    // Use run-from-line: LinuxCNC sẽ verify path to that line
    sendCommand(QString("set run %1").arg(targetLine));
    // Note: program will RUN from targetLine. Caller should set optional-stop
    // or use set pause after motion settles.
}
```

| Precondition | Program loaded |
| Note | Sau stepBack, program chạy từ line đó. Nếu muốn dừng ngay → cần `set pause` sau khoảng delay |
| Better approach | DocumentController track feature boundaries → jump to feature start line |

### 2.6 Forward (Step Forward)

| Property | Value |
|----------|-------|
| Chức năng | Tiến 1 step (execute 1 line then auto-pause) |
| Native | `set step` = LinuxCNC single-step mode |

```cpp
void LinuxCncComm::stepForward() {
    ensureMode("auto");
    sendCommand("set step");
}
```

| Precondition | Program loaded + paused |

### 2.7 Return Mid (Program Zero — Tube Center)

| Property | Value |
|----------|-------|
| Chức năng | Di chuyển về giữa ống (program zero point) |
| Algorithm | X = tube_length / 2, A = 0 |

```cpp
void LinuxCncComm::returnMid(double tubeLength) {
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");  // safe Z
    sendCommand(QString("set mdi G0 X%1 A0")
        .arg(tubeLength / 2.0, 0, 'f', 3));
}
```

| Precondition | Homed + tube length known |
| Caller | MainWindow pass doc.profile.length |

### 2.8 Manual Center (Set Work Offset)

| Property | Value |
|----------|-------|
| Chức năng | User nhập X/Z offset thủ công cho ống dị hình |
| UI | Dialog: nhập offsetX, offsetZ → apply |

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
| Chức năng | Tự động đo deviation ống bằng probe/capacitance sensor |
| Complexity | HIGH — requires probe hardware + multi-step sequence + result parsing |
| Implementation | Separate `ProbeRoutine` class (future phase) |

```cpp
void LinuxCncComm::autoCenter() {
    ensureMode("mdi");
    // Step 1: Move to start position
    sendCommand("set mdi G53 G0 Z20");
    // Step 2: Probe down to tube top
    sendCommand("set mdi G38.2 Z-50 F100");
    // Step 3: Read probed position
    QString probeZ = sendCommand("get probed_position");
    // Step 4: Retract, probe from other directions
    // Step 5: Compute center offset
    // Step 6: Apply G10 L2 P1
    // TODO: full implementation requires parsing + multi-axis probe
}
```

| Precondition | Probe hardware configured in HAL (`motion.probe-input`) |
| Status | **DEFERRED** — implement when probe hardware available |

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
| Chức năng | Tạm dừng motion. Laser auto OFF (M63 P0 in trajectory). |
| LinuxCncComm | `pause()` ← **đã implement** |
| After pause | `saveBreakpoint()` — lưu vị trí cho PtLOC |
| Quick Resume | `resume()` — skip re-pierce (material vẫn nóng) |

### 3.3 Continue (with Re-pierce)

| Property | Value |
|----------|-------|
| Chức năng | Tiếp tục SAU stop/alarm. Include re-pierce nếu cần |
| Logic | Nếu sau `pause()` → `resume()` (quick, no pierce) |
| Logic | Nếu sau `stop()` → cần `ptLoc()` + MDI pierce sequence + `runProgram(savedLine)` |
| Implementation | Controller logic trong MainWindow decides dựa trên prior state |

### 3.4 Stop

| Property | Value |
|----------|-------|
| Chức năng | Abort job hoàn toàn. Laser OFF, Gas OFF, motion decelerate. |
| LinuxCncComm | `stop()` ← **đã implement** (`set abort`) |
| After stop | `saveBreakpoint()`, state → Idle |

### 3.5 SampleCut (Checkbox)

| Property | Value |
|----------|-------|
| Chức năng | Cắt 1 feature thử, không return home sau khi xong |
| Algorithm | Export G-code chỉ chứa selected features, `returnToOrigin = false` |
| Implementation | PostProcessorConfig flag + DocumentController filter features |
| UI | Checkbox state stored, affect next Start |

---

## 4. Summary: Methods cần thêm vào LinuxCncComm

| Method | Priority | Complexity | Status |
|--------|----------|------------|--------|
| `shutter(bool on)` | HIGH | LOW | NEW |
| `aiming(bool on)` | HIGH | LOW | NEW |
| `laserPulse(int power, int durationMs)` | HIGH | LOW | NEW |
| `blow(bool on)` | HIGH | LOW | NEW (replace setMist) |
| `o2(bool on)` | HIGH | LOW | NEW (replace setFlood) |
| `follow(bool on)` | MEDIUM | LOW | NEW |
| `frame(xMin, xMax, aMin, aMax)` | HIGH | MEDIUM | NEW |
| `dryRun(filePath)` | HIGH | MEDIUM | NEW |
| `returnZero()` | HIGH | LOW | NEW |
| `saveBreakpoint()` | HIGH | LOW | NEW (internal) |
| `ptLoc()` | HIGH | MEDIUM | NEW |
| `stepBack(lines)` | MEDIUM | MEDIUM | NEW |
| `stepForward()` | MEDIUM | LOW | NEW |
| `returnMid(tubeLength)` | MEDIUM | LOW | NEW |
| `setWorkOffset(offX, offZ)` | LOW | LOW | NEW |
| `autoCenter()` | LOW | HIGH | DEFERRED |

**Remove:** `setFlood()`, `setMist()` — replaced by `o2()`, `blow()` using M64/M65 digital outputs.

---

## 5. HAL Pin Assignment (Reference)

| Pin | Type | Chức năng | Controlled by |
|-----|------|-----------|---------------|
| `motion.digital-out-00` | DO | Laser Modulation (gate) | M62/M63 P0 (G-code), M64/M65 P0 (manual) |
| `motion.digital-out-01` | DO | Gas O2 valve | M62/M63 P1 (G-code), M64/M65 P1 (manual) |
| `motion.digital-out-02` | DO | Gas Air valve | M62/M63 P2 (G-code), M64/M65 P2 (manual) |
| `motion.digital-out-03` | DO | Laser Enable (shutter/arm) | M64/M65 P3 (manual only) |
| `motion.analog-out-00` | AO | Laser Power (0-100%) | M67 E0 Qxx (G-code), M68 E0 Qxx (manual) |
| `motion.analog-out-01` | AO | THC Enable (follow mode) | M68 E1 Q0/Q1 (manual) |

**Note:** KHÔNG dùng `iocontrol.0.coolant-flood` / `coolant-mist` — tất cả qua digital-out pins để independent control.

---

## 6. linuxcncrsh Protocol Notes

| Constraint | Detail |
|-----------|--------|
| MDI single-line only | Mỗi `set mdi <gcode>` chỉ 1 lệnh. Multi-line phải gửi nhiều `set mdi` riêng biệt. |
| Mode switch required | Trước MDI cần `set mode mdi`. Trước auto cần `set mode auto`. |
| Blocking response | `sendCommand()` đợi response trước khi gửi lệnh tiếp (sequential). |
| MDI queue | Mỗi MDI command chạy xong mới accept command tiếp (không queue). |
| Workaround long sequence | Cho Frame/Probe: gửi sequence, mỗi command đợi "ok" response. |
