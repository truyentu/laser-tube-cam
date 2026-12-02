# Codex VS Code Continuous C++ Execution Runbook — Wave 1A (`Plan 32`)

## 1. Mục tiêu vận hành liên tục (`W1A-M1 -> W1A-M6`)

Tài liệu này là giao thức chạy tự động liên tục trong VS Code cho **Wave 1A (`Plan 32`)**:
- **Đặc tả kỹ thuật & toán học:** [32-wave1a-closed-tubes-and-miter-ends-spec.md](32-wave1a-closed-tubes-and-miter-ends-spec.md)
- **Kế hoạch TDD từng mốc:** [32-wave1a-closed-tubes-and-miter-ends.md](32-wave1a-closed-tubes-and-miter-ends.md)
- **Máy trạng thái & bộ gác cổng C++/CTest:** [WAVE1A-STATE.json](WAVE1A-STATE.json) điều khiển qua `tools/impl_gate.py`

> **Chốt cơ khí bắt buộc (4-Axis Law):**
> - Máy mục tiêu là **máy 4 trục chuẩn (`XYZA`), mỏ cắt laser luôn ĐỨNG THẲNG ĐỨNG / vuông góc bề mặt ống** (`SurfaceNode::normalLocal` vuông góc với trục `+X`, `|normal.x| == 0`).
> - **TUYỆT ĐỐI KHÔNG** cài đặt nghiêng mỏ cắt 5 trục (`5-axis bevel head`). Các góc `Left end / Right end` (`beginMiterDeg`, `beginBevelDeg`, `endMiterDeg`, `endBevelDeg`) chỉ là **mặt phẳng cắt chéo mút đầu phôi nội suy 4 trục (`X-A`)**.
> - **Thép hình hở `L / U / H`** để sang `Wave 1B`; giữ `ImportOptions::isProfileSteel` bị khóa.

---

## 2. Vòng lặp tự trị chống quên & chống báo cáo ảo (`Autonomous Gate Loop`)

Đặt biến Python chuẩn trong PowerShell:
```powershell
$py = "C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe"
```

Thực hiện lặp liên tục cho tới khi `wave_complete: true`:

1. **Lấy milestone đang mở:**
   ```powershell
   & $py tools/impl_gate.py next
   ```
   - Nếu trả về `"status": "ALL_MILESTONES_COMPLETE"`, dừng vòng lặp và xuất báo cáo nghiệm thu cuối.
2. **Đọc đúng phạm vi:**
   - Đọc phần tương ứng của `active_milestone.id` trong [32-wave1a-closed-tubes-and-miter-ends.md](32-wave1a-closed-tubes-and-miter-ends.md) và công thức/ràng buộc trong [32-wave1a-closed-tubes-and-miter-ends-spec.md](32-wave1a-closed-tubes-and-miter-ends-spec.md).
3. **Thực thi chuẩn TDD (`RED -> GREEN`):**
   - **RED:** Viết/mở rộng unit test trước trong các file `tests/...` của milestone đó; chạy build target để xác nhận test mới fail đúng lý do thiếu tính năng.
   - **GREEN:** Viết code C++20 sạch, tối giản, bám sát dung sai `src/core/tolerances.h`.
4. **Tự kiểm tra nhanh trong khi code (`verify`):**
   ```powershell
   & $py tools/impl_gate.py verify --id <MILESTONE_ID>
   ```
   - Lệnh này tự động kiểm độ dài file status (`<= 150` dòng), kiểm SHA-256 bảo toàn các file `.exe` lịch sử (`r51`, `pc-r01`), chạy `cmake --build` đúng target và chạy bộ CTest/GoogleTest của milestone đó.
   - Nếu một lỗi sửa 1 lần chưa qua, ghi giả thuyết bằng:
     ```powershell
     & $py tools/impl_gate.py attempt --id <MILESTONE_ID> --note "Nguyên nhân gốc & hướng sửa"
     ```
     (Tối đa `4` lần thử mù; nếu chạm ngưỡng phải phân tích nguyên nhân gốc vào `debug_output/wave1a-debug-<ID>.md` trước khi sửa tiếp).
5. **Khóa sổ milestone và tự động nhảy sang milestone tiếp theo (`complete`):**
   ```powershell
   & $py tools/impl_gate.py complete --id <MILESTONE_ID> --summary "Tóm tắt ngắn gọn kết quả & số lượng test PASS"
   ```
   - **Tuân thủ tuyệt đối Kênh Giám Sát (`Supervisor Inbox`):**
     - Nếu output có `[SUPERVISOR_ADVISORY ...]` hoặc `supervisor_advisories`, đọc kỹ và áp dụng chỉ dẫn kỹ thuật đó ngay trong code.
     - Nếu `complete` báo `SUPERVISOR_BLOCK [<ID>]`, nghĩa là Kỹ sư giám sát đã phát hiện lỗi toán học/kiến trúc trong file `.cpp/.h` vừa sửa — hãy đọc kỹ yêu cầu sửa trong thông báo lỗi, sửa đúng code + test rồi chạy `verify` lại (TUYỆT ĐỐI KHÔNG tự sửa `docs/plans/qt-cam/SUPERVISOR-INBOX.json` hay `debug_output/wave1a-baseline/baseline-text.zip`).
     - Nếu gặp `SUPERVISOR_HARD_PAUSE` (`exit 2`), dừng ngay lập tức không sửa thêm file nào và báo trạng thái hiện tại cho user.
   - **KHÔNG dừng lại hỏi người dùng sau khi xong `W1A-M1..M5`** — đọc ngay `next_milestone` trong JSON trả về và làm tiếp cho tới hết `W1A-M6`.

---

## 3. Các quy tắc an toàn tuyệt đối trên máy trạm này

1. **KHÔNG gọi `git`:** Máy này không cài `git` trong PATH; tuyệt đối không chạy `git status`, `git diff`, `git commit`, `git checkout`.
2. **KHÔNG xóa file:** Không xóa bất kỳ file hay thư mục nào nếu chưa có xác nhận riêng từ user.
3. **KHÔNG ghi đè binary lịch sử & baseline đã duyệt:**
   - Khi build UI review ở `W1A-M6`, đăng ký `'r52'` vào `tools/qt_desktop.py` + `tools/tests/test_qt_desktop.py` và cấu hình `-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r52` để tạo file `.exe` song song, giữ nguyên `laser-tube-cam-ui-r51.exe` và `laser-tube-cam-ui-pc-r01.exe`.
   - Không sửa bất kỳ file nào trong `docs/approved/`.
4. **Dọn tiến trình GUI sạch sẽ ở `W1A-M6`:**
   - Ghi lại danh sách tiến trình trước khi mở `laser-tube-cam-ui-r52.exe`; sau khi chụp ảnh & kiểm tra xong qua `tools/qt_desktop.py --review-build r52`, đóng sạch process vừa mở (không đụng `EmpowerTubekit` `PID 13132` của user nếu đang mở).
5. **Giữ file bộ nhớ siêu gọn (`<= 150` dòng):**
   - Không chèn nhật ký từng bước vào `docs/PROJECT_STATUS.md` hay `docs/QT_CAPABILITY_STATUS.md`; chỉ cập nhật bảng tổng hợp ở `W1A-M6`.
