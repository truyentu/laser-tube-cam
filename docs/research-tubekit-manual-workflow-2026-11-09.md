# Hiểu workflow TubeKit trước khi inspire UI

Ngày đọc: 2026-11-09. Phạm vi: hiểu sản phẩm tham chiếu từ manual, ảnh và control đã quan sát; chưa dựng HTML hay sửa CAM trong đợt đọc này. UI đích vẫn là English, en-US. Các scope thiết kế vẫn NOT_REVIEWED.

## Nguồn và mức độ kiểm tra

- Nguồn chính: [manual TubeKit local](raytools/TubeKit.pdf), 77 trang PDF. Bản này chưa có revision được xác minh trùng build TubeKit 2.0.0.53437 đang cài. Trong các trang đã kiểm tra, số in trên trang trùng số trang PDF; không áp dụng giả định này cho manual khác.
- Đã đọc nội dung text của toàn bộ 77 trang; đã mở và xem ảnh toàn trang cho 18 trang: 5, 6, 7, 8, 12, 13, 14, 18, 34, 51, 56, 63, 64, 65, 72, 73, 75, 77. Các trang còn lại mới được đọc text, không coi là đã kiểm tra ảnh.
- [Source map và SHA-256](../debug_output/tubekit-manual-study-20261109/SOURCE_MAP.json), [text theo trang và trạng thái xem ảnh](../debug_output/tubekit-manual-study-20261109/PAGES.json). Đã render 26 trang; render thành công không tự đồng nghĩa đã xem ảnh.
- Ảnh user gửi trong lượt này đã được xem trực tiếp: main window English, popup **Standard part** mở trên empty workspace, có Circle, Square, Rectangle, Ellipse, Stadium shape và Cancel. Ảnh vẫn là conversation attachment, chưa có file local/hash. Ảnh khớp cấu trúc chooser trong manual trang 13; chưa chứng minh các màn nhập kích thước sau chooser giống nhau.
- User xác nhận tự bấm Add hoạt động bình thường. Lỗi timeout/coordinate input geometry ở lần trước là giới hạn của công cụ agent, không phải bằng chứng lỗi TubeKit. Không có thêm thao tác desktop trong đợt đọc manual này.

## Luồng làm việc cốt lõi

Manual trang 6 nêu luồng: **Add Parts → Edit Parts → Set Process → Nest → Sort → Export**. Simulation là chức năng kiểm tra riêng được mô tả ở trang 77; manual không đặt nó thành một bước bắt buộc trong sơ đồ sáu bước.

| Bước | Đối tượng và thay đổi | Căn cứ |
| --- | --- | --- |
| Add Parts | Đưa bản vẽ vào thư viện part bằng import hoặc các công cụ tạo part | Trang 11-33 |
| Edit Parts | Điều chỉnh hướng tiết diện, contour/vector, chia/gộp đường và các đặc trưng phù hợp | Trang 7, 14-18, 51-62 |
| Set Process | Gán starting point, lead, kerf compensation, microjoint, flycut, weld compensation và các công nghệ khác lên contour/part theo scope | Trang 34-50 |
| Nest | Đặt các bản thể part lên stock tube theo số lượng yêu cầu, phôi, khoảng cách, tail allowance và common-line options | Trang 7, 62-70 |
| Sort | Sắp thứ tự gia công các contour trên part/kết quả; khác với vị trí part trên phôi | Trang 8, 71-72 |
| Export | Xuất kết quả riêng lẻ hoặc gói nhiều kết quả để phía gia công tiếp nhận; có đường xuất bản vẽ part riêng | Trang 8, 73-75 |

Đây là chuỗi thao tác do người dùng chủ động điều khiển. Manual mô tả auto trong từng chức năng như nesting, sorting, anti-collision; không dùng những chức năng đó làm bằng chứng rằng toàn bộ pipeline tự chạy sau import. Trình tự thủ công của project đã được chốt riêng trong ADR-003.

## Tổ chức màn hình và dữ liệu

Trang 5 và ảnh user cho thấy: ribbon phía trên; part library bên trái; 3D viewport ở giữa; layer palette bên phải; nesting results và log phía dưới. Part đang hiển thị có dấu màu xanh. Double-click thumbnail đổi part đang xem; part do công cụ vẽ tạo có nút bút để trở lại editor.

Các khái niệm cần giữ tách biệt khi thiết kế (đây là mô hình để hiểu UI, không phải khẳng định schema nội bộ của OEM):

