# UI fidelity gate — approved target → draft kế thừa → Qt

2026-11-10. User yêu cầu UI thực tế phải bám draft/approved, có so sánh bằng Computer Use hoặc công cụ tương đương. Quy tắc này áp dụng ngay cho công việc kế tiếp; không đổi approval đã có hoặc native semantics.

## Ưu tiên hiện hành — quyết định user 2026-11-12

User yêu cầu: “chủ yếu bám vào UI thiếu về button, layout hoặc thiếu UI tương ứng”,
“các lỗi về font dc bỏ qua”, “icon có thể dung icon gần giống” và “UI /workflow
phải giống nhau so với approved tubekit”. Đây là thay đổi tiêu chí nghiệm thu cho
draft/Qt UI Inspire tiếp theo, được ưu tiên hơn các yêu cầu strict font/icon lịch sử.

- Ưu tiên đủ button/control, menu/dialog/screen trong scope; đúng ribbon/group,
  panel hierarchy, columns, placement và tỷ lệ layout theo selected approved target.
- Kiểm tra workflow, navigation, đầu vào/kết quả, selected/disabled/error,
  Apply/Cancel/no-op và revision/stale trong scope. Thiếu màn hoặc producer phải
  được ghi rõ và xử lý theo plan; không gán hoàn tất chỉ vì có nút mở.
- Bỏ qua font family/size/weight, glyph raster, font antialiasing; không probe/tune
  typography hoặc lặp build/capture chỉ để sửa font. Icon gần giống được chấp nhận
  nếu cùng chức năng/ý nghĩa và dễ nhận biết. Không cần xin duyệt lại từng icon đó.
- Text/control bị clipping, chồng lấp hoặc không đọc/thao tác được vẫn là lỗi UI
  cần sửa về layout/usability. Không miễn trừ missing buttons, wrong states,
  panel/columns thay đổi hoặc workflow khác approved.
- Ghi phần font/icon đã được chấp nhận là `ACCEPTED_COSMETIC`, không là lỗi chặn.
  Một finding trộn cosmetic với layout/behavior phải được tách để phần còn lại
  tiếp tục kiểm tra. Không chuyển cả state sang PASS chỉ từ quyết định này.

Không sửa frozen approved PNG/SPEC/hash hoặc historical evidence. Bằng chứng
strict font/icon FAIL cũ giữ nguyên; đánh giá mới dẫn quyết định này và kết luận
theo UI/workflow. Build/behavior/context/engine vẫn là các kết quả riêng.

## Chuẩn và phạm vi

[Registry](../APPROVALS.md) chọn baseline cho từng screen. Đọc BASELINE/SPEC/functions và mở selected PNG trước code. SPEC trong frozen package có thể còn chữ pending lịch sử; registry/decision vẫn là authority. Chọn **approved target** làm chuẩn triển khai; TubeKit/manual kiểm ý nghĩa nguồn và các OPEN gaps. Không ép Qt chạy real CAD phải vẽ SVG fixture giống từng pixel; shell, controls và workflow vẫn phải theo baseline.

Scope mới phải kế thừa shell cũ. Settings/Layers có thể thêm editor/Assign và catalogue8 theo user choice; không được thay toàn bộ ribbon, mất playback, đổi Results columns hoặc panel widths ngoài delta. Icon thay thế theo cùng ý nghĩa được phép theo quyết định hiện hành ở trên. [Audit R01](../reviews/ui-fidelity/2026-11-10-R01/AUDIT.md) là ví dụ lỗi thực đã xác nhận. R01 vẫn giữ nguyên để truy vết, không phải candidate đã đạt fidelity.

## Trước implementation

1. Ghi exact screen/baseline/state IDs và hash BASELINE/PNG từ registry. State phải thuộc scope đã duyệt; dùng ảnh trong package không tự làm state đó được approve.
2. Lập mapping **region/control → approved image/function → Qt widget/objectName/source file**. Ghi x/y/w/h, labels/ý nghĩa icon, colors, groups/order, dialog/footer placement, selected/disabled/error state. Không cần đo font để đạt pixel match. Không chỉ chép một câu “giữ hierarchy”.
3. Lập delta list nhỏ cho scope mới. Mọi thay đổi ngoài delta là regression cần sửa; không ngầm chấp thuận vì framework khác.
4. Lập capture matrix: populated part, result, selected, menus, wizard steps, editor, invalid, Cancel, dirty/stale theo scope thực sửa. Exact empty Main vẫn OPEN trong B07; không gán nó thành state approved.

## Vòng kiểm tra bắt buộc

