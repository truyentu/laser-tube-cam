# Guarded modifier-click cho khảo sát Part correction

2026-11-18. PROPOSED design; chưa sửa helper hoặc gửi modifier input.

## Mục tiêu và lựa chọn

Đóng PC-06 Ctrl+click và PC-13 Shift+left/right bằng thao tác thật; PC-05
Shift routing được kiểm riêng theo instruction trong app. Sky và CUA Windows
hiện không giữ modifier cùng mouse. Không thay producer/Qt/UI target.

1. **Khuyến nghị:** mở rộng đúng helper hiện có `tools/tubekit_desktop.py`
   bằng một bounded modifier-click. Giữ cùng transport và toàn bộ guards.
2. User thực hiện từng Ctrl/Shift+click khi agent đã chuẩn bị fixture, agent
   capture/readback/Undo. Không sửa helper nhưng cần user trực tiếp thao tác.
3. Chờ desktop API mới hỗ trợ modifier. Không đóng được nhánh hiện tại.

## Thiết kế nhỏ, phạm vi cố định

- `click` thêm optional modifier `shift` hoặc `ctrl`, chỉ một modifier;
  chỉ left/right click. Default click cũ không đổi. Popup-click/double-click/
  filename/Escape không nhận modifier. Không general key/chord API.
- Cố định executable TubeKit như hiện tại; pin PID/HWND/title/bounds/hash;
  snapshot còn hạn và một attempt; foreground/root hit/visibility/held-key
  checks như cũ. Không dùng app khác, OS/security/terminal/controller.
- Một packet key-down → mouse-down → mouse-up → key-up sau khi guards PASS.
  Xác minh trạng thái release sau packet. Không để key-down giữa hai tool calls.
- Nếu SendInput chèn thiếu: tính trạng thái held từ prefix đã chèn, release
  đúng key/button còn held, không replay click. Ghi outcome unknown; chỉ
  inventory/capture lại. Không nới freshness/bounds hoặc bỏ guards.
- Receipt ghi modifier và kết quả input/capture. Observe → one packet →
  capture/view. Handler effect vẫn phải được chứng minh qua app, không từ
  test hoặc receipt.

## Kiểm chứng trước live use

TDD cho packet Shift/Ctrl trái/phải, reject modifier lạ/tổ hợp/popup/double;
partial insertion ở từng prefix release đúng key/button, không replay;
giữ regression suite về scope/foreground/hit/stale/hash/one-attempt.
Sau tests mới live probe trên scratch editor/curve; kiểm node count hoặc
fragment direction, Confirm/reopen và Undo; giữ nguyên originals.

## Gate

Chưa implementation. Cần user chọn phương án vì đây là thay capability helper
ngoài workflow khảo sát hiện có. Skill brainstorming yêu cầu trình bày design
và user approval trước code. Tiếp tục PC-12 độc lập trong lúc chờ; không xem
im lặng/thời gian trôi là approval. Không thay installed skills/provider/security.
