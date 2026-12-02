# Roadmap: Nâng cấp laser_asking — Inspired by TubeHMI Architecture

**Date:** 2026-06-28
**Baseline:** laser_asking hiện tại (Qt6 C++, LinuxCNC linuxcncrsh, OCCT)
**Reference:** TubeHMI 3DCutAhead v7.0 (AheadTechs)

---

## Kiến trúc hiện tại vs Target

```
                    HIỆN TẠI                              TARGET (inspired TubeHMI)
                                          
┌──────────────────────────┐          ┌──────────────────────────────────────────┐
│ laser_asking (Qt6, C++)   │          │ laser_asking v2 (Qt6, C++)                │
│                           │          │                                          │
│ • Import STEP             │          │ • Import STEP/IGES/DXF                   │
│ • Recognize features      │          │ • Recognize + Bevel detect               │
│ • Generate toolpath       │          │ • Layer-based process mapping             │
│ • Export G-code (flat)    │          │ • Export G-code (subroutine structure)    │
│ • Machine control (basic) │          │ • Arc fitting (G02/G03)                  │
│ • Jog/Shutter/Blow        │          │ • G64 path blending                      │
│ • linuxcncrsh text        │          │ • Safety checks (range, Z height)        │
│                           │          │ • Custom buttons                          │
│ MISSING:                  │          │ • Nesting (basic)                         │
│ • Nesting                 │          │ • Process library (material/thickness)    │
│ • Arc fitting             │          │ • Simulation (animation playback)         │
│ • Layer mapping           │          │ • REST API (mobile monitoring)            │
│ • Safety M-codes          │          │ • OPC-UA (factory integration)            │
│ • Process library         │          │ • Multi-language                          │
│ • Subroutine G-code       │          │                                          │
└──────────────────────────┘          └──────────────────────────────────────────┘
         │                                           │
    linuxcncrsh                                 linuxcncrsh (hoặc Thrift sau này)
    TCP 5007                                    TCP 5007
         │                                           │
┌──────────────────────────┐          ┌──────────────────────────────────────────┐
│ LinuxCNC (standard)       │          │ LinuxCNC (tuned)                          │
│ • sim-9axis config        │          │ • Custom HAL config cho laser              │
│ • Default M-codes         │          │ • Custom M-codes (remapped)               │
│                           │          │ • G64 blending tuned                      │
│                           │          │ • Servo period optimized                  │
│                           │          │ • EtherCAT (Mesa hoặc custom)             │
└──────────────────────────┘          └──────────────────────────────────────────┘
```

---

## Phase 1: Quick Wins (1-2 ngày) 🔴

Thay đổi nhỏ, impact lớn. Không cần kiến trúc mới.

### 1.1 G-Code Header Enhancement

**File:** `src/postprocessor/custom/CustomPostProcessor.cpp`

```gcode
; --- Thêm vào header ---
G21                    ; Metric (mm)
G90                    ; Absolute mode
G64 P0.03 Q0.0001     ; Path blending — smooth corners
G92 X0 Y0 A0          ; Zero work coordinates (tùy workflow)
```

**Impact:** Motion mượt hơn tại corners, giảm vibration, chất lượng cắt tốt hơn.

### 1.2 Pre-Run Range Check

**File:** `src/ui/LinuxCncComm.cpp` hoặc `MainWindow.cpp`

Trước khi `Start`:
- Scan all machinePaths → tìm max/min X, A, Z
- Compare vs machine travel limits (từ config)
- Nếu out of range → warning dialog, block Start

**Impact:** Tránh crash khi program vượt soft limits.

### 1.3 G-Code Subroutine Hooks (basic)

```gcode
; --- Wrap mỗi feature ---
(Feature 1: Hole ø20)
o<layer_start> call
G01 X... A... F...
...
o<layer_end> call
```

User tạo `layer_start.ngc` / `layer_end.ngc` trên LinuxCNC chứa:
- Enable follow
- Set gas pressure
- Clear pins

**Impact:** Customizable per-machine mà không sửa CAM output.

---

## Phase 2: Core CAM Improvements (1-2 tuần) 🟡

### 2.1 Arc Fitting (G02/G03 Output)

**Concept:** Thay vì output hàng trăm G01 segments cho 1 circle, fit lại thành G02/G03.

**Algorithm:**
1. Scan consecutive G01 points
2. Try fit 3+ consecutive points vào arc (least-squares circle fit)
3. Nếu max deviation < `arcFitTolerance` (0.05mm) → output G02/G03 I J
4. Nếu không → giữ G01

**Files:**
- New: `src/postprocessor/ArcFitter.h/.cpp`
- Modify: `CustomPostProcessor.cpp` — call ArcFitter trước output

**Impact:** 
- File size giảm 50-80%
- Motion mượt hơn (controller interpolate arc natively)
- Đặc biệt quan trọng cho holes/circles

### 2.2 Layer-to-Process Mapping

**Concept:** Khác feature type → khác power/speed/gas.

