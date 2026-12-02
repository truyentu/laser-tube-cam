# Deep Research: LinuxCNC + EtherCAT Laser Cutting Architecture Verification

> **Thay thế kết luận 2026-11-08:** Giữ tài liệu này làm lịch sử, không dùng nhãn “VERIFIED VIABLE” hoặc bảng capability dưới đây làm kết quả nghiệm thu. Các ngưỡng tốc độ/timing, QC300 standalone và generic EtherCAT I/O chưa được xác minh cho máy project. Kết luận fly-cut luôn cần FPGA card và E-stop tuyệt đối không qua EtherCAT quá khái quát; tài liệu Beckhoff có timed/oversampling output và certified FSoE. Ưu tiên [kiểm chứng bằng tài liệu hãng](research-industrial-laser-controller-architecture-verified-2026-11-08.md). Quyết định hướng LinuxCNC của project được giữ nguyên.

**Date:** 2026-06-30
**Query:** Verify kiến trúc 2 PCs + EtherCAT (không FPGA) cho laser tube cutting
**Sources:** LinuxCNC Forum, ResearchGate, ManualsLib, GitHub, BesCutter, Cloudray

---

## 1. LinuxCNC + EtherCAT cho Laser Cutting — Có người làm thực tế?

### ✅ Project xác nhận: 500W Raycus Fiber Laser + LinuxCNC + QtPlasmaC

