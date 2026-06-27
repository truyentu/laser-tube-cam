# Research: DIY Wireless Pendant cho LinuxCNC Laser Cutting

**Date:** 2026-06-27
**Query:** LinuxCNC có hỗ trợ wireless remote control handle như CypCut không? DIY custom pendant?
**Sources:** GitHub, LinuxCNC Forum, YouTube, Debian manpages

---

## 1. LinuxCNC Pendant Support — Tổng quan

LinuxCNC hỗ trợ pendant qua HAL (Hardware Abstraction Layer). Bất kỳ device nào expose HAL pins đều control được machine.

### Các loại pendant đã có:

| Pendant | Giá | Connection | Driver | Phù hợp Laser? |
|---------|-----|------------|--------|-----------------|
| XHC WHB04B-6 | ~$125 | Wireless 2.4GHz USB | `xhc-whb04b-6` (built-in) | Partial — CNC-oriented |
| XHC WHB04B-4 | ~$80 | Wireless USB | Same | Partial |
| USB Gamepad | ~$5-20 | USB/Bluetooth | `input` HAL | Basic jog only |
| P2-S MPG | ~$50 | USB wired | HID | Jog + overrides |
| **multigcs/linuxcnc-mpg** | ~$30-50 DIY | USB + ESP-NOW | Python HAL | **Best for custom** |

### Vấn đề với XHC WHB04B cho laser:
- Buttons labeled cho milling (Spindle, Tool Change, Probe...)
- Không có Shutter/Aiming/Blow/O2/Follow buttons
- Có thể remap qua HALUI MDI commands nhưng labels trên pendant không match
- Không có LCD status hiển thị laser power/gas state

---

## 2. Best Match: multigcs/linuxcnc-mpg

**GitHub:** https://github.com/multigcs/linuxcnc-mpg

### Hardware Specs

| Component | Detail |
|-----------|--------|
| MCU | ESP32-S2 Mini |
| Display | 2.4" ILI9341 TFT color (320×240) |
| Buttons | 6×4 matrix = 24 buttons |
| Encoders | 4× rotary (jog, feed OVR, rapid OVR, spindle OVR) |
| LEDs | 6× status indicators |
| E-Stop | 1× mushroom button |
| Connection | USB (`/dev/ttyACM0`) |
| Wireless | ESP-NOW planned (dongle folder in repo) |
| LinuxCNC | Python HAL component, 200+ pins |
| Requirement | LinuxCNC ≥ 2.9 |

### Features

- Jog 6 axes (X, Y, Z, A, B, C) via rotary encoder
- Feed/Rapid/Spindle override via dedicated encoders
- Program Run/Stop/Pause/Resume
- Axis homing with visual LED feedback
- Button toggle support (on/off state tracking)
- Long-press detection (different action for long vs short)
- TFT shows: positions, overrides, state, encoder values

### HAL Integration

```hal
# In custom_postgui.hal:
loadusr -W mpg

# Jog
net mpg-jog-counts   mpg.jog-counts  => axis.x.jog-counts
net mpg-jog-scale    mpg.jog-scale   => axis.x.jog-scale

# Buttons → HALUI
net mpg-start  mpg.button.0  => halui.program.run
net mpg-stop   mpg.button.1  => halui.program.stop
net mpg-pause  mpg.button.2  => halui.program.pause

# Custom MDI (laser-specific)
net mpg-btn-shutter  mpg.button.3  => halui.mdi-command-00
net mpg-btn-blow     mpg.button.4  => halui.mdi-command-02
```

---

## 3. DIY Laser Pendant Design (Custom)

### CypCut Remote vs Proposed Layout

**CypCut Remote (28 buttons):**
```
┌────────────────────────────────────┐
│ [开始] [暂停] [空走] [停止]          │  Start/Pause/DryRun/Stop
│ [吹气] [跟随] [光闸] [红光]          │  Blow/Follow/Shutter/Aiming
│ [断点] [回退] [前进] [激光点射]      │  PtLOC/Back/Forward/LaserPulse
│ [K1]  [K2]  [K3]  [K4]            │  User keys (configurable)
│ [寻边] [Fn]  [K5]  [K6]  [Fn]     │  Edge find / Function
│ [W↺]  [▲]   [W↻]                  │  A-/Z+/A+
│ [◄]   [→]   [►]                   │  X-/Frame/X+
│ [W↺]  [▼]   [W↻]                  │  A-/Z-/A+
│ [回零] [→]   [快速]                 │  ReturnZero/Step/Rapid
│ [WC]  [▼]   [步进]                 │  (reserved)
└────────────────────────────────────┘
```

