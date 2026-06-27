# Research: LinuxCNC Fiber Laser Control via EtherCAT

**Date:** 2026-06-27
**Query:** LinuxCNC có cơ chế gì chuyên biệt để điều khiển laser fiber?
**Sources:** LinuxCNC Forum, LinuxCNC docs, Intel ECI docs, Maker Forums

---

## 1. Kiến trúc tín hiệu điều khiển Fiber Laser

Fiber laser công nghiệp (Raycus, IPG, MAX, nLIGHT...) nhận **3 tín hiệu**:

| Signal | Mô tả | Loại | Hardware output |
|--------|--------|------|-----------------|
| **Power** | Mức công suất laser (0-100%) | 0-10V Analog | Mesa DAC / EtherCAT Analog module |
| **Modulation** | Bật/tắt beam (gate) | 24V Digital | EtherCAT Digital I/O |
| **Enable** | Arm/ready laser source | 24V Digital | EtherCAT Digital I/O |

**Raycus "AD" mode** (phổ biến): 0-10V analog = power, 24V modulation = gate, 24V enable = arm.

---

## 2. G-code Commands — Motion-Synchronized vs Immediate

### Motion-Synchronized (QUAN TRỌNG cho laser cutting)

Lệnh **queued** — thực thi CHÍNH XÁC tại điểm trong trajectory, đồng bộ với chuyển động:

| M-code | Chức năng | Ứng dụng laser |
|--------|-----------|----------------|
| `M62 Pn` | Digital output ON, queued | Laser modulation ON tại điểm pierce |
| `M63 Pn` | Digital output OFF, queued | Laser OFF tại cuối cut |
| `M67 En Qv` | Analog output set value, queued | Thay đổi power giữa segments |

### Immediate (không đồng bộ)

| M-code | Chức năng | Ứng dụng |
|--------|-----------|-----------|
| `M64 Pn` | Digital output ON, immediate | Laser enable (arm) trước job |
| `M65 Pn` | Digital output OFF, immediate | Laser disable sau job |
| `M68 En Qv` | Analog output, immediate | Set power trước motion |

### Spindle-based (alternative, đơn giản hơn)

| M-code | Chức năng | Ứng dụng |
|--------|-----------|-----------|
| `M3 Sxxx` | Spindle ON, speed = S | Laser ON, power = S/S_MAX |
| `M5` | Spindle OFF | Laser OFF |

**Nhược điểm spindle approach:** M3/M5 break blending (dừng motion), không thay đổi power mid-motion.

---

## 3. Phương pháp điều khiển — So sánh

### Phương pháp A: Spindle (hiện tại trong code)

```gcode
M3 S1000        ; laser on, full power
G1 X100 F3000   ; cut
M5              ; laser off
```

**Pros:** Đơn giản, tương thích nhiều controller
**Cons:** M3/M5 phá vỡ motion blending, không sync chính xác, không thay đổi power mid-cut

### Phương pháp B: M67 + M62/M63 (production laser cutting)

```gcode
M67 E0 Q80      ; set power 80% (queued — sync with motion)
M62 P0          ; modulation ON (queued — sync)
G1 X100 F3000   ; cut — power changes AT this point
M63 P0          ; modulation OFF (queued — sync)
M67 E0 Q0      ; power to 0
```

**Pros:** 
- Power thay đổi CHÍNH XÁC tại điểm motion (không delay)
- Không break blending — motion liên tục
- Cho phép thay đổi power per-segment (corner, lead-in, different thickness)
- Gas control cũng sync (M62 P1 cho O2, M62 P2 cho air)

**Cons:** G-code phức tạp hơn, PostProcessor phải handle

### Quyết định: **Phương pháp B** cho production

---

## 4. HAL Pin Mapping (EtherCAT)

