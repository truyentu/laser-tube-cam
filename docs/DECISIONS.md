# Architecture Decisions — laser_asking

Ghi lại các quyết định kiến trúc quan trọng để không phải bàn lại sau.

> **Làm rõ bằng chứng 2026-11-08:** Giữ nguyên các quyết định tách CAM/Machine và hướng LinuxCNC. Phần bối cảnh lịch sử gán LinuxCNC/IgH hoặc gRPC/SSH/FTP cho controller OEM chưa được xác minh; xem [đối chiếu tài liệu hãng](research-industrial-laser-controller-architecture-verified-2026-11-08.md). Sự tương đồng về phân lớp không xác nhận cùng runtime hoặc cùng hardware.

---

## ADR-001: Tách 2 phần mềm (CAM + Machine) theo mô hình RayTools

**Ngày:** 2026-07-30
**Trạng thái:** Đã chốt
**Người quyết định:** User

### Bối cảnh

Sau khi khảo sát kỹ RayTools (TubeKit + TubeHMI) — xem `research-tubekit-*.md`, `research-tubeHMI-architecture.md`, `research-gcode-convert-flow.md` — xác định được mô hình sản phẩm của họ:

- **TubeKit** = CAM authoring đầy đủ (vẽ ống, import 3D, toolpath, nesting → xuất `.epf`). Chạy PC văn phòng.
- **TubeHMI** = HMI vận hành máy (Windows). Đọc `.epf` → sinh G-code → điều khiển máy. **KHÔNG có UI vẽ ống** (chỉ nhúng `TubeKit.dll` để đọc/xử lý, không chạy `TubeKit.exe`).
- **LinuxCNC** = máy Linux riêng (192.168.3.137), motion realtime + EtherCAT. TubeHMI (192.168.3.88) nối qua LAN (gRPC/SSH/FTP).

Project laser_asking hiện tại **gộp** cả CAM + Machine Mode trong 1 app (modular monolith, có `toggleMode()` CAM/Machine).

### Quyết định

**Tách project thành 2 software riêng, tương tự RayTools:**

1. **Project hiện tại → phát triển thành "TubeKit-like" (CAM thuần)**
   - Giữ toàn bộ pipeline CAM 8 stage: Import → Recognition → Unwrap → Toolpath → Compensate → Ordering → Kinematics → PostProcess
   - Giữ CAM UI: ribbon, PartsListWidget, LayerPanel, NestingResults, TubeViewer
   - Xuất G-code / định dạng trung gian (.epf-like) cho software Machine
   - **Kinematics + PostProcess vẫn thuộc CAM** (giống TubeKit sinh được G-code)

2. **Phần Machine → tách ra, build software riêng SAU (TubeHMI-like)**
   - Machine Mode UI + LinuxCncComm + điều khiển máy tách thành project riêng
   - Chưa làm bây giờ — chỉ loại khỏi CAM project hiện tại

### Cách thực hiện (đợt này)

**Vô hiệu hóa Machine Mode UI, GIỮ code** (không xóa):
- Gỡ Machine Mode khỏi UI (toggleMode, machine dock, nút chuyển mode) trong MainWindow
- Giữ nguyên các file: LinuxCncComm, MachineControlPanel, MachineStatusBar, AlarmBar, MachineConfigDialog
- Lý do: an toàn, dễ khôi phục, không mất code khi sau này build software Machine riêng

### Lý do chọn TÁCH (dù trước đó phân tích "gộp hợp lý")

Phân tích trước khuyến nghị "modular monolith" vì team nhỏ + 1 máy. Nhưng user quyết định TÁCH vì:
- **Dễ phát triển về sau** — 2 codebase độc lập, mỗi cái tập trung 1 việc
- **Giống mô hình RayTools** đã được kiểm chứng thực tế (CAM offline + HMI vận hành)
- CAM và điều khiển máy là 2 lĩnh vực kỹ thuật khác nhau, vòng đời khác nhau

### Ranh giới tách (điểm cắt kỹ thuật)

- **CAM project (hiện tại):** kết thúc ở **PostProcess** → xuất G-code / .epf-like
- **Machine project (sau):** nhận G-code/.epf → điều khiển LinuxCNC qua LAN
- Ranh giới sạch: **file G-code/.epf là hợp đồng giữa 2 software** (giống TubeKit→TubeHMI qua .epf)

### Hệ quả

- CAM project: bỏ mọi phụ thuộc LinuxCNC/máy khỏi luồng chính. UI chỉ còn CAM mode.
- Machine project (tương lai): tham chiếu `research-tubeHMI-architecture.md` (jog/home/alarm/status, gRPC/SSH/FTP, EtherCAT).
- **Layer craft params (power/speed/gas):** vì CAM tự sinh G-code → tham số này đặt ở **CAM project** (inline trong G-code hoặc bảng layer), KHÔNG chờ Machine project.

### Xem thêm
- Plan thực hiện: `docs/plans/plan-remove-machine-mode.md`
- Kiến trúc RayTools: `research-tubeHMI-architecture.md`, `research-gcode-convert-flow.md` §4

---

