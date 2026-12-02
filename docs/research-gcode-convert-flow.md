# Luồng convert Ống → G-code (TubeKit) + Đối chiếu CustomPostProcessor

**Nguồn:** manual TubeKit + `GcodeParameter.xml` (TubeKit), `GcodeParameterConfig.xml` + `LinuxNestingConfigV7.ini` (TubeHMI)
**Ngày:** 2026-07-30
**Đối chiếu với:** `src/postprocessor/custom/CustomPostProcessor.cpp` của project laser_asking

---

## PHẦN 1 — Luồng convert Ống → G-code

### Nguyên tắc: mọi nguồn hội tụ về 1 mô hình chung
Ống từ **import STEP** hay **vẽ part mới** (AnyCAD Sketch/Feature) đều tạo ra **mô hình B-Rep ống nội bộ chung**. Từ đó pipeline giống hệt nhau, không phân biệt nguồn.

### Pipeline (khớp 8 stage project mình)
```
ỐNG 3D (import STEP / vẽ part mới)
  ▼ ① Recognition — nhận tiết diện, hướng ép, tách feature (lỗ/cắt đứt)
  ▼ ② Unwrap — 3D→2D (UV), rời rạc hóa (CircleTubePointAngle=2°)
  ▼ ③ Craft/Toolpath — lead, compensate, microjoint, bridge, chop, 相贯孔, 焊缝补偿
  ▼ ④ Nest + Sort — xếp part lên chiều dài ống, thứ tự cắt (theo Y / theo mặt)
  ▼ ⑤ Kinematics — 2D toolpath → tọa độ máy (X Y Z U A)
  ▼ ⑥ PostProcess — sinh text G-code (theo GcodeParameter.xml)
  ▼
FILE .epf (mở bằng TubeHMI để cắt)
```

### Bước ⑤ Kinematics — ánh xạ trục (TubeKit)
| Trục | Vai trò | Nguồn |
|------|---------|-------|
| X (Beam) | dầm ngang | tọa độ ngang trên mặt ống |
| Y (Feed) | nạp phôi dọc | vị trí dọc theo ống |
| Z | nâng/hạ đầu cắt | standoff |
| U (Rotation) | **xoay ống** | góc quanh chu vi ống |
| A (Pendulum) | **lắc đầu cắt (bevel)** | góc vát 焊缝补偿 |

### Bước ⑥ PostProcess — cấu trúc G-code TubeKit (từ GcodeParameter.xml)
```gcode
G21                        ; mm
G90                        ; absolute
G64 P0.065 Q0.00001        ; path blending
o<process_start> call      ; macro khởi tạo (LinuxCNC subroutine)
G92 X0 Y0 U0 Z0            ; set gốc
M180 P0
  o<part_start> call
    o<layer_start> call    ; = bật laser/gas cho layer này
      G01/G02/G03 ...      ; cắt (arc fit bật, I/J cho cung)
    o<layer_end> call      ; = tắt laser
  o<part_end> call
o<process_end> call
M02
```

Cấu trúc phân cấp macro: `process → part → layer(shape)`. Mỗi cấp gọi subroutine `o<...> call` (LinuxCNC O-word). Laser/gas/follow được đóng gói TRONG các macro này, không viết inline.

### M-code TubeKit/TubeHMI (từ LinuxNestingConfigV7.ini)
| M-code | Chức năng |
|--------|-----------|
| M62 P0 / M63 P0 | Laser ON / OFF (synchronized digital output) |
| M64 P1 / M65 P1 | Flycut bật / tắt |
| M62 P5 / M63 P5 | Short distance (di chuyển ngắn) |
| M101 P1..P9 | Chọn tool/layer công suất |
| M160 P1 | Focus test |
| M180 P0 | Init (đầu chương trình) |

**Đặc trưng TubeKit:** dùng **macro subroutine** (`o<layer_start>`) để đóng gói toàn bộ logic pierce/laser/gas/follow — file G-code chính chỉ gọi macro, chi tiết nằm trong file .ngc subroutine riêng của controller.

---

## PHẦN 2 — Đối chiếu CustomPostProcessor vs GcodeParameter.xml

### 2.1 Bảng so sánh tổng thể

