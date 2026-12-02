# Codex VS Code Continuous C++ Execution Runbook — Wave 2B (`Plan 35`)

## 1. Mục tiêu vận hành liên tục (`W2B-M1 -> W2B-M6`)

Tài liệu này là giao thức chạy tự động liên tục trong VS Code cho **Wave 2B (`Plan 35` $\rightarrow$ `laser-tube-cam-ui-r55.exe`)**:
- **Đặc tả kỹ thuật & toán học:** [35-wave2b-sort-nest-merge-spec.md](35-wave2b-sort-nest-merge-spec.md)
- **Kế hoạch TDD từng mốc:** [35-wave2b-sort-nest-merge.md](35-wave2b-sort-nest-merge.md)
- **Máy trạng thái & bộ gác cổng C++/CTest:** [WAVE2B-STATE.json](WAVE2B-STATE.json) điều khiển qua `tools/impl_gate.py`

> **Chốt cơ khí, Đối xứng mặt cắt & UI bắt buộc (`ADR-001` & `UI Fidelity Law`):**
> - **4-Axis Vertical Cutting Head ONLY:** Mọi điểm xuất đường cắt (`SurfaceNode`, `CamEvaluatedPoint`, `ViewPathScene`) PHẢI giữ `|normal.x| < 1e-9` mọi nơi; `BUILD_MACHINE_MODE=OFF`; tuyệt đối không nghiêng đầu cắt 5 trục.
> - **Section Symmetry Law:** `Angle L` và `Channel U` khóa cứng `rotationDeg == 0°` và `flipZ == false`; `Rectangle / Ellipse / Stadium / HBeam` cho phép `rotationDeg ∈ {0°, 180°}` và `flipZ ∈ {false, true}`; `Square` cho phép `rotationDeg ∈ {0°, 90°, 180°, 270°}` và `flipZ ∈ {false, true}`; `Circle` cho phép góc xoay hữu hạn quanh `+X` và `flipZ ∈ {false, true}`.
> - **Bảo toàn 100% kích thước khung chuẩn `B04` (`NestDialog` `820×516`), `B05` (`resultSortMenu` `250×159`, `faceSortDialog` `430×240`), `MM` (`mergeEntryMenu` rộng `203`), `B02` (`StandardPartDialog`) và `B07` (`RibbonToolbar` / `camPlayback` cao `43`)**. Kiểm tra kỹ `x + width <= parent.width()` để không một nút/ô nhập nào bị tràn hay cắt chữ!
> - Trên `ApprovedToolButton` (Qt6), menu gắn qua `QAction::setMenu` nằm ở `button->defaultAction()->menu()`, **KHÔNG** nằm ở `button->menu()` (`nullptr`).

---

## 2. Vòng lặp tự trị chống quên & chống báo cáo ảo (`Autonomous Gate Loop`)

Đặt môi trường chuẩn trong PowerShell:
```powershell
$env:PYTHONUTF8 = "1"
$py = "C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe"
```

Thực hiện lặp liên tục cho tới khi `wave_complete: true`:

1. **Lấy milestone đang mở:**
   ```powershell
   & $py tools/impl_gate.py next
   ```
   - Nếu trả về `"status": "ALL_MILESTONES_COMPLETE"`, dừng vòng lặp và xuất báo cáo nghiệm thu cuối.
2. **Đọc đúng phạm vi:**
   - Đọc phần tương ứng của `active_milestone.id` trong [35-wave2b-sort-nest-merge.md](35-wave2b-sort-nest-merge.md) và công thức/ràng buộc trong [35-wave2b-sort-nest-merge-spec.md](35-wave2b-sort-nest-merge-spec.md).
3. **Thực thi chuẩn TDD (`RED -> GREEN`):**
   - **RED:** Viết/mở rộng unit test trước trong các file `tests/...` của milestone đó; chạy build target để xác nhận test mới fail đúng lý do thiếu tính năng.
   - **GREEN:** Viết code C++20 sạch, tối giản, bám sát dung sai `src/core/tolerances.h`.
   - **Mẹo tốc độ build:** Trong `W2B-M1..M5`, không chạy lại `cmake -S . -B ...` trừ khi thật sự thêm file `.cpp` mới; chạy trực tiếp target test `.exe` để vòng lặp kiểm thử chỉ mất vài giây!
