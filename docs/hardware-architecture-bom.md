# Hardware Architecture & BOM — Laser Tube Cutting Controller

**Date:** 2026-06-30
**Architecture:** Approach 2 — Dual PC (Windows HMI + Linux RT) + EtherCAT
**Status (historical):** Hardware selection finalized (Beckhoff + China options)

> **Giới hạn kiểm chứng 2026-11-08:** Đây là lựa chọn thiết kế lịch sử, chưa phải BOM đã commissioning. Các claim OEM dùng LinuxCNC/IgH, timing/tốc độ cắt, QC300, giới hạn fly-cut và safety trong file chưa được xác nhận trên máy project. Windows có thể kết hợp realtime runtime chuyên dụng; hai PC là lựa chọn của project, không phải yêu cầu chung của ngành. Ưu tiên [đối chiếu tài liệu hãng](research-industrial-laser-controller-architecture-verified-2026-11-08.md); không tự đổi lựa chọn hardware từ nghiên cứu này.

---

## 1. System Architecture

```
┌────────────────────────┐         ┌──────────────────────────────────────────────┐
│ Windows PC (HMI/CAM)    │  TCP    │ Linux PC (Realtime Controller)                │
│                         │  5007   │                                              │
│ • laser_asking (Qt6)    │◄───────►│ LinuxCNC + PREEMPT_RT kernel                 │
│   - CAM mode (TubeKit   │linuxcncrsh│ IgH EtherCAT Master + lcec HAL driver       │
│     inspired)           │  (later: │ Servo thread 1kHz                            │
│   - Machine mode         │  gRPC)   │ M62/M63 motion-sync digital out             │
│   - 3D viewer (OCCT)    │         │ M67 motion-sync analog out                   │
│                         │         │                                              │
└────────────────────────┘         └──────────────────┬───────────────────────────┘
                                                       │ EtherCAT bus (1ms cycle)
              ┌────────────────────────────────────────┼──────────────────────────┐
              │                    │                    │                          │
        ┌─────┴──────┐      ┌──────┴──────┐      ┌──────┴──────┐         ┌────────┴────────┐
        │ Servo ×4   │      │ Digital I/O │      │ Analog Out  │         │ QC300 Standalone │
        │ Delta B3-E │      │ (16DI/16DO) │      │ (0-10V)     │         │ Height Controller│
        │ CSP mode   │      │             │      │             │         │ (NOT on EtherCAT)│
        │ X/Y/Z/A    │      │ GATE,EMON,  │      │ Laser power │         │ Controls Z servo │
        │            │      │ gas,alarms  │      │ O2 valve    │         │ directly, 10kHz  │
        └────────────┘      └─────────────┘      └─────────────┘         └─────────────────┘
                                   │
                            ┌──────┴──────┐
                            │ HARDWIRED    │
                            │ E-Stop relay │ → Laser EMON + Servo enable + AC contactor
                            │ (bypass      │   Response/safety: chưa được xác minh
                            │  EtherCAT)   │
                            └─────────────┘
```

### Lý do chọn Approach 2:
- Windows không có realtime → không thể chạy servo loop 1kHz chính xác
- Linux + PREEMPT_RT → đảm bảo timing motion control
- Tách biệt: Windows crash ≠ machine crash
- Standard LinuxCNC (open source, không lock-in)
- Đây là pattern TubeHMI dùng (verified qua reverse engineering)

---

## 2. Capabilities & Limitations

| Feature | Supported? | Max speed | Notes |
|---------|-----------|-----------|-------|
| Normal cutting (tube) | ✅ | 10000 mm/min | M62/M63 position-sync |
| Corner power modulation | ✅ | Real-time @1kHz | M67 analog update |
| CW laser power control | ✅ | 0-10V analog | DA signal |
| Laser modulation (pulse) | ✅ | Built-in laser | GATE toggle, laser tự pulse |
| Height following | ✅ | Standalone QC300 | No FPGA needed |
| Multi-axis interpolation | ✅ | 4 axes CSP | Standard LinuxCNC |
| E-Stop safety | ✅ | <5ms | Hardwired + EtherCAT report |
| Gas valve control | ✅ | 10-50ms | EtherCAT DO |
| **Fly-cut (PSO)** | ❌ | — | Cần FPGA (bỏ feature này) |
| **>12000mm/min laser sync** | ⚠️ | Marginal | Position error >0.2mm |