```
┌─────────────────────────────────────────────────────────┐
│ LinuxCNC G-code                                          │
│   M67 E0 Q80 → motion.analog-out-00 = 80               │
│   M62 P0     → motion.digital-out-00 = TRUE             │
│   M62 P1     → motion.digital-out-01 = TRUE (gas)       │
└────────────────────────┬────────────────────────────────┘
                         │ HAL connections
┌────────────────────────▼────────────────────────────────┐
│ HAL file (.hal)                                          │
│   net laser-power motion.analog-out-00 => scale.0.in    │
│   net laser-power-scaled scale.0.out => lcec.0.5.aout-0 │
│   net laser-mod motion.digital-out-00 => lcec.0.5.dout-0│
│   net gas-o2 motion.digital-out-01 => lcec.0.5.dout-1   │
│   net gas-air motion.digital-out-02 => lcec.0.5.dout-2  │
└────────────────────────┬────────────────────────────────┘
                         │ EtherCAT bus
┌────────────────────────▼────────────────────────────────┐
│ EtherCAT Slaves                                          │
│   Slave 0-3: Servo drives (X, Y, Z, A axes)            │
│   Slave 4:   Digital I/O module (16 DI + 16 DO)         │
│              → DO0: Laser Modulation (24V)               │
│              → DO1: Gas O2 valve (24V)                   │
│              → DO2: Gas Air valve (24V)                  │
│              → DO3: Laser Enable (24V)                   │
│   Slave 5:   Analog output module (4ch, 0-10V)          │
│              → AO0: Laser Power (0-10V = 0-100%)         │
└─────────────────────────────────────────────────────────┘
```

---

## 5. G-code Output Pattern cho Tube Laser

### Pierce Sequence

```gcode
; --- Pierce ---
M67 E0 Q0        ; power = 0 (safe)
G0 X50.000 A90.000  ; rapid to pierce position
M67 E0 Q100      ; pierce power 100%
M62 P1            ; gas O2 ON (sync)
M62 P0            ; laser modulation ON (sync)
G4 P0.2           ; pierce dwell 200ms
M67 E0 Q80       ; reduce to cutting power
```

### Cutting

```gcode
; --- Cut (power stays at 80%, modulation stays ON) ---
G1 X55.000 A92.000 F3000
G1 X60.000 A95.000 F3000
```

### Corner Slow-down

```gcode
; --- Corner: reduce speed + power ---
M67 E0 Q50       ; reduce power at corner
G1 X65.000 A100.000 F1500  ; slow feed
M67 E0 Q80       ; restore power
G1 X70.000 A105.000 F3000  ; resume speed
```

### Micro-Joint

```gcode
; --- Micro-joint gap: laser OFF, traverse, laser ON ---
M63 P0            ; modulation OFF (sync)
G1 X72.000 A107.000 F3000  ; traverse gap (no cutting)
M62 P0            ; modulation ON (sync)
G1 X75.000 A110.000 F3000  ; resume cutting
```

### End of Feature

```gcode
; --- End cut ---
M63 P0            ; modulation OFF (sync)
M63 P1            ; gas O2 OFF (sync)
M67 E0 Q0        ; power to 0
```

### Program Structure

```gcode
%
O1000 (TUBE-LASER-JOB)
G21 G90 G94       ; metric, absolute, feed/min
G0 X0 A0          ; home position
M64 P3            ; laser ENABLE (immediate, arm source)

; [Feature 1: pierce + cut + end]
; [Feature 2: pierce + cut + end]
; ...

M65 P3            ; laser DISABLE (immediate, disarm)
M65 P0            ; modulation OFF (safety)
M67 E0 Q0        ; power to 0 (safety)
G0 X0 A0          ; return home
M2                ; program end
%
```

---

## 6. Velocity-Proportional Power (Advanced)

LinuxCNC **KHÔNG** có built-in "laser mode" như GRBL ($32=1). Workarounds:

### Option A: HAL component (real-time)
```
motion.current-vel → mult2.in0
                     mult2.in1 = scale_factor
                     mult2.out → lcec.0.5.aout-0
```
Power tỉ lệ với velocity — tự động giảm power khi giảm tốc (corner).