| Khái niệm | Ý nghĩa | Căn cứ |
| --- | --- | --- |
| Part definition | Hình học/contour của một loại chi tiết, có quantity yêu cầu | Trang 5, 7, 12-18 |
| Selected contour | Đường/hole đang chọn để áp dụng một công nghệ | Trang 9, 34-50 |
| Part instance / placement | Một bản thể part đã được xếp lên một phôi | Trang 64-65 |
| Stock tube | Phôi với profile, length, available quantity và các điều kiện nesting | Trang 63-64 |
| Nest result | Một cách bố trí trên phôi, có số part, số lần cần gia công, chiều dài và utilization | Trang 7, 73 |
| Process layer | Nhóm đường mang ý nghĩa/công nghệ; TubeHMI có thể gọi tham số gia công theo màu layer | Trang 55-56 |

Không gộp các quantity: số part user cần, số phôi khả dụng, số part trên một kết quả và số lần chạy kết quả là những giá trị khác nhau. Trang 7/73 mô tả số part và số lần gia công riêng biệt.

**Tail length trong tham số nesting** là phần chiều dài theo điều kiện kẹp/cơ cấu được manual giải thích ở trang 63. **Remnant length trong bảng kết quả** là cột kết quả khác. Không đồng nhất hai trường hoặc tự áp một công thức utilization mà manual chưa cung cấp.

Scope lựa chọn cũng khác nhau: checkbox của part library, contour selection trong viewport, và chọn dòng nesting result. Một lệnh có thể áp cho selected/all/current result tùy dialog; phải ghi scope vào function contract.

## Các đường tạo part

| English entry trong ảnh user | Chức năng theo manual | Trang |
| --- | --- | --- |
| Add from file | Import STEP/STP hoặc eedf; kiểm tra nhận dạng tiết diện và preview, chọn hướng kéo Auto/X/Y/Z; có tùy chọn profile steel, nested-hole recognition và layer mapping | 6, 12-13 |
| Add standard part | Tạo nhanh part chuẩn; chooser gồm 5 tiết diện Circle/Square/Rectangle/Ellipse/Stadium | 13; ảnh user English xác nhận chooser |
| Add wrapping part | Bao hình 2D lên mặt ống làm đường cắt; ảnh dialog minh họa chọn DXF, vị trí, khoảng cách, độ dày và preview | 14 |
| Draw part | Editor tham số: main tube, branch/hole, array, V groove, cutoff/arc end; Preview/Apply rồi xác nhận tạo part | 14-18 |
| Add railing part | Tạo một loại chi tiết lan can; part parameters, angle, ends, surface holes; marking và insert assembly có kết quả khác nhau | 18-23 |
| Quick create part | Sinh part theo profile, chiều dài, dạng đầu, quy luật lỗ, quantity và marking | 23-25 |
| Dismantling of stair railings | Sinh cả bộ chi tiết từ thông số cầu thang/lan can, có model preview và danh sách quantity từng loại | 25-33 |

Trang 11 liệt kê sáu entry; mục 2.2.7 ở trang 25 bổ sung stair-railing breakdown. Ảnh app hiện tại có bảy entry. Không bỏ entry thứ bảy chỉ vì overview cũ ghi sáu.

**Standard Part và Draw Part là hai entry khác nhau.** Manual trang 13 chỉ mô tả chooser Standard Part rất ngắn. Không suy ra trường kích thước, defaults, ranges, OK/Cancel hoặc tạo part sau chooser từ những field của Draw Part. Phần tiếp sau chooser là một khoảng trống cần khảo sát khi đến scope đó.

## Part correction và công nghệ đường cắt

- **Starting point / Lead:** manual phân biệt điểm bắt đầu, closed/gap/overcut; lead-in đưa điểm bắt đầu vào scrap. Lệnh đặt điểm có mode chờ click và có cách thoát (trang 34-37).
- **Compensate:** bù kerf trên contour, có inward/outward/auto và scope. Manual khuyến nghị làm trước nesting vì sửa sau có thể đổi khoảng cách hoặc gây chồng đường (trang 37-39). Không biến ví dụ giá trị bù thành default sản phẩm.
- **Microjoint:** để lại đoạn không cắt nhằm giữ phần rời; đặt thủ công hoặc batch theo quantity/spacing và scope/loại contour/chiều dài contour (trang 39-43).
- **Flycut, waste cutting, move, bridge, reverse, clear:** là các thao tác khác nhau; reverse contour direction, lật một part và đảo một nest result không phải cùng một hành vi (trang 43-48).
- **Intersect hole, inner contour, weld compensation, male/female joint:** xử lý hướng cắt hoặc hình đường cắt phục vụ lắp ghép; không coi weld compensation là tên khác của kerf compensation (trang 48-51).
- **Section correction / curve tools / anti-collision:** có mirror, rotate section, chia/gộp curve, text, wrapping lines, split long holes, sửa contour vector. Riêng R fine adjustment được manual nói rõ là điều chỉnh hiệu ứng gia công mà không đổi kích thước bản vẽ gốc (trang 51-62).
- Trang 55-56 minh họa gộp các đoạn thành một đường liên tục nhưng vẫn mang công nghệ/layer khác nhau. UI/model đích phải biểu đạt được scope của process mà không mặc định mọi contour dùng một bộ tham số.

