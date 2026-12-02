# Graphic Process — Function & Coverage Matrix (Bounded Closed for Survey Phase)

> **TRẠNG THÁI HIỆN HÀNH (2026-11-24 — LOCKED DONE):** Đợt khảo sát hành vi `Graphic Process` (`GP-01` → `GP-13`) đã hoàn tất ở mốc **R169** với **401/444 câu hỏi đã có bằng chứng giới hạn** (`310 RECORDED_BOUNDED` + `91 CLOSED_BY_EXISTING_EVIDENCE`, `6 N/A`, `13 DEFERRED_ENGINEERING`). **24 câu hỏi còn lại** (17 câu đo tọa độ sub-mm bị chặn bởi GUI đóng + 7 câu biên phụ Flycut/Check-lead/Empty-result trong [R169-RESIDUAL-HANDOFF.md](handoff/R169-RESIDUAL-HANDOFF.md)) đã được **đóng băng sang giai đoạn thiết kế thuật toán (`DEFERRED_ENGINE_DESIGN`)**.
>
> **CẤM LẶP LẠI:** Codex/Agent **TUYỆT ĐỐI KHÔNG** chạy lại các phép thử của `GP-01..GP-13`. Lộ trình khảo sát hiện tại đã chuyển sang toàn bộ các nhóm chức năng còn lại của TubeKit tại [MASTER-MILESTONES.md](../../full-survey/MASTER-MILESTONES.md). Nhật ký lịch sử đến R169 được lưu tại [GP_FUNCTION_MATRIX_HISTORY_TO_R169.md](../../archive/2026-11-24-pre-compaction/GP_FUNCTION_MATRIX_HISTORY_TO_R169.md).

## Bảng tổng hợp 13 nhóm chức năng Graphic Process (`LOCKED_DONE`)