### Option B: PostProcessor pre-calculate
Tính power per segment dựa trên feedrate trong G-code:
```gcode
G1 X100 F3000    ; full speed → M67 E0 Q80
G1 X105 F1500    ; half speed → M67 E0 Q40 (proportional)
```

### Option C: Adaptive Feed (M52)
```gcode
M52 P1           ; enable adaptive feed
; HAL: analog-out → adaptive-feed → velocity scale
```

**Cho tube cutting:** Option B (PostProcessor) là practical nhất — tính toán offline, deterministic.

---

## 7. EtherCAT System Architecture

```
┌───────────────────────────────────────┐
│ PC (Debian 12 + PREEMPT_RT kernel)    │
│   LinuxCNC 2.9+                       │
│   IgH EtherCAT Master                │
│   lcec (LinuxCNC-EtherCAT HAL driver)│
└──────────┬────────────────────────────┘
           │ Ethernet (EtherCAT)
┌──────────▼────────────────────────────┐
│ EtherCAT Slave 0: X-axis servo drive  │
│ EtherCAT Slave 1: A-axis servo drive  │
│ EtherCAT Slave 2: Z-axis servo drive  │
│ EtherCAT Slave 3: Y-axis servo drive  │
│ EtherCAT Slave 4: Digital I/O (Beckhoff EL1809/EL2809) │
│ EtherCAT Slave 5: Analog Out (Beckhoff EL4004)         │
│ EtherCAT Slave 6: Analog In (Beckhoff EL3004) [optional]│
└───────────────────────────────────────┘
```

### Software stack:
- **Kernel:** Debian 12 + PREEMPT_RT patch (hoặc xenomai)
- **EtherCAT Master:** IgH EtherCAT Master (GPLv2)
- **HAL driver:** `lcec` (LinuxCNC-EtherCAT component)
- **LinuxCNC:** 2.9+ (master branch cho EtherCAT best support)
- **Config:** XML file define slave topology + HAL file wire pins

---

## 8. Ảnh hưởng tới Project laser_asking

### PostProcessor cần update

| Hiện tại (M3/M5) | Cần chuyển sang (M62/M63/M67) |
|-------------------|-------------------------------|
| `M3 S1000` | `M67 E0 Q100` + `M62 P0` |
| `M5` | `M63 P0` + `M67 E0 Q0` |
| `M10` (custom pierce) | `M62 P0` + `G4 Px` |
| `M11` (custom off) | `M63 P0` |

### HAL pin assignment convention

| Digital Out | Chức năng |
|------------|-----------|
| `motion.digital-out-00` | Laser Modulation (gate) |
| `motion.digital-out-01` | Gas O2 valve |
| `motion.digital-out-02` | Gas Air valve |
| `motion.digital-out-03` | Laser Enable (arm) |

| Analog Out | Chức năng |
|-----------|-----------|
| `motion.analog-out-00` | Laser Power (0-100 → 0-10V) |

### G-code reference in PostProcessor config

```cpp
struct PostProcessorConfig {
    // M-codes (motion-synchronized)
    std::string laserModOn = "M62 P0";    // queued laser gate ON
    std::string laserModOff = "M63 P0";   // queued laser gate OFF
    std::string laserPower = "M67 E0 Q";  // + value (0-100)
    std::string gasO2On = "M62 P1";
    std::string gasO2Off = "M63 P1";
    std::string gasAirOn = "M62 P2";
    std::string gasAirOff = "M63 P2";
    
    // Immediate (program start/end)
    std::string laserEnableOn = "M64 P3";
    std::string laserEnableOff = "M65 P3";
};
```

---

## 9. Kết luận

