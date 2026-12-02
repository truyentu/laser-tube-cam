# XC4000T2 — Hardware & Kiến trúc điều khiển

> **Đính chính kiểm chứng 2026-11-08:** Manual xác nhận EDM3000 là PC motion realtime, IPC-E4000 là upper IPC tùy chọn và hệ hỗ trợ EtherCAT. Chưa xác minh OS/runtime của EDM3000, LinuxCNC hay IgH. Các suy luận Linux/LinuxCNC ở §B/§H không phải kết luận đã được hãng xác nhận. Ưu tiên [bản đối chiếu tài liệu hãng](research-industrial-laser-controller-architecture-verified-2026-11-08.md).

> **Điều cao Z:** Đã kiểm tra trực quan sơ đồ bus/pulse và sensor input. Phân lớp thực tế là upper HMI ↔ EDM3000 + EDS3000; chưa xác định CPU chạy toàn bộ thuật toán bám chiều cao. Xem [phân tích height following](research-xc4000t-height-control-2026-11-08.md).

**Nguồn:** `docs/raytools/xc4000t_zh_ts.txt` (manual điều chỉnh/setup, extract từ XC4000T2.0-zh-ts.pdf) + `xc4000t_full_text.txt` (manual vận hành)
**Ngày:** 2026-07-31
**Mục đích:** Hiểu hardware controller XC4000T2 — nền tảng mà TubeKit + TubeHMI chạy trên đó. Tham chiếu cho software Machine tương lai (ADR-001).

---

## A. XC4000T2 là gì

**XC4000T2 = hệ thống điều khiển cắt laser ống** của EMPOWER/嘉强 (Jiaqiang). KHÔNG phải 1 bo mạch đơn — là **cả bộ điều khiển** gồm controller realtime + board I/O + phần mềm.

**TubeKit + TubeHMI là phần mềm chạy TRÊN hệ XC4000T2** (user xác nhận). Tức:
- XC4000T2 = product/hệ thống hardware+controller
- TubeKit (CAM) + TubeHMI (3DCutAhead HMI) = phần mềm ứng dụng của hệ này

---

## B. Kiến trúc 2 máy (upper Windows + lower Linux)

```
┌─────────────────────────────────────┐
│ UPPER — Windows (IPC-E4000)           │
│  TubeKit + TubeHMI (.NET/DevExpress)  │
│  - CAM, HMI, sinh G-code              │
│  - System/ chứa file "Linux*" =       │
│    config GỬI cho controller Linux    │
└────────────────┬────────────────────┘
                 │ LAN (gRPC/SSH/FTP) — strLocalIP 192.168.3.88
                 ▼                      strLinuxIP 192.168.3.137
┌─────────────────────────────────────┐
│ LOWER — EDM3000 (Linux realtime)      │
│  nhân motion + EtherCAT master        │
│  "PC chủ bus realtime"                │
└────────────────┬────────────────────┘
                 │ EtherCAT (RJ45 IN/OUT daisy-chain)
                 ▼
   Servo drivers · EDS3000 I/O · Laser source
                 │ (analog/PWM/DA)
                 ▼
   Servo motor · cutting head · van khí · sensor
```

**Về "EDM3000 có phải Linux":** Manual XC4000T2 KHÔNG nói literal OS. Bằng chứng gián tiếp mạnh nghiêng về **Linux realtime**:
- EDM3000 là "PC chủ bus realtime" (dòng 202) — PC x86: 1×2.5"HDD + 1×MSATA + 2× card gigabit (dòng 208-214)
- Kiến trúc 2 lớp "phần mềm HMI ↔ 内核 kernel, restart kernel độc lập" — giống LinuxCNC
- **Loạt file "Linux*" trong TubeHMI/System** (`LinuxNestingConfigV7.ini`, `LinuxWarning.xml`, `LinuxIPConfig.exe`, `strLinuxIP`) — đây là bằng chứng chính: RayTools đặt tên "Linux" cho phía controller vì controller (EDM3000) chạy Linux. Các file này nằm ở máy Windows nhưng để **giao tiếp với/cấu hình cho** máy Linux.
- EtherCAT master phần mềm (IgH) chạy phổ biến trên Linux realtime (RT-preempt/Xenomai)
- → **Rất khả năng Linux**, nhưng manual không xác nhận literal. Để chắc 100% cần kiểm máy thật (OS boot, file .ini/.hal).

**Làm rõ:** TubeHMI chạy **Windows**, KHÔNG chạy Linux. File "Linux*" trong System/ của TubeHMI là phần Windows dùng để nói chuyện với controller Linux (config gửi đi + alarm nhận về), KHÔNG phải TubeHMI chạy trên Linux.

---

## C. 2 chế độ điều khiển: pulse HOẶC EtherCAT bus

Dòng 93: "XC4000T2 同时也支持脉冲和总线两种控制方式" — hỗ trợ **CẢ HAI** phương thức:
| Chế độ | Z axis | Đấu nối |
|--------|--------|---------|
| **总线 Bus (EtherCAT)** | velocity control (dòng 136) | RJ45 IN/OUT daisy-chain |
| **脉冲 Pulse (step/dir)** | position control (dòng 140) | dây xung riêng |

→ Giải quyết mâu thuẫn "step/dir vs EtherCAT" ở khảo sát trước: XC4000T2 hỗ trợ cả hai, tùy chọn theo nhu cầu/đời máy. Cấu hình EtherCAT khớp với `CNCAxisServoWarning.xml` (EtherCAT slave) của TubeHMI.

---

## D. Danh sách thiết bị hardware (từ mục lục + nội dung)

