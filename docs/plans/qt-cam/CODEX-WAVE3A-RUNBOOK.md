# Codex Continuous C++ Execution Runbook — Wave 3A (`Plan 36` $\rightarrow$ `r56`)

## 1. Mục tiêu vận hành theo từng Milestone (`W3A-M1 -> W3A-M6`)

Tài liệu này điều khiển quá trình thực thi C++20/OCCT/Qt6 cho **Wave 3A (`Plan 36` $\rightarrow$ `laser-tube-cam-ui-r56.exe`)**:
- **Đặc tả kỹ thuật & toán học:** [36-wave3a-smart-draw-and-wrapping-spec.md](36-wave3a-smart-draw-and-wrapping-spec.md)
- **Kế hoạch TDD từng mốc:** [36-wave3a-smart-draw-and-wrapping.md](36-wave3a-smart-draw-and-wrapping.md)
- **Máy trạng thái & bộ gác cổng C++/CTest:** [WAVE3A-STATE.json](WAVE3A-STATE.json) điều khiển qua `tools/impl_gate.py --state docs/plans/qt-cam/WAVE3A-STATE.json`

> **Chốt cơ khí, Kiến trúc & Bảo toàn dữ liệu bắt buộc (`ADR-001` & `UI Fidelity Law`):**
> - **4-Axis Vertical Cutting Head ONLY:** Mọi điểm xuất đường cắt (`SurfaceNode`, `CamEvaluatedPoint`, `ViewPathScene`) PHẢI giữ `|normal.x| < 1e-9` mọi nơi; `BUILD_MACHINE_MODE=OFF`; tuyệt đối không nghiêng đầu cắt 5 trục.
> - **Zero OCCT Leak:** Không bao giờ `#include` bất kỳ header `.hxx` nào của OpenCascade vào `src/core/` hoặc `src/io/`.
> - **Bảo toàn 100% các binary lịch sử (`r51`, `pc-r01`, `r52`, `r53`, `r54`, `r55`), `docs/approved/**`, và `StandardPartDialog.h/.cpp` (`B02`).**
> - **CMake Direct-Source Targets:** Khi thêm file `.cpp` mới vào `src/core/` (như `smart_draw.cpp`) hoặc `src/ui/dialogs/` (`WrappingPartDialog.cpp`, `DrawPartDialog.cpp`), nhớ cập nhật `src/core/CMakeLists.txt`, `src/ui/CMakeLists.txt` VÀ các target test tương ứng trong `tests/CMakeLists.txt` (`layer_ui_tests`...), sau đó chạy `cmake --build` (CMake sẽ tự re-run configure một lần khi `CMakeLists.txt` thay đổi — lưu ý lúc configure không được ghi đè `r55.exe` nếu build `ALL_BUILD` trước khi đặt `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r56`!).

---

## 2. Giao thức thực thi từng Milestone với `impl_gate.py`

Đặt môi trường chuẩn trong PowerShell:
```powershell
$env:PYTHONUTF8 = "1"
$py = "C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe"
$state = "docs/plans/qt-cam/WAVE3A-STATE.json"
```

Quy trình chuẩn cho mỗi milestone:

1. **Lấy milestone đang mở:**
   ```powershell
   & $py tools/impl_gate.py --state $state next
   ```
2. **Đọc đúng phạm vi & Supervisor Advisories:**
   - Đọc kỹ mục tương ứng của `active_milestone.id` trong [36-wave3a-smart-draw-and-wrapping.md](36-wave3a-smart-draw-and-wrapping.md) và đặc tả trong [36-wave3a-smart-draw-and-wrapping-spec.md](36-wave3a-smart-draw-and-wrapping-spec.md).
   - Tuân thủ mọi chỉ dẫn trong `supervisor_advisories`.
3. **Thực thi chuẩn TDD (`RED -> GREEN`):**
   - **RED:** Viết unit/UI test mới trước; build target của milestone đó để xác nhận test fail đúng lý do thiếu tính năng.
   - **GREEN:** Viết code C++20 sạch, tối giản, bám sát dung sai `src/core/tolerances.h` và đảm bảo build `windows-core` (`USE_OCCT=OFF`) vẫn biên dịch sạch sẽ không phụ thuộc OCCT!
4. **Kiểm tra cổng tự động (`verify`) và khóa mốc (`complete`):**
   ```powershell
   & $py tools/impl_gate.py --state $state verify --id <MILESTONE_ID>
   & $py tools/impl_gate.py --state $state complete --id <MILESTONE_ID> --summary "Tóm tắt ngắn gọn kết quả & số lượng test PASS"
   ```
   - Nếu sửa lỗi 1 lần chưa qua, ghi giả thuyết bằng `& $py tools/impl_gate.py --state $state attempt --id <MILESTONE_ID> --note "..."`.
   - Nếu gặp `SUPERVISOR_BLOCK`, sửa đúng vấn đề được Kỹ sư giám sát chỉ ra; tuyệt đối KHÔNG tự sửa `SUPERVISOR-INBOX.json` hay `baseline-text.zip`.

---

## 3. Các quy tắc an toàn tuyệt đối trên máy trạm này

1. **KHÔNG gọi `git`** (`git` không cài đặt trên máy này).
2. **KHÔNG xóa bất kỳ file hay thư mục nào** nếu chưa có xác nhận riêng từ user.
3. **KHÔNG ghi UTF-8 BOM vào JSON** (dùng Python `encoding="utf-8"`).
4. **Bảo vệ `laser-tube-cam-ui-r55.exe` ngay từ đầu:** Đặt sẵn `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r56` trong `out/build/windows-cam` trước khi build `ALL_BUILD` ở `W3A-M6`.
5. **Đóng sạch tiến trình GUI ở `W3A-M6`:** Kiểm tra từng file PNG chụp ra, đóng mọi instance `r56.exe` do QA mở (`0` tiến trình QA tồn đọng), giữ nguyên `TubeKit.exe` của user.