| Aspect | Decision |
|--------|----------|
| Power control method | **M67 E0 Qxx** (motion-synchronized analog, 0-100%) |
| Laser ON/OFF | **M62/M63 P0** (motion-synchronized digital, modulation gate) |
| Gas control | **M62/M63 P1** (O2), **M62/M63 P2** (Air) |
| Laser arm/disarm | **M64/M65 P3** (immediate, program start/end only) |
| Hardware | EtherCAT: servo drives + Beckhoff I/O + Analog modules |
| Corner handling | PostProcessor output M67 giảm power + giảm F |
| No built-in laser mode | PostProcessor pre-calculate power per segment |
| linuxcncrsh still works | Cho MDI, jog, program load/run — không ảnh hưởng |

---

## 10. Laser Gate Switching Speed — Timing Analysis

### Câu hỏi: LinuxCNC có đủ nhanh để bật/tắt laser cho cutting không?

### Chuỗi timing (từ G-code → laser output)

```
G-code M62 P0 (laser ON, queued)
    ↓ trajectory planner (đồng bộ với vị trí motion)
    ↓
LinuxCNC servo thread (1ms default, configurable 250µs-1ms)
    ↓
EtherCAT bus cycle (250µs - 1ms, configurable)
    ↓
Digital output module (Beckhoff EL2808: ~1µs switching)
    ↓
Fiber laser modulation response (<10µs cho Raycus/IPG)
```

### Timing tại từng layer

| Layer | Latency | Configurable? |
|-------|---------|---------------|
| Fiber laser hardware | <10 µs | Không (hardware spec) |
| EtherCAT DO switching | ~1 µs | Không (hardware) |
| EtherCAT bus cycle | 250µs - 1ms | Có (ethercat.conf) |
| **LinuxCNC servo thread** | **1ms (default)** | **Có (INI: SERVO_PERIOD)** |
| Trajectory planner sync | 0 (queued at exact position) | N/A |

**Bottleneck = LinuxCNC servo period (1ms)**

M62/M63 được queued trong trajectory planner — output thay đổi TẠI servo cycle gần nhất với vị trí target. Worst-case delay = 1 servo period.

### Position error do 1ms delay

| Feedrate | Velocity | 1ms error | Chấp nhận? |
|----------|----------|-----------|------------|
| 1000 mm/min | 17 mm/s | 0.017 mm | ✓ Excellent |
| 3000 mm/min | 50 mm/s | **0.05 mm** | ✓ OK (kerf 0.1-0.3mm) |
| 6000 mm/min | 100 mm/s | **0.1 mm** | ✓ Acceptable |
| 10000 mm/min | 167 mm/s | **0.17 mm** | ⚠ Borderline |
| 20000 mm/min | 333 mm/s | **0.33 mm** | ✗ Need faster servo |

### Fiber laser modulation specs

| Laser Source | Modulation Freq | Response Time | Mode |
|--------------|----------------|---------------|------|
| Raycus CW | 20-80 kHz | <50 µs | Gate ON/OFF |
| Raycus QCW | 0-5000 Hz | <10 µs | Pulse mode |
| IPG YLR | 5-50 kHz | <10 µs | Gate/Analog |
| MAX | 20-80 kHz | <50 µs | Gate ON/OFF |

→ Laser hardware KHÔNG phải bottleneck. Response <50µs << servo period 1ms.

### Cách giảm servo period (nếu cần tốc độ cao hơn)

```ini
# INI file
[EMCMOT]
SERVO_PERIOD = 500000    ; 500µs (nửa default)
# hoặc
SERVO_PERIOD = 250000    ; 250µs (cần PC mạnh + PREEMPT_RT tuned)
```

**Yêu cầu:** 
- CPU latency <25µs (test với `latency-test`)
- BIOS: disable C-states, hyperthreading, power saving, turbo boost
- Dedicated RT core (isolcpus)
- EtherCAT cycle phải khớp (hoặc nhỏ hơn) servo period

### Kết luận

