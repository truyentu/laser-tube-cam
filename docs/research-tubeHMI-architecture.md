# TubeHMI — Kiến trúc điều khiển máy cắt laser ống

> **Đính chính kiểm chứng 2026-11-08:** Các nhận định về LinuxCNC, giao thức gRPC/SSH/FTP và proxy dưới đây là suy luận từ bộ file tham chiếu, chưa xác minh runtime/protocol đang hoạt động trên controller OEM. File `Linux*`, macro, hai IP hoặc DLL không đủ chứng minh LinuxCNC/IgH hay topology triển khai. Manual hãng xác nhận upper IPC + realtime motion controller; xem [kết quả kiểm chứng](research-industrial-laser-controller-architecture-verified-2026-11-08.md). LinuxCNC vẫn là hướng thiết kế của project, không phải bằng chứng về nội bộ RayTools.

**Nguồn:** Phân tích trực tiếp các file config trong `C:\RayToolSoftWare\TubeHMI\System\`
**Ngày phân tích:** 2026-07-30
**Mục đích:** Tham chiếu khi phát triển Machine Mode (LinuxCncComm, MachineControlPanel) của project laser_asking.

> **Phân biệt:** TubeKit = CAM offline (model → G-code). TubeHMI = HMI vận hành máy (Windows/.NET), nhận .epf → sinh G-code → gửi controller. Cả TubeKit + TubeHMI chạy trên **máy Windows (upper computer)**; LinuxCNC chạy trên **máy Linux riêng (lower computer)**, nối qua **mạng LAN** — xem §B.

> **⚠️ Đính chính (2026-07-30):** Bản trước ghi "chạy cùng máy với LinuxCNC" là SAI. Bằng chứng từ `MachineConfigParamters/SystemParam.xml`: `<strLinuxIP>192.168.3.137</strLinuxIP>` (controller) + `<strLocalIP>192.168.3.88</strLocalIP>` (máy Windows HMI) → **2 máy riêng, cùng subnet 192.168.3.x, nối Ethernet**. Địa chỉ `127.0.0.1:7171` thấy trong `3DCutAhead2.0.exe.config` là **proxy/gateway local trên máy Windows**, không phải LinuxCNC.

---

## A. Kiến trúc tổng thể

TubeHMI gồm các subsystem chính, suy ra từ các file config:

| Subsystem | File config chứng minh |
|-----------|------------------------|
| Motion control (5 trục + gantry đôi) | `GcodeParameterConfig.xml` → `AxisConfig` |
| Servo/driver (EtherCAT, 7 hãng) | `DirverPulse.xml`, `CNCAxisServoWarning.xml` |
| Đầu cắt + kiểm tra va chạm | `CuttingHeadConfigParameter.xml` |
| Nạp phôi (pallet/loader, 4 loại) | `PalletStatusHydro/Motor/HorAxis/PX.xml` |
| Sinh/chạy G-code (LinuxCNC) | `LinuxNestingConfigV7.ini`, `GcodeParameter.xml` |
| Alarm + giải pháp | `LinuxWarning.xml`, `CNCAxisServoWarning.xml`, `LinuxWarningSolution.alarmSo` |
| Chuẩn tiết diện ống | `RectangleTube/EllipseTube/WaistTube_Standard.xml` |
| Đa ngôn ngữ | `CamLanguageTranslation.xml`, `NestLanguageTranslations.xml` |

---

## B. Controller nền tảng: LinuxCNC + EtherCAT

**Bằng chứng:**
- `CNCAxisServoWarning.xml`: mỗi trục = một **EtherCAT Slave**
  - "Y Axis Servo drive error **EtherCAT Slave Number:0**"
  - X = slave 1, Y1 (gantry phụ) = slave 2
- `LinuxNestingConfigV7.ini`: G-code dùng macro subroutine `o<...> call` (đặc trưng LinuxCNC), file mang tên "Linux"
- Toàn bộ driver servo trong `DirverPulse.xml` là "总线" = **fieldbus (EtherCAT)**

→ Xác nhận hướng kiến trúc project laser_asking (LinuxCNC laser cutting) là đúng.

### B.1 Mô hình 2 máy (upper/lower) — nối qua LAN

**Kiến trúc thật: 2 máy tính riêng biệt**, KHÔNG phải cùng máy:

```
┌──────────────────────────────────┐        ┌────────────────────────────┐
│ UPPER — máy Windows (192.168.3.88) │        │ LOWER — LinuxCNC (192.168.3.137)│
│  TubeKit (CAM) + TubeHMI (HMI)     │◄──LAN─►│  LinuxCNC realtime           │
│  .NET / DevExpress / WinForms      │Ethernet│  + EtherCAT master           │
│  sinh G-code, gửi lệnh             │        │  lowerJson.json config       │
└──────────────────────────────────┘        └──────────────┬─────────────┘
                                                            │ EtherCAT
                                                            ▼  servo / laser / I/O