**Proposed ESP32 Laser Pendant (24 buttons + 4 encoders):**
```
┌────────────────────────────────────┐
│ [E-STOP]                    [LCD]  │
│                             2.4"   │
│ [START] [PAUSE] [CONT] [STOP]     │  Process control
│ [SHUT]  [AIM]  [LASER] [FOLLOW]   │  Laser control
│ [BLOW]  [O2]   [FRAME] [DRYRUN]   │  Gas + actions
│ [PtLOC] [ZERO] [MID]  [FWD]      │  Navigation
│                                    │
│  [ENC1: Jog]  [ENC2: Feed OVR]   │  Rotary encoders
│  [ENC3: Axis] [ENC4: Power]      │  (with push-button)
│                                    │
│ X-[BTN] X+[BTN] A-[BTN] A+[BTN] │  Direct jog buttons
│ Z-[BTN] Z+[BTN] [LOW]   [HIGH]   │  Z + speed toggle
└────────────────────────────────────┘
```

### BOM (Bill of Materials)

| Component | Qty | Price | Note |
|-----------|-----|-------|------|
| ESP32-S2 Mini | 2 | $10 | Pendant + USB dongle |
| ILI9341 2.4" TFT | 1 | $8 | SPI, 320×240 color |
| Tactile switch 12×12mm | 24 | $3 | 6×4 matrix |
| Rotary encoder (KY-040) | 4 | $4 | Jog/Feed/Axis/Power |
| E-Stop mushroom button | 1 | $3 | NC contact |
| LED 3mm (R/G/B) | 6 | $1 | Status indicators |
| LiPo 3.7V 1000mAh | 1 | $5 | Wireless operation |
| TP4056 charge module | 1 | $1 | USB-C charging |
| 3D printed enclosure | 1 | $5 | Custom design |
| Misc (wires, PCB, etc.) | - | $5 | |
| **Total** | | **~$45** | |

### Communication: ESP-NOW

```
Pendant (ESP32-S2)                    LinuxCNC PC
    ├─ Buttons (24)                      ├─ USB dongle (ESP32-S2)
    ├─ Encoders (4)                      │     ↕ Serial /dev/ttyACM0
    ├─ TFT Display                       ├─ Python HAL component
    ├─ LEDs (6)                          │     ↕ HAL pins
    └─ E-Stop                            └─ LinuxCNC motion controller
         ↕ ESP-NOW (2.4GHz)
    Latency: ~5ms (acceptable for jog)
    Range: ~10-30m (line of sight)
    No WiFi/router needed
```

**ESP-NOW advantages:**
- Latency ~5ms (vs WiFi ~50-200ms)
- Peer-to-peer (không cần router)
- Range 10-30m (đủ cho workshop)
- Không interference với WiFi network
- Battery efficient

---

## 4. Software Architecture

### Pendant Firmware (ESP32)

```
main loop:
    scan_button_matrix()     → detect press/release/long-press
    read_encoders()          → jog counts, override values
    send_espnow_packet()     → {buttons_state, encoder_counts, encoder_deltas}
    receive_espnow_packet()  → {positions, state, overrides} from PC
    update_tft_display()     → show positions, state, power, gas
    update_leds()            → shutter ON = green, alarm = red blink
```

### USB Dongle Firmware (ESP32 receiver)

```
main loop:
    receive_espnow_packet()  → from pendant
    send_serial_usb()        → to LinuxCNC PC (protocol: binary or text)
    receive_serial_usb()     → status from LinuxCNC
    send_espnow_packet()     → back to pendant (for display)
```

### LinuxCNC HAL Component (Python)

```python
#!/usr/bin/env python3
# laser-pendant HAL component

import hal, serial

h = hal.component("laser-pendant")

# Buttons (24)
for i in range(24):
    h.newpin(f"button.{i}", hal.HAL_BIT, hal.HAL_OUT)
    h.newpin(f"button.{i}-long", hal.HAL_BIT, hal.HAL_OUT)

# Encoders
h.newpin("jog-counts", hal.HAL_S32, hal.HAL_OUT)
h.newpin("feed-ovr", hal.HAL_S32, hal.HAL_OUT)
h.newpin("axis-select", hal.HAL_S32, hal.HAL_OUT)
h.newpin("power-adjust", hal.HAL_S32, hal.HAL_OUT)

# Feedback (to pendant display)
h.newpin("pos-x", hal.HAL_FLOAT, hal.HAL_IN)
h.newpin("pos-a", hal.HAL_FLOAT, hal.HAL_IN)
h.newpin("pos-z", hal.HAL_FLOAT, hal.HAL_IN)
h.newpin("state", hal.HAL_S32, hal.HAL_IN)
h.newpin("laser-power", hal.HAL_FLOAT, hal.HAL_IN)

h.ready()

ser = serial.Serial('/dev/ttyACM0', 115200)

while True:
    # Read from dongle
    data = ser.read_packet()
    # Update HAL pins
    for i in range(24):
        h[f"button.{i}"] = data.buttons[i]
    h["jog-counts"] = data.jog_encoder
    
    # Send feedback to pendant
    feedback = pack_feedback(h["pos-x"], h["pos-a"], h["state"])
    ser.write(feedback)
```