| Hạng mục | TubeKit (GcodeParameter.xml) | CustomPostProcessor (project) | Đánh giá |
|----------|------------------------------|-------------------------------|----------|
| Controller | LinuxCNC | LinuxCNC | ✅ khớp |
| Đơn vị | G21 | G21 | ✅ |
| Tọa độ | G90 | G90 | ✅ |
| Feed mode | (không nêu) | G94 | ✅ (project rõ hơn) |
| **Path blending** | **G64 P0.065 Q0.00001** | ❌ không có | ⚠️ THIẾU |
| Set gốc | G92 X0 Y0 U0 Z0 | ❌ không có (chỉ G0 X0 A0) | ⚠️ THIẾU |
| **Trục** | **X Y Z U A** | **X Y A** (Y optional) | ⚠️ THIẾU Z, U |
| **Macro subroutine** | **o\<part/layer/process\> call** | ❌ inline hết | ⚠️ Kiến trúc khác |
| Laser control | M62/M63 (digital sync) | **M67 E0 Q (analog) + M62/M63** | ⚠️ Kiểu khác |
| Flycut | M64/M65 P1 | ❌ không có | ⚠️ THIẾU |
| Arc fitting | G02/G03 + I/J (IsEnableArcFit) | ❌ chỉ G0/G1 | ⚠️ THIẾU |
| Tool/layer | M101 P1..P9 | ❌ không có | ⚠️ THIẾU |
| Chuck avoid | ChuckAvoid=true (macro avoidcontrol) | ❌ không có | ⚠️ THIẾU |
| Corner slow-down | o\<leadline_start/end\> | ✅ có (tự tính góc >45°) | ✅ project có, cách khác |
| Pierce | macro | ✅ pierceSequence (dwell + power ramp) | ✅ project có |
| Microjoint | macro layer_end/start | ✅ M63/M62 gap | ✅ |
| Cooling point | o\<cool\> call | ✅ dwell 500ms | ✅ |
| File ext | .ngc / .epf | .ngc | ✅ |

### 2.2 Điểm KHÁC BIỆT CỐT LÕI: analog vs digital laser control

**TubeKit** — laser điều khiển qua **digital output đồng bộ motion**:
```gcode
M62 P0   ; laser ON (synced with next motion)
M63 P0   ; laser OFF
```
Công suất/tần số nằm trong macro `o<layer_start>` (gọi theo layer màu — mỗi màu 1 bộ tham số, cấu hình trong TubeHMI).

**CustomPostProcessor** — laser qua **analog power (M67) + digital gate**:
```gcode
M67 E0 Q80   ; set analog power 80% (E0 = analog output 0)
M62 P0       ; modulation/gate ON (synced)
...
M63 P0       ; gate OFF
M67 E0 Q0    ; power to 0
```
→ Project mình điều khiển **công suất trực tiếp trong G-code** (M67 analog), TubeKit **ẩn công suất trong macro layer**. Cả 2 đều hợp lệ LinuxCNC, nhưng khác triết lý:
- TubeKit: G-code gọn, tham số ở controller (dễ đổi tham số không cần sinh lại G-code)
- Project mình: G-code tự chứa đủ, không phụ thuộc macro controller (portable hơn, nhưng đổi tham số phải sinh lại)

### 2.3 Những gì CustomPostProcessor CÓ mà đáng giữ
- **pierceSequence**: dwell + power ramp (pierce 100% → cut power) — TubeKit ẩn trong macro, project mình rõ ràng. Tốt.
- **Corner slow-down tự động**: phát hiện góc >45° → giảm power+feed. TubeKit dùng macro leadline. Cách project mình chủ động hơn.
- **Microjoint/cooling inline**: rõ ràng, không cần macro controller.
- Gas control M62/M63 P1 (O2), P2 (Air).

### 2.4 Những gì CustomPostProcessor THIẾU (theo độ ưu tiên)