```

**Bằng chứng (file config):**
- `MachineConfigParamters/SystemParam.xml`:
  - `<strLinuxIP>192.168.3.137</strLinuxIP>` — IP controller LinuxCNC (lower)
  - `<strLocalIP>192.168.3.88</strLocalIP>` — IP máy Windows HMI (upper)
- `MachineConfigParamters/Wired_connection_EPC_*Config`: `address1=192.168.3.137/24, gateway 192.168.3.1` — cấu hình card mạng nối 2 máy, cùng subnet `192.168.3.x`
- `LinuxIPConfig.exe` — tool set IP controller

**Lưu ý về 127.0.0.1:** `3DCutAhead2.0.exe.config` có `<remoteAddress>127.0.0.1</remoteAddress><remotePort>7171</remotePort>` — đây là **proxy/gateway service chạy local trên máy Windows**, service đó forward tiếp qua LAN tới `192.168.3.137`. KHÔNG phải LinuxCNC ở localhost.

### B.2 Cơ chế kết nối Windows HMI ↔ LinuxCNC (3 kênh)

| Kênh | DLL | Mục đích |
|------|-----|----------|
| **gRPC** | `Grpc.Core.dll`, `GrpcServer.dll` (+ proxy local :7171) | Lệnh realtime: jog/home/start/stop, đọc vị trí/trạng thái/alarm |
| **SSH** | `Renci.SshNet.dll` | Chạy lệnh shell trên máy LinuxCNC (Linux) |
| **FTP** | `FluentFTP.dll` | Upload file G-code/.epf sang controller |
| Comm layer riêng | `EMCommunication.dll` (EM = Empower) | Lớp giao tiếp đóng gói của RayTools |
| Cấu hình IP | `LinuxIPConfig.exe` | Set strLinuxIP / strLocalIP |

**Vì sao tách 2 máy:** LinuxCNC cần **realtime kernel** (motion + EtherCAT + chống trễ laser) → chạy Linux riêng, không kiêm HMI. Giao diện đẹp (DevExpress) cần Windows → máy riêng. Đây là pattern chuẩn "LinuxCNC remote HMI". Chống trễ laser (M62/M63 sync) xảy ra ở **lower (LinuxCNC realtime)**, không phải upper.

### B.3 Ý nghĩa cho project laser_asking

- App mình (Windows/Qt) = **upper computer** → `LinuxCncComm` cần nối LinuxCNC qua **LAN (IP controller)**, KHÔNG phải localhost.
- LinuxCNC = **máy riêng** chạy motion + EtherCAT (tương ứng `lowerJson.json`).
- Giao thức tham chiếu: RayTools dùng gRPC riêng (:7171 proxy) + SSH + FTP. LinuxCNC chuẩn thường expose **linuxcncrsh (telnet :5007)** hoặc **Python NML**.
- Ranh giới thật cần quan tâm = **app upper (mình) ↔ LinuxCNC lower**, qua LinuxCncComm.

---

## C. Cấu hình trục & motion — máy gantry 5 trục

Từ `GcodeParameterConfig.xml` → `<AxisConfig>`:

| Trục | Tên | Vai trò | Direction |
|------|-----|---------|-----------|
| Feed | Y | Nạp phôi dọc (có Y1 = gantry phụ) | 0 |
| Beam | X | Dầm ngang | 0 |
| Z | Z | Nâng/hạ đầu cắt | 0 |
| Rotation | **U** | **Xoay ống** (chuck quay) | 0 |
| Pendulum | **A** | **Trục lắc** (nghiêng đầu cắt để vát mép/bevel) | 1 |

**Khác biệt với project mình:** TubeHMI dùng **X Y Z U A** (+ Y1 gantry đôi). Project mình đang **X Y A**.
- Thiếu **U** (quay ống tách khỏi lắc đầu cắt)
- Thiếu **A dạng pendulum** (lắc để cắt vát/bevel) — mình đang dùng A cho xoay
- Thiếu **Z** (nâng hạ đầu cắt) và **Y1** (gantry đôi)

### Servo driver (`DirverPulse.xml`) — pulse count theo hãng
| Hãng | Pulse/rev |
|------|-----------|
| CDHD (Bus) | 100000 |
| DELTA (Bus) | 1280000 |
| Panasonic (Bus) | 8388608 |
| Inovance (Bus) | 65536 |
| AheadTechs (Bus) | 131072 |
| Fuji (Bus) | 65536 |
| Servo (pulse control) | 10000 |

---

## D. Đầu cắt (cutting head) — `CuttingHeadConfigParameter.xml`

- Thư viện đầu cắt: `BC.BM03E.1002`, `BD08K`... (`CurCuttingHeadIndex` chọn cái đang dùng)
- Mỗi đầu cắt có **profile hình nón nhiều tầng**: mỗi `CuttingHeadSize` = `{BottomDiameter, TopDiameter, Height}`
  - Ví dụ BC.BM03E: 9 tầng từ Ø78×50 (thân trên) thu nhỏ dần xuống Ø3.2 (đầu nozzle)
- **Công dụng:** profile nón này dùng để **kiểm tra va chạm nozzle với phôi** → chính là tính năng **"Toolpath anti-collision"** trong ribbon CAM (nút mình đang thiếu icon đúng và không rõ tên).

---

## E. Nạp phôi (pallet/loader) — 4 loại cơ cấu

TubeHMI hỗ trợ 4 kiểu bàn nạp phôi tự động (mỗi file ~18KB trạng thái):
- `PalletStatusHydro.xml` — thủy lực (hydraulic)
- `PalletStatusMotor.xml` — động cơ (motor)
- `PalletStatusHorAxis.xml` — trục ngang (horizontal axis)
- `PalletStatusPX.xml` — loại PX (nhỏ hơn, ~5.7KB)

→ Project mình hiện chưa có subsystem nạp phôi.

---

## F. Loại tiết diện ống hỗ trợ

- Round (mặc định)
- `RectangleTube_Standard.xml` — ống chữ nhật
- `EllipseTube_Standard.xml` — ống elip
- `WaistTube_Standard.xml` — ống oval (waist/腰形)

→ Project mình hiện có round + rectangle. Thiếu ellipse, oval.

---

## G. G-code: TubeHMI vs TubeKit

**GcodeParameter.xml** (TubeKit style) vs **GcodeParameterConfig.xml** (TubeHMI, có `AxisConfig` đầy đủ hơn):
- CodeStart TubeHMI: `G21/G90/G64 P0.03 Q0.0001/o<process_start> call/G92 X0 Y0 U0/#<_IsAvoidFlag>=0/#<_AvoidFlag>=0`
- Có biến avoid flag (`#<_AvoidFlag>`), G64 blending (P0.03 Q0.0001)