### INI Configuration

```ini
[HALUI]
; Laser-specific MDI commands (mapped to pendant buttons)
MDI_COMMAND = M64 P3                    ; 00: Shutter ON
MDI_COMMAND = M65 P3                    ; 01: Shutter OFF
MDI_COMMAND = M68 E0 Q1\nM64 P0        ; 02: Aiming ON (subroutine better)
MDI_COMMAND = M65 P0\nM68 E0 Q0        ; 03: Aiming OFF
MDI_COMMAND = M64 P2                    ; 04: Blow ON
MDI_COMMAND = M65 P2                    ; 05: Blow OFF
MDI_COMMAND = M64 P1                    ; 06: O2 ON
MDI_COMMAND = M65 P1                    ; 07: O2 OFF
MDI_COMMAND = M68 E1 Q1                ; 08: Follow ON
MDI_COMMAND = M68 E1 Q0                ; 09: Follow OFF
MDI_COMMAND = G53 G0 Z0 X0 A0          ; 10: Return Zero
MDI_COMMAND = o<frame> call             ; 11: Frame (subroutine)
MDI_COMMAND = o<dryrun> call            ; 12: DryRun (subroutine)
```

---

## 5. So sánh: Buy vs DIY

| Aspect | XHC WHB04B-6 (Buy) | DIY ESP32 Pendant |
|--------|--------------------|--------------------|
| Cost | ~$125 | ~$45 |
| Setup time | 1 hour (plug & play) | 2-4 weeks (build + firmware) |
| Laser-specific buttons | No (must relabel) | Yes (custom layout) |
| LCD feedback | Small segment LCD | 2.4" color TFT |
| Wireless | ✓ (proprietary 2.4GHz) | ✓ ESP-NOW (~5ms latency) |
| Jogwheel quality | High (100PPR optical) | Medium (KY-040 detent) |
| LinuxCNC integration | Built-in driver | Custom HAL component |
| Customizable | Button remap only | Full firmware control |
| Maintenance | Replace unit if broken | Fix/upgrade individual parts |

### Khuyến nghị

**Short term:** Dùng XHC WHB04B-6 + remap buttons qua HALUI MDI commands. Works today.

**Medium term:** Fork `multigcs/linuxcnc-mpg`, customize buttons cho laser. Add ESP-NOW wireless. 2-3 weeks effort.

**Long term:** Design custom PCB (KiCAD), 3D print ergonomic enclosure, production-quality pendant.

---

## 6. Kết luận cho Project laser_asking

| Decision | Choice |
|----------|--------|
| Pendant support | ✓ LinuxCNC handles natively via HAL — no app code needed |
| laser_asking impact | NONE — pendant operates parallel via HAL, app sees same status |
| Recommended HW | XHC WHB04B-6 (immediate) or DIY ESP32 (custom) |
| Custom pendant repo | Fork `multigcs/linuxcnc-mpg` as base |
| Key advantage DIY | Laser-specific buttons + TFT showing laser power/gas/state |

**App không cần thay đổi gì** — pendant và app đều control machine qua LinuxCNC (HAL vs linuxcncrsh). Status sync tự động.

---

## Sources

- [multigcs/linuxcnc-mpg](https://github.com/multigcs/linuxcnc-mpg) — ESP32 MPG for LinuxCNC
- [positron96/ESP32_CNC_Pendant](https://github.com/positron96/ESP32_CNC_Pendant) — WiFi CNC pendant
- [ESP32 GRBL Pendant (Bluetooth)](https://github.com/drandrewthomas/ESP32_GRBL_CNC_Wireless_Pendant)
- [XHC WHB04B-6 driver docs](https://manpages.debian.org/unstable/linuxcnc-uspace/xhc-whb04b-6.1.en.html)
- [LinuxCNC Forum: pendant HAL config](https://forum.linuxcnc.org/plasmac/49082-trying-to-figure-out-how-to-program-hal-for-a-pendant)
- [LinuxCNC Forum: WHB04B-4 working config](https://forum.linuxcnc.org/24-hal-components/45092-working-config-for-xhc-whb04b-4-pendant)
- [Wireless CNC Pendant with ESP-NOW (YouTube)](https://www.youtube.com/watch?v=lYjtsSwlnhk)
