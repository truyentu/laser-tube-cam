# Project instructions — TubeKit UI Inspire

## Bộ nhớ tiến độ Qt và task dài

Khi resume, hỏi tiến độ hoặc thực thi task dài của Qt/CAM, đọc
[Qt capability status](docs/QT_CAPABILITY_STATUS.md) và phần mới nhất của
[PROJECT_STATUS](docs/PROJECT_STATUS.md) trước khi chọn việc. Bảng tổng hợp ghi
workflow đã chạy, UI/intent có giới hạn, missing producers và evidence/hash.
Không dùng ledger/checkpoint lịch sử làm trạng thái hiện hành.

Sau task/milestone làm thay đổi capability hoặc kết quả kiểm chứng, cập nhật
các dòng liên quan trong bảng, evidence và remaining gaps; đồng bộ status/cursor.
Phân biệt candidate chưa kiểm với final đã QA, session với disk, intent với
geometry, design approval với implementation acceptance. Nếu chỉ sửa docs thì
ghi rõ không có lượt app/test mới. Quy tắc bộ nhớ này không tự kích hoạt quy trình
source-to-HTML hay cấp quyền cho scope mới.

## Khi áp dụng

Chỉ dùng các hướng dẫn dưới đây cho **TubeKit UI Inspire**: học manual/app thật, lấy bằng chứng UI, dựng HTML review, duyệt/freeze và tiếp tục/checkpoint luồng này. Các task CAM implementation, thuật toán hoặc công việc khác không tự kích hoạt quy trình source-to-HTML.

Khi mở session mới hoặc nhận yêu cầu tiếp tục UI Inspire:

1. Đọc [START-HERE](docs/ui-inspire/START-HERE.md), rồi làm theo thứ tự đọc ở đó.
2. Lấy approval từ [registry](docs/APPROVALS.md), tiến độ từ phần mới nhất của [status](docs/PROJECT_STATUS.md). Đọc [CURRENT](docs/ui-inspire/CURRENT.md) để tìm đúng checkpoint, không đoán từ filename mới nhất.
3. Đọc [runbook](docs/ui-inspire/WORKFLOW.md) trước source intake, và [desktop guide](tools/TUBEKIT_DESKTOP.md) trước input TubeKit. Kiểm tra tool/quyền thực tế của session mới.
4. Không yêu cầu người dùng giải thích lại thông tin đã có trong các file này. Chỉ hỏi phần thực sự thiếu sau khi đọc nguồn liên quan.
5. Trước khi kết thúc công việc UI Inspire, cập nhật CURRENT và status theo [checkpoint template](docs/ui-inspire/CHECKPOINT-TEMPLATE.md). Lưu cả task chưa xong, kết quả thực tế và bước tiếp theo.

## Quy tắc của luồng này

- Trả lời tiếng Việt; giữ English technical terms khi rõ hơn. Không spawn/delegate agents nếu người dùng chưa yêu cầu rõ.
- Đọc manual **text và mở ảnh trang**, thao tác app thật cho phần cần xác minh; không mô tả fixture HTML như kết quả TubeKit.
- Giữ OBSERVED / MANUAL / INFERRED / PROPOSED / APPROVED / OPEN tách biệt. Approval target không chứng minh native parity.
- Không sửa approved packages hoặc prepared snapshots. Revision mới dùng thư mục mới; không xóa/move dữ liệu người dùng, không đổi Windows/UAC để điều khiển app.
- Tiếp tục phần việc đã được ủy quyền; không hỏi lại quyền cho routine review/checkpoint. File ghi lịch sử không thay thế quyền/tool còn hiệu lực ở session mới.
- B07 đã được duyệt; các từ “pending / NOT_REVIEWED / PROPOSED” trong package lịch sử không phủ định registry hiện tại. Không mở lại B01–B07 chỉ vì session đổi provider.
- Đây là hướng dẫn cục bộ cho project/UI Inspire. Không chỉnh global instructions, provider config, credentials hay skills cài trên máy để phục vụ resume.

## UI fidelity — áp dụng cho draft kế thừa và Qt implementation