Các định nghĩa trên là nội dung manual của reference. Chưa có kiểm chứng tính toán, thuật toán, phạm vi hỗ trợ hay thao tác thực tế của project; không coi đọc manual là nghiệm thu chức năng.

## Nest, điều chỉnh kết quả và Sort

**Auto Nest** (trang 63-64): chọn all/selected parts; nhập stock length/quantity/profile, part spacing, tail length; có điều kiện rotation và common-line. Hình dialog minh họa nhiều stock/profile rows. Không coi số ví dụ 6000/999/6 mm trong ảnh là giá trị bắt buộc hay default đã xác minh của build hiện tại.

**Manual Nest** (trang 64-65): tạo stock trống từ nút riêng, chọn profile/thông số rồi thêm part đã chọn vào stock hiện tại. Các kết quả auto hoặc manual đều có thể chỉnh placement. Popup theo part cho phép move trước/sau, remove khỏi stock, rotate và flip. Remove placement không đồng nghĩa xóa part definition khỏi thư viện.

**Merge Parts** (trang 65-71): phục vụ yêu cầu chiều dài cuối phôi hoặc chiều dài part tối thiểu cho cơ cấu máy; có auto/manual, current/all results và undo/redo. Đây là công nghệ tùy điều kiện máy, chưa tự động trở thành yêu cầu project.

**Sort** (trang 71-72): theo Y tăng dần, theo mặt với chiều dài phân đoạn, hoặc chọn thủ công. Manual dùng Y là hướng dọc ống. Khi manual sort, hình chuyển xám, đường đã chọn chuyển xanh và kết thúc bằng right-click. Không dùng quy ước Y này để thay ngầm tọa độ x/a đã chốt cho .ltcp.

**Simulation** (trang 77): kiểm tra thứ tự/hướng trên current part/result; nếu đã chọn contours thì mô phỏng selection, nếu chưa chọn thì mô phỏng current context. Có tốc độ, progress và stop; không coi mô phỏng hình ảnh là đã xác minh động học/collision hay an toàn máy của project.

## File và ranh giới CAM/Machine

| Định dạng trong manual | Vai trò được mô tả | Trang |
| --- | --- | --- |
| STEP/STP | Nhập hình học CAD | 6, 12 |
| eedf | Xuất bản vẽ của một part; có thể mở lại bằng TubeKit | 12, 75 |
| epf riêng lẻ | Kết quả nesting hoặc kết quả chứa một part, dùng cho phía TubeHMI | 8, 74-75 |
| epf task package | Gộp nhiều kết quả, phía gia công theo dõi done/total và chuyển kết quả khi đủ số lần | 73 |

Manual mô tả các đường epf/eedf trên; không đủ để kết luận mọi build TubeKit đều không có khả năng xuất NC. Cây accessibility của build đang cài có entry NC chưa khảo sát. Không diễn giải nút đó bằng suy đoán hoặc dùng file extension để đoán nội dung binary/kinematics bên trong.

Quyết định project giữ nguyên: CAM và Machine riêng; thao tác từng bước; output chính .ltcp theo ADR-002/003; G-code chỉ preview/test nội bộ theo quyết định hiện có. Sơ đồ/phân lớp trong manual không xác nhận OEM dùng LinuxCNC, IgH hoặc gRPC.

## Hệ quả cho lần dựng UI tiếp theo

1. Dựng UI theo đối tượng/trạng thái thực: empty library, part loaded/current, contour selection, nested stock/result, active editing mode. Mỗi state quyết định action nào áp được và scope nào đang có hiệu lực.
2. Giữ sự khác nhau giữa tạo part, sửa part, gán process, xếp phôi và sắp thứ tự cắt; không cho một nút Add tự chạy toàn pipeline.
3. Lấy manual làm nền cho meaning/workflow, rồi đối chiếu ảnh app English cho đúng screen/state của build hiện tại. Chỗ manual thiếu chỉ đánh OPEN; không bắt user chụp từng popup trước khi tận dụng phần manual đã có.
4. Khi bắt đầu draft thật, giữ TK-MAIN-001 và TK-PART-001; chooser năm tiết diện đã có hai nguồn ảnh, màn dimensions sau chooser còn OPEN. Không dùng việc user mở được popup làm approval thiết kế.
5. Chưa tạo baseline, chưa thay source CAM/Qt và chưa thực thi lệnh máy trong lần đọc này.