### D.1 Controller & PC
| Thiết bị | Vai trò |
|----------|---------|
| **EDM3000** | Nhân bus realtime — lõi motion control, EtherCAT master. 2×RJ45 (EtherCAT IN/OUT), 24V riêng, 0~+55°C, HDD+MSATA, 2×gigabit NIC |
| **IPC-E4000** | Máy tính công nghiệp (có bản vẽ kích thước + cấu hình). Chạy Windows + TubeKit/TubeHMI |
| **EDS3000** | Board I/O — 1 cổng follow laser + 2×RJ45 EtherCAT + 1 cổng F axis. Có sơ đồ đấu dây riêng (mục 3.1) |

### D.2 Servo driver — hỗ trợ 6 hãng (mỗi hãng có sơ đồ đấu dây)
安川 Yaskawa · 禾川 Hechuan · 松下 Panasonic · 台达 Delta · 富士 Fuji · 洛源 Luoyuan
- Phần mềm ghi tham số servo trực tiếp cho một số hãng

### D.3 Nguồn laser — 3 hãng (mục 2.1-2.3)
| Hãng | Model |
|------|-------|
| MAX 创鑫 Max Photonics | fiber laser |
| 热刺 Reci | single-mode continuous fiber |
| 锐科 Raycus | RFL-C3000 (3000W continuous fiber) |
- Điều khiển: PWM (占空比 duty + 频率 frequency + peak power), power-speed curve

### D.4 Follow / đầu cắt
- 1 cổng điều khiển follow laser (随动) trên EDS3000
- **External capacitive amplifier** (外置电容放大器) → điều cao điện dung độ chính xác cao qua bus (dòng 178)
- Cảm biến điện dung: calib parabol, dùng cả để phát hiện va chạm (碰板)

---

## E. Trục & mâm cặp (từ manual vận hành)

| Trục | Vai trò |
|------|---------|
| X | Beam ngang / né chuck (soft limit thứ 2) |
| Y | Feed dọc / lùi về vị trí nạp phôi |
| Z | Follow height (bus=velocity, pulse=position), servo loop kín |
| U, U2 | 2 trục xoay cho 2 mâm cặp (主卡 chính + 中卡 giữa) |
| 托举轴 | Trục nâng đỡ phôi (servo phụ, bám góc xoay) |
| 支撑轴 | Trục đỡ ống (servo phụ) |
| 抽尘轴 | Trục hút bụi/khói (servo phụ) |
| F axis | Trục phụ (cổng riêng trên EDS3000) |

**Mâm cặp:** 2 chuck — 主卡盘 (chính) + 中卡盘 (giữa/phụ), khí nén, cơ chế tránh va (卡盘避让).

---

## F. Khí trợ, sensor, nạp phôi

- **Khí:** O2 / N2 / Air — áp riêng cho cắt + đục lỗ, hiệu chuẩn DA (van tỉ lệ analog)
- **I/O:** giám sát board (点位输入输出), servo, khí+quang; ép xuất DO
- **Sensor:** cảm biến điện dung (đầu cắt), tín hiệu đến vị (chuck), timeout alarm
- **Nạp phôi tự động:** PLC 8 nhóm lệnh (support/卡爪/delay/định tâm/feed/tín hiệu ngoài/xy lanh/hút bụi), toàn xy lanh khí nén

---

## G. Module chức năng hardware (cho software Machine tương lai)

| Chức năng | Chi tiết |
|-----------|----------|
| Home 回原点 | 7 kiểu, đồng bộ trục xoay, bù offset, kiểm chuck trước |
| Jog 步进 | jog từng bước theo trục |
| Tìm cạnh 探边/寻边 | tốc độ chậm, 2 kiểu (định cao / follow), sai số 2D≤0.08mm 3D≤0.12mm |
| Tìm tâm 寻中 | 7 kiểu (单面/两面/两点/三面/四点/四面/校平+四点) tùy loại ống |
| Follow 随动 | mức follow, tốc độ, real-time calib, self-tuning Z (trễ ≤10ms) |
| Alarm servo | báo lỗi truyền thông (dây mạng/servo), OP state check, quá dòng |
| Focus | tiêu điểm cắt/đục lỗ theo công thức |
| Reset kernel | restart nhân realtime độc lập khỏi HMI |

---

## H. Ý nghĩa cho project laser_asking

1. **Xác nhận kiến trúc 2 máy:** Windows (HMI/CAM) + Linux (motion realtime + EtherCAT) — project mình: app Qt = upper, LinuxCNC = lower.
2. **XC4000T2 hỗ trợ cả pulse + EtherCAT** — máy đích có thể dùng EtherCAT (hiện đại) như TubeHMI.
3. **Tài liệu tham chiếu cho software Machine tách ra (ADR-001):** danh sách chức năng ở §G (home/jog/find-edge/find-center/follow/alarm) + thiết bị ở §D là spec cho phần điều khiển máy.
4. **Nguồn laser + servo đa hãng** — nếu làm PostProcessor/config máy, cần trừu tượng hóa để hỗ trợ nhiều hãng như XC4000T2.
5. **Follow control + capacitive sensing** — phần điều cao đầu cắt, thuộc controller (EDM3000/EDS3000), không thuộc CAM. Project CAM chỉ cần sinh G-code với Z/standoff; follow realtime để controller lo.

---

## I. Điểm chưa xác nhận (cần verify nếu quan trọng)
- OS chính xác của EDM3000 (Linux? bản nào? RT-preempt/Xenomai?) — manual không nói literal.
- Có phải LinuxCNC hay nhân tự phát triển của EMPOWER — "由 EMPOWER 技术开发的运动控制算法" (dòng 202) gợi ý có layer tùy biến.
- Giao thức chính xác Windows↔EDM3000 (gRPC port 7171 proxy đã thấy; SSH/FTP cho file).