| ID / Card | Manual | Nhánh đã khảo sát & có bằng chứng | Residual chuyển sang bước Thiết kế Thuật toán |
| --- | --- | --- | --- |
| [GP-01 — Starting point / Overcut–Gap–Seal](functions/GP-01-starting-point.md) | 2.3.1; tr. 34 | Manual pick (12mm); Batch Near/Far/Long/MaxZ + Accuracy (`R160`) + Corner avoidance (`R156`); Overcut; Gap (5mm); Seal; Undo/Redo | `GP-01-OVERCUT-METRIC`, `GP-01-SEAL-METRIC` (GUI đóng không xuất snap đầu mút toolpath) |
| [GP-02 — Lead in/out & Check lead](functions/GP-02-lead.md) | 2.3.2; tr. 34–37 | Line / Line+arc / N/A; góc & vị trí đặt; Introduced/Out-lead outside plate trên thép hình; Check lead hợp lệ/lỗi/auto-adjust + Undo riêng | Đo góc/bán kính/chiều dài thực của đoạn Lead sinh ra (`G-DATA`) và ảnh chụp màu đỏ khi modal đang mở (`GP-02-CHECK-RED-MANUAL`) |
| [GP-03 — Compensation](functions/GP-03-compensation.md) | 2.3.3; tr. 37–38 | Auto judge / Inner shrink / Outer expand (2mm mỗi cạnh); góc 90° nhọn vs Round bo tròn; đổi chiều dài hiển thị đầu ống; Cancel/Undo/Redo | `GP-03-CIRCLE`, `GP-03-ROUND-METRIC` (đo bán kính/tiếp tuyến chính xác trên đường bù) |
| [GP-04 — Compensation extended style](functions/GP-04-compensation-extended-style.md) | 2.3.4; tr. 38–39 | Checkbox Allow extended style; Max vs Min trên lỗ xiên 45° dày 6mm và đầu cắt nghiêng; giữ Lead cùng đầu ống (`R140`); Clear/Undo/Redo | `GP-04-EXACT-BOUNDARY` (tách riêng phần bù kerf thường và phần bù chiều dày thành ống bằng công thức hình học 3D) |
| [GP-05 — Microjoint](functions/GP-05-microjoint.md) | 2.3.5; tr. 39–43 | Đặt thủ công (2mm/4mm); Batch theo Count & Interval; auto-start OFF/ON; lọc Size range (bao gồm biên bằng 64mm); lọc Surface hole / Cutoff line / Pseudo; validation âm (`R167`); Clear/Undo | `GP-05-FIRST-SLOT` (đường cắt ngầm tại khe đầu tiên trùng điểm start) |
| [GP-06 — Chop (native `Cutoff`)](functions/GP-06-chop.md) | 2.3.6; tr. 43 | `Grid` trên mặt phẳng; `Conner cutoff` (Single/Double qua góc bo, từ chối trên ống tròn); `Manual cutoff` 2 điểm; lỗ qua đường sinh (`R142`); Clear/Undo | `GP-06-RCORNER-METRIC-R55` (tọa độ đầu mút chính xác của đường cắt vụn qua góc R) |
| [GP-07 — Reverse](functions/GP-07-reverse.md) | 2.3.7; tr. 43–44 | Đảo chiều trực tiếp (toggle), `Batch CW`, `Batch CCW`, đảo trên đường hở & lỗ qua seam, lật placement 180° (`R150`); Undo/Redo | Đã khép toàn bộ câu hỏi hành vi (`0` residual mở) |
| [GP-08 — Flycut](functions/GP-08-flycut.md) | 2.3.8; tr. 44–46 | `Arc flycut` & `Square hole flycut`: gom nhóm theo khoảng cách, hướng X/Y, chia đoạn `Segment` (xác nhận mốc lower-extent cho Square ở `R152`), trên ống tròn/vuông/oblate (`R159`, `R168`, `R169`); Clear/Undo | `GP-08-ARC-INTERVAL`, `GP-08-ARC-ANCHOR`, `GP-08-ARC-SURFACE`, `GP-08-SQUARE-SURFACE`, `GP-08-ELIGIBILITY` (quy tắc phân loại nội bộ OEM được chốt bằng thiết kế riêng khi code CAM) |
| [GP-09 — Move / micro-shift](functions/GP-09-move.md) | 2.3.9; tr. 46 | Dịch chuyển tương đối có dấu `±X / ±Y` trên mặt phẳng & ống tròn (`R142`), giữ nguyên kích thước lỗ, form tự về `0/0`, Clear move, Undo | Đã khép toàn bộ câu hỏi hành vi (`0` residual mở) |
| [GP-10 — Bridge](functions/GP-10-bridge.md) | 2.3.10; tr. 47 | Kéo 2 điểm nối cầu chữ/hình rỗng trên mặt phẳng & mặt cong (`R159`), phân biệt `Max distance` và `Bridge width`, Clear bridge, Undo/Redo | `GP-10-MAX-METRIC` (công thức khoảng cách chiếu xiên chính xác giữa 2 contour) |
| [GP-11 — Delete placement](functions/GP-11-delete-placement.md) | 2.3.11; tr. 47 | Click vùng trống part trên phôi → nút `X` nổi: xóa placement không cuối (cập nhật remnant/un-nested, giữ process phần còn lại `R144`), bấm `X` trên placement duy nhất là no-op (`R146`, `R167`), Undo | `GP-11-REAPPLY` nhánh phôi rỗng (không tạo được từ thao tác xóa placement duy nhất) |
| [GP-12 — Clear process](functions/GP-12-clear-process.md) | 2.3.12; tr. 48 | Đã kiểm chứng đủ 11 lệnh `Clear` hiển thị trên menu (bao gồm локаlity giữa part nguồn và các placement trên phôi `R116`, `R159`) + Undo | Đã khép toàn bộ câu hỏi hành vi (`0` residual mở) |
| [GP-13 — Outer/Inner cut](functions/GP-13-outer-inner-cut-candidate.md) | Nút trên Ribbon GP | Đảo phía đặt Lead-in/Lead-out (trong ↔ ngoài contour) cho cả Line, Line+arc, góc 90°/45° mà không mở hộp thoại; chạy lặp lại tự đảo chiều về vị trí cũ; Undo từng bước | `GP-13-METRIC` (ma trận biến đổi tọa độ chính xác khi đảo phía trên mặt cong) |

## Phân ranh giới sang các Milestone khảo sát mới (`M1` – `M5`)

| Nhóm liên quan trên Ribbon GP | Xử lý trong lộ trình tổng thể [MASTER-MILESTONES.md](../../full-survey/MASTER-MILESTONES.md) |
| --- | --- |
| `Intersect hole`, `Inner contour`, `Weldseam compensation`, `Male and female splicing` | Khảo sát đầy đủ tại **Milestone 1 (`M1 — Special Process`)** |
| `2D editing` (trình vẽ trải phẳng 2D) | Khảo sát đầy đủ tại **Milestone 2 (`AP-06`)** |
| Các nhãn chỉ thấy trong cây AX (`Auto process`, `Cooling point`, `Line flycut`, `Optimize`, `校平`, `坡口识别`) | Kiểm tra hiển thị/điều kiện kích hoạt thực tế tại **Milestone 4 (`CF-02`)** và **Milestone 5 (`RS-03`)** |
