# Checkpoint — Freeze `AD-R01-P1` & Complete Qt Wave 3B (`r57`)

- **Thời điểm:** `2026-11-26` (`Asia/Bangkok`)
- **Ủy quyền user:** Duyệt gói UI Inspire `TK-ADD-DRAW-015` / `AD-R01-P1` (`"doongfo ý duyệt"`) sau kiểm toán đối chiếu 100% với `EmpowerTubekit`.

## 1. Kết quả thực tế đã hoàn thành

1. **Freeze Baseline `AD-R01-P1` (`16/16 PASS`):**
   - Ghi [2026-11-25-add-draw-r01.json](../approval-decisions/2026-11-25-add-draw-r01.json), đóng băng `docs/approved/TK-ADD-DRAW-015/AD-R01-P1/` và cập nhật [APPROVALS.md](../APPROVALS.md).
   - Chạy `node inspire.mjs verify --project .`: **`16/16 PASS`** (`0` lỗi byte/hash).
2. **Triển khai C++/OCCT/Qt Wave 3B (`r57` — khép kín 24/24 điểm `M-01..M-24` & `AD-01..AD-06`):**
   - Mở rộng engine hình học OCCT + unwrap/toolpath/surface/codec `.ltcp` (`G3`/`G4`) & `.eedf` (`LTC_EEDF_V1`) lên đủ **12 biên dạng `Main tube`** (`Circle`, `Rectangle`, `Waist shape`, `Ellipse`, `Angle steel`, `U steel`, `Hot-rolled angle steel`, `Hot-rolled U steel`, `Flat steel`, `H steel`, `C steel`, `T steel`), **5 tính năng `Branch`** (gồm `Nested hole` + hộp thoại `Create nested holes` `980×640`, `Reverse cut`, `Through all`, mảng phẳng `Arrange X/Y`), **6 loại `V-groove`** (`Sharp`, `Round`, `Left/Right 90°`, `Cut bottom`, `Bottom release hole`), **2 lệnh `Cut`** (`Arc tube top`, `Cut`), `Hidden feature` trong `Resource tree`, QAT 5 nút (`New/Open/Save .eedf/Undo/Redo`), menu `View` 8 hướng, và đồng bộ wizard `Standard part` (`511×348`) / `Wrapping` (`511×369`, `Nested hole recognition`).
   - Giữ nghiêm luật cơ khí 4 trục `ADR-001` (`BUILD_MACHINE_MODE=OFF`, `|normalLocal.x| < 1e-9`; `Offset cut` & `F/M joint` fail-closed rõ ràng).
3. **Build Side-by-Side & CTest:**
   - Binary mới: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r57.exe` (`11,408,896` bytes · SHA-256 `D8D238467EBD703FD897550EFEC998D4E211B060B95A95379B65F3C58BBCA1C8`). Giữ nguyên vẹn từng byte các bản build lịch sử `r49..r56`.
   - Full CTest `windows-cam`: **`865/865 PASS`** (`0` lỗi) + kiểm thử lại gói UI sau tinh chỉnh hiển thị **`7/7 PASS`**.
4. **Kiểm chứng Trực tiếp bằng Computer Use & Dọn dẹp Tiến trình:**
   - Mở trực tiếp `laser-tube-cam-ui-r57.exe` trên màn hình `1366×768` (`DPR 1.0`), chụp và đọc kiểm tra từng ảnh tại `debug_output/wave3b-r57/computer-use-live/` đối chiếu cạnh `screens-r2/01..22.png`; phát hiện và sửa triệt để 2 điểm tràn mép thanh taskbar (`availableGeometry` `728px`) và khoảng cách mũi tên `▾` nút `Sharp V-groove` (`08c/11b/17b/20b`).
   - Đóng sạch các tiến trình QA (`PID 6644`, `PID 17484`) bằng `Alt+F4` (`0` tiến trình `laser-tube-cam*` còn chạy); giữ nguyên `TubeKit.exe` (`PID 13132`) của user; thực thi `ControlStatus(release=true)`.

## 2. Bước tiếp theo gợi ý

- Xem báo cáo nghiệm thu chi tiết tại [R57-VERIFICATION.md](../reviews/qt-wave3b/R57-VERIFICATION.md).
- Chọn chặng kế tiếp khi user yêu cầu: **Special Process (`SP-01..04`)**, **Graphic Process nâng cao (`Flycut / Bridge / Cutoff-Chop`)**, **Part Correction producers (`PC-01..13`)**, hoặc **System/Pricing (`CF-01..03`)**.
