# G4 R44 — desktop QA

2026-11-14. Route: existing `tools/qt_desktop.py --review-build r44`, guarded
Pillow13/GDI. Native `@oai/sky` initialization vẫn lỗi kernel-assets/os error3,
không có native input. Đã đọc desktop guide/recovery và dùng fresh inventory/capture
trước mỗi input sau resume; không replay unknown input hoặc đổi guard/security.

## Exact final binary

SHA256 `6e1ed6d98838cb7290ac5fb34f19553bf8e3728ef3f4e667fc571cda0daf9869`.
Tất cả ba directories `*-final-a01` bên dưới pin hash này trong launch/sidecar.
Current run cũ không có chữ `final` thuộc hash8EEC… và chỉ giữ làm lịch sử.

| Run / exact PID | Quan sát và thao tác | Kết quả |
| --- | --- | --- |
| `debug_output/g4-r44-desktop-all-final-a01`, PID16940 | All preview2 Results; Save As Cancel→same preview; reopen Save→receipt; reopen Save→Confirm Save As→No→Cancel | Job9282bytes, strict read-back2 Results/954points. Before/after overwrite-cancel hash `1a2c74429136cf556bad9a209620364cc72d9fa2ad59465087191d9883a59127` không đổi. Authoring/dirty/project path unchanged |
| `debug_output/g4-r44-desktop-checked-final-a01`, PID23896 | Resume khi chooser đang mở; fresh03 frame→Save→receipt; cuộn receipt→Done | Job7203bytes; Checked manual1 Result/318points; byte count đọc được sau cuộn. Strict read-back, authoring/dirty/project path unchanged |
| `debug_output/g4-r44-desktop-current-final-a01`, PID14632 | Form Current→Build preview→native Save As→Save→Done | Job7785bytes; Current fresh1 Result/636points; strict read-back, authoring/dirty/project path unchanged |
| Cùng PID14632 sau Current Export | Activate source→Starting point palette→Batch dialog→All current-part→Apply | Craft0→1, dirty title, dependent fresh Result thành Stale; selected stale Result không có preview và Export current disabled |
| Cùng PID14632 | Ribbon Files→Export processing package→Build review preview→stale error→Cancel | Cùng staged route, visible `Result is stale; rebuild Nest first`; không ghi lại output |
| Cùng PID14632 | Files→Save project→Save project button→main clean→Close | Chỉ Save fixture agent-owned sau Craft mutation; không discard. Final editable fixture giữ Craft revision1/stale Results |

Các image/sidecar/one-attempt action receipts giữ nguyên trong từng run directory.
Ảnh resume Checked03–06 và toàn bộ PNG thành công của Current-final đã được mở;
All Cancel/overwrite/No/return images cũng đã kiểm lại. App-owned engine/visual
runs d01 và automated tests là evidence riêng, không cộng thành mouse actions.

## Unknown after-capture và process closure

Sau Close, helper báo không còn window cho after-capture; đây chưa tự chứng minh
exit. Đã inventory lại bằng helper và process list, xác nhận PID23896/PID14632
không còn và R44 windows `[]`. All PID16940 cũng đã thoát. Không kill theo tên.
Một số after-title dự kiến khác actual palette/dialog title (Starting point,
Files, Save project) hoặc dialog đã đóng sau Apply; đều fresh list/capture để
khôi phục, không replay click. Các failure receipts được giữ nguyên.

Native destination/overwrite Cancel verified bằng mouse trên final binary.
Write begin failure/context-changed/unsupported/unchecked/busy verified trên
final binary app-owned state captures; current-project aliases, owner destruction,
late/New, injected short-write/commit failure và Cancel/no-op/revision được kiểm
bằng typed Qt/atomic tests. Không mô tả các branches đó là toàn bộ native desktop
đã lặp lại. Empty/missing-path/invalid scope có tests, không giả screenshot live.

Final inventory: không Qt QA/build/test process còn lại; user TubeKit PID19852
và các user apps ngoài task giữ nguyên. Process/hash/timestamp trong EVIDENCE.json.
No TubeKit input, file ngoài project, UAC/security/provider/skill edits.
