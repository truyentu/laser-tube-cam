# Đọc đầu tiên — TubeKit UI Inspire

Bộ nhớ bằng file cho session/model/provider mới của **luồng UI Inspire trong project này**. Mục đích: hiểu đang làm gì, dùng nguồn nào, thao tác/lấy bằng chứng ra sao và tiếp tục đúng điểm dừng. Không cần lịch sử chat để khởi động lại luồng.

## Khởi động trong một lượt

> **Nếu đang chạy đợt Khảo sát Toàn bộ Chức năng TubeKit (`M1 → M5`):** Đọc ngay [CURRENT.md](CURRENT.md) → [MASTER-MILESTONES.md](../full-survey/MASTER-MILESTONES.md) → [CODEX-CONTINUOUS-RUNBOOK.md](../full-survey/CODEX-CONTINUOUS-RUNBOOK.md) và gọi `python tools/survey_gate.py status` (hoặc `next`) để chạy tiếp đúng package hiện hành. Không đọc lại lịch sử `docs/archive/` và không chèn log từng bước vào `PROJECT_STATUS.md` / `QT_CAPABILITY_STATUS.md`.

1. Đọc [CURRENT](CURRENT.md): con trỏ task, checkpoint và bước tiếp theo; đây không phải sổ approval thứ hai.
2. Đọc [APPROVALS](../APPROVALS.md): bảng và embedded JSON chọn baseline hiện tại. Đọc phần **Latest checkpoint / Current Phase / Current Task** của [PROJECT_STATUS](../PROJECT_STATUS.md); các phần cũ phía dưới là lịch sử.
   Đọc [Qt capability status](../QT_CAPABILITY_STATUS.md) để biết workflow nào đã
   hoạt động, phần nào chỉ có UI/intent, missing producers và evidence hiện hành.
3. Đọc [WORKFLOW](WORKFLOW.md) cho cách làm. Chỉ mở active plan, source dossier, SPEC/function map và handoff được CURRENT/status trỏ tới; không nạp toàn bộ lịch sử B01–B07 một lượt.
4. Đọc [desktop guide](../../tools/TUBEKIT_DESKTOP.md) trước input. Kiểm tra runtime/tool/quyền/image viewing thực có; khi cần dùng native Computer Use hãy đọc skill/guidance của integration đang được session cung cấp. Không giả sử session mới có cùng tool.
5. Tóm tắt ngắn: **scope hiện tại → phần đã duyệt → việc còn làm → nguồn/tool sẽ dùng**. Tiếp tục bước thuộc phạm vi user đã cho phép. Không hỏi lại vị trí manual hay cách lấy ảnh khi đã đọc được tài liệu.

## Thứ tự thẩm quyền

| Cần biết | Nguồn dùng |
| --- | --- |
| Yêu cầu/sửa hướng mới nhất | Lời người dùng trong session hiện tại, cùng system/developer instructions |
| Gói nào được duyệt, scope nào | APPROVALS.md → BASELINE.json → decision → SPEC/functions/images đã ghim |
| Đang dừng ở đâu | Latest PROJECT_STATUS → CURRENT → checkpoint/handoff được trỏ tới |
| Qt đã chạy được gì, còn thiếu gì | QT_CAPABILITY_STATUS → final coverage/evidence được dẫn; ledgers cũ là lịch sử |
| Quy trình ổn định | WORKFLOW + desktop guide + Inspire skill nếu có |
| App đang ở màn nào | **List/capture/view mới trong session hiện tại** |
| Mẫu để ghi checkpoint lần sau | CHECKPOINT-TEMPLATE; không phải task hay dữ liệu hiện tại |

Nếu CURRENT và registry khác nhau, giữ nguyên approved bytes, dùng registry cho approval, kiểm tra quyết định/status mới nhất rồi sửa con trỏ mutable. Không “sửa hash để PASS”.

## Dùng với nhiều provider

- Trong Codex, mở đúng project root để project `AGENTS.md` được phát hiện. Hướng dẫn chính thức: [AGENTS.md](https://learn.chatgpt.com/docs/agent-configuration/agents-md).
- Với host/provider không tự đọc `AGENTS.md`, gửi nội dung [PROMPT-RESUME.txt](PROMPT-RESUME.txt), hoặc một câu: **“Đọc docs/ui-inspire/START-HERE.md rồi tiếp tục từ checkpoint UI Inspire.”**
- Nếu AI không có file access, cung cấp START-HERE + CURRENT + WORKFLOW và các tài liệu được trỏ tới qua cơ chế context/file của host đó. Đường dẫn trên máy không tự làm API bên ngoài đọc được file.
- File lưu được ngữ cảnh và cách làm; runtime, image input, desktop tools và quyền thực thi phải có thật. Thiếu image viewing thì chưa thể xác minh visual; thiếu desktop thì tiếp tục inventory/manual/HTML trong khả năng hiện có, ghi rõ phần native chưa kiểm tra.

## Khi kết thúc hoặc sắp đổi provider

Cập nhật [CURRENT](CURRENT.md) và latest status theo [mẫu checkpoint](CHECKPOINT-TEMPLATE.md). Không append vô hạn vào CURRENT; giữ một con trỏ hiện tại, lịch sử để trong handoff/status và evidence của batch. Approved packages/prepared snapshots không được chỉnh để cập nhật checkpoint.
Nếu task đổi capability/kết quả QA, cập nhật các dòng liên quan trong
[Qt capability status](../QT_CAPABILITY_STATUS.md) cùng evidence/hash/remaining gaps.

Chưa chạy thử một session/provider mới độc lập chỉ nhờ tạo file này. Không báo “đã tự động resume qua mọi provider” khi chưa quan sát điều đó.