| Scenario | Servo Period | Max Feedrate (error ≤0.1mm) | Phù hợp? |
|----------|-------------|----------------------------|-----------|
| Default | 1ms | 6000 mm/min | ✓ Tube cutting thường |
| Tuned | 500µs | 12000 mm/min | ✓ High-speed thin tube |
| Aggressive | 250µs | 24000 mm/min | ✓ Ultra-fast (cần HW tốt) |

**Cho project laser_asking:**
- Tube cutting feedrate thường 1000-6000 mm/min → **servo period 1ms (default) đủ tốt**
- M62/M63 đồng bộ trajectory → laser ON/OFF tại đúng vị trí, error ≤0.05mm @ 3000mm/min
- **KHÔNG cần** PWM tốc độ cao hay special hardware cho gate signal
- Fiber laser nhận: analog 0-10V (power, liên tục) + digital gate (ON/OFF, 1ms OK)

---

## 11. Cách tăng Feedrate — Phân tích giới hạn thực tế

### Position error chỉ ảnh hưởng tại điểm ON/OFF

Trong lúc **đang cắt liên tục** (laser đã ON), feedrate KHÔNG bị giới hạn bởi servo period — laser vẫn ON, motion chạy bình thường. Error 1ms chỉ xảy ra tại:
- Điểm pierce (laser ON)
- Điểm kết thúc cut (laser OFF)
- Micro-joint boundaries
- Corner power change (M67)

→ **Trong 95% thời gian cutting, feedrate không bị giới hạn bởi servo timing.**

### Giới hạn thực tế của feedrate

| Yếu tố | Giới hạn bởi | Cách tăng |
|---------|-------------|-----------|
| **Servo max velocity** | Drive + motor specs | Chọn servo mạnh hơn |
| **Công suất laser vs thickness** | F ∝ Power / (thickness × kerf) | Tăng power laser |
| **Gia tốc (acceleration)** | Profile có nhiều corner → giảm tốc | Tăng accel trong INI |
| **EtherCAT cycle** | 1ms default | Giảm xuống 250µs |
| **Servo period** | Chỉ ảnh hưởng ON/OFF points | Giảm xuống 500/250µs |
| **Trajectory blending** | Dừng giữa segments | Enable arc blend |

### A. Tăng hardware performance (INI config)

```ini
# Axes — cho phép velocity/accel cao hơn
[AXIS_X]
MAX_VELOCITY = 333.33          ; 20000 mm/min
MAX_ACCELERATION = 5000        ; mm/s² (quan trọng cho corner)

[AXIS_A]
MAX_VELOCITY = 6000            ; 360000 °/min
MAX_ACCELERATION = 20000       ; °/s²
```

### B. Giảm servo period

```ini
[EMCMOT]
SERVO_PERIOD = 500000          ; 500µs → ON/OFF precision gấp đôi
; hoặc
SERVO_PERIOD = 250000          ; 250µs (cần PC mạnh + PREEMPT_RT tuned)
```

Yêu cầu:
- CPU latency <25µs (test với `latency-test`)
- BIOS: disable C-states, hyperthreading, power saving, turbo boost
- Dedicated RT core (isolcpus)
- EtherCAT cycle phải khớp hoặc nhỏ hơn servo period

### C. Trajectory planner blending (quan trọng nhất cho tốc độ thực tế)

```ini
[TRAJ]
ARC_BLEND_ENABLE = 1              ; smooth blending between segments
ARC_BLEND_FALLBACK_ENABLE = 1     ; fallback nếu arc blend fail
ARC_BLEND_OPTIMIZATION_DEPTH = 50 ; look-ahead 50 segments
; G64 P0.01 Q0.01 trong G-code → path tolerance 0.01mm
```

→ Motion KHÔNG giảm tốc đến 0 giữa các segments → feedrate thực tế tăng 30-50%.

### D. G-code offset compensation (advanced PostProcessor)