**Build → launch đúng binary → seed cùng fixture/context → capture → mở cạnh baseline → ghi lỗi → fix → recapture.** Làm theo từng màn nhỏ; không chờ code xong toàn app mới so sánh.

- Ghi path/SHA256 executable, build configuration/time/revision có thật; tránh mở nhầm binary trong `build/` thay vì `out/build/windows-cam/`. Machine mode OFF cho CAM scope.
- Chuẩn hóa **client** 1366×768, en-US, theme/DPR; ghi font thực tế nếu hữu ích nhưng không yêu cầu trùng font. Native frame/browser chrome phải ghi riêng. Không resize ảnh để che sai tỷ lệ. Nếu chỉ quan sát desktop work area1366×705 thì không claim đã test client1366×768.
- Seed cùng part/geometry/demand/results/checks/selection/current context, dialog state và capability. Nếu không dựng được same fixture thì ghi CONTEXT_MISMATCH, chỉ audit shell ở vùng có thể so sánh; không pass full state.
- Computer Use: fresh inventory/observe → một action → fresh capture; xem ảnh thực, không lấy accessibility tree làm visual proof. Nếu route này lỗi, dùng app-owned Qt capture/test harness hiện có và ghi giới hạn native/OpenGL/modal/frame. Không sửa UAC/security hoặc viết helper điều khiển Windows để vượt guard.
- Mở từng selected actual screenshot và exact reference. Kiểm đủ ribbon group/order/actions; left/center/right/bottom hierarchy; spacing/panel boundaries; table columns; dialog geometry/footer; default/selected/disabled/error state; clipping/scrollbars và workflow tương ứng. Bỏ qua font; icon chỉ cần tương đương ý nghĩa. Check widget geometry/DOM bổ sung bằng chứng, không thay ảnh.
- Có thể tạo side-by-side/overlay/diff. Pixel diff là diagnostic; Qt/HTML font antialiasing, native frames và real CAD không dùng một global percent làm auto acceptance. Nếu mask dynamic geometry thì giữ mask bounds/reason, vẫn kiểm toàn bộ chrome và kiểm scene riêng. Không mask buttons, bảng hoặc panel bị lệch.
- Build, interaction tests và engine acceptance có các kết quả riêng. Tests PASS không được nâng fidelity từ FAIL/UNVERIFIED lên PASS.

## Kết quả một state

| Status | Ý nghĩa / hành động |
| --- | --- |
| FAIL | Thiếu/sai control, layout, state hoặc workflow ngoài reviewed delta; sửa và capture lại |
| UNVERIFIED | Không có usable actual capture hoặc chưa mở ảnh; chưa được báo UI xong |
| CONTEXT_MISMATCH | Không cùng viewport/DPR/fixture/state; không kết luận full match |
| PASS | Có actual capture đã mở, controls/layout/states/workflow đúng selected scope và đã kiểm tương tác; font/icon theo ngoại lệ hiện hành không chặn; không tự là engine/native approval |
| ACCEPTED_COSMETIC | Phân loại cho phần finding về font/icon được user chấp nhận; không phải kết luận PASS cho toàn state |

Evidence tối thiểu: baseline ID/manifest hash/state/reference hash; actual app or draft provenance/hash/client size/DPR/context; original PNG; comparison; per-region findings; actual interactions/Cancel/errors; deliberate reviewed deltas; reviewer/time và remaining gates. Không điền PASS chỉ từ checksum/ảnh tồn tại.

## Thứ tự sửa hiện tại

1. Settings/Layers **R02** phải bắt đầu từ B07 selected shell (copy sang draft mới hoặc reuse read-only reference). Giữ View/Part correction/Graphic process/Nest/Sort/Process/File/Help, library tools, viewport playback, Results/Log và narrow layer strip. Chỉ thêm Project layers/Assign/editor và user-chosen8. Giữ model contract đã nghiên cứu, chuyển technical fixture tools ra review wrapper.
2. Capture R02 shell cạnh B07 và kiểm regions/unchanged controls **trước** test toàn bộ editor states. Sau đó kiểm Apply/Cancel/validation/Assign/stale. Prepare package mới; không sửa SL-R01-P1.
3. Qt triển khai theo từng slice từ mapping đã kiểm; chưa nhận Settings/Layers mới là approved. Dựng capture harness/test fixtures để tái tạo đúng state rồi so Qt với approved target. Không thiết kế lại Qt shell dựa screenshot R01.

Đây là acceptance policy cho yêu cầu hiện tại. Không yêu cầu user duyệt lại B01–B07 hoặc xác nhận routine build/capture/fix đã ủy quyền. New UI/functions chưa duyệt vẫn theo scoped approval của runbook.