### Quyết định: BỎ fly-cut → không cần FPGA
- Mất: cycle time tăng 30-50% cho parts nhiều lỗ nhỏ
- Được: architecture đơn giản, rẻ hơn, standard LinuxCNC config

---

## 3. Servo Drives — Delta ASDA-B3 (EtherCAT)

**Đã chốt:** Delta ASDA-B3-E series (suffix **-E** = EtherCAT)

| Spec | Value |
|------|-------|
| Communication | EtherCAT (CoE / CiA 402) |
| Mode | CSP (Cyclic Synchronous Position) |
| LinuxCNC | ✅ Compatible (lcec driver, CiA 402 standard) |
| Safety | STO (Safe Torque Off) built-in |
| Motor | ECM-B3 series |

### 4 axes config:

| Axis | Role | Motor power | Drive model | Giá ~USD |
|------|------|-------------|-------------|----------|
| X | Transverse (cutting) | 750W | ASD-B3-0721-E | ~$700 |
| Y | Feed (chuck advance) | 1-2kW | ASD-B3-1021-E | ~$800 |
| Z | Height (follow) | 400W | ASD-B3-0421-E | ~$600 |
| A | Rotary (chuck) | 750W | ASD-B3-0721-E | ~$700 |
| **Motors ×4** | ECM-B3 matched | | | ~$800 |
| **Servo total** | | | | **~$3,600** |

**Model naming:**
- `ASD-B3-xxxx-E` = EtherCAT ← chọn cái này
- `ASD-B3-xxxx-L` = EtherCAT + FSoE safety
- `ASD-B3-xxxx-F` = CANopen (KHÔNG chọn)

---

## 4. I/O Modules — 2 Options

### OPTION A: Beckhoff (chuẩn quốc tế, used market) ⭐ Recommended

**Ưu điểm:** lcec driver test chủ yếu với Beckhoff → zero ESI headache, plug-and-play.

| Module | Function | Channels | Giá used |
|--------|----------|----------|----------|
| **EK1100** | EtherCAT Coupler (bus start) | — | $15-40 |
| **EL1809** | Digital Input | 16× DI, 24V | $30-50 |
| **EL2809** | Digital Output | 16× DO, 24V, 0.5A | $30-50 |
| **EL4004** | Analog Output | 4× AO, 0-10V, 12-bit | $50-80 |
| **EL9011** | Bus end cap | — | $5-10 |
| **Total** | | | **~$130-230 used** |

**Mua used ở đâu:** eBay, Taobao (闲鱼), industrial surplus
**Lưu ý:** Check version suffix -0000 (standard), mua cùng lot (cùng firmware)

### OPTION B: China generic (rẻ nhất)

**Ưu điểm:** Giá 1/2 Beckhoff. **Nhược:** Phải verify ESI file + LinuxCNC compatibility.

#### Digital I/O:

| Module | Function | Giá | Ghi chú |
|--------|----------|-----|---------|
| **EC3A-IO1631** | 16DI + 16DO (NPN) | ~¥368 (~$50) | ✅ Đã chốt. Optical isolation, dual ethernet |
| 艾莫迅 (Amotion) 16DI/16DO | Alt option | ¥139 (~$19) | Bán chạy (91 buyers), có ESI |

#### Analog Output:

| Module | Function | Giá | Ghi chú |
|--------|----------|-----|---------|
| **XDS-ECT-AI4Q2** | 4AI + 2AO (0-10V, 12-bit) | ¥268 (~$37) | 2 AO đủ cho laser + O2 valve |
| EC3A-AQ0810 | 8AO (0-10V) | ~¥368 | Nhiều output hơn |

**Total China I/O: ~¥636 (~$87)**

#### Lưu ý khi mua China:
Hỏi shop trước khi mua:
1. `请提供ESI/XML文件用于LinuxCNC` (cung cấp ESI file)
2. `支持第三方主站吗?(非TwinCAT)` (support master ngoài TwinCAT?)
3. `双网口是EtherCAT In/Out daisy chain吗?` (dual port daisy chain?)

