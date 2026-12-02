# Đánh giá lại khảo sát behavior Part correction PC-01…PC-12

Ngày: 2026-11-16, Asia/Bangkok. Phạm vi: rà hồ sơ và ảnh bằng chứng đã lưu.
Lượt đánh giá này không thao tác/chụp app mới, không build/test hay sửa source.
Con trỏ khảo sát vẫn là **PC-13**; PC-09 và PC-12 còn OPEN cho nhánh kết quả chính.

## Manual modify contour vector nằm ở đâu

Trong TubeKit: **ribbon → Part correction → Toolpath anti-collision ▼ →
Manual modify contour vector**, dòng thứ hai, ngay dưới Auto anti-collision.
Đây là PC-13. [Ảnh menu TubeKit từ lượt PC-12](../../../debug_output/part-correction-pc12-20261116/01-collision-menu.png)
được mở lại trong lượt đánh giá này; đây không phải ảnh live mới.

Manual physical/printed page61, §2.5.3, mục2:
[trang ảnh](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-061.png)
và [text](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-061.txt)
đã được đọc/mở lại. MANUAL: dùng khi auto sửa không thành công hoặc kết quả
chưa tốt; chỉnh contour vectors bằng kéo node; Restore default trả về mặc định.
Ảnh manual còn chỉ rõ Shift + left để thêm node, Shift + right để bỏ node,
Interference detection, Confirm/Cancel. Đây là hướng dẫn nguồn, chưa phải
bằng chứng đã thực hiện các nhánh edit/Confirm trên app.

Theo [source study trước đây](../../ui-reference/tubekit/PART-CORRECTION-R01-source/SOURCE-STUDY.md),
PC-13 mới có form và một nhãn No interference; chưa kéo/thêm/bỏ node hoặc
Confirm kết quả sửa. Nhãn đó chỉ thuộc fixture/head đã thử, không chứng minh
collision solver đúng. PC-13 chưa có behavior card khảo sát có kiểm soát riêng.

## Kết quả thực tế của các task trước

Đếm theo 12 card đã có, không coi mọi EVIDENCE_READY là hiểu đầy đủ chức năng:

- **9 chức năng** có kết quả quan sát trên scene/path hoặc trạng thái xử lý:
  PC-02…PC-08, PC-10, PC-11. Mức bằng chứng là các fixture/nhánh được ghi;
  chưa phải toàn bộ geometry hay full parity.
- **1 chức năng — PC-01** xác nhận nhập/áp dụng R và đổi metadata hiển thị;
  chưa đo/xác nhận hình học R thực tế hoặc phân biệt absolute/delta từ nominal R.
- **2 chức năng — PC-09, PC-12** mới có UI/nhánh Cancel/no-match hoặc không
  thấy vector đổi; chưa quan sát kết quả chính thành công.
- **PC-13** có intake lịch sử, chưa thực hiện survey edit riêng. PC-14 là
  transaction của LaserTubeCam, không tính vào số function TubeKit khảo sát.

| Function/card | Đã thu được từ manual/app theo hồ sơ | Khoảng trống behavior cần giữ rõ |
|---|---|---|
| [PC-01 R corner adjust](PC-01-r-corner-adjust.md) | Nhập R1/R4, mở lại đúng giá trị, Cancel và trả R0; kích thước envelope hiển thị giữ nguyên | Kết quả mới chắc ở metadata; nominal/effective, absolute/delta và ý nghĩa giới hạn ±3 còn OPEN |
| [PC-02 Mirror](PC-02-mirror.md) | Xác nhận YOZ, dấu bất đối xứng đổi vị trí; mirror lần hai đảo lại; current Part hoạt động khi không check library | Ánh xạ chính xác OEM/import frame và nhánh unsupported chưa rõ |
| [PC-03 Rotate/Re-rotate](PC-03-rotate-rerotate.md) | Rectangle bị từ chối; irregular được chấp nhận; CW/CCW, angle, Confirm và Re-rotate đổi hướng/bounds hiển thị | Quy tắc đầy đủ của trạng thái Re-rotate và exact transform còn thiếu |
| [PC-04 Draw text](PC-04-draw-text.md) | Form, đặt text lên mặt, Rotate 90°, click ngoài mặt không tạo kết quả; Cancel/Undo | Disrupt text when bridging và các face/seam khác chưa thử |
| [PC-05 Drawing wrapping line](PC-05-wrapping-line.md) | Chọn hai điểm, tạo trên cùng/khác mặt, tạo lặp, giữ đường đã tạo khi thoát; Undo từng đường | Shift đổi hướng và đường đi ở seam/mặt khuất còn OPEN |
| [PC-06 Curve segment](PC-06-curve-segment.md) | Click chia contour/open line; chọn riêng được các phần; chia lặp, thoát giữ kết quả, Undo từng lần | Ctrl reverse, endpoint/corner/seam/curve types chưa rõ |
| [PC-07 Merge connecting line](PC-07-merge-connecting-line.md) | Ba phần thành một contour chọn chung; checked giữ span vàng, unchecked đổi xanh; no-match/Cancel/Undo | Quy tắc gap/max distance chưa thử; giữ màu chưa chứng minh giữ actual process data |
| [PC-08 Break up the curve](PC-08-break-curve.md) | L → 2 path, U → 3; chọn/sửa riêng, no-match/Undo | I-steel chưa được nhận đúng; các kiểu cutoff/rounded/oblique khác chưa khảo sát |
| [PC-09 Split long hole](PC-09-split-long-hole.md) | Mục đích từ manual; form/scope/equal/max/tolerance/warning, no-match/Cancel | Chưa có một ca split thành công; equal/max/remainder/C-common-edge là behavior còn thiếu |
| [PC-10 Replace as line](PC-10-replace-as-line.md) | Ca đơn/mixed: narrow được đổi, wider được giữ; các giá trị ngưỡng đã thử, hai kết quả line-like, Undo | Centerline/endpoints/chiều dài/hướng chính xác và eligibility rộng hơn còn thiếu; không khẳng định đã biết công thức |
| [PC-11 Quick set special toolpath](PC-11-special-toolpath.md) | End R0 thêm bốn sublabels; chọn một side vẫn chọn cả end; no-match, Undo/Redo | Chưa biết đường cắt/extension/order thực tế; bốn labels không chứng minh bốn curve độc lập |
| [PC-12 Auto anti-collision](PC-12-auto-anti-collision.md) | Form/head/defaults, hai lần Auto báo Complete, X/reopen/Escape; head size table và cảnh báo simulation-3D | Chưa thấy sửa vector thành công; actual selected/all scope, allowance, deviation effect cần ca gây interference |