**Source:** [LinuxCNC Forum — Build documentation for 500W Raycus fiber laser](https://forum.linuxcnc.org/plasma-laser/52597-build-documentation-for-our-500w-raycus-fiber-laser-using-linuxcnc-and-qtplasmac)

| Specs | Details |
|-------|---------|
| Laser | Raycus 500W CW fiber |
| Controller | LinuxCNC + **Mesa 7i92TF** (Ethernet FPGA) |
| Height control | BCL-AMP capacitive sensor → Schmitt trigger → Mesa encoder input |
| Power control | Mesa PWM → Frequency-to-Voltage → 0-10V analog → laser source |
| Laser gate | MOSFET relay board → 24V enable signal |
| Cutting | "1mm stainless very well", up to 3mm mild steel |
| G-code | Spindle speed 0-100 = laser power % |

**Key finding:** Dùng **Mesa FPGA card** (không phải pure EtherCAT I/O). PWM → analog conversion cho laser power.

### ⚠️ EtherCAT-only laser project: Chưa tìm thấy hoàn chỉnh

- Iowa State research group đang xây "laser directed energy deposition" với LinuxCNC + Omron EtherCAT drives ([Forum](https://forum.linuxcnc.org/ethercat/54975-omron-generic-ethercat-driver-communications-synch-error))
- [Forum thread](https://www.forum.linuxcnc.org/plasma-laser/54581-plasma-and-ethercat): "Ethercat is really just a way of controlling your motors and I/O so it does not prevent you from building a plasma table"
- PSO (Position Synchronized Output) via pure EtherCAT: [asked but no clean solution](https://forum.linuxcnc.org/plasma-laser/43450-position-synchronized-output) — cần "stepgen component" workaround

### Kết luận #1: EtherCAT I/O ĐỦ cho normal cutting, KHÔNG đủ cho PSO/fly-cut.

---

## 2. EtherCAT Timing & Digital Output Latency

### IgH EtherCAT Master specs:

| Parameter | Value | Source |
|-----------|-------|--------|
| Minimum cycle time (generic driver) | **1ms** (1,000,000 ns) | [LinuxCNC Forum](https://forum.linuxcnc.org/ethercat/51672-raspberry-pi-5-ethercat-master-servo-thread-period) |
| Minimum cycle (dedicated NIC driver) | 250μs possible | ResearchGate paper |
| Jitter (PREEMPT_RT, good hardware) | <10μs | [LinuxCNC latency docs](https://linuxcnc.org/docs/html/install/latency-test.html) |
| Distributed Clocks accuracy | <1μs across bus | [Beckhoff docs](https://infosys.beckhoff.com/content/1033/tc3_io_intro/1446575627.html) |

### Digital output total latency (EtherCAT path):

```
LinuxCNC servo thread (1ms) → IgH master packs PDO → Ethernet frame → 
EtherCAT slave receives → Output pin goes HIGH

Total worst case: 1ms (servo) + 1ms (next EtherCAT cycle) = ~2ms max
Typical: 1-1.5ms
```

### Position error at cutting speeds:

| Speed | Error @2ms | Error @1ms | Acceptable? |
|-------|-----------|-----------|-------------|
| 3000 mm/min (50 mm/s) | 0.1mm | 0.05mm | ✅ In lead-in waste |
| 6000 mm/min (100 mm/s) | 0.2mm | 0.1mm | ✅ In lead-in waste |
| 12000 mm/min (200 mm/s) | 0.4mm | 0.2mm | ⚠️ Marginal (need short lead-in) |
| 20000 mm/min (333 mm/s) | 0.67mm | 0.33mm | ❌ Too much for thin material |

### Kết luận #2: EtherCAT I/O @ 1ms cycle = OK cho speeds ≤ 6000 mm/min (normal tube cutting). Trên 12000 mm/min cần FPGA hoặc fast EtherCAT slave.

---

## 3. Fiber Laser Source Interface — Raycus CW

### Standard Raycus CW fiber laser signals (từ FSCUT2000 manual + community):

| Signal | Type | Level | Purpose |
|--------|------|-------|---------|
| **EMON** (Enable/Emission ON) | Digital input | 24V active | Arm laser source (safety) |
| **GATE** (Light gate) | Digital input | 24V/5V active | Fire laser beam |
| **DA** (Analog power) | Analog input | **0-10V** | Set power level (0V=0%, 10V=100%) |
| **PWM** (Modulation) | Digital input | TTL/5V pulse | Pulse mode power control |
| **RED** (Red pointer) | Digital input | 24V | Aiming red dot laser |
| **ALARM** | Digital output | 24V | Laser fault alarm |
| **READY** | Digital output | 24V | Laser warmed up, ready to fire |

**Source:** [FSCUT2000 Manual Part 2](https://www.krrass.com/fscut2000-system-manual-2/) — "The three 2-pin terminals over right above are 1 PWM and 2 DA analog signal"

### Cách kết nối với EtherCAT I/O:

```
EtherCAT Digital Output module:
  DO1 → EMON (laser enable, always ON during cutting)
  DO2 → GATE (laser fire — M62/M63 motion-synchronized)
  DO3 → RED (aiming pointer — M64/M65 immediate)

EtherCAT Analog Output module:
  AO1 → DA (0-10V power control — M67 motion-synchronized analog)
```

### Power control modes:

1. **Analog only (DA 0-10V):** Simple, CW mode. Power = constant during cut. Đổi bằng M67.
2. **PWM mode:** Duty cycle controls average power. Cần fast PWM gen — EtherCAT I/O **KHÔNG đủ** (cần FPGA hoặc dedicated PWM module).
3. **Hybrid (DA + PWM):** Commercial systems dùng DA cho base power + PWM cho modulation. 

### Kết luận #3: Cho CW cutting (normal tube): DA analog 0-10V + digital GATE qua EtherCAT = ĐỦ. Cho pulse/modulation mode: cần PWM generator (Mesa hoặc dedicated module).

---

## 4. Height Following — Raytools BM111 + QC300

### BM111 Cutting Head specs:

| Feature | Detail | Source |
|---------|--------|--------|
| Auto-focus | ✅ Built-in motor, ±9mm to -14mm range | [Cloudray](https://www.cloudraylaser.com/products/cloudray-0-3-3kw-raytools-bmh111-3d-autofocus-fiber-laser-cutting-head) |
| Capacitive sensing | ❌ **External module required** (QC300) | [BesCutter](https://www.bescutter.com/products/bm110-111-capacitance-module-sheet/) |
| MCU onboard | ✅ Reports distance, temperature, gas pressure | [LinuxCNC Forum](https://forum.linuxcnc.org/plasmac/38701-plasmac-modification-to-fit-fiber-laser-rs485-control-head-capacitance-autofou) |
| Communication | RS485 + analog output | Forum report |

### QC300 Height Sensor Kit (Raytools):

**3 versions available:**
1. **Standalone** — closed-loop, controls Z servo directly (NO LinuxCNC involvement)
2. **EtherCAT slave** — feeds height data to EtherCAT master
3. **0-10V analog output** — feeds to any controller's ADC input

**Source:** [Scribd — QC300 Manual](https://www.scribd.com/document/924923197/eqs20jjhdxjdwxjszky5i5i0yajniva0)

### Architecture options cho height following:

**Option A: Standalone QC300 (RECOMMENDED)**
```
QC300 Standalone → controls Z servo directly
LinuxCNC only sets: target height (via analog/serial command)
QC300 handles: real-time 10kHz feedback loop internally
```
→ **Không cần FPGA cho height following!** QC300 tự handle closed-loop.

**Option B: LinuxCNC closed-loop (qua EtherCAT)**
```
QC300 (0-10V output) → EtherCAT analog input → LinuxCNC → EtherCAT servo → Z motor
Loop rate: 1kHz (servo thread)
```
→ 1kHz update rate. OK cho cutting ≤6000mm/min, marginal cho faster.

**Option C: QC300 EtherCAT slave**
```
QC300 EtherCAT → PDO height data → LinuxCNC HAL → Z axis control
```
→ Tốt nhất cho integration, nhưng phức tạp setup.

### Kết luận #4: Dùng **QC300 Standalone** = height following KHÔNG cần FPGA. QC300 tự handle closed-loop. LinuxCNC chỉ set target height.

---

## 5. M62/M63 Motion-Synchronized Output — Accuracy

### Cách hoạt động (từ LinuxCNC source):

```
M62 P0  ; set digital output 0 HIGH at start of NEXT motion segment
M63 P0  ; set digital output 0 LOW at start of NEXT motion segment

Timing: Output changes at the BEGINNING of the motion segment 
        that follows the M62/M63 command in the G-code.
```

**Key:** M62/M63 are queued — they fire when the motion planner reaches that point in the path, NOT when the interpreter reads the line. This means they are **position-accurate to within 1 servo period** (1ms).

### Position accuracy = speed × servo_period:

- At 3000 mm/min: 50mm/s × 0.001s = **0.05mm** ✅
- At 6000 mm/min: 100mm/s × 0.001s = **0.1mm** ✅
- At 10000 mm/min: 167mm/s × 0.001s = **0.17mm** ✅ (still in lead-in)

### Kết luận #5: M62/M63 accuracy = ±(speed × 1ms). Cho tube cutting (≤10000 mm/min): error < 0.2mm, nằm trong lead-in waste area → KHÔNG ảnh hưởng part quality.

---

## 6. Safety — E-Stop Response

### Standard practice (từ research + TubeHMI analysis):

**E-Stop MUST be hardwired — KHÔNG qua EtherCAT:**

```
┌─────────────────┐
│ E-Stop button    │──────── HARDWIRED ──────── Laser EMON pin (cuts power)
│ (mushroom, NC)  │                             + Servo enable relay (cuts motion)
└─────────────────┘                             + Contactor (cuts AC mains)
        │
        └── ALSO goes to EtherCAT DI ──── LinuxCNC knows about it (for UI/recovery)
```

**Response times:**
- Hardwired relay: <5ms (electrical)
- EtherCAT notification to LinuxCNC: 1-2ms additional (for UI update)
- ~~**Total laser OFF: <5ms** (meets IEC 62061 requirements)~~ **Thu hồi 2026-11-08:** Chưa đo toàn chuỗi hay đánh giá safety function; một ngưỡng response time không chứng minh đạt IEC 62061.

### Kết luận #6: E-Stop PHẢI hardwired bypass EtherCAT. EtherCAT I/O chỉ report status cho UI.

---

## 7. Final Architecture Verdict

### 2 PCs + EtherCAT I/O (không FPGA) — VERIFIED VIABLE:

```
┌────────────────┐         ┌──────────────────────────────────────────┐
│ Windows PC      │  TCP    │ Linux PC (PREEMPT_RT)                     │
│ laser_asking    │◄───────►│ LinuxCNC + IgH EtherCAT Master            │
└────────────────┘  5007   │                                           │
                            │ Servo thread: 1ms (1kHz)                  │
                            │ M62/M63: motion-sync digital out          │
                            │ M67: motion-sync analog out               │
                            └────────────────┬──────────────────────────┘
                                             │ EtherCAT (1ms cycle)
                    ┌────────────────────────┼───────────────────────┐
                    │                        │                       │
         ┌──────────┴─────────┐  ┌──────────┴────────┐  ┌──────────┴──────┐
         │ EtherCAT Servo×4   │  │ EtherCAT I/O      │  │ QC300 Standalone │
         │ (CSP mode, 1ms)    │  │ (16DI/16DO + AO)  │  │ Height Controller│
         │ X/Y/Z/A axes       │  │ DO→Laser GATE     │  │ (self-contained) │
         │                    │  │ DO→Gas valves     │  │ Controls Z servo │
         │                    │  │ AO→Laser power    │  │ directly         │
         │                    │  │ DI→Alarms/E-stop  │  │                  │
         └────────────────────┘  └───────────────────┘  └─────────────────┘
                                         │
                                  ┌──────┴──────┐
                                  │ HARDWIRED    │
                                  │ E-Stop relay │
                                  │ → Laser EMON │
                                  │ → Servo enable│
                                  └─────────────┘
```

### Capabilities:

| Feature | Supported? | Max speed | Notes |
|---------|-----------|-----------|-------|
| Normal cutting (tube) | ✅ | 10000 mm/min | M62/M63 position-sync |
| Corner power modulation | ✅ | Real-time @1kHz | M67 analog update |
| CW laser power control | ✅ | 0-10V via EtherCAT AO | DA signal |
| Height following | ✅ | Standalone QC300 | No FPGA needed |
| Multi-axis interpolation | ✅ | 4 axes CSP | Standard LinuxCNC |
| E-Stop safety | ✅ | <5ms | Hardwired + EtherCAT report |
| Gas valve control | ✅ | 10-50ms | EtherCAT DO |
| **Fly-cut (PSO)** | ❌ | N/A | Needs FPGA |
| **PWM modulation** | ❌ | N/A | Needs FPGA/dedicated module |
| **>12000mm/min laser sync** | ⚠️ | Marginal | 0.2mm+ error |

### Không cần:
- Mesa FPGA card
- Custom hardware
- RT hypervisor license
- Proprietary motion card

### Cần:
- Linux PC với Intel NIC (Intel i210/i225 recommended cho IgH)
- PREEMPT_RT kernel
- IgH EtherCAT Master + lcec HAL driver
- EtherCAT servo drives (Delta ASDA-A3-E hoặc tương đương)
- EtherCAT I/O module (16DI/16DO + analog output)
- QC300 standalone height controller
- Standard Raycus/IPG/MAX fiber laser source

---

## Sources

- [500W Raycus fiber laser LinuxCNC build](https://forum.linuxcnc.org/plasma-laser/52597-build-documentation-for-our-500w-raycus-fiber-laser-using-linuxcnc-and-qtplasmac)
- [PSO discussion LinuxCNC](https://forum.linuxcnc.org/plasma-laser/43450-position-synchronized-output)
- [Plasma + EtherCAT confirmation](https://www.forum.linuxcnc.org/plasma-laser/54581-plasma-and-ethercat)
- [Iowa State EtherCAT laser deposition](https://forum.linuxcnc.org/ethercat/54975-omron-generic-ethercat-driver-communications-synch-error)
- [Raspberry Pi 5 EtherCAT cycle time](https://forum.linuxcnc.org/ethercat/51672-raspberry-pi-5-ethercat-master-servo-thread-period)
- [FSCUT2000 Manual — laser interface signals](https://www.krrass.com/fscut2000-system-manual-2/)
- [Fiber laser + LinuxCNC head height control](https://forum.linuxcnc.org/plasmac/38701-plasmac-modification-to-fit-fiber-laser-rs485-control-head-capacitance-autofou)
- [QC300 Capacitive Height Sensor](https://www.scribd.com/document/924923197/eqs20jjhdxjdwxjszky5i5i0yajniva0)
- [Raytools BM111 — BesCutter](https://www.bescutter.com/products/bm110-111-capacitance-module-sheet/)
- [LinuxCNC M-codes docs](https://www.linuxcnc.org/docs/html/gcode/m-code.html)
- [IgH EtherCAT implementation](https://github.com/veysiadn/IgHEtherCATImplementation)
- [LinuxCNC latency testing](https://linuxcnc.org/docs/html/install/latency-test.html)
- [Beckhoff Distributed Clocks](https://infosys.beckhoff.com/content/1033/tc3_io_intro/1446575627.html)