| # | Thiếu | Độ ưu tiên | Lý do |
|---|-------|-----------|-------|
| 1 | **G64 path blending** | CAO | Thiếu → máy dừng-chạy tại mỗi điểm, cắt góc cạnh giật. Thêm `G64 P<tol> Q<tol>` vào header |
| 2 | **Arc output G02/G03** | CAO | Hiện chỉ G1 tuyến tính → cung tròn thành nhiều đoạn thẳng, file lớn + cắt không mượt. Cần arc fitting |
| 3 | **Trục U (xoay ống riêng)** | TB | Project dùng A cho xoay. Nếu máy đích tách U (xoay) và A (bevel) thì cần bổ sung |
| 4 | **G92 set gốc** | TB | Đảm bảo gốc tọa độ nhất quán |
| 5 | **Flycut M64/M65** | TB | Tăng tốc cắt lỗ đều — chưa có ToolpathStage flycut |
| 6 | **Layer/tool M101** | THẤP | Nếu dùng nhiều bộ tham số theo layer màu |
| 7 | **Chuck avoid** | THẤP | An toàn — tránh cắt vùng kẹp |
| 8 | **Trục Z** | THẤP | Nâng/hạ đầu cắt (nếu máy có follow control riêng) |

### 2.5 Khuyến nghị

**Nên làm ngay (ảnh hưởng chất lượng cắt):**
1. Thêm `G64 P0.065 Q0.00001` vào `header()` (path blending)
2. Thêm arc output (G02/G03) — cần ToolpathStage/Kinematics giữ thông tin cung thay vì chỉ điểm

**Cân nhắc theo máy đích:**
3. Nếu máy có trục U riêng + bevel A → mở rộng MachinePoint (đã có Z, U fields trong KinematicsStage)
4. Flycut nếu cần tốc độ

**Giữ nguyên (project làm tốt hơn/rõ hơn TubeKit):**
- Analog power M67 (portable, tự chứa)
- Pierce sequence tường minh
- Corner slow-down chủ động

**Quyết định kiến trúc cần chốt:** giữ kiểu **inline analog (M67)** hay chuyển sang **macro subroutine (o<> call)** như TubeKit?
- Inline: G-code portable, không cần cài macro lên controller. Phù hợp nếu controller mình tự quản.
- Macro: giống TubeKit/TubeHMI, tham số đổi ở controller. Phù hợp nếu dùng chung hệ TubeHMI.
→ Vì project độc lập (không chạy trên TubeHMI), **kiểu inline hiện tại hợp lý** — chỉ cần bổ sung G64 + arc.

---

## PHẦN 3 — Laser control tốc độ cao + chống trễ (M62/M63 sync vs M64/M65)

**Nguồn:** `GcodeParameter.xml` (TubeKit + TubeHMI), `LinuxNestingConfigV7.ini` section `[NC_CUT_Fly]`
**Vấn đề:** Cắt laser ống bật/tắt liên tục (nhiều lỗ). Làm sao start/stop laser ở tốc độ cao mà không bị trễ / không dừng máy?

### 3.1 Hai chế độ cắt

**Chế độ thường (từng lỗ, có pierce):** đóng gói trong macro
```
o<layer_start> call   ← bật laser + gas + pierce cho 1 đường cắt
o<layer_end> call     ← tắt laser
```

**Chế độ tốc độ cao = FLYCUT (飞行切割):** từ GcodeParameter.xml
```xml
<FlyCutStart>M64 P1</FlyCutStart>            ← bật chế độ flycut
<FlyCutEnd>M65 P1</FlyCutEnd>                ← tắt chế độ flycut
<FlyCutTurnOnLaser>M62 P0</FlyCutTurnOnLaser>   ← BẬT laser (sync motion)
<FlyCutTurnOffLaser>M63 P0</FlyCutTurnOffLaser> ← TẮT laser (sync motion)
```
Fly micro-connection (kênh P5): `M63 P5` / `M62 P5`.

### 3.2 Điểm mấu chốt: M62/M63 KHÁC M64/M65 (LinuxCNC)

| M-code | Loại | Hành vi | Dùng cho |
|--------|------|---------|----------|
| **M62/M63 P\<n\>** | **Synchronized digital output** | Xếp hàng CÙNG segment motion kế tiếp; bật/tắt đúng thời điểm bắt đầu segment; **KHÔNG dừng máy** | Bật/tắt laser tốc độ cao (flycut) |
| M64/M65 P\<n\> | Immediate digital output | Thực thi ngay khi interpreter đọc tới; KHÔNG sync vị trí | Set chế độ flycut on/off (không cần chính xác thời điểm) |
| M66/M67/M68 | Analog I/O | Đọc/ghi analog (công suất) | M67 = công suất laser |
| M3/M5, M-code user thường | Queue-buster | **CHỜ queue rỗng → DỪNG motion** | KHÔNG dùng cho tốc độ cao |