## ADR-002: File trung gian .ltcp — tầng cắt, JSON lib, tầng serialization

**Ngày:** 2026-07-31
**Trạng thái:** Đã chốt
**Spec chi tiết:** `docs/spec-ltcp-intermediate-format.md`

### Bối cảnh
Theo ADR-001 (tách CAM + Machine), cần định dạng file trung gian làm "hợp đồng" giữa 2 software (như .epf của TubeKit→TubeHMI).

### Quyết định

**1. Tầng cắt = TRƯỚC Kinematics (CLPoint 2D).**
File `.ltcp` chứa toolpath 2D unwrapped (x dọc ống, a góc quanh chu vi) — CHƯA map trục máy, CHƯA G-code.
- Bằng chứng: manual XC4000T2 dòng 547 (controller chọn hướng xoay + tìm tâm ống 寻中 + follow Z realtime). Nếu file đã chứa tọa độ trục thì các bước này vô nghĩa.
- Machine software làm: đọc .ltcp → tìm tâm → Kinematics (x,a→X/Y/U/A) → follow Z → PostProcess → G-code.
- Máy-độc-lập hoàn toàn: không trục, không Z, không M-code trong file.

**2. Layer = ý nghĩa; power/speed ở Machine (theo material/thickness).**
File ghi layer id + màu + intent (cut/engrave). Power/speed/gas thực nằm ở Machine software (bảng layer theo material/thickness, như controller RayTools 7 layer).
- Giai đoạn CAM-first: .ltcp có `suggested` params để CAM tự sinh G-code test. Khi có Machine software → chuyển sang bảng layer riêng.

**3. JSON lib = nlohmann/json (header-only).**
- Lý do: khớp core types (std::string/double), KHÔNG kéo Qt vào tầng logic, Machine software (có thể không dùng Qt) tái dùng reader được.
- Không chọn QJsonDocument vì trói serialization vào Qt/ui.

**4. Tầng serialization = `src/io/` mới (core-level).**
- `io/LtcpWriter.{h,cpp}` (TubeDocument → .ltcp), `io/LtcpReader.{h,cpp}` (.ltcp → TubeDocument).
- Lý do: I/O thuần thuộc core-level; Machine software tái dùng `io/LtcpReader` nguyên vẹn; test round-trip headless (BUILD_TESTS). Dependency: `io/` → `core/`, không phụ thuộc geometry/ui.

### Thời điểm implement
Implement writer/reader (L1-L5 trong spec) **SAU** khi Phase A xong (A4 normal vector, A2 arc) — vì schema `toolpaths.points` phụ thuộc normal/arc. Làm giờ sẽ thiếu field, phải sửa lại.

### Còn để ngỏ
- Tên `.ltcp` (đề xuất, có thể đổi)
- Bảng layer theo material/thickness: làm khi build Machine software

---

## ADR-003: Workflow UX — không auto, output là .ltcp (G-code chỉ preview)

**Ngày:** 2026-07-31
**Trạng thái:** Đã chốt
**Spec:** `docs/spec-workflow-ux.md`, `docs/spec-ltcp-intermediate-format.md`

### Bối cảnh
Cân nhắc auto-pipeline (PipelineRunner tự chạy 8 stage) vs thủ công như TubeKit. Đồng thời phát hiện mâu thuẫn: TubeKit KHÔNG xuất G-code (xuất .epf trung gian), nhưng pipeline mình sinh G-code luôn.

### Quyết định

**1. KHÔNG auto-pipeline.** Theo mô hình TubeKit — user thao tác thủ công từng bước (import/vẽ → craft từng công nghệ → nesting → sort → export). Bỏ hướng "auto-first".
- TubeKit chỉ có "auto cục bộ" trong từng chức năng (auto nesting/sort/anti-collision khi user bấm nút đó), KHÔNG auto toàn pipeline.
- `autoGenerateEnabled_` (trong MainWindow) → tắt/bỏ. User bấm nút để chạy từng bước.

**2. Output CHÍNH = `.ltcp` (không phải G-code).** Giống TubeKit xuất .epf. G-code do Machine software sinh sau.

**3. Option B (chốt): CAM TẠM giữ Kinematics + PostProcess để PREVIEW/TEST nội bộ.**
- Lý do: giai đoạn CAM-first chưa có Machine software → cần sinh G-code để test/verify kết quả cắt.
- G-code chỉ để **preview nội bộ** (xem trước trong app), KHÔNG phải output chính thức.
- Output chính thức = `.ltcp` (đúng hợp đồng TubeKit→Machine).
- Khi có Machine software: G-code chuyển hẳn sang đó, CAM chỉ xuất `.ltcp`.

### Hệ quả
- Ranh giới CAM đúng nghĩa dừng ở Ordering → `.ltcp`. Kinematics+PostProcess là "tạm giữ để preview", không phải chức năng CAM cốt lõi.
- UI: bỏ auto, thêm nút export `.ltcp` (chính) + export G-code (preview/test).
- Khớp ADR-002 mục "thời điểm implement .ltcp".

### Xem thêm
- `spec-workflow-ux.md` (workflow thủ công, so sánh TubeKit)
