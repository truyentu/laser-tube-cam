# UI Function — Settings: Machine & Motion

Settings liên quan đến cấu hình máy, motion, axes — tương ứng TubePro §4.14.2 (Motion).
Target: **LinuxCNC** via linuxcncrsh (TCP).

---

## 1. Settings Architecture

```
laser_asking Settings
├── Machine Settings      ← file này
│   ├── Connection (LinuxCNC TCP)
│   ├── Axes Configuration
│   ├── Motion Limits
│   ├── Homing
│   ├── Laser
│   └── Chuck & Feed
├── Process Settings      ← file riêng
│   ├── Cutting Technique (per-layer)
│   ├── Pierce
│   ├── Corner
│   ├── Lead-in/out
│   └── Gas Control
└── Application Settings  ← file riêng
    ├── Units & Display
    ├── Production
    └── Export / PostProcessor
```

Truy cập: Menu → Machine → Machine Configuration...
Hoặc: Menu → Edit → Project Settings... (cho per-project)

---

## 2. Connection Settings

```
┌────────────────────────────────────────────────────┐
│ Connection (LinuxCNC)                               │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Network ──                                      │
│ IP:             [192.168.1.100  ]                  │
│ Port:           [5007           ]                  │
│ Server name:    [EMCNETSVR      ]                  │
│ Connect pass:   [EMC            ]                  │
│ Enable pass:    [EMCTOO         ]                  │
│                                                    │
│ ── Polling ──                                      │
│ Status rate (Run):  [10] Hz                       │
│ Status rate (Idle): [2]  Hz                       │
│ Timeout:            [3000] ms                     │
│ Auto-reconnect:     [☑]                           │
│ Reconnect attempts: [3]                           │
│                                                    │
│ ── File Transfer ──                                │
│ Method:      [Shared folder ▼]  (Shared / SCP)   │
│ Local path:  [Z:\programs       ] [Browse]        │
│ Remote path: [/home/cnc/programs]                  │
│                                                    │
│         [Test Connection]  [Save]                 │
└────────────────────────────────────────────────────┘
```

| Setting | Mô tả |
|---------|--------|
| IP / Port | LinuxCNC machine address (linuxcncrsh) |
| Server name | Match linuxcncrsh --name option |
| Connect/Enable pass | Handshake passwords |
| Status rate | Frequency gửi GET commands |
| File transfer | Cách chuyển G-code đến LinuxCNC machine |

---

## 3. Axes Configuration

Mapping giữa physical axes và LinuxCNC INI config.

```
┌────────────────────────────────────────────────────┐
│ Axes Configuration                                  │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Axis Mapping ──                                 │
│                                                    │
│ Physical        G-code    LinuxCNC INI    Type     │
│ ─────────────────────────────────────────────      │
│ Axial (tube)    X         [AXIS_X]       Linear   │
│ Feed (chuck)    Y         [AXIS_Y]       Linear   │
│ Height (Z)      Z         [AXIS_Z]       Linear   │
│ Rotary (B)      A         [AXIS_A]       Rotary   │
│                                                    │
│ ── Rotary Axis ──                                  │
│ A-axis mode:     [Wrapped   ▼]                    │
│   (Wrapped 0-360 / Continuous / Limited)           │
│ A-axis max:      [9999] °  (continuous mode)      │
│                                                    │
│ ── Verify from LinuxCNC ──                         │
│ (Read-only — configured in LinuxCNC INI file)      │
│ X max velocity:  [read from INI]                  │
│ X max accel:     [read from INI]                  │
│ A max velocity:  [read from INI]                  │
│                                                    │
│     [Read from LinuxCNC INI]  [Save]              │
└────────────────────────────────────────────────────┘
```

| Setting | LinuxCNC INI | TubePro equiv | Mô tả |
|---------|-------------|---------------|--------|
| Axis mapping | [AXIS_X/Y/Z/A] sections | Machine Config | Trục nào là gì |
| A-axis mode | WRAPPED_ROTARY | — | Continuous cho tube cutting |
| Max velocity | MAX_VELOCITY per axis | Travel Speed | Đọc từ INI (read-only) |

