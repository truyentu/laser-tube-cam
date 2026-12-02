# Nghiệm thu Nâng cấp Giao diện Công nghiệp HMI/HMD (`r66` — Wave 1 + Wave 2)

- **Ngày hoàn tất:** `2026-12-02` (`Asia/Bangkok`)
- **Kế hoạch đã duyệt:** [2026-12-02-r66-industrial-hmi-ui-ux-polish-plan.md](../../plans/2026-12-02-r66-industrial-hmi-ui-ux-polish-plan.md)
- **Thực thi Release Candidate (`r66`):** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r66.exe`
  - **Kích thước:** `23,475,200` bytes
  - **SHA-256:** `80FA75697B1C987515168B6A5CD2DE9312E87278D2CBCE9596105B09D6298624`
- **Bảo toàn lịch sử & Baselines:**
  - `60/60` file thực thi lịch sử (`r02..r65.exe`) giữ nguyên từng byte (`HISTORICAL_CHECKED=60`, `MISMATCHES=0` đối chiếu với `debug_output/r66-hmi-polish-20261202/pre-r66-historical-binaries.sha256.txt`).
  - `16/16` gói baseline đóng băng trong `docs/approved/**` vượt qua `inspire.mjs verify` (`"status": "PASS", "errors": []`).
- **Kiểm thử tự động (`CTest`):** **`930/930 PASS` (`100%`, `0` lỗi)** — bao gồm toàn bộ `925` test hiện hữu + **`5/5` test mới `IndustrialHmiR66.*`** tại [test_industrial_hmi_r66.cpp](../../../tests/test_industrial_hmi_r66.cpp).

---

## 1. Hạng mục Nâng cấp Đã Triển khai (`Wave 1A + Wave 1B + Wave 2`)

### Wave 1A — Nhận diện Thương mại, Ribbon 2-Tone, Cột Trái, Bảng Nest & Dải Layer
1. **Window Branding & Header đơn gọn gàng (`IndustrialHmiTheme`, `MainWindow`, `main.cpp`):**
   - Thiết kế App Icon riêng (`makeLaserTubeAppIcon()`: ống thép vát 3D + tia laser cam `#FF6B32`) cho tiêu đề cửa sổ và Windows Taskbar.
   - Đổi tiêu đề cửa sổ từ tên thư mục dev `"laser_asking"` sang chuẩn thương mại `"Laser Tube CAM — Untitled.ltcp"` / `"Laser Tube CAM — <file>.ltcp *"` (và `"Chưa đặt tên.ltcp"` ở chế độ Tiếng Việt).
   - Xóa cụm 3 nút cửa sổ giả lặp `− □ ×` trên thanh `camTitleBar`, giữ thanh `camTitleBar` cao `30px` gradient Deep Navy-Steel (`#3B5B8A → #2E4A73`) sạch sẽ.
2. **Hệ thống Icon Ribbon 2-Tone Công nghiệp (`makeIndustrialRibbonIcon`, `RibbonToolbar.cpp`):**
   - Kết hợp kho icon độ phân giải cao `:/icons/resources/icons/*.png` (`@2x` DPR) và bộ vector 2-tone (`#334155` slate + điểm nhấn ngữ nghĩa `#0284C7` xanh / `#16A34A` lá / `#EA580C` cam / `#DC2626` đỏ).
   - Chế độ `QIcon::Disabled` giữ lại `55%` độ bão hòa màu ngữ nghĩa + `68%` alpha (thay cho lớp sương mù xám `opacity 0.36` trước đây), giúp kỹ thuật viên nhận diện tức thì nhóm lệnh từ khoảng cách `60–80 cm`.
   - Ẩn nhãn nhóm lặp thừa ở đáy các cột đơn (`Sort`, `File`, `Help`) và căn giữa nút theo chiều dọc.
3. **Cột Trái (`PartsListWidget` & `LayerContextWidget`):**
   - Nâng cấp 7 nút `Add ...` thành thẻ card bo góc `35px` (`icon 22×22`, hover `#EFF6FF` viền `#2563EB`).
   - Thu gọn khung `Current context` ở trạng thái rỗng (`maxHeight: 58px`, ẩn thanh cuộn thô `16px`) nhưng vẫn giữ hiển thị hợp lệ cho hợp đồng `LayerUi.EmptyLibraryKeepsContextVisibleAndDropsOldPart`, tự động mở rộng toàn phần với thanh cuộn mảnh `7px` khi có phôi.
   - Chuẩn hóa tiêu đề `"identity / Craft"` thành `"Part Info & Craft"`.
4. **Bảng Kết quả Nest (`NestingResultsWidget`) & Thanh Bố cục Thanh (`PlacementStripWidget`):**
   - Thay màu dòng chọn đỏ-nâu báo lỗi `#834949` bằng **Selection Steel Blue** (`#DBEAFE` nền, chữ `#0F172A` demibold, vạch nhấn trái `3px #2563EB`) và căn phải các cột số (`1..5`).
   - Phân màu huy hiệu `P1, P2, P3...` theo từng loại chi tiết (`distinctPartBadgeColor`), định dạng `Tail` thành huy hiệu cảnh báo cam hổ phách (`#B45309`) và chống đè nhãn `Remnant` khi phần dư hẹp.
5. **Dải Màu Layer Phải (`LayerPanelWidget`):**
   - Thay nhãn tĩnh `✓ / ×` lệch lề bằng 2 nút thao tác nhanh `✓` (`L1 Default Cut`) và `M` (`L8 Mark / Engrave`), bo góc `3px` các ô màu, nâng độ tương phản `L3` (`#2563EB`) và in số thứ tự `1..8` ở góc phải dưới mỗi ô.

### Wave 1B — Viewport 3D Midnight CAD, Cụm Phím Góc Nhìn Nổi, Dark HUD & Hộp Thoại Đồng Nhất
1. **Viewport 3D Midnight CAD Gradient & Trục XYZ Sáng Rõ (`TubeViewerWidget`):**
   - Mặc định nền 3D chuyển sắc dọc **Midnight CAD (`#0F172A` trên → `#1E293B` dưới)** qua OCCT `SetBgGradientColors(..., Aspect_GFM_VER)`, có tùy chọn chuyển 1-click về nền đen tuyền `Classic black viewport (#000000)` trong `Display -> Modify theme`.
   - Nâng cấp trục tọa độ góc trái dưới bằng `ZBufferTriedronSetup` RGB tươi sáng + nhãn trục màu trắng tuyết `Quantity_NOC_SNOW` (`scale = 0.10`, thay cho `GRAY30` chìm vào nền tối).
2. **Thanh Góc nhìn Nhanh Nổi (`floatingViewBar`) & Dark Simulate HUD (`camPlayback`):**
   - Bổ sung cụm pill `[Fit | Iso | Top | Front | Right | G0 | Chuck]` ở góc trên phải viewport 3D (kèm phím tắt `F` để Fit, `Ctrl+N` mở Auto Nest, `Ctrl+G` mở PostProcessor).
   - Tái thiết kế thanh `camPlayback` thành thanh **Dark HUD** (`#0F172A`, viền `#334155`, nút chính `▶ Simulate` `#2563EB`, con trượt `#38BDF8`), nâng `camLegend` lên `height() - 122` để không bao giờ che `PlacementStrip`, và gắn nút hành động trực tiếp `[Auto Nest ▸]` lên banner cảnh báo stale.
3. **Đồng bộ Hộp thoại, G-Code Syntax Highlighter & Huy hiệu An toàn (`PostProcessorDialog`, `SystemConfigDialogs`):**
   - Áp dụng `applyUnifiedDialogCardStyle` + thanh cuộn mảnh `7px` và Dark Tooltip toàn cục.
   - Tích hợp `GCodeSyntaxHighlighter` (tô màu header thanh, comment, `G0` rapid xanh, `G1/G2/G3` cắt lá, `M62..M68` laser/khí đỏ, góc quay `A/U` lam đậm, tốc độ `F` cam) và 4 huy hiệu an toàn trực tiếp (`[✓ 4-Axis XYZA/YXZU]`, `[✓ Chuck Safe]`, `[✓ ΔA ...]`, `[⚡ -N Moves]`).
   - Mở rộng `CuttingHeadParaDialog` (`824×616`, cột danh sách `288px`) để hiển thị trọn vẹn tên dài nhất `BS12KCAT/20KCAT/30KCAT/40KCATplus 海外 220/300` không cắt chữ và cập nhật placeholder `.igs/.iges`.

### Wave 2 — Mâm cặp 3D Chuck + Vùng Cấm Đỏ Mờ, Kéo-Thả File, Select-on-Focus & Chuyển Nhanh `EN/VI` · `mm/in`
1. **Mô hình 3D Mâm cặp 4 Chấu (`chuckShape`) & Vùng Cấm Đuôi Phôi (`deadZoneShape`):**
   - Dựng trực tiếp mâm cặp kim loại 4 chấu kẹp ở đuôi cây phôi (`x = stockLen`) cùng khối trụ/hộp cảnh báo đỏ mờ (`transparency = 0.68`, viền nét đứt) đúng bằng chiều dài `reservedTailMm`, tự động quay đồng bộ theo góc `chuckRotationDeg` khi chạy mô phỏng 4 trục và bật/tắt tức thì qua nút `[Chuck]` hoặc `Display -> Modify theme -> Show 3D chuck & dead-zone`.
2. **Kéo-Thả File Toàn Cửa sổ (`Drag & Drop`):**
   - Kéo thả trực tiếp `.ltcp` (mở dự án), `.step`/`.stp` (nhập ống 3D), `.eedf`/`.modelpart` và `.dxf` vào cửa sổ chính.
3. **Shop-Floor Select-All-On-Focus & Nút Chuyển Nhanh `[EN / VI]` · `[mm / in]`:**
   - Bộ lọc toàn cục tự bôi đen giá trị số khi click vào ô nhập (`QLineEdit`, `QAbstractSpinBox`).
   - Cụm nút 1-click `[EN]` ↔ `[VI]` và `[mm]` ↔ `[inch]` ngay góc phải thanh trạng thái (đồng bộ hai chiều với `Display -> Select language` và `SystemConfig`).

---

## 2. Bằng chứng Kiểm chứng Thực tế (`Computer Use Hybrid v2` tại `1366×768`)

Thư mục bằng chứng PNG đã chụp và mở đối chiếu từng vùng bằng `read_file`: `debug_output/r66-hmi-polish-20261202/`

| STT | Màn hình / Quy trình kiểm chứng | Ảnh chụp thực tế (`WGC D3D11`) | Kết quả |
| --- | --- | --- | --- |
| 1 | Màn hình khởi động `r66` (App icon, tiêu đề `Laser Tube CAM — Untitled.ltcp`, header đơn, Ribbon 2-tone, 7 card `Add ...`, nền Midnight CAD gradient, trục XYZ trắng/RGB, thanh `floatingViewBar`, Dark `Simulate` HUD, ô `Current context` gọn sạch) | `06-r66-final-empty-shell.png` (so với `r65` `debug_output/ui-ux-audit-20261202/02-live-laser-tube-cam.png`) | **PASS** |
| 2 | Cảnh phôi xếp thanh thực tế (`Ø60 × 450`, `Stock 1000 mm`, `Tail 140 mm`) với **Mâm cặp 3D 4 chấu + Vùng cấm đỏ mờ `140 mm`**, dòng chọn **Selection Steel Blue `#DBEAFE`**, thanh `P1 | Remnant | Tail` phân màu rõ ràng và `camLegend` nằm tách biệt phía trên | `10-r66-final-result-bar.png`, `02-r66-nested-3d-chuck-hud.png` | **PASS** |
| 3 | Hộp thoại `4-Axis G4 PostProcessor Settings` (`Ctrl+G`) với **G-Code Syntax Highlighting** + **4 Safety Pill Badges** (`✓ 4-Axis XYZA`, `✓ Chuck Safe`, `✓ ΔA 3.0°`, `⚡ -341 Moves`) + giao diện thẻ card đồng nhất | `03-r66-postprocessor-syntax-badges.png` | **PASS** |
| 4 | Hộp thoại `Cutting head para` (`824×616`, danh sách `288px`) hiển thị đầy đủ cả `34/34` model đầu cắt Raytools (kể cả `BS12KCAT...plus 海外 220/300`), các nút `+ / − / Copy` sắc nét và placeholder `.igs/.iges` | `08-r66-final-cutting-head-catalog.png` | **PASS** |
| 5 | Chuyển đổi ngôn ngữ 1-click `[EN]` ↔ `[VI]` (`Laser Tube CAM — Chưa đặt tên.ltcp`, nhóm Ribbon & bảng tạo phôi Tiếng Việt không tràn chữ, khôi phục sạch về `EN`) | `05-r66-vietnamese-mode.png` | **PASS** |

---

## 3. Trạng thái Tiến trình (`Process Hygiene`)

- Đã đóng êm tiến trình cũ `laser-tube-cam-ui-r65.exe` (`PID 18696`) và các phiên QA trung gian (`PID 19940`, `PID 9364`); `0` tiến trình `ctest` / `*_tests` còn tồn đọng.
- Không can thiệp tiến trình tham chiếu `TubeKit.exe` (`PID 12616`) của người dùng.
- Khởi chạy sẵn 1 phiên sạch `laser-tube-cam-ui-r67.exe` (`PID 9024`, trạng thái mặc định `Untitled.ltcp`, `EN`, `mm`, `Ice-Steel Light #B8C7D9 → #E2E8F0`) sau khi đã đóng sạch `r66.exe` (`PID 10568`) và các phiên QA `r67` trung gian (`PID 10360`, `PID 20268`).

---

## 4. Bản Cập nhật `r67` — Viewport Mặc định **Ice-Steel Light (`#B8C7D9 → #E2E8F0`)** & Tương phản CAM Thông minh (`2026-12-02`)

- **Thực thi Release Candidate hiện hành (`r67`):** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r67.exe`
  - **Kích thước:** `23,536,128` bytes
  - **SHA-256:** `5663F31A82E5B504AA93B3EE3E5393F92647D0CECA150B9D793806D37ECD3F39`
  - **Bảo toàn lịch sử:** `63/63` nhị phân `laser-tube-cam-ui*.exe` lịch sử (tới `r66.exe`) giữ nguyên từng byte (`HISTORICAL_CHECKED=63`, `MISMATCHES=0` đối chiếu với `debug_output/r67-ice-steel-20261202/pre-r67-historical-binaries.sha256.txt`); `inspire.mjs verify` **`16/16 PASS`**.
  - **Kiểm thử tự động:** **`112/112 PASS`** trên toàn bộ các bộ UI/Viewport (`IndustrialHmiR66.*` `6/6`, `ViewToolsUi.*` `11/11`, `ViewCompletionUi.*` `10/10`, `CamViewerUi.*` `10/10`, `LayerUi.*` `67/67`, `ImportUi.*` `8/8`; tổng CTest toàn repo = `931`).
- **Nội dung triển khai theo lựa chọn của người dùng (*Phương án C — Ice-Steel Light*):**
  1. **Nền 3D Mặc định `Ice-Steel Light` (`#B8C7D9` trên → `#E2E8F0` dưới, phong cách SolidWorks / Inventor Studio)** kèm bộ chuyển 4 preset 1-click ngay trên nút `[Bg ▾]` góc trên phải (`floatingViewBar`) và trong `Display -> Modify theme`:
     - `Ice-Steel Light (#B8C7D9 → #E2E8F0)` *(mặc định)*
     - `CAD Steel Horizon (#2B3D54 → #4B627E)`
     - `Soft Slate (#334155 → #52637A)`
     - `Classic Black (#000000)`
  2. **Tự động Tăng Tương phản Thông minh (`adaptWireColor` — Presentation-Only, không đổi dữ liệu `DocumentController` / `ProjectLayer`):**
     - Khi bật nền sáng `Ice-Steel Light`, các đường cắt neon độ chói cao tự động chuyển sang tông công nghiệp đậm sắc nét: Vàng `#FFFF00` / G0 Travel → Hổ phách đậm `#B45309`; Cyan `#00FFFF` / Normals → Lam Cerulean `#0369A1`; Xanh lá `#00FF00` → Lục bảo `#047857`; Đỏ Lead → Đỏ thẫm `#DC2626`; Trắng tham chiếu bù dao / vết cắt mô phỏng đã qua → Xám than / Xanh đen `#334155` / `#0F172A`.
     - Bật đường viền cạnh khối CAD (`SetFaceBoundaryDraw(Standard_True)`, `#334155` `1.15px`) trên thân ống 3D và các chi tiết xếp thanh; đổi chữ trục `X / Y / Z` góc trái dưới sang xám than `Quantity_NOC_GRAY15` trên nền sáng (tự chuyển về `Quantity_NOC_SNOW` khi chọn nền tối).
  3. **Đồng bộ Toàn bộ Thanh HUD Sáng Sắc nét (`applyHudThemeStyles` & `applyViewportChromeStyle`):**
     - Đồng bộ `camViewportRegion`, `floatingViewBar`, `tubeInfoOverlay`, `camRoleLegend`, `PlacementStripWidget`, `camPlayback` (`Simulate` bar) và huy hiệu số thứ tự `SerialLabel` sang thẻ nền sáng đục `#F8FAFC` / `#DCE5F0` viền `#94A3B8` (`border-radius: 0px` trên khung container con của `WA_PaintOnScreen` để triệt tiêu hoàn toàn vệt đen góc ngoài).
- **Bằng chứng Computer Use Hybrid v2 (`1366×768`) tại `debug_output/r67-ice-steel-20261202/`:**
  - `04-r67-final-empty-shell.png`: Màn hình khởi động `r67` trên nền **Ice-Steel Light** liền mạch hoàn toàn với Ribbon và cột trái (**PASS**).
  - `05-r67-final-part-view.png`: Ống hộp chữ nhật vát `30°` (`90×50×R5×t2×L374.434`) với cạnh khối CAD sắc nét, đường cắt lục bảo `#047857`, nhãn số `[1]/[2]` và trục XYZ đậm rõ (**PASS**).
  - `08-r67-final-nested-3d-chuck-bar.png`: Thanh phôi xếp lồng `6000 mm` kèm mâm cặp 3D 4 chấu + vùng cấm đuôi phôi `450 mm`, thanh `[P1 | Remnant | Tail]` và toàn bộ thẻ HUD sáng không có bất kỳ lỗi góc hay chồng lấp nào (**PASS**).
