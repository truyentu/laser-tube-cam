# Runbook Chạy Liên Tục 1 Mạch Cho Codex — Full TubeKit Survey (`M1 → M5`)

Tài liệu này thiết kế riêng để Codex thực thi **1 task dài liên tục** xuyên suốt `20 Function Packages` (`M1 → M5`) mà **không bị quên ngữ cảnh, không lặp lại phần đã làm, và không sa lầy vào chi tiết vụn vặt**.

---

## 1. Vòng lặp Thực thi Chuẩn cho Từng Package (Bắt buộc)

Ở đầu phiên làm việc và sau mỗi package, thực hiện đúng 5 bước sau:

### Bước 1 — Lấy đúng 1 Package hiện hành từ State Machine
```powershell
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/survey_gate.py next
```
- Lệnh này trả về JSON của **duy nhất 1 `active_package`** (bắt đầu từ `SP-01`), danh sách `locked_done_groups` và `hidden_ax_exclusions`.
- **KHÔNG** đọc lại lịch sử trong `docs/archive/` hay các vòng `R101..R169` cũ.

### Bước 2 — Đọc trang Manual tương ứng (Text + Ảnh trang)
- Render trang manual được ghi trong `active_package.manual_pages` (nếu chưa có sẵn trong `docs/ui-reference/`):
```powershell
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' docs/skills/inspire/scripts/pdf.py render docs/raytools/TubeKit.pdf --project . --pages <PAGES> --dpi 130 --source-id TK-MANUAL --out debug_output/full-survey-<id_lower>/manual
```
- Đọc file `.txt` **và mở xem ảnh `.png`** của trang manual đó để nắm ý nghĩa nghiệp vụ trước khi bấm app.

### Bước 3 — Thao tác có kiểm soát trên `EmpowerTubekit`
- Dùng `tools/tubekit_desktop.py` (xem cú pháp tại [TUBEKIT_DESKTOP.md](../../tools/TUBEKIT_DESKTOP.md)) kết hợp đọc cây Accessibility/cửa sổ khi cần.
- Lưu toàn bộ ảnh chụp của package vào thư mục riêng: `debug_output/full-survey-<id_lower>/`.
- Thực hiện gọn để thu đủ **6 nhóm thông tin** trong [CARD-TEMPLATE.md](CARD-TEMPLATE.md):
  1. Mở đúng menu/dialog (chú ý các split button như `Intersect hole` / `Weldseam compensation` cần click mũi tên `v` ở nửa dưới để mở menu con).
  2. Ghi nhận toàn bộ trường tham số, đơn vị, giá trị mặc định hiển thị.
  3. Tạo 1 fixture nháp gọn (ví dụ Standard Part / Draw Part / STEP sẵn có trong `debug_output/tubekit-b02/fixtures`), chạy **1–2 case dương chuẩn** quan sát kết quả Before → After (bật `Display -> Normal vector` hoặc `Display processing path` khi khảo sát đường cắt/vector).
  4. Kiểm tra nhanh **1 lần Cancel** và **1 trường hợp không hợp lệ / trống lựa chọn**.
  5. Bấm `Undo` (hoặc xóa part nháp do chính package vừa tạo) để **trả `EmpowerTubekit` về trạng thái sạch** cho package kế tiếp.
- **Nếu muốn thử thêm nhánh phụ:** Phải đăng ký qua:
```powershell
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/survey_gate.py probe --id <ID> --note "Mô tả ngắn"
```
  Ngay khi nhận cảnh báo `HARD_STOP_REACHED` (`2/2` probes), **dừng thử thêm ngay lập tức**, ghi phần chưa rõ vào mục `Open for Engineering`.

### Bước 4 — Viết Card Kết quả gọn, sắc nét
- Tạo file `docs/full-survey/cards/<ID>.md` theo đúng 6 tiêu đề của [CARD-TEMPLATE.md](CARD-TEMPLATE.md) (không để `TODO` hay `TBD`).
- **TUYỆT ĐỐI KHÔNG** chèn nhật ký từng package vào `docs/PROJECT_STATUS.md` hay `docs/QT_CAPABILITY_STATUS.md`.

### Bước 5 — Khép Package & Tự động Nhảy sang Package Kế tiếp (Không dừng hỏi user!)
```powershell
& 'C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe' tools/survey_gate.py complete --id <ID> --summary "Tóm tắt 1-2 câu kết quả chính"
```
- Nếu tính năng bị khóa license / không khả dụng trên bản `2.0.0.53437` sau khi đã kiểm tra bằng chứng rõ ràng, dùng thêm cờ `--defer-reason "..."`.
- Kết quả JSON của lệnh `complete` sẽ tự động trả về:
  - `milestone_completed: true` nếu vừa xong trọn 1 Milestone (`M1`..`M5`) → chỉ khi đó mới cập nhật dòng trạng thái của Milestone đó trong bảng mục 3 của `docs/PROJECT_STATUS.md`.
  - `next_package`: thông tin của package kế tiếp → **Lập tức lặp lại Bước 2 cho `next_package` trong cùng lượt chạy liên tục** cho tới khi `survey_complete: true`!