---

## 5. Laser Source — Raycus / MAX

### Built-in Modulation: ✅ CẢ HAI ĐỀU CÓ

| Laser | Model | Modulation | Source |
|-------|-------|-----------|--------|
| **Raycus** | RFL-C series | "CW/Modulated mode", wide modulation frequency | [ManualsLib RFL-C1500H](https://www.manualslib.com/manual/2561789/Raycus-Rfl-C1500h.html) |
| **MAX** | MFSC series | Continuous adjustable | [maxphotonics.com](http://maxphotonics.com/product/12.html) |

### Control signals cần (từ controller → laser):

| Signal | Type | Level | Từ module | Dùng cho |
|--------|------|-------|-----------|----------|
| **EMON** (Enable) | Digital | 24V | EtherCAT DO | Arm laser (safety) |
| **GATE** (Light gate) | Digital | 24V | EtherCAT DO (M62/M63) | Fire laser + modulation |
| **DA** (Power) | Analog | 0-10V | EtherCAT AO (M67) | Set power level |
| **RED** (Pointer) | Digital | 24V | EtherCAT DO (M64/M65) | Aiming red dot |
| **READY** (in) | Digital | 24V | EtherCAT DI | Laser warmed up |
| **ALARM** (in) | Digital | 24V | EtherCAT DI | Laser fault |

### Quan trọng: KHÔNG cần PWM generator / pulse output module
- Laser source tự có built-in modulation
- Controller chỉ cần toggle GATE → laser tự pulse theo frequency
- Modulation frequency: up to 5-50kHz (laser internal), response <100μs
- → BỎ EC3A-PS0200 pulse module

### Recommend: Raycus RFL-C1500 (1.5kW) ~$3000

---

## 6. Cutting Head + Height Controller

### Cutting Head — Raytools options

**KEY FINDING:** KHÔNG head nào có **built-in height controller**. Cả 2 đều chỉ có preamplifier interface (SMB) đưa tín hiệu capacitance ra ngoài — cần module riêng (QC300/BCS100) để closed-loop control.

#### BM110 / BM111 — Sheet metal head (auto-focus)

| Feature | Detail |
|---------|--------|
| Auto-focus | ✅ Built-in motor, accuracy 0.05mm, range +9 đến -14mm (23mm) |
| Focus speed | 10 m/min |
| Power | Up to 3kW (BM110) / 3.3kW (BM111) |
| Capacitance | ⚠️ Có preamplifier interface, cần QC300 module riêng |
| Height controller | ❌ KHÔNG built-in |
| Use case | Sheet metal phẳng (2D) |
| Giá | ~$500-2000 |

#### BT220 — Tube cutting head (manual focus, 3D-capable)

| Feature | Detail |
|---------|--------|
| Focus | ❌ **Manual focus** (set thủ công theo độ dày) |
| Power | 2kW |
| Design | Light & small, dovetail mount |
| Capacitance | ⚠️ Preamplifier interface (SMB), cần QC300 riêng |
| Height controller | ❌ KHÔNG built-in |
| Use case | Flat + 3D + **tube cutting** |

### 2D vs 3D version — Khác biệt Focal Length

| | 2D version | 3D version |
|--|-----------|-----------|
| Focal length | FL 75:100, 75:125, 100:100, 100:125 | **FL 75:150, 100:150** (dài hơn) |
| Working distance | Ngắn | **Xa hơn** |
| Depth of focus | Ngắn | **Dài hơn** |
| Ceramic body | Standard | Option (tăng standoff) |
| Spot size | Nhỏ (cắt mỏng sắc) | Lớn hơn (kerf rộng hơn) |

### Tại sao 3D / tube dùng Focal Length DÀI (150mm):

1. **Depth of focus dài** — Bề mặt ống cong, độ cao thay đổi khi A-axis xoay → FL dài cho nhiều vùng vẫn trong tiêu điểm
2. **Working distance xa** — Head cách ống xa hơn → tránh va chạm bề mặt cong/cạnh nhô
3. **Tolerance cao** — Cắt góc nghiêng (saddle/cope/miter), bề mặt không vuông góc với chùm → FL dài forgive hơn
4. **Cắt dày** — Ống thường dày, FL dài giữ năng lượng tập trung qua độ dày

**Trade-off:** FL dài → spot size lớn hơn → kerf rộng hơn, chậm hơn cho vật mỏng. Nhưng cần thiết cho bề mặt cong + độ cao thay đổi.

### Recommend cho tube cutting:

| Head | Phù hợp? | Lý do |
|------|----------|-------|
| **BT220 3D (FL150)** | ✅ Đúng cho ống | Tube-specific, depth of focus dài, nhẹ |
| BM110/111 | ⚠️ Cho sheet metal | Auto-focus tốt nhưng thiết kế tấm phẳng |

**Lưu ý:** BT220 manual focus → set focus thủ công cho từng độ dày ống. Nếu cần auto-focus nhiều độ dày → cân nhắc tube head có auto-focus (BM06K 3D hoặc tương đương).

### Height Controller: Raytools QC300 (Standalone)

| Version | Mô tả | Cho project? |
|---------|-------|-------------|
| **Standalone** | Closed-loop, control Z servo trực tiếp | ✅ CHỌN — không cần FPGA |
| EtherCAT slave | Feed data to master | Phức tạp hơn |
| 0-10V output | Feed to controller ADC | Alt |

**Lý do chọn Standalone:** QC300 tự handle closed-loop 10kHz internally. LinuxCNC chỉ set target height. KHÔNG cần FPGA cho height following.

**Giá:** ~$200-300

---

## 7. Linux PC — Realtime Controller

| Spec | Recommend | Lý do |
|------|-----------|-------|
| CPU | Intel N100 / i3 | Đủ cho LinuxCNC trajectory |
| **NIC** | **Intel i210 / i225** | ⚠️ QUAN TRỌNG: IgH master cần Intel NIC (dedicated driver) |
| RAM | 8GB | Đủ |
| Storage | 128GB SSD | LinuxCNC + Debian |
| OS | Debian 12 + PREEMPT_RT | Standard LinuxCNC base |
| Giá | ~$200-400 | Mini PC |

**Lưu ý:** NIC Intel i210/i225 quan trọng — IgH EtherCAT master có native driver cho Intel, generic driver chỉ chạy được 1ms cycle.

---

## 8. Full BOM — 2 Options

### Option A: Beckhoff I/O (an toàn, ~$8,500)

| Component | Model | Giá USD |
|-----------|-------|---------|
| Linux Mini PC + Intel NIC | N100 + i210 | $300 |
| Servo drives ×4 | Delta ASD-B3-E | $2,800 |
| Servo motors ×4 | Delta ECM-B3 | $800 |
| EtherCAT coupler | Beckhoff EK1100 | $30 |
| Digital input 16ch | Beckhoff EL1809 | $40 |
| Digital output 16ch | Beckhoff EL2809 | $40 |
| Analog output 4ch | Beckhoff EL4004 | $60 |
| End cap | Beckhoff EL9011 | $8 |
| Height controller | Raytools QC300 | $250 |
| Fiber laser 1.5kW | Raycus RFL-C1500 | $3,000 |
| Cutting head | Raytools BM111 | $800 |
| 24V PSU + wiring + enclosure | — | $400 |
| **Total** | | **~$8,528** |

### Option B: China I/O (rẻ nhất, ~$8,200)

| Component | Model | Giá USD |
|-----------|-------|---------|
| Linux Mini PC + Intel NIC | N100 + i210 | $300 |
| Servo drives ×4 | Delta ASD-B3-E | $2,800 |
| Servo motors ×4 | Delta ECM-B3 | $800 |
| Digital I/O 16DI/16DO | EC3A-IO1631 | $50 |
| Analog 4AI/2AO | XDS-ECT-AI4Q2 | $37 |
| Height controller | Raytools QC300 | $250 |
| Fiber laser 1.5kW | Raycus RFL-C1500 | $3,000 |
| Cutting head | Raytools BM111 | $800 |
| 24V PSU + wiring + enclosure | — | $400 |
| **Total** | | **~$8,437** |

**So sánh:** China tiết kiệm ~$90, nhưng Beckhoff zero compatibility risk + giữ giá tốt.

**So với commercial:** Máy cắt ống XC4000T2 thương mại = $30,000-80,000. DIY tiết kiệm 70-85%.

---

## 9. LinuxCNC HAL Config (skeleton)

```hal
# Load EtherCAT
loadusr -W lcec_conf ethercat-conf.xml
loadrt lcec
addf lcec.read-all servo-thread
addf lcec.write-all servo-thread

# Servo drives (Delta B3, CSP mode) — slaves 1-4
net x-pos-cmd  joint.0.motor-pos-cmd  => lcec.0.1.srv-target-position
net y-pos-cmd  joint.1.motor-pos-cmd  => lcec.0.2.srv-target-position
net z-pos-cmd  joint.2.motor-pos-cmd  => lcec.0.3.srv-target-position
net a-pos-cmd  joint.3.motor-pos-cmd  => lcec.0.4.srv-target-position

# Digital I/O module — slave 5
net laser-gate    motion.digital-out-00  => lcec.0.5.dout-0   # M62/M63 P0
net laser-enable  motion.digital-out-01  => lcec.0.5.dout-1   # M64/M65 P1 (EMON)
net red-pointer   motion.digital-out-02  => lcec.0.5.dout-2   # M64/M65 P2
net gas-n2        motion.digital-out-03  => lcec.0.5.dout-3
net gas-o2        motion.digital-out-04  => lcec.0.5.dout-4
net dust          motion.digital-out-05  => lcec.0.5.dout-5

net estop-in      lcec.0.5.din-0  => iocontrol.0.emc-enable-in
net home-x        lcec.0.5.din-1  => joint.0.home-sw-in
net laser-ready   lcec.0.5.din-5
net laser-alarm   lcec.0.5.din-6

# Analog output module — slave 6
net laser-power   motion.analog-out-00   => lcec.0.6.aout-0   # M67 E0 (0-10V DA)
net o2-pressure   motion.analog-out-01   => lcec.0.6.aout-1   # M67 E1

# QC300: standalone, NOT in HAL (controls Z directly)
```

---

## 10. Deployment Phases

| Phase | Hardware | Purpose |
|-------|----------|---------|
| **Phase 1 (now)** | LinuxCNC sim (VM) | Develop/test CAM + machine control |
| **Phase 2** | Linux PC + Delta B3 + I/O modules | Motion control commissioning |
| **Phase 3** | + Laser source + cutting head + QC300 | Real cutting |
| **Phase 4 (optional)** | + Colorlight/Mesa FPGA | Add fly-cut/PSO if needed |

**Hiện tại:** laser_asking software ready. Hardware = mua dần theo phases.

---

## 10b. Communication Upgrade — linuxcncrsh → Thrift (Future)

### Hiện tại: linuxcncrsh (text protocol)

```
Windows (laser_asking) ──TCP port 5007──► Linux (linuxcncrsh daemon)
                          text commands
                          "set mdi M64 P3"
                          "get abs_act_pos"
```

| Aspect | linuxcncrsh |
|--------|-------------|
| Protocol | Text-based, plain TCP |
| Port | 5007 |
| Type-safe | ❌ Không |
| Speed | Chậm (text parsing mỗi lệnh) |
| Streaming | ❌ Polling-based (poll 100ms) |
| Setup | ✅ Built-in LinuxCNC, không code thêm phía Linux |
| Code | `LinuxCncComm.cpp` (QTcpSocket) |

### Tương lai: Thrift RPC (giống TubeHMI)

**Lý do nâng cấp:** TubeHMI (reverse engineering) dùng **Apache Thrift** (port 9090) thay vì text — binary, typed, fast, bidirectional streaming. Đây là pattern chuẩn công nghiệp.

```
Windows (laser_asking) ──Thrift RPC port 9090──► Linux (Thrift server HAL component)
                          binary, typed
                          MotionService.jog(axis, speed)
                          StatusStream (server push)
```

| Aspect | Thrift (target) | Cải thiện |
|--------|-----------------|-----------|
| Protocol | Binary RPC | Nhanh hơn nhiều |
| Type-safe | ✅ IDL-defined | Compile-time check |
| Streaming | ✅ Bidirectional | Status push, không polling |
| Latency | ~1-5ms | vs ~10-50ms text |
| Setup | Cần Thrift server HAL component (Python/C++) phía Linux | Phức tạp hơn |

### Migration plan:

1. **Define Thrift IDL** (`laser_control.thrift`):
   ```thrift
   service MotionService {
       void jog(1: i32 axis, 2: double speed),
       void jogStop(1: i32 axis),
       void runProgram(1: i32 startLine),
       void sendMdi(1: string gcode),
       void setLaserPower(1: double percent),
       MachineStatus getStatus(),
   }
   // Bidirectional status stream
   service StatusStream {
       stream MachineStatus subscribe(),
   }
   ```

2. **Linux side:** Thrift server = LinuxCNC user-space HAL component (Python `python3-thrift` hoặc C++)
   - Reads/writes HAL pins
   - Exposes Thrift service
   - Pushes status via stream (no polling)

3. **Windows side:** Replace `LinuxCncComm` TCP text → Thrift client
   - Generate C++ stubs từ IDL (`thrift --gen cpp`)
   - Same signals/slots interface, chỉ đổi transport layer
   - `LinuxCncComm` internals → Thrift calls thay vì text commands

### Khi nào nâng cấp:
- **Phase 1-2:** Giữ linuxcncrsh (đủ cho develop/commissioning)
- **Phase 3+:** Nâng Thrift khi cần:
  - Status streaming (real-time DRO không lag)
  - Nhiều commands/giây (high-frequency jog, override)
  - Production reliability (typed, không parse error)

### Lưu ý kiến trúc:
- `LinuxCncComm.cpp` đã thiết kế signals/slots interface tách biệt với transport → **đổi sang Thrift KHÔNG ảnh hưởng UI code** (MachineControlPanel, MainWindow giữ nguyên)
- Chỉ cần rewrite internals của `LinuxCncComm` (TCP text → Thrift client)
- Đây là lý do dùng mediator pattern (DocumentController) — decoupling

---

## 11. Key Decisions Log

| Decision | Choice | Reason |
|----------|--------|--------|
| Architecture | 2 PC (Win + Linux) | Realtime needs Linux, đã verify TubeHMI dùng pattern này |
| Motion | EtherCAT servo (Delta B3-E) | CSP mode, CiA 402, LinuxCNC compatible |
| Fly-cut | BỎ | Tránh FPGA complexity, normal cutting đủ |
| FPGA | KHÔNG dùng | EtherCAT I/O đủ cho ≤10000mm/min |
| Laser modulation | Built-in laser | Raycus/MAX tự pulse, không cần PWM module |
| Height control | QC300 Standalone | Self-contained, không cần FPGA |
| I/O modules | Beckhoff (safe) hoặc China (cheap) | Cả 2 viable |
| Communication | linuxcncrsh now → gRPC later | Đơn giản trước, optimize sau |
| E-Stop | Hardwired bypass EtherCAT | Safety requirement (IEC 62061) |

---

## Sources

- [Research: EtherCAT laser architecture verification](research-ethercat-laser-architecture-verification.md)
- [Delta ASDA-B3 EtherCAT specs](https://deltaacdrives.com/delta-asd-b3a-3023-e-servo-drive/)
- [Raycus RFL-C1500H CW/Modulated](https://www.manualslib.com/manual/2561789/Raycus-Rfl-C1500h.html)
- [Raytools QC300 height sensor](https://www.scribd.com/document/924923197/eqs20jjhdxjdwxjszky5i5i0yajniva0)
- [Raytools BM111 cutting head](https://www.bescutter.com/products/bm110-111-capacitance-module-sheet/)
- [LinuxCNC 500W Raycus build](https://forum.linuxcnc.org/plasma-laser/52597-build-documentation-for-our-500w-raycus-fiber-laser-using-linuxcnc-and-qtplasmac)
- [Beckhoff EtherCAT terminals](https://www.beckhoff.com/en-en/products/i-o/ethercat-terminals/)