```
Layer 1 (default): Power 100%, Speed 3000 mm/min, N2
Layer 2 (thin):    Power 60%, Speed 5000 mm/min, N2  
Layer 3 (thick):   Power 100%, Speed 1500 mm/min, O2
Layer 4 (mark):    Power 20%, Speed 8000 mm/min, Air
```

**Implementation:**
- Add `ProcessLayer` struct (power, speed, gas, duty, freq)
- Add layer assignment rules (by feature type, thickness, zone)
- PostProcessor emit layer-switch commands (M67 power change, F speed change)

**Files:**
- New: `src/core/process_layer.h`
- Modify: `src/core/process_params.h` — add layers array
- Modify: `CustomPostProcessor.cpp` — emit layer changes

### 2.3 Per-Feature Process Override

**Concept:** User click feature → override process params cho feature đó.

UI: Right-click feature → "Set Process" → Power/Speed/Gas override

**Files:**
- Modify: `src/core/cut_feature.h` — add optional `ProcessOverride`
- Modify: `src/ui/ParamsPanel.cpp` — per-feature editor
- Modify: `CustomPostProcessor.cpp` — check override before emit

---

## Phase 3: Production Features (2-4 tuần) 🟡

### 3.1 Process Library (Material Database)

**Concept:** Như TubeHMI `CreatePartParameter.xml` + `TubeKitSystemParameter.xml`

```
ProcessLibrary/
├── materials.json
│   ├── Mild Steel
│   │   ├── 1.0mm → {power: 800W, speed: 4000, gas: N2, pressure: 12bar}
│   │   ├── 1.5mm → {power: 1000W, speed: 3000, gas: N2, pressure: 14bar}
│   │   ├── 2.0mm → {power: 1200W, speed: 2500, gas: O2, pressure: 6bar}
│   │   └── 3.0mm → {power: 1500W, speed: 1800, gas: O2, pressure: 8bar}
│   ├── Stainless Steel
│   │   └── ...
│   └── Aluminum
│       └── ...
└── techniques.json    ← lead-in, micro-joint, corner params per material
```

**UI:** Dropdown "Material" + "Thickness" → auto-fill all params

### 3.2 Safety M-Codes

Implement tương đương TubeHMI:

| Feature | Implementation |
|---------|---------------|
| Range check (M276) | Pre-scan toolpath bounds vs machine limits |
| Z height check (M198) | Poll Z position before laser fire, alarm if too low |
| Chuck collision (M233) | Check X/A path vs chuck position |

### 3.3 Custom Buttons (16 slots)

**Concept:** User define macro buttons trên Machine Panel.

```cpp
struct CustomButton {
    int index;           // 1-16
    QString name;        // "Đổi khí N2"
    QString mdiCommand;  // "M64 P2"  
    bool latching;       // toggle vs momentary
    bool enabled;
};
```

**UI:** Settings dialog → Custom Buttons tab → Name + MDI command per slot.
Machine Panel hiện thêm row custom buttons.

### 3.4 Nesting (Basic)

**Concept:** Xếp N copies of same part lên 1 ống.

Phase đầu — simple linear nesting:
- Input: part length + quantity + tube length + gap distance
- Output: Y-offset array + modified G-code with feed advance

Không cần OR-Tools cho basic case — chỉ arithmetic.

---

## Phase 4: Communication Upgrade (1-2 tuần) 🟢

### 4.1 Upgrade từ linuxcncrsh → gRPC/Protobuf

**Lý do:**
- linuxcncrsh = text-based, slow parsing, no typing, no streaming
- gRPC = binary, fast, typed, bidirectional streaming
- TubeHMI dùng Thrift (similar concept)

**Approach:**
- Build gRPC server HAL component cho LinuxCNC (Python hoặc C)
- Define `.proto` service: JogService, ProgramService, StatusStream
- Replace `LinuxCncComm` TCP text → gRPC client

**Benefits:**
- Status streaming (không cần polling 100ms)
- Typed commands (compile-time check)
- Bidirectional (server push alarms)

### 4.2 LinuxCNC Custom HAL Config

Tạo HAL config chuyên cho laser tube:

```hal
# laser-tube.hal
loadrt motmod servo_period_nsec=1000000 num_joints=4

# Digital outputs
net laser-fire    => parport.0.pin-02
net laser-enable  => parport.0.pin-03
net gas-o2        => parport.0.pin-04
net gas-n2        => parport.0.pin-05
net follow-enable => parport.0.pin-06

# Analog output (laser power)
loadrt pwmgen output_type=1
net laser-power pwmgen.0.value <= motion.analog-out-00
```

### 4.3 Custom M-Code Remapping

```ini
# remapped M-codes in INI
[RS274NGC]
REMAP=M150 modalgroup=10 ngc=m150
REMAP=M151 modalgroup=10 ngc=m151
REMAP=M276 modalgroup=10 ngc=m276
```

Cho phép `process_start.ngc`, `layer_start.ngc` custom tương tự TubeHMI.

---

## Phase 5: Integration & Ecosystem (1-3 tháng) 🟢

### 5.1 REST API (Mobile Monitoring)

**Concept:** Embedded HTTP server trong laser_asking → mobile app xem status.

