# Checkpoint — Full TubeKit Survey Architecture (`M1 → M5`) Ready

- **Updated:** 2026-11-24T03:46:00+07:00 (Asia/Bangkok)
- **Scope/track:** Full TubeKit Function & Behavior Survey (`M1 → M5`, 20 packages); `Qt UNCHANGED`
- **Latest user steering:** Duyệt phương án tách lịch sử chống nhiễu context (không xóa file), khảo sát read-only thanh Ribbon TubeKit thực tế, khóa cứng các mục đã xong (`LOCKED_DONE`) và lập lộ trình 5 Milestones ưu tiên High-Value kèm cơ chế State Machine để Codex chạy 1 mạch liên tục không quên/không lặp.
- **Phase:** `READY_FOR_CONTINUOUS_EXECUTION` (`SP-01` đầu hàng đợi `M1`)

## Capability / Workflow Qt
- [QT_CAPABILITY_STATUS.md](../QT_CAPABILITY_STATUS.md): **Không thay đổi capability** (`Qt UNCHANGED`, docs-only reorganization + survey orchestration). Bản verify gần nhất vẫn là `R51` (CTest `726/726 PASS`) và candidate shell `pc-r01` (`739/739 PASS`).

## Đã xong trong lượt chuẩn bị này
- **Bảo toàn lịch sử 100% (Zero-Deletion Archive):** Sao lưu nguyên vẹn 6 file status/matrix phình to sang `docs/archive/2026-11-24-pre-compaction/` kèm `ARCHIVE_MANIFEST.json` kiểm khớp SHA-256; rút gọn `docs/PROJECT_STATUS.md` và `docs/QT_CAPABILITY_STATUS.md` về dưới 115 dòng chuẩn.
- **Kiểm tra trực quan Ribbon `EmpowerTubekit` thực tế (`read-only`):** Đã chụp và mở xem trực tiếp 5 ảnh `debug_output/full-survey-preflight-01..05*.png`; phân định rõ các nút hiển thị thật và danh sách nhãn DevExpress ẩn trong cây AX tại [LIVE-RIBBON-AUDIT-20261124.md](../full-survey/LIVE-RIBBON-AUDIT-20261124.md).
- **Xây dựng CLI Gatekeeper (`TDD`):** Viết `tools/tests/test_survey_gate.py` (RED) → `tools/survey_gate.py` (GREEN); chạy toàn bộ suite `tools/tests` đạt **102/102 tests PASS**.
- **Khởi tạo lộ trình 20 gói chức năng (`M1 → M5`):** [MASTER-MILESTONES.md](../full-survey/MASTER-MILESTONES.md), [SURVEY-STATE.json](../full-survey/SURVEY-STATE.json), [CARD-TEMPLATE.md](../full-survey/CARD-TEMPLATE.md), [CODEX-CONTINUOUS-RUNBOOK.md](../full-survey/CODEX-CONTINUOUS-RUNBOOK.md).
- **Approval Baselines:** Giữ nguyên bất biến **15/15 selected baselines PASS** trong [APPROVALS.md](../APPROVALS.md).

## Đang làm / Bước tiếp theo cho Codex
- Chạy `python tools/survey_gate.py next` để bắt đầu ngay từ **`SP-01` (`Intersect hole: Common / Vertical / Horizontal`)** và đi tuần tự xuyên suốt `M1 → M5` theo [CODEX-CONTINUOUS-RUNBOOK.md](../full-survey/CODEX-CONTINUOUS-RUNBOOK.md).

## App cuối đã quan sát
- **Timestamp & Window:** `2026-11-24 03:40 +07:00`, `EmpowerTubekit` (`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, Handle `198232`, Maximized `1382×744`, sẵn có của user).
- **Trạng thái cuối (`full-survey-preflight-05-clean-restored.png`):** Workspace trống sạch (`No parts added. Please select:`), không có menu/modal/pick đang mở, Results và Log trống, không tạo/lưu/xóa file nào; quyền điều khiển desktop đã nhả (`release=true`). Giữ nguyên cửa sổ sẵn có này cho lượt chạy liên tục của Codex; khi resume vẫn phải fresh observe lại handle/ảnh mới.
