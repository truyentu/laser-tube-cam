# Quyết định trình tự CAM delivery

2026-11-10, Asia/Bangkok. Category: **planning / delivery sequence**, không phải UI registry decision hoặc engineering format approval.

User hỏi khi nào xử lý Settings/Layers/Reports và advanced authoring/Craft. Đề xuất được trình: đưa các phần này vào roadmap ngay; Settings/Layers sau core model design và trước module code phụ thuộc; Reports khi Parts/Nest/Results data ổn định; advanced sau luồng cơ bản được kiểm chứng; mỗi UI scope đi manual/app → HTML review → duyệt → Qt. Bước tiếp theo là lập roadmap tổng và xác định Settings/Layers cần cho phiên bản đầu.

User trả lời nguyên văn: **“ok,đồng ý”**.

Áp dụng:

- Lập [roadmap](../ROADMAP-tubekit-cam-delivery.md), chọn scope source/review Settings/Layers V1 và nối dependencies với plan Qt/CAM hiện có.
- Tiếp tục routine planning/source/review trong phạm vi đã chọn mà không hỏi lại quyền chọn hướng. Chưa có exact screens/fields/snapshot mới được duyệt.
- B01–B07 và chín selected baselines giữ approval cũ; không mở lại hoặc sửa approved bytes.
- Technical proposal `cam-project`/`cam-job`, version2.0/assets, numerical ranges, source/native parity và production geometry/file acceptance không được câu đồng ý về trình tự tự động chấp thuận.
- Product implementation có execution scope/checkpoint riêng sau review các dependency áp dụng; không triển khai product code trong chặng roadmap này. Không delegation.