**Tại sao M-code thường không dùng được (đúng lo ngại về độ trễ):**
- Interpreter LinuxCNC look-ahead hàng trăm dòng để blend đường (G64)
- M-code thường chờ queue rỗng rồi mới chạy → dừng máy từng lỗ → chậm + cháy mép
- **M62/M63 giải quyết:** được queue cùng motion, motion controller (realtime) thực thi output đúng vị trí, máy vẫn blend liên tục

### 3.3 Chống trễ ở 2 tầng dưới G-code

G-code chỉ *khai báo* "bật laser tại điểm này". *Thực thi đúng thời điểm* (chống trễ) do 2 tầng dưới lo:

**Tầng 1 — LinuxCNC realtime (HAL):** chu kỳ ~1kHz (1ms)
- `motion.digital-out-NN` synchronized — bật đúng servo cycle
- Độ chính xác thời điểm cỡ mili-giây

**Tầng 2 — Phần cứng laser (quan trọng nhất):**
- Fiber laser nhận PWM/analog trực tiếp từ card điều khiển (EtherCAT / digital I/O riêng), đáp ứng cỡ **micro-giây**
- Card cao cấp: **position-synchronized output** — bật/tắt theo vị trí encoder thay vì lệnh phần mềm → trễ gần bằng 0
- TubeHMI có card chuyên dụng + EtherCAT (thấy trong `CNCAxisServoWarning.xml` — mỗi trục là EtherCAT slave)

### 3.4 Tóm tắt trả lời "có sợ độ trễ không"

- **Vẫn qua M-code LinuxCNC** — nhưng M62/M63 (sync), KHÔNG phải M3/M5 hay M-code chờ queue
- Độ trễ KHÔNG nằm ở "gửi M-code" mà ở **cách LinuxCNC queue lệnh sync + card laser đáp ứng realtime**
- Cần **LinuxCNC realtime kernel + EtherCAT + card laser chuyên dụng** — không phải PC thường

### 3.5 Đối chiếu project laser_asking

| Hạng mục | TubeKit/TubeHMI | CustomPostProcessor (project) | Ghi chú |
|----------|-----------------|-------------------------------|---------|
| Laser gate sync | M62 P0 / M63 P0 | ✅ có M62 P0 / M63 P0 | Đúng cơ chế sync |
| M64/M65 | P1 = flycut mode | dùng P3 = arm/disarm source | **Khác nghĩa!** cần thống nhất |
| Flycut mode | M64 P1 / M65 P1 | ❌ chưa có | Phase B5 |
| Logic cắt hàng loạt lỗ không dừng | có | ❌ chưa có | Phase B5 |
| Chống trễ (HAL + card) | LinuxCNC realtime + EtherCAT + card laser | Thuộc setup máy đích | Phase F (Machine Mode) |

**Kết luận cho project:**
1. PostProcessor mình đã đúng nguyên lý (M62/M63 sync gate). ⚠️ Lưu ý: M64/M65 mình dùng cho arm/disarm — nếu thêm flycut cần tránh xung đột nghĩa với M64/M65 P1.
2. **Flycut (Phase B5)** = cần: (a) ToolpathStage nhận diện lỗ đều → nối thành đường flycut; (b) PostProcessor sinh M64 P1...M62/M63 P0...M65 P1.
3. **Chống trễ thực tế** phụ thuộc phần cứng máy đích (HAL config + card laser), nằm ngoài G-code — thuộc Machine Mode setup (Phase F). Nếu máy không có card sync-by-position, flycut vẫn chạy nhưng tốc độ giới hạn bởi realtime latency (~1-2ms), vẫn nhanh hơn nhiều so với pierce từng lỗ.

---

## PHẦN 4 — Ranh giới kiến trúc: TubeKit (.epf) → TubeHMI (G-code)

**Nguồn:** manual TubeKit mục 2.8.1, 2.8.2
**Vấn đề:** TubeKit xuất G-code trực tiếp cho TubeHMI, hay xuất định dạng khác?

### 4.1 TubeKit KHÔNG xuất G-code — xuất .epf