```
GET /api/status        → {position, state, progress, alarms}
GET /api/job           → {file, features, eta}
POST /api/control/pause
POST /api/control/resume
```

Qt có `QHttpServer` (Qt6.4+) hoặc dùng cpp-httplib.

### 5.2 OPC-UA (Factory Integration)

**Concept:** Expose machine status qua OPC-UA cho MES/SCADA.

```
ns=2;s=Machine.Status.State      → "Running"
ns=2;s=Machine.Position.X        → 123.456
ns=2;s=Machine.Laser.Power       → 1000
ns=2;s=Machine.Job.Progress      → 75%
```

Library: open62541 (C, MIT license) hoặc FreeOpcUa (C++).

### 5.3 Multi-Language (i18n)

**Concept:** Tương tự TubeHMI `LanguageTranslations.xml`

Qt đã có `QTranslator` + `.ts` files. Cần:
1. Wrap tất cả UI strings trong `tr("...")`
2. Generate `.ts` files
3. Translate (vi, en, zh ít nhất)

### 5.4 Report Generation

**Concept:** Production reports — cutting time, material usage, part count.

```
Report:
- Job: testv4.STEP
- Date: 2026-06-28
- Parts: 5/5 completed
- Material: Round tube ø60 × L500, Mild Steel 2.0mm
- Total cut length: 1234mm
- Total time: 3:45
- Gas usage: N2 estimated 0.5m³
```

Output: PDF (Qt PDF module) hoặc HTML.

---

## Phase 6: Advanced CAM (3-6 tháng) 🟢

### 6.1 Smart Draw (vẽ trực tiếp trên ống)

Tương tự TubesT Smart Draw — constraint-based 2D sketch trên unwrapped surface.

### 6.2 Full Nesting (OR-Tools)

Multi-part, rotation-aware, common-path optimization.
Google OR-Tools (MIT license) cho C++.

### 6.3 Bevel Recognition & Processing

Detect bevel angles từ STEP geometry → auto-assign process layers.
TubeHMI hỗ trợ 0°/30°/45° breakpoints.

### 6.4 Fly-Cut Mode

On-the-fly cutting (không dừng giữa features) cho small holes.
Giảm cycle time đáng kể cho parts nhiều lỗ nhỏ.

### 6.5 Digital Twin / Simulation

Full 3D machine simulation:
- Tube rotation animation
- Chuck position
- Head movement
- Collision preview

---

## Priority Matrix

| Feature | Impact | Effort | Priority |
|---------|--------|--------|----------|
| G64 path blending header | ⭐⭐⭐ | 5 min | **P0** |
| G21/G90 header | ⭐⭐ | 5 min | **P0** |
| Pre-run range check | ⭐⭐⭐ | 30 min | **P0** |
| Subroutine hooks (layer_start/end) | ⭐⭐⭐ | 1 hour | **P1** |
| Arc fitting (G02/G03) | ⭐⭐⭐⭐ | 2 days | **P1** |
| Process library (material DB) | ⭐⭐⭐ | 3 days | **P1** |
| Layer→Process mapping | ⭐⭐⭐ | 2 days | **P2** |
| Per-feature override | ⭐⭐ | 1 day | **P2** |
| Custom buttons (16 slots) | ⭐⭐ | 1 day | **P2** |
| Safety M-codes | ⭐⭐⭐ | 2 days | **P2** |
| Basic nesting (linear) | ⭐⭐⭐ | 3 days | **P2** |
| gRPC communication | ⭐⭐ | 1 week | **P3** |
| Custom HAL config | ⭐⭐⭐ | 2 days | **P3** |
| REST API | ⭐⭐ | 3 days | **P3** |
| OPC-UA | ⭐ | 1 week | **P4** |
| Multi-language | ⭐ | 3 days | **P4** |
| Smart Draw | ⭐⭐ | 1 month | **P5** |
| Full nesting (OR-Tools) | ⭐⭐⭐ | 2 weeks | **P4** |
| Bevel recognition | ⭐⭐ | 1 week | **P4** |
| Fly-cut mode | ⭐⭐⭐ | 1 week | **P3** |
| Digital twin | ⭐ | 1 month | **P5** |

---

## Implementation Order (đề xuất)

```
Week 1:  P0 (header, range check) + P1 start (subroutine hooks)
Week 2:  P1 (arc fitting)
Week 3:  P1 (process library) + P2 start (layer mapping)
Week 4:  P2 (per-feature override, custom buttons)
Month 2: P2 (safety, nesting) + P3 (fly-cut, HAL config)
Month 3: P3 (gRPC, REST API)
Month 4+: P4/P5 (OPC-UA, nesting advanced, bevel, Smart Draw)
```

---

## Technical Debt to Address

1. **Remove debug qDebug()** trong `sendCommand()` — flood console
2. **Remove deprecated `setFlood`/`setMist`** — replaced by blow()/o2()
3. **Separate toolpath shapes from boundary shapes** — comment in code acknowledges this
4. **Thread safety** — `LinuxCncComm` blocking calls vs Qt event loop
5. **Error handling** — sendCommand() không check response for "error"