4. **Tự kiểm tra nhanh trong khi code (`verify`):**
   ```powershell
   & $py tools/impl_gate.py verify --id <MILESTONE_ID>
   ```
   - Lệnh này tự động kiểm độ dài file status (`< 150` dòng), kiểm SHA-256 bảo toàn các file `.exe` lịch sử (`r51`, `pc-r01`, `r52`, `r53`, `r54`), chạy `cmake --build` đúng target và chạy bộ GoogleTest của milestone đó.
   - Nếu một lỗi sửa 1 lần chưa qua, ghi giả thuyết bằng:
     ```powershell
     & $py tools/impl_gate.py attempt --id <MILESTONE_ID> --note "Nguyên nhân gốc & hướng sửa"
     ```
     (Tối đa `4` lần thử; nếu chạm ngưỡng phải phân tích nguyên nhân gốc vào `debug_output/wave2b-debug-<ID>.md` trước khi sửa tiếp).
5. **Khóa sổ milestone và tự động nhảy sang milestone tiếp theo (`complete`):**
   ```powershell
   & $py tools/impl_gate.py complete --id <MILESTONE_ID> --summary "Tóm tắt ngắn gọn kết quả & số lượng test PASS"
   ```
   - **Tuân thủ tuyệt đối Kênh Giám Sát (`Supervisor Inbox`):**
     - Nếu output có `[SUPERVISOR_ADVISORY ...]` hoặc `supervisor_advisories`, đọc kỹ và áp dụng chỉ dẫn kỹ thuật đó ngay trong code.
     - Nếu `complete` báo `SUPERVISOR_BLOCK [<ID>]`, đọc kỹ lỗi toán học/UI do Kỹ sư giám sát chỉ ra, sửa đúng code + test rồi chạy `verify` lại (**TUYỆT ĐỐI KHÔNG** tự sửa `docs/plans/qt-cam/SUPERVISOR-INBOX.json` hay `debug_output/wave2b-baseline/baseline-text.zip`).
     - Nếu gặp `SUPERVISOR_HARD_PAUSE` (`exit 2`), dừng ngay lập tức không sửa thêm file nào và báo trạng thái hiện tại cho user.
   - **KHÔNG dừng lại hỏi người dùng sau khi xong `W2B-M1..M5`** — đọc ngay `next_milestone` trong JSON trả về và làm tiếp cho tới hết `W2B-M6`.

---

## 3. Các quy tắc an toàn tuyệt đối trên máy trạm này

1. **KHÔNG gọi `git`:** Máy này không cài `git` trong PATH; tuyệt đối không chạy `git status`, `git diff`, `git commit`, `git checkout`.
2. **KHÔNG xóa file:** Không xóa bất kỳ file hay thư mục nào nếu chưa có xác nhận riêng từ user.
3. **KHÔNG ghi UTF-8 BOM vào JSON:** Khi tạo `R55-EVIDENCE.json` ở `W2B-M6`, ghi bằng Python `path.write_text(..., encoding="utf-8")` (không dùng PowerShell `Set-Content -Encoding UTF8` có BOM).
4. **KHÔNG ghi đè binary lịch sử & baseline đã duyệt:**
   - Khi build UI review ở `W2B-M6`, đăng ký `'r55'` vào `tools/qt_desktop.py` + `tools/tests/test_qt_desktop.py` và cấu hình `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r55` để tạo file `.exe` song song, giữ nguyên `r51.exe`, `pc-r01.exe`, `r52.exe`, `r53.exe`, và `r54.exe`.
   - Không sửa bất kỳ file nào trong `docs/approved/` hay `StandardPartDialog.h/.cpp`.
5. **Mở ảnh kiểm tra thật & dọn tiến trình GUI sạch sẽ ở `W2B-M6`:**
   - Mở từng file `client.png` của bộ ảnh `debug_output/wave2b-r55/` để kiểm bằng mắt thật không có control nào bị cắt/tràn khung; chụp bằng đúng bản `r55.exe` cuối cùng; sau khi xong đóng sạch process `r55` vừa mở (`0` leftover QA processes, tuyệt đối không đụng `TubeKit.exe` của user).
6. **Giữ file bộ nhớ siêu gọn (`< 150` dòng):**
   - Không chèn nhật ký từng bước vào `docs/PROJECT_STATUS.md` hay `docs/QT_CAPABILITY_STATUS.md`; chỉ cập nhật bảng tổng hợp ở `W2B-M6`.
