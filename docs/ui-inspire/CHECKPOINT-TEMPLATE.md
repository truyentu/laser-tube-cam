# Mẫu checkpoint UI Inspire — không phải current state

Dùng khi kết thúc một chặng, trước reload/provider switch hoặc user yêu cầu lưu ngữ cảnh. Cập nhật CURRENT.md ngắn gọn và latest PROJECT_STATUS; chi tiết để trong handoff của batch. Không sửa approved/prepared artifacts.

```text
Updated: ngày giờ + timezone
Scope/track: UI Inspire; batch/revision/screen IDs
Latest user request/steering: nguyên ý, scope được ủy quyền
Phase: source / authoring / QA / review-ready / approved / blocked

Capability/workflow Qt:
- QT_CAPABILITY_STATUS.md: QT-Wxx/QT-Gxx nào thay đổi, trạng thái + evidence/hash
- Intent/session/UI destination khác geometry/disk; remaining gaps + điều kiện đóng
- Candidate chưa kiểm / final đã QA / docs-only; không relabel evidence cũ là run mới

Đã xong:
- Kết quả thực tế, đường dẫn evidence, số checks/ảnh đã thực sự xem
- Approval: trỏ registry + exact decision + baseline, không tự chép thành authority mới

Đang làm/chưa xong:
- File/job cụ thể, bước cuối thành công, bước tiếp theo
- Lệnh đang chạy/session ID nếu có; cách kiểm tra hoàn tất, không replay mutation
- Lỗi/blocker, đã thử gì, side effect nào phải giữ

App cuối đã quan sát:
- Timestamp + executable/title + ảnh/sidecar
- Dialog/context/part/demand/results/checks/selection/dirty/stopped
- Có input sau ảnh đó không? Có source/file mutation không?
- KHÔNG dùng lại handles/tọa độ/snapshot sau resume

Nguồn/tool:
- Manual path/hash/physical và printed pages; text + PNG thực sự đã xem
- Source dossier/OBSERVATIONS; mức OBSERVED/MANUAL/PROPOSED/OPEN
- Runtime/tool route đã hoạt động, giới hạn thực tế, quyền cần kiểm tra lại

Artifacts:
- Mutable draft / prepared candidate / selected baseline phải phân biệt
- QA reports, screenshot selection, chưa xem ảnh nào, superseded captures
- Read-only/repeatable checks có thể chạy
- One-shot scripts không được replay, file ngoài workspace/side effects cần giữ

Resume:
- 3–5 bước theo thứ tự; bước nào tự làm được, bước nào thiếu thông tin/quyền thật
- Next action thuộc scope hiện tại hay chỉ là đề xuất đổi phase
- Các điều KHÔNG được claim: native parity, visual inspection chưa làm, solver/file/hardware acceptance
```

Nếu đang chờ review, phải trỏ đúng prepared snapshot và exact states/function IDs. Nếu user đã duyệt, ghi decision và registry xong; không để CURRENT còn báo “chờ duyệt”. Khi interruption xảy ra trước input, ghi rõ **chưa có input**, tránh session sau replay nhầm.