**Note:** Steps/mm, direction invert, acceleration được cấu hình trực tiếp trong LinuxCNC INI file + HAL. laser_asking chỉ ĐỌC (qua `get ini`) để hiển thị, không ghi.

---

## 4. Motion Limits

```
┌────────────────────────────────────────────────────┐
│ Motion Limits                                       │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Travel Limits (Soft Limits) ──                  │
│ (Read from LinuxCNC INI — reference only)          │
│                                                    │
│           Min         Max        Enable            │
│ X:  [  0.000] mm  [500.000] mm  [☑]              │
│ Y:  [  0.000] mm  [2000.00] mm  [☑]              │
│ Z:  [-50.000] mm  [ 50.000] mm  [☑]              │
│ A:  [-9999  ] °   [ 9999  ] °   [☐]  (rotary)    │
│                                                    │
│ ── Max Speed (Travel/Rapid) ──                     │
│ X: [10000] mm/min                                 │
│ Y: [10000] mm/min                                 │
│ Z: [ 3000] mm/min                                 │
│ A: [ 36000] °/min  (= 100 RPM)                   │
│                                                    │
│ ── Max Speed (Cutting) ──                          │
│ X: [6000] mm/min                                  │
│ Y: [6000] mm/min                                  │
│ Z: [1000] mm/min                                  │
│ A: [18000] °/min                                  │
│                                                    │
│ ── Acceleration ──                                 │
│ X: [500] mm/s²                                    │
│ Y: [500] mm/s²                                    │
│ Z: [200] mm/s²                                    │
│ A: [3600] °/s²                                    │
│                                                    │
│     [Read from LinuxCNC INI]  [Save]              │
└────────────────────────────────────────────────────┘
```

| Setting | LinuxCNC INI | TubePro equiv | Mô tả |
|---------|-------------|---------------|--------|
| Soft limits | MIN_LIMIT / MAX_LIMIT per axis | Machine Config | Travel range |
| Max rapid speed | MAX_VELOCITY per axis | Travel Speed X/Y/A/B | Tốc độ G0 |
| Max cutting speed | (app-enforced in G-code) | Max Cutting Speed | Giới hạn F-word |
| Acceleration | MAX_ACCELERATION per axis | Cutting acceleration | Gia tốc |

**Note:** Motion limits được cấu hình trong LinuxCNC INI file. laser_asking đọc qua `get ini AXIS_X MAX_VELOCITY` etc. để hiển thị và validate G-code output. App enforce max cutting speed trong PostProcessor (clamp F-word).

---

## 5. Homing Settings

```
┌────────────────────────────────────────────────────┐
│ Homing                                              │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Homing Enable ──                                │
│ Enable homing cycle: [☑]                          │
│ Homing on startup:   [☐]                          │
│ Force homing before cut: [☑]                      │
│                                                    │
│ ── Homing Order ──                                 │
│ (Configured in LinuxCNC INI [HOMING] section)      │
│ Display: Z → X → Y → A                           │
│                                                    │
│ ── App Behavior ──                                 │
│ Auto-home on connect: [☐]                         │
│ Warn if not homed:    [☑]                         │
│ Block Start if not homed: [☑]                     │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

| Setting | Mô tả |
|---------|--------|
| Force homing before cut | Block Start button nếu joints chưa homed |
| Homing order | Read-only — cấu hình trong LinuxCNC INI |
| Auto-home on connect | Tự gửi `set home -1` sau khi connect thành công |

**Note:** Homing sequence, speed, direction, switch type đều cấu hình trong LinuxCNC INI file (`[JOINT_N]` sections). laser_asking chỉ trigger homing (`set home`) và monitor kết quả (`get joint_homed`).

---

## 6. Laser Configuration

```
┌────────────────────────────────────────────────────┐
│ Laser                                               │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Laser Type ──                                   │
│ Type: [Fiber    ▼]  (Fiber / CO2 / Diode)         │
│ Max power: [2000] W                               │
│                                                    │
│ ── Control Mode ──                                 │
│ Mode: [PWM         ▼]                             │
│   (PWM / Analog 0-10V / Serial)                   │
│ Configured in: LinuxCNC HAL (motion.spindle-speed) │
│                                                    │
│ ── Power Mapping ──                                │
│ S-value range: [0] to [1000]                      │
│ 0% power  = S[0]                                  │
│ 100% power = S[1000]                              │
│ Min firing power: [10] %  (below this = no lase)  │
│                                                    │
│ ── Laser Behavior ──                               │
│ Dynamic power (M4): [☑]                           │
│   (power proportional to actual speed)            │
│ LinuxCNC: M3=constant, M4=velocity-adaptive       │
│   (requires motion.adaptive-feed HAL setup)       │
│                                                    │
│ ── Safety ──                                       │
│ Max test pulse: [500]  ms                         │
│ Max test power: [50]   %                          │
│ Laser off on pause: [☑]  (LinuxCNC auto-handles)  │
│ Laser off on disconnect: [☑]                      │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