```gcode
; Offset M62 TRƯỚC vị trí thực tế để bù servo delay
; offset = feedrate × servo_period
; Ví dụ: 6000mm/min × 1ms = 0.1mm offset

G1 X99.900 A...           ; M62 placed 0.1mm before actual ON point
M62 P0                    ; laser ON — actual activation at ~X=100.000
G1 X150.000 A... F6000    ; cutting continues
M63 P0                    ; laser OFF placed 0.1mm before end
G1 X200.100 A...          ; actual OFF at ~X=200.000
```

PostProcessor tính: `offset_mm = feedrate_mm_per_s * servo_period_s`

### E. Công suất laser vs vật liệu (giới hạn vật lý)

| Vật liệu | Thickness | Laser Power | Max Feedrate (thực tế) |
|-----------|-----------|-------------|------------------------|
| Carbon steel | 1mm | 1000W | 8000-12000 mm/min |
| Carbon steel | 2mm | 1500W | 4000-6000 mm/min |
| Carbon steel | 3mm | 2000W | 2500-4000 mm/min |
| Stainless steel | 1mm | 1000W | 5000-8000 mm/min |
| Stainless steel | 2mm | 2000W | 3000-5000 mm/min |
| Aluminum | 1mm | 1500W | 6000-10000 mm/min |

→ **Feedrate thường bị giới hạn bởi laser power vs material, KHÔNG phải controller.**

### Tổng kết cách tăng feedrate

| Approach | Effort | Impact | Khi nào cần |
|----------|--------|--------|-------------|
| Arc blending (INI config) | Zero cost | +30-50% actual speed | **Luôn enable** |
| Chọn servo drive accel cao | Hardware cost | Tốc độ đỉnh + corner speed | Ống nhiều corner |
| Giảm servo period 500µs | Cần PC tốt | ON/OFF precision ×2 | Speed >10000mm/min |
| G-code offset compensation | PostProcessor code | Bù chính xác delay | Speed >6000mm/min |
| Tăng laser power | Hardware cost | Cắt nhanh hơn cùng thickness | Bottleneck = material |

### Khuyến nghị cho laser_asking

1. **Default:** servo 1ms + arc blend ON + G64 P0.01 → đủ cho 95% use cases
2. **High-speed option:** servo 500µs + offset compensation trong PostProcessor
3. **PostProcessor nên output `G64 P0.01`** ở header (path blending tolerance 0.01mm)
4. **Acceleration > velocity** cho tube cutting — ống có nhiều small features, accel quyết định thời gian cycle hơn max velocity

---

## Sources

- [LinuxCNC Forum: Laser Control by Spindle PWM](https://forum.linuxcnc.org/38-general-linuxcnc-questions/30327-laser-control-by-spindle-pwm)
- [LinuxCNC Forum: laser + pwm in sync with motion](https://www.forum.linuxcnc.org/plasma-laser/36967-laser-pwm-in-sync-with-motion-how)
- [LinuxCNC Forum: M62-M65 user defined M-codes](https://forum.linuxcnc.org/38-general-linuxcnc-questions/37512-user-defined-m-codes-vs-m62-m65)
- [LinuxCNC Forum: Changing Digital Outputs without Interrupting Motion](https://forum.linuxcnc.org/38-general-linuxcnc-questions/35636-changing-digital-outputs-without-interrupting-motion)
- [LinuxCNC Forum: 500W Raycus fiber laser with QtPlasmaC](https://forum.linuxcnc.org/plasma-laser/52597-build-documentation-for-our-500w-raycus-fiber-laser-using-linuxcnc-and-qtplasmac)
- [LinuxCNC M-code docs](https://linuxcnc.org/docs/html/gcode/m-code.html)
- [LinuxCNC motion HAL docs](https://linuxcnc.org/docs/html/man/man9/motion.9.html)
- [Intel ECI: LinuxCNC with EtherCAT](https://eci.intel.com/docs/3.3/development/tutorials/enable-linuxcnc.html)
- [LinuxCNC Forum: EtherCAT HAL driver](https://forum.linuxcnc.org/ethercat/22346-ethercat-hal-driver)