---

## 2. Prompt Mẫu Dán Cho Codex Trong VS Code (Thay thế `/goal` Để Chạy 1 Mạch Liên Tục)

> **Thiết lập trên Codex VS Code trước khi gửi:**
> 1. Bấm **`+` (New Chat)** mở luồng mới sạch context; chọn chạy **Local** (không chọn Cloud).
> 2. Chọn chế độ **Agent (Full Access)** *(hoặc ở chế độ **Agent** thì chọn luôn "Approve for session / Always allow" cho `python.exe` chạy `tools/survey_gate.py` và `tools/tubekit_desktop.py` để không bị ngắt hỏi quyền mỗi lần chụp màn hình)*.

Sao chép nguyên đoạn dưới đây dán vào Codex VS Code:

```text
Đọc @docs/ui-inspire/CURRENT.md, @docs/full-survey/MASTER-MILESTONES.md và @docs/full-survey/CODEX-CONTINUOUS-RUNBOOK.md.

NHIỆM VỤ CHẠY LIÊN TỤC (AUTONOMOUS LOOP — KHÔNG DỪNG GIỮA CHỪNG):
Thực thi vòng lặp khảo sát tuần tự toàn bộ 20 gói chức năng (M1 -> M5) trên EmpowerTubekit cho đến khi lệnh `survey_gate.py complete` trả về `"survey_complete": true` (hoặc `"status": "ALL_MILESTONES_COMPLETE"`).

QUY TẮC BẮT BUỘC ĐỂ KHÔNG DỪNG SỚM & KHÔNG LẶP:
1. ĐIỀU KIỆN KẾT THÚC DUY NHẤT: Chỉ kết thúc lượt trả lời khi `"survey_complete": true` HOẶC khi gặp rào cản hệ thống/quyền xóa dữ liệu bắt buộc phải hỏi người dùng. TUYỆT ĐỐI KHÔNG dừng lại để báo cáo tóm tắt hay hỏi "có tiếp tục không" sau từng package hay sau từng milestone; hễ `complete` trả về `next_package != null` là phải làm ngay `next_package` đó trong cùng lượt chạy.
2. MỖI PACKAGE LÀM ĐÚNG 5 BƯỚC:
   - Chạy `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe tools/survey_gate.py next` lấy `active_package`.
   - Render & đọc trang manual (text + mở xem ảnh PNG).
   - Thao tác trên EmpowerTubekit qua `tools/tubekit_desktop.py`, thu đủ 6 mục vào `docs/full-survey/cards/<ID>.md` (tối đa 2 nhánh thử phụ qua `survey_gate.py probe`; chạm `HARD_STOP_REACHED` là dừng thử phụ ngay), rồi `Undo` trả sạch workspace.
   - Chạy `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe tools/survey_gate.py complete --id <ID> --summary "..."` để khóa package và nhận ngay `next_package`.
   - Chỉ khi `"milestone_completed": true` mới cập nhật 1 dòng trạng thái của Milestone đó trong `docs/PROJECT_STATUS.md`.
3. CẤM TUYỆT ĐỐI: Không mở lại các mục `LOCKED_DONE` (GP-01..13, PC-01..13, B01..B07); không click các nhãn ẩn trong `hidden_ax_exclusions`; không chèn log từng bước vào `PROJECT_STATUS.md` hay `QT_CAPABILITY_STATUS.md`; không xóa file của user.

Bắt đầu ngay từ lệnh `survey_gate.py next` đầu tiên.
```

### Prompt nối tiếp siêu gọn (nếu phiên Codex bị ngắt do hết quota / giới hạn độ dài lượt chạy)
Nếu chạy được nửa chừng (ví dụ tới `NS-02`) mà VS Code ngắt lượt do giới hạn thời gian/quota của OpenAI, bạn chỉ cần gõ đúng 1 câu sau (không cần giải thích lại gì cả):

```text
Chạy `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe tools/survey_gate.py next` để lấy đúng package đang dở và tiếp tục vòng lặp tự động theo @docs/full-survey/CODEX-CONTINUOUS-RUNBOOK.md cho tới khi `"survey_complete": true` (không dừng báo cáo giữa các package).
```