**LinuxNestingConfigV7.ini** — chi tiết hơn nhiều, 16 section:
- `[nc_tool]`: tool table `T0000-T0009` → `M101 P1-P9` (chọn layer/công suất laser)
- `[nc_cut_normal]`: cắt thường — `o<layer_start>/o<layer_end> call`
- `[nc_cut_PrePirce]`: **đục lỗ trước** — `o<layer_piercing>` → `o<layer_cutting>`
- `[NC_CUT_Film]`: cắt **màng phủ** (film)
- `[NC_CUT_Fly]`: **flycut** — `M64 P1`/`M65 P1` (bật/tắt flycut), `M62 P0`/`M63 P0` (laser on/off)
- `[NC_CUT_Donet]`: cắt donet
- `[NC_Making]`: **khắc/marking**
- `[NC_Other]`: short distance `M62 P5`/`M63 P5`, cooling `o<cool> call`
- `[NC_Conner_Control]`: **giảm tốc góc** — `o<leadline_start>/o<leadline_end> call`
- `[NC_Format]`: G00/G01/G02/G03, arc I/J, 4 chữ số thập phân
- `[NC_END]`: `o<process_end>`, `o<endpos>`, M2
- `[NC_Marking]`: khí `o<open_markingair>`, `o<do_marking>`