## Đánh giá chất lượng và cách hiểu trạng thái

Các lượt khảo sát đã tạo được tài liệu hữu ích: mục đích, đường vào chức năng,
thứ tự thao tác, selection, before/after và nhiều Cancel/no-match/Undo có dẫn
nguồn. PC-06/07/10 có các nhánh so sánh rõ như chọn riêng fragment, checked vs
unchecked và narrow vs wider. Những kết quả này giúp đặt câu hỏi thuật toán
đúng ở giai đoạn sau.

Cách ghi trạng thái cần được đọc thận trọng:

1. EVIDENCE_READY của một bounded slice không có nghĩa chức năng khảo sát đầy
   đủ. PC-09/12 chưa có nhánh kết quả chính; PC-01 chủ yếu chứng minh metadata.
2. Card cũ có cả các mục producer/TDD/CAM/persistence chưa check. Chúng thuộc
   các mức công việc khác nhau; không dùng tổng số checkbox để kết luận survey
   behavior thất bại hoặc hoàn tất. PC-02 vẫn ghi IN_PROGRESS dù đã có ca mirror.
3. Mẫu card cũ chưa đồng nhất số mục với template hiện hành. Đây là vấn đề
   trình bày/handoff, không phủ định bằng chứng; chưa chuẩn hóa lại ở lượt này.
4. Ảnh/hash/action receipts chứng minh nguồn và trace thao tác, không tự chứng
   minh geometry, full parity hoặc LaserTubeCam đã thực hiện chức năng.

Cho mục tiêu user đã chốt, nên đánh giá độc lập: đã hiểu mục đích/workflow;
đã quan sát kết quả chính; các nhánh behavior còn thiếu; và phần dành cho nghiên
cứu/implementation. Chưa cần chọn OCCT/solver hoặc viết TDD để đóng một lượt
khảo sát behavior cơ bản. Các yêu cầu implementation hiện có vẫn giữ nguyên
cho giai đoạn tương ứng; báo cáo này không đổi approval hay nghiệm thu.

## Bước tiếp theo trong scope

1. Hoàn tất survey PC-13 trước: kéo node, thêm/bỏ node, detection, Restore
   default, Confirm/Cancel và kết quả trước/sau trên fixture được xác nhận.
2. Return pass tập trung PC-09 và PC-12 để có một ca kết quả chính thành công;
   bổ sung PC-01 với nominal R khác0 để phân biệt ý nghĩa tham số.
3. Gom nhánh behavior còn thiếu: Shift ở PC-05, Ctrl ở PC-06, distance/mode ở
   PC-07, recognized I ở PC-08, bridging ở PC-04. Chưa đổi cursor sang nghiên
   cứu thuật toán ở lượt đánh giá này.
4. Exact numeric geometry, thuật toán, representation/provenance và producer
   tests được theo dõi riêng cho giai đoạn sau; không gọi chúng là đã xác minh.

Đây là đánh giá hồ sơ, không phải replay hay QA độc lập toàn bộ các app runs.
Không có app input/capture, GUI launch/close, source/build/test, capability,
registry/approved/prepared package change trong lượt này.