| Setting | LinuxCNC config | Mô tả |
|---------|----------------|--------|
| S-value max | INI [SPINDLE] MAX_SPEED | Max S value in G-code |
| Dynamic power | M4 mode + HAL adaptive-feed | Power scales with speed |
| PWM freq | HAL pwmgen.0.frequency | Configured in HAL file |
| Min power | App-enforced | Below = PostProcessor outputs M5 |

---

## 7. Chuck & Feed Axis

```
┌────────────────────────────────────────────────────┐
│ Chuck & Feed                                        │
├────────────────────────────────────────────────────┤
│                                                    │
│ ── Chuck Configuration ──                          │
│ Chuck type:    [2-Chuck   ▼]  (2-Chuck / 3-Chuck)│
│ Chuck control: [M-code    ▼]  (M-code / IO)      │
│ Clamp M-code:  [M10]                             │
│ Unclamp M-code:[M11]                             │
│ Clamp delay:   [500]  ms                         │
│ Unclamp delay: [300]  ms                         │
│                                                    │
│ ── Feed Axis (Y) ──                                │
│ Working mode: [Floating   ▼]                      │
│   Floating: start from current Y position         │
│   Workpiece: move to file start point first       │
│                                                    │
│ Chuck grip length: [50] mm  (dead zone)           │
│   (material cannot be cut within this zone)       │
│                                                    │
│ ── Holder (Support) ──                             │
│ Holders installed: [☐]                            │
│ Number of holders: [0]                            │
│ Holder up M-code:  [M62]                         │
│ Holder down M-code:[M63]                         │
│                                                    │
│     [Save]                                        │
└────────────────────────────────────────────────────┘
```

| Setting | TubePro equiv | Mô tả |
|---------|---------------|--------|
| Chuck type | System Selection | 2/3 chuck machine |
| Working mode | Y/B working mode (Floating/Workpiece) | Origin mode |
| Chuck grip length | Dead zone / grip | Material waste zone |
| Holder | Holder debugging §4.5.2 | Support arms |

---

## 8. Settings Storage

| Scope | Location | Content |
|-------|----------|---------|
| Machine config | `~/.laser_asking/machine.json` | Connection, axes, limits, homing, laser, chuck |
| Per-project | `<project>.ltc` file | Process params, tube profile, feature techniques |
| LinuxCNC config | INI + HAL files on CNC machine | Steps, accel, limits, HAL pins (read-only from app) |
| Window state | QSettings (registry/ini) | UI layout, recent files |

### Phân chia trách nhiệm config

```
laser_asking config (app quản lý):
  - Connection settings (IP, port, passwords)
  - File transfer method
  - Polling rates
  - App behavior (auto-home, force-home, safety)
  - Laser power mapping (S-value range)
  - Chuck M-codes
  - Max cutting speed (app-enforced limit)

LinuxCNC config (INI/HAL — machine integrator quản lý):
  - Steps per unit (joint calibration)
  - Direction invert
  - Homing sequence, speeds, switches
  - Soft/Hard limits
  - Max velocity, acceleration per axis
  - HAL wiring (PWM, I/O, encoders)
  - Spindle/laser HAL config
```

laser_asking **đọc** LinuxCNC INI qua `get ini` để hiển thị + validate, nhưng **không ghi** — thay đổi machine config phải edit INI file trực tiếp trên LinuxCNC machine.