**M-code mapping (LinuxCNC) đã xác nhận:**
| M-code | Chức năng |
|--------|-----------|
| M62/M63 P0 | Laser on/off (synchronized với motion) |
| M64/M65 P1 | Flycut bật/tắt |
| M62/M63 P5 | Short distance (di chuyển ngắn không tắt hẳn) |
| M101 P1-P9 | Chọn tool/layer công suất |
| M160 P1 | Focus test |
| M180 P0 | (trong CodeStart TubeKit) |

---

## H. Alarm / cảnh báo

- `LinuxWarning.xml` (2.2MB) — kho cảnh báo đa ngôn ngữ
- `CNCAxisServoWarning.xml` — lỗi servo **map theo EtherCAT slave number** (Type=WID)
- `LinuxWarningSolution.alarmSo` (95KB) — DB giải pháp khắc phục cho từng alarm
- Format: `<AlarmID><ID><Type><zh-CN><en-US></AlarmID>`

→ Nên tổ chức alarm của Machine Mode theo **EtherCAT slave number** + kèm solution.

---

## I. So sánh với Machine Mode project laser_asking

| Subsystem TubeHMI | Project có? | Ghi chú / Việc cần làm |
|-------------------|-------------|------------------------|
| LinuxCNC + macro `o<> call` | ✅ CustomPostProcessor | Đang đúng hướng |
| EtherCAT servo (slave-based) | ⚠️ Một phần | Alarm nên map theo slave number |
| 5 trục X Y Z U A + Y1 gantry | ❌ Mình X Y A | Cân nhắc bổ sung U (quay), A pendulum (vát), Z, Y1 nếu máy đích có |
| Tool table nhiều chế độ cắt | ⚠️ Cơ bản | Thiếu PrePierce/Film/Marking/Donet |
| Cutting head collision check | ❌ | = "anti-collision"; dùng profile nón trong CuttingHeadConfigParameter |
| Pallet loader (4 loại) | ❌ | Chưa có subsystem nạp phôi |
| Alarm + solution DB | ⚠️ AlarmBar cơ bản | Map EtherCAT slave + kèm solution |
| 4 loại tiết diện ống | ⚠️ Round+Rect | Thiếu ellipse, oval |

---

## Kết luận — điểm quan trọng nhất

1. **TubeHMI (Windows) điều khiển LinuxCNC + EtherCAT** → xác nhận hướng project đúng. Lưu ý: TubeHMI KHÔNG chạy trên LinuxCNC — nó là app Windows nối tới **máy LinuxCNC riêng qua LAN** (192.168.3.88 HMI ↔ 192.168.3.137 controller), qua gRPC/SSH/FTP. Xem §B.1–B.3.
2. **Trục học phức tạp hơn**: X Y Z U A (+ Y1). Đặc biệt **U (quay ống) tách khỏi A (lắc đầu cắt vát mép)**. Nếu máy đích có bevel → cần bổ sung.
3. **"Anti-collision"** thực chất là **kiểm tra va chạm nozzle** dùng profile hình nón đầu cắt.
4. **Alarm** nên tổ chức theo **EtherCAT slave number** + solution DB như TubeHMI.
5. **G-code M-code mapping** đã xác nhận đầy đủ (M62/M63 laser, M64/M65 flycut, M101 tool) — dùng cho CustomPostProcessor.