- Đọc [UI fidelity gate](docs/ui-inspire/UI-FIDELITY.md) trước khi dựng draft kế tiếp hoặc sửa `src/ui/` theo UI Inspire. Registry chọn exact baseline; không tự dựng lại workspace từ trí nhớ hoặc dùng draft mới nhất chưa duyệt làm authority.
- Kế thừa ribbon/groups, panel arrangement, kích thước/tỷ lệ, labels và placement của controls từ selected baseline. Scope mới chỉ thay vùng đã được yêu cầu; việc thêm Settings/Layers không cho phép thiết kế lại shell. Mọi delta về layout/workflow phải được liệt kê và review; không coi “fixture” là lý do đổi layout.
- **Ưu tiên user chốt ngày 2026-11-12:** tập trung UI/workflow giống approved TubeKit: đủ button/control, menu/dialog/screen tương ứng trong scope, đúng groups/panel/columns, bố cục và thứ tự thao tác; đúng selected/disabled/error và Apply/Cancel/no-op/revision/stale. Bỏ qua khác biệt font family/size/weight/raster/antialiasing; không tiếp tục vòng chỉnh font. Icon được phép gần giống, miễn đúng ý nghĩa và nhận biết được chức năng. Các khác biệt cosmetic này không chặn nghiệm thu. Text bị cắt/che controls, thiếu control/state, sai layout hoặc workflow vẫn phải sửa. Khi review ghi rõ cosmetic được user chấp nhận; không tự suy ra toàn state đã PASS hoặc mọi dependency đã hoàn tất.
- Tách **behavior QA**, **baseline integrity**, **visual fidelity**, **engine acceptance**. Build/test/hash/overflow PASS không thay thế visual match. Native TubeKit là nguồn; selected approved target là chuẩn implementation trong scope đã duyệt.
- Trước khi nói UI hoàn tất: chạy đúng executable vừa build, đúng viewport/client size và DPI, cùng fixture/state/context; chụp actual Qt, mở ảnh cạnh exact approved PNG, kiểm từng vùng và fix→recapture. Lưu executable/hash, baseline/state/hash, viewport/DPR, findings và ảnh. Thiếu ảnh hoặc khác context thì ghi UNVERIFIED/CONTEXT_MISMATCH, không PASS. Computer Use hoặc app/test capture hiện có đều dùng được; không đổi security để vượt lỗi capture.
- Thiếu controls, đổi groups/panel hierarchy/columns hoặc dialogs lệch là lỗi cần sửa. Không tự update approved screenshots, mask vùng lớn hoặc tăng tolerance để cho qua. Native frame/font antialiasing/3D renderer chỉ được tách phạm vi so sánh với lý do rõ; Qt 3D vẫn cần kiểm riêng.
- Settings/Layers SL-R01-P1 đã bị user báo visual regression ngày 2026-11-10; xem [audit](docs/reviews/ui-fidelity/2026-11-10-R01/AUDIT.md). Giữ nguyên prepared bytes, chưa dùng làm chuẩn implementation; sửa ở revision mới kế thừa B07.

## Vòng đời process khi chạy app/test trong project

- Trước launch, kiểm tra app đang chạy; tái sử dụng instance phù hợp. Chỉ mở thêm khi bài test cần instance mới, và ghi exact executable/PID cùng các process có trước.
- Khi hoàn tất test hoặc không còn dùng app, đóng các process do agent tạo và không còn cần thiết, kể cả instance từ lượt trước. Chỉ giữ mở khi đang dùng cho bước tiếp theo hoặc user yêu cầu; checkpoint phải nêu rõ lý do giữ.
- Ưu tiên Close/Alt+F4 để app thoát bình thường; chờ ngắn rồi kiểm tra cả process và window đã biến mất. Lệnh Close trả về chưa chứng minh process đã thoát; không lặp input mù khi timeout hoặc kết quả chưa rõ.
- Kiểm tra trạng thái trước khi đóng. Không tự discard dữ liệu chưa lưu, đóng app không thuộc task hoặc kill hàng loạt theo tên. Nếu cần buộc dừng một process QA sạch, xác minh exact PID/executable và trạng thái hiện tại trước.
- Trước kết thúc lượt làm việc, kiểm tra lại inventory và ghi các process đã đóng/còn giữ. Không để process test tích lũy sau mỗi build/capture.
