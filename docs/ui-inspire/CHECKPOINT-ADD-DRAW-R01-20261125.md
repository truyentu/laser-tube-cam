# Checkpoint UI Inspire — `TK-ADD-DRAW-015` / `AD-R01-P1` (2026-11-25)

- **Updated:** 2026-11-25T21:20:00+07:00 (`Asia/Bangkok`)
- **Scope / Track:** UI Inspire + Computer Use audit; `TK-ADD-DRAW-015` / `AD-R01-P1` (`Add part`, `Add standard part`, `Add wrapping part`, `Draw part` / Smart Draw extrusion & cutting)
- **Latest user request / steering:** Kiểm tra trực tiếp từng UI của `TubeKit` và bản Qt hiện tại (`r56`) bằng Computer Use + skill `inspire`, tập trung vào nhóm menu `Add part` và `Draw part` (cắt/chỉnh sửa ống bằng extrude), chỉ ra đầy đủ thiếu/sai và dựng bản mẫu Inspire bám sát 100% `TubeKit`.
- **Phase:** `review-ready` (`AD-R01-P1` prepared snapshot hoàn tất; chờ user review/duyệt hoặc ủy quyền triển khai Qt `r57`).

## Capability / Workflow Qt
- `docs/QT_CAPABILITY_STATUS.md`: ghi rõ `r56` (`596B26F7...`) đang chạy được core Smart Draw (`8` biên dạng, `4` lỗ Branch, `Sharp V-groove`, `Plane cut`, `Arc tube top`) & `WrappingPartDialog`, nhưng qua kiểm toán đối chiếu trực tiếp với `EmpowerTubekit` đã xác định **24 điểm lệch/thiếu UI & feature (`M-01..M-24`)**; chưa có lượt build C++ mới sau `r56`.
- Phân tách rõ: `AD-R01-P1` là **prepared Inspire target (`NOT_REVIEWED`)**, chưa freeze vào `docs/APPROVALS.md` và chưa thay thế nghiệm thu engine/Qt `r57`.

## Đã xong
- Kiểm tra trực tiếp bằng `brand-windows-desktop` MCP trên cả `EmpowerTubekit` (`PID 13132`) và `laser-tube-cam-ui-r56.exe` (`PID 15852`, đã đóng sạch); mở xem trực tiếp toàn bộ trang manual `TubeKit.pdf` tr. 11–18 + 50 ảnh chụp `TubeKit` thật + 16 ảnh `Qt r56` + 22 ảnh `screens-r2` + `REVIEW.html`.
- Lập hồ sơ [SOURCE-STUDY.md](../ui-reference/tubekit/ADD-DRAW-R01-source/SOURCE-STUDY.md) và [MISMATCH-AUDIT-R56.md](../ui-reference/tubekit/ADD-DRAW-R01-source/MISMATCH-AUDIT-R56.md) (24 mục `M-01..M-24`).
- Dựng và đóng gói snapshot bất biến [REVIEW.html](../drafts/tubekit-add-draw/R01/review/AD-R01-P1/REVIEW.html) (`22` trạng thái, `6` hợp đồng hàm `AD-01..06`, `0` console/page errors, `15/15` baseline cũ `verify PASS`).

## App cuối đã quan sát
- `EmpowerTubekit` (`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, `PID 13132`): trả về màn hình chính trống sạch (`28-tubekit-returned-clean.png`), không sửa/xóa dữ liệu user.
- `laser-tube-cam-ui-r56.exe` (`PID 15852`): đã đóng sạch qua nút `×`, kiểm tra `0` tiến trình `laser-tube-cam` tồn đọng; đã gọi `ControlStatus(release=true)`.

## Resume
1. Trình bày [MISMATCH-AUDIT-R56.md](../ui-reference/tubekit/ADD-DRAW-R01-source/MISMATCH-AUDIT-R56.md) và gói [REVIEW.html](../drafts/tubekit-add-draw/R01/review/AD-R01-P1/REVIEW.html) cho user.
2. Khi user duyệt `AD-R01-P1`, ghi `USER_DECISION.json` và chạy `inspire.mjs freeze` vào `docs/APPROVALS.md` (không sửa tay snapshot đã prepare).
3. Nếu user ủy quyền cập nhật code Qt sang `r57`, lập kế hoạch Wave 3B/R57 đóng toàn bộ 24 mục `M-01..M-24` theo quy tắc 4 trục `ADR-001`.