Từ manual:
- Mục 2.8.1: "TubeKit 会将所有排样结果保存到...文件格式为 **epf**" — lưu kết quả nesting dạng **.epf**
- Mục 2.8.2: ".epf... 可用 **TubeHMI 软件打开加工**" — .epf mở bằng TubeHMI để gia công
- Mục 2.8.1: "在 [TubeHMI] 里打开时，将自动进入**加工计划界面**" — TubeHMI mở .epf → giao diện kế hoạch gia công, đếm số lần cắt

```
TubeKit (CAM offline)                TubeHMI (điều khiển máy)
─────────────────────                ────────────────────────
vẽ part / import STEP
   ▼
recognition → toolpath → craft
   ▼
nesting + sort
   ▼
Export → .epf  ────────────────────▶ mở .epf
  (KHÔNG phải G-code)                   ▼
                                     SINH G-code (LinuxCNC)
                                     theo GcodeParameter.xml của HMI
                                        ▼
                                     controller realtime → cắt
```

### 4.2 .epf chứa gì (suy luận)

`.epf` = "processing file" — chứa **toolpath đã xử lý công nghệ + nesting**, KHÔNG phải G-code text:
- Đường cắt (contour) đã unwrap + đã thêm lead/compensate/microjoint/flycut
- Thông tin part, tiết diện ống, layer (màu → tham số cắt)
- Kết quả nesting (part ở đâu trên ống) + thứ tự sort
- Số lượng cần cắt / đếm

### 4.3 Tại sao tách CAM (.epf) và sinh G-code (2 bước riêng)

| Lý do | Giải thích |
|-------|-----------|
| Tham số máy ở HMI | Công suất/tốc độ/gas theo layer màu cấu hình ở TubeHMI. CAM không biết máy cụ thể |
| 1 file .epf chạy nhiều máy | Mỗi máy sinh G-code riêng theo config (trục U/A, driver servo, M-code) |
| G-code phụ thuộc realtime | Flycut, chuck avoid, tìm tâm ống cần thông tin máy thật lúc chạy |
| Macro `o<layer_start> call` | Nội dung macro nằm ở controller/HMI, không ở CAM |

→ **TubeKit = phần "hình học + công nghệ" (máy-độc-lập); TubeHMI = phần "biến thành G-code cho máy cụ thể" (máy-phụ-thuộc).**

### 4.4 Đối chiếu project laser_asking — GỘP hay TÁCH?

| | TubeKit + TubeHMI | laser_asking (mình) |
|---|-------------------|---------------------|
| Ranh giới CAM/máy | TubeKit xuất .epf → TubeHMI sinh G-code | **Sinh G-code TRỰC TIẾP** trong PostProcess |
| Phân tách | 2 phần mềm riêng | 1 app (CAM + PostProcess chung pipeline) |
| Tham số máy | Ở HMI, tách khỏi CAM | Inline trong G-code (M67 analog) |
| Định dạng trung gian | .epf | Không có — pipeline chạy thẳng tới G-code |

**Project mình GỘP cả 2 vai trò** vào 1 app: pipeline 8 stage chạy thẳng tới PostProcess sinh G-code, không qua .epf.

### 4.5 Ưu/nhược & khuyến nghị

**Cách GỘP (project mình):**
- ✅ Đơn giản, 1 app, G-code portable tự chứa
- ✅ Phù hợp khi chạy độc lập, tự quản controller
- ❌ Đổi tham số máy → phải sinh lại G-code; 1 build G-code chỉ cho 1 cấu hình máy

**Cách TÁCH (TubeKit/TubeHMI):**
- ✅ Linh hoạt: 1 file .epf chạy nhiều máy; đổi tham số ở HMI không cần sinh lại CAM
- ❌ Phức tạp: 2 phần mềm, cần định dạng trung gian + macro ở controller

**Khuyến nghị cho project:**
- **Hiện tại GỘP là hợp lý** — project độc lập, không dùng chung hệ TubeHMI.
- **Nếu sau này** cần tách CAM (PC văn phòng) khỏi máy (controller riêng) → mới cần định dạng trung gian kiểu .epf. Chưa cần bây giờ.
- Ranh giới trong project mình tương ứng: **Kinematics stage = ranh giới "máy-độc-lập"** (toolpath 2D→tọa độ máy), **PostProcess stage = "máy-phụ-thuộc"** (sinh G-code). Nếu cần tách sau này, xuất dữ liệu tại ranh giới sau Kinematics (giống .epf) là điểm cắt tự nhiên.
