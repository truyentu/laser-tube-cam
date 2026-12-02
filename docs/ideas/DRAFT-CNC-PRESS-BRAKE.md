# Bản thảo dự án controller máy chấn CNC servo điện

- Phiên bản: Draft v0.3.
- Ngày cập nhật: 08/11/2026, múi giờ Asia/Saigon.
- Giai đoạn: nghiên cứu, thu thập yêu cầu và xác định hướng phát triển.
- Mục đích: lưu bối cảnh đã trao đổi để bổ sung dần và làm đầu vào cho Codex trong project thực tế.
- Tài liệu này là bản thảo ban đầu, chưa phải đặc tả kỹ thuật hoàn chỉnh hoặc kế hoạch triển khai đã duyệt.
- Thư mục project đã xác định: E:\DEV_CONTEXT_PROJECTs\pressbrake.
- Thư mục hồ sơ chính: E:\DEV_CONTEXT_PROJECTs\pressbrake\docs.

## 1. Mục tiêu

Phát triển phần mềm CNC/HMI và logic điều khiển cho máy chấn CNC servo điện hoàn toàn, dùng servo truyền động vít me. Dự kiến sử dụng bộ điều khiển chuyển động Leadshine.

Giai đoạn đầu ưu tiên nghiên cứu và tái hiện sát UI, luồng thao tác và chức năng được mô tả trong manual tham chiếu. Codex sẽ được dùng để hỗ trợ phát triển project khi hướng triển khai được bổ sung đầy đủ.

## 2. Những điểm đã chốt trong trao đổi

| Hạng mục | Nội dung đã xác nhận |
| --- | --- |
| Loại máy | Máy chấn servo điện hoàn toàn, không có hệ thủy lực |
| Cơ cấu tạo chuyển động đầu chấn | Servo truyền động vít me |
| Dòng máy dưới 6 tấn | Một servo truyền động một vít me ở giữa, trục đầu chấn Y |
| Dòng máy 6-12 tấn | Hai servo truyền động hai vít me độc lập ở hai bên, trục Y1-Y2 |
| Controller dự kiến | Leadshine SMC606S, theo tên model người dùng cung cấp; cần xác minh mã đầy đủ và phiên bản |
| Công cụ phát triển dự kiến | Codex hỗ trợ coding project |
| Mẫu UI chính cho giai đoạn đầu | Cybelec CybTouch 15PS Win / VisiTouch, theo manual V1.6 tháng 01/2024 đã thu thập |
| Nguồn đối chiếu chức năng | Delem, trước mắt là manual DA-66T V3.3, phiên bản tài liệu V0716 |

Các khoảng tải trọng trên là phân loại sản phẩm dự kiến của người dùng, không phải kết luận chung về cách chọn cơ cấu hoặc số servo cho mọi máy chấn.

SMC606S hiện là lựa chọn dự kiến. Chưa có xác nhận rằng model cụ thể này đáp ứng đầy đủ yêu cầu máy, đặc biệt đối với cấu hình hai servo Y1-Y2.

## 3. Hướng tham khảo UI đã thống nhất

### 3.1. Mẫu chính: CybTouch 15PS Win

Người dùng muốn giai đoạn đầu bám sát tối đa UI của hãng tham chiếu, với cách diễn đạt ban đầu là “inspire 100% UI”. Mẫu chính được chọn là CybTouch 15PS Win theo bộ manual V1.6 đã thu thập.

Phạm vi tham khảo gồm bố cục màn hình, màu sắc, tổ chức nút, menu, hộp thoại, bàn phím nhập liệu, trạng thái hiển thị và luồng điều hướng được tài liệu thể hiện.

Lý do chọn bộ tài liệu này:

- Có sơ đồ Screen Map liên kết các màn hình bằng mũi tên.
- Có screenshot kèm chú thích vùng thao tác và ý nghĩa thành phần.
- Có mô tả điều hướng, trạng thái, lập trình chấn, dao cối và hiệu chỉnh.
- Thuận tiện chuyển thành catalogue màn hình và yêu cầu hành vi để Codex sử dụng.

Mục tiêu bám sát UI chưa đồng nghĩa đã có tiêu chí nghiệm thu về kích thước pixel, font, bộ icon hoặc toàn bộ trạng thái tương tác. Các tiêu chí này cần được xác định sau khi kiểm kê tài liệu và chọn màn hình phần cứng thực tế.

### 3.2. Nguồn bổ sung: Delem

Dùng manual Delem để đối chiếu độ đầy đủ của chức năng và làm rõ quy tắc nghiệp vụ khi cần: ý nghĩa tham số, điều kiện sử dụng, quản lý chương trình, dao cối, thứ tự chấn và hiệu chỉnh.

Giữ một ngôn ngữ UI thống nhất theo mẫu CybTouch đã chọn. Bổ sung yêu cầu từ Delem cần được ghi nhận rõ về nguồn và quyết định áp dụng.

Các tên CybTouch, VisiTouch, Delem và DA-66T trong tài liệu này là nguồn tham khảo; chưa quyết định tên thương mại hoặc nhận diện của sản phẩm sẽ phát triển.

## 4. Bộ PDF dùng làm reference

Hai PDF dưới đây là bộ reference đã chọn cho đợt nghiên cứu đầu tiên. Lưu chúng trong docs/references/manuals và giữ nguyên nội dung file gốc.

| Mã | Tài liệu và phiên bản | File trong thư mục docs | Vai trò | Nguồn trực tuyến |
| --- | --- | --- | --- | --- |
| R01 | VisiTouch Series / CybTouch 15PS Win User Manual, V1.6, January 2024 | [cybtouch-v16.pdf](references/manuals/cybtouch-v16.pdf) | Mẫu UI chính: bố cục, màu, nút, menu, hộp thoại, bàn phím, trạng thái và luồng thao tác được mô tả | [Trang tải chính thức Cybelec](https://cybelec.ch/download/usermanual_visitouch_cybtouch-15win_v1-6_en-2) |
| R02 | Delem DA-66T Reference Manual, Operation of Version 3.3, manual V0716 | [delem-da66t-v33.pdf](references/manuals/delem-da66t-v33.pdf) | Đối chiếu chức năng: ý nghĩa tham số, điều kiện sử dụng, quản lý chương trình, dao cối, thứ tự chấn, hiệu chỉnh | [PDF do hãng máy OEM LZK đăng](https://www.lzkcnc.com/wp-content/uploads/2022/11/DA-66T-V3.3-English1.pdf) |

Thứ tự sử dụng: đọc R01 trước để xác lập ngôn ngữ UI và hành vi nguồn; dùng R02 bổ sung bảng yêu cầu khi cần. Giữ cố định đời controller và phiên bản manual làm mẫu.

Thông tin nhận diện hai file đã thu thập:

| Mã | Kích thước file | Số trang vật lý của PDF | SHA-256 |
| --- | --- | --- | --- |
| R01 | 6.223.211 byte | 96 | AC02C5BCF1E370F368A8852103F0DA98CB2A8D6EBF16EB10484680DD5879E5D4 |
| R02 | 9.568.328 byte | 268 | C55E1C0341B6F1D7BA7C1422FCE84586A67087C0BAB4EAACADD683ECA1DE51E3 |

R01 có 96 trang vật lý trong bản PDF đã thu thập, trong khi các nhãn trang được kiểm tra dùng mẫu số /97. Giữ nguyên nguồn và kiểm tra từng trang khi lập chỉ mục; không mặc định nhãn in trùng thứ tự trang PDF.

Ngày đăng trên website có thể khác ngày hoặc phiên bản in trong manual. Khi triển khai, nhận diện phiên bản theo chính nội dung PDF và lưu nguyên bản để đối chiếu.

Bản thảo và hai PDF được lưu cùng thư mục docs theo cấu trúc bên dưới. Nếu chuyển project sang máy khác, mang theo cả thư mục này hoặc cập nhật lại liên kết.

    E:\DEV_CONTEXT_PROJECTs\pressbrake\docs\
      DRAFT-CNC-PRESS-BRAKE.md
      references\manuals\
        cybtouch-v16.pdf
        delem-da66t-v33.pdf

Tài liệu motion cần bổ sung sau: manual phần cứng, môi trường lập trình/SDK/API và ví dụ chính thức của đúng phiên bản SMC606S, cùng manual servo drive, motor và cảm biến được chọn. Những tài liệu này chưa thuộc bộ PDF đã xác minh ở trên. R01 và R02 không thay thế tài liệu tích hợp phần cứng.

Các vị trí khởi đầu trong manual CybTouch, theo số trang in trên tài liệu:

- Trang 11-12: Screen Map.
- Trang 13: General Navigation.
- Trang 14: Status Page.
- Trang 30: Bend Numerical Page.
- Trang 39 trở đi: Tools Management.
- Trang 47 trở đi: Creating a Part Program / Graphical 2D.
- Trang 52 trở đi: Bend Sequencing.
- Trang 63 trở đi: Bending Corrections.

Số trang in và thứ tự trang trong trình đọc PDF có thể lệch nhau. Khi lập catalogue, lưu cả hai cách đánh số và kiểm tra tiêu đề trang thực tế.

Đã trích văn bản theo trang của hai PDF và rà soát các phần về nhập liệu, vật liệu, dao cối, hiệu chỉnh, cấu hình cùng các hình tiêu biểu. Chưa hoàn tất kiểm kê toàn bộ màn hình hoặc đặc tả toàn bộ chức năng. Xem thêm [hướng dẫn người dùng bổ sung dữ liệu](USER-CONTRIBUTION-GUIDE.md).

## 5. Định hướng phần mềm đề xuất, chưa chốt thiết kế

Đề xuất dùng chung một phần mềm cho hai cấu hình máy. Cấu hình máy quyết định hiển thị trục Y hoặc Y1-Y2 và các chức năng hiệu chỉnh, giám sát tương ứng.

| Phần việc đề xuất | Trách nhiệm dự kiến |
| --- | --- |
| HMI và quản lý dữ liệu | Màn hình, thao tác, sản phẩm, chương trình, dao cối, vật liệu và lịch sử |
| Tính toán công nghệ chấn | Chuyển yêu cầu sản phẩm thành tham số chấn và hiệu chỉnh, theo mô hình sẽ nghiên cứu |
| Logic chu trình và motion | Thực thi chu trình, phối hợp trục, kiểm tra điều kiện và giám sát lỗi theo khả năng thực tế của controller |
| Servo drive và phản hồi | Điều khiển motor, cung cấp trạng thái và phản hồi theo model drive cụ thể |
| Hệ thống an toàn máy | Thiết kế chức năng an toàn phù hợp cơ cấu và đánh giá rủi ro, độc lập với hoạt động của HMI |

Chưa chốt hệ điều hành, ngôn ngữ, UI framework, cấu trúc tiến trình, giao thức HMI-controller hoặc vị trí thực thi từng thuật toán. Bảng trên chỉ là cách phân chia trách nhiệm để tiếp tục thảo luận.

## 6. Các nhóm chức năng cần khảo sát

Đây là danh sách ứng viên để đọc manual và xác định phạm vi; chưa phải cam kết triển khai toàn bộ.

| Nhóm | Nội dung cần khảo sát |
| --- | --- |
| Điều hướng và nhập liệu | Màn hình chính, menu theo ngữ cảnh, bàn phím, đơn vị, thông báo và trạng thái nút |
| Sản phẩm và chương trình | Tạo, mở, lưu, sao chép, tìm kiếm, quản lý các bước chấn |
| Dao cối và vật liệu | Thư viện, dữ liệu hình học, thuộc tính vật liệu, chọn bộ dao cho bước chấn |
| Lập trình dạng số | Góc, kích thước, vị trí trục và các tham số của từng bước |
| Hiệu chỉnh | Bù góc, bù vị trí trục, phạm vi lưu và áp dụng hiệu chỉnh |
| Vận hành | Manual, Auto, các trạng thái chu trình và điều kiện chuyển trạng thái |
| Chẩn đoán | Vị trí trục, I/O, lỗi, nhật ký và các thông tin phục vụ kiểm tra |
| Cấu hình máy | Một trục Y hoặc hai trục Y1-Y2; cấu hình các trục phụ nếu có |
| Đồ họa và tính năng mở rộng | Vẽ tiết diện 2D, thứ tự chấn, mô phỏng, kiểm tra va chạm, nhập dữ liệu CAD |

Ưu tiên dựng UI với dữ liệu mô phỏng trước khi tích hợp motion là đề xuất cho giai đoạn đầu. Phạm vi bản đầu, thứ tự ưu tiên và tiêu chí nghiệm thu cần được chốt riêng.

## 7. Quy trình dùng PDF có hình UI để Codex tham khảo

Trong dự án này, “học/inspire” là quá trình đọc nguồn, mở xem hình, phân tích và lưu đặc tả tham chiếu. Quy trình này không triển khai huấn luyện lại model. Hồ sơ trong project là đầu vào để Codex đọc lại ở các phiên làm việc sau.

Người dùng không cần screenshot thủ công từng hình. Codex thực hiện các bước dưới đây khi được giao phân tích bộ reference và môi trường có công cụ phù hợp.

### 7.1. Kiểm tra và cố định nguồn

1. Đọc bản thảo này, kiểm tra R01/R02 tồn tại và đúng phiên bản; đối chiếu checksum khi cần xác nhận bản gốc.
2. Ghi nhận số trang vật lý, nhãn trang in và tiêu đề trang. Số trang PDF dùng trong catalogue phải là thứ tự 1-based để người đọc dễ tìm; nếu công cụ nhận chỉ số 0-based, ghi rõ phép quy đổi trong thao tác đó.
3. Đọc mục lục và các trang Screen Map của R01 trước; lập danh sách màn hình và chức năng cần kiểm kê.

### 7.2. Tạo dữ liệu chữ và hình

1. Trích chữ theo từng trang để tìm kiếm và liên kết mô tả với screenshot.
2. Render PDF thành PNG bằng công cụ có sẵn, ví dụ Poppler/pdftoppm hoặc PyMuPDF. Có thể dùng khoảng 150 DPI để kiểm kê; render riêng các trang cần đọc chi tiết ở khoảng 250-300 DPI nếu hữu ích.
3. Tạo contact sheet, tức bảng ảnh thu nhỏ nhiều trang, để tìm các trang có UI và các trạng thái khác nhau.
4. Nếu screenshot có ảnh nhúng riêng, có thể trích ảnh gốc để giữ chất lượng. Nếu UI gồm nhiều phần hoặc nội dung vector, render vùng trang để giữ đầy đủ thành phần.
5. Cắt riêng vùng màn hình, menu hoặc hộp thoại cần tham khảo. Lưu trang nguồn và tọa độ vùng cắt với hệ tọa độ đã ghi rõ để có thể tái tạo ảnh.

Các mức DPI chỉ là thiết lập xử lý ảnh tham khảo, không phải thông số phần cứng đã chốt. Render lớn hơn không tạo thêm chi tiết mà ảnh gốc không có. Không dùng ảnh do AI vẽ lại làm bằng chứng cho thiết kế của hãng.

### 7.3. Codex phải mở xem hình thực tế

- Sau khi tạo PNG hoặc trích ảnh, mở ảnh bằng công cụ xem ảnh của phiên Codex, ví dụ view_image nếu có.
- Đọc song song phần mô tả và các chú thích của trang nguồn. Đọc text/OCR hoặc chỉ tạo file PNG chưa đủ để phân tích hình thức UI.
- Dùng contact sheet để tìm trang; dùng ảnh trang/vùng UI đủ rõ để phân tích chi tiết.
- Kiểm kê toàn bộ trang của R01, kể cả các trang không có screenshot. Những đoạn mô tả trên trang kế tiếp có thể xác định hành vi của hình ở trang trước.
- Làm theo từng nhóm màn hình liên quan và lưu kết quả sau mỗi nhóm. Không cần nạp toàn bộ hình vào một lần trao đổi.
- Ghi rõ những trang và ảnh đã mở xem. Nếu công cụ render hoặc xem ảnh không hoạt động, báo đúng phần chưa xem được; chưa đánh dấu hoàn tất kiểm kê.

### 7.4. Lập catalogue UI và bảng chức năng

Mỗi màn hình/trạng thái cần có mã riêng, ví dụ CT-MAIN-001, cùng các thông tin:

| Nhóm thông tin | Nội dung cần lưu |
| --- | --- |
| Nguồn | R01/R02, model, phiên bản manual, trang PDF 1-based, nhãn trang in, tiêu đề mục |
| Bằng chứng hình | Đường dẫn PNG nguồn và vùng cắt; kích thước ảnh, thiết lập render và tọa độ cắt nếu áp dụng |
| Hình thức | Bố cục, vùng nội dung, màu, kiểu chữ quan sát được, icon, nút và thành phần dùng chung |
| Trạng thái | Mặc định, được chọn, đang mở menu, hộp thoại, bàn phím, đang chạy, bị khóa hoặc lỗi nếu nguồn thể hiện |
| Dữ liệu | Tên trường, ý nghĩa, đơn vị, giá trị mặc định, phạm vi hợp lệ khi có căn cứ |
| Tương tác | Thao tác chạm/giữ/nhập, điều kiện, kết quả, tác động dữ liệu và màn hình tiếp theo |
| Áp dụng | Chung cho hai cấu hình, riêng Y, riêng Y1-Y2 hoặc phụ thuộc phần cứng/tùy chọn |
| Mức bằng chứng | Quan sát trong hình; mô tả bằng chữ trong manual; suy luận; hoặc chưa rõ |
| Khoảng trống | Hình thiếu/mờ, hành vi chưa mô tả, dữ liệu mâu thuẫn hoặc cần người dùng quyết định |

Trong bảng chức năng, mỗi hàng phải nối được: chức năng -> màn hình/thao tác -> đầu vào/đơn vị -> điều kiện -> kết quả -> nguồn -> cách áp dụng cho máy dự kiến -> điểm cần xác minh với SMC/drive.

Không tự điền một giới hạn, đơn vị hoặc quy tắc nghiệp vụ chỉ vì hình mẫu có con số minh họa. Nếu có khác biệt giữa R01 và R02, ghi cả hai và đề xuất lựa chọn để rà soát, thay vì gộp thành một hành vi không có nguồn.

### 7.5. Hồ sơ sẽ tạo khi bắt đầu phân tích UI

Cấu trúc đề xuất dưới đây là đầu ra của công việc phân tích tương lai; các mục chưa được tạo không được xem là đã hoàn tất:

    docs/ui-reference/
      INDEX.md                 Danh sách nguồn, phạm vi và tiến độ kiểm kê
      SCREEN_CATALOG.md        Màn hình, trạng thái và bằng chứng tham chiếu
      NAVIGATION.md            Các liên kết và điều kiện chuyển màn hình
      FUNCTION_MATRIX.csv      Bảng chức năng và yêu cầu
      OPEN_QUESTIONS.md        Khoảng trống và quyết định còn mở
      assets/pages/R01/        Ảnh trang nguồn cần lưu làm tham chiếu
      assets/crops/            Vùng UI đã cắt và đặt tên theo mã màn hình

Script, log và ảnh thử tạm thời có thể đặt ở work/ui-reference. Các ảnh được catalogue tham chiếu cần được giữ cùng hồ sơ để phiên Codex sau có thể mở lại.

### 7.6. Dùng bộ reference khi coding và kiểm tra

1. Chọn nhóm màn hình trong phạm vi đã thống nhất, đọc mục catalogue tương ứng và mở lại ảnh nguồn trước khi dựng.
2. Dùng dữ liệu mô phỏng và các trạng thái đã được đặc tả cho prototype UI. Tách việc kiểm tra giao diện khỏi việc điều khiển máy thật.
3. Xác định viewport dùng để dựng và so sánh. Ghi riêng độ phân giải screenshot nguồn với độ phân giải màn hình sản phẩm, vì hai thông số này chưa chắc giống nhau.
4. Chụp màn hình prototype cho cùng màn hình/trạng thái, mở xem cả ảnh mẫu lẫn ảnh ứng dụng; so sánh bố cục, tỷ lệ, màu, chữ, icon và các trạng thái tương tác.
5. Kiểm tra các bước điều hướng và kết quả nhập liệu theo bảng chức năng, ngoài việc so sánh hình thức.
6. Lưu các sai khác còn lại và giới hạn của bằng chứng. Chỉ tuyên bố đã bám sát những phần thực sự được đối chiếu.

Các tín hiệu và nút trong manual của máy nguồn không mặc nhiên là I/O hoặc chức năng của máy servo điện sẽ phát triển. Những nội dung liên quan bơm, van, thủy lực hoặc tùy chọn mà máy dự kiến chưa có cần được lập mapping và quyết định riêng. Logic thực tế cho cấu hình Y và Y1-Y2 cũng phải được xác minh theo thiết kế phần cứng.

### 7.7. Yêu cầu mẫu để giao Codex phân tích bộ nguồn

> Đọc docs/DRAFT-CNC-PRESS-BRAKE.md. Dùng docs/references/manuals/cybtouch-v16.pdf (R01) làm mẫu UI chính và delem-da66t-v33.pdf (R02) làm nguồn đối chiếu chức năng. Trước hết thực hiện quy trình mục 7: kiểm tra phiên bản, đọc mục lục/Screen Map, trích chữ, render hoặc trích hình, mở xem thực tế các ảnh liên quan và kiểm kê R01 theo từng nhóm màn hình. Lưu catalogue, điều hướng, bảng chức năng, ảnh bằng chứng và câu hỏi còn mở vào docs/ui-reference. Phân biệt nội dung quan sát được, mô tả trong manual và suy luận. Ở bước này, đầu ra cần là hồ sơ tham chiếu và đề xuất phạm vi UI; chưa thực hiện kết nối hoặc vận hành phần cứng.

Đoạn yêu cầu mẫu này chưa được thực thi toàn bộ trong phiên chuẩn bị bản thảo. Hiện đã có hai PDF nguồn, các hình mẫu đã xem ở bước lựa chọn và tài liệu hướng dẫn; catalogue hoàn chỉnh và bộ prototype chưa được tạo.

### 7.8. Phần người dùng bổ sung

Codex cần tự trích thông tin đọc được từ nguồn trước khi hỏi lại. Người dùng chủ yếu bổ sung quyết định sản phẩm, quy ước và dữ liệu máy thật, quy trình thao tác, catalog dụng cụ/vật liệu, sản phẩm mẫu và bằng chứng đo kiểm. Các dữ liệu chưa biết phải được giữ ở trạng thái chưa xác định.

[USER-CONTRIBUTION-GUIDE.md](USER-CONTRIBUTION-GUIDE.md) có ví dụ gắn với trang PDF, các nhóm thông tin cần bổ sung và mẫu mô tả để người dùng điền dần. Tài liệu này chưa thay đổi các quyết định đã chốt trong mục 2-3.

## 8. Những điểm còn cần xác minh

### 8.1. Controller và phần cứng

- Mã đầy đủ của SMC606S, phiên bản phần cứng, firmware và bộ tài liệu đi kèm.
- Tài liệu công khai đã tìm được nhắc đến SMC606-BAS và SMC606 phiên bản IEC. Chưa xác nhận chúng tương ứng với model người dùng gọi là SMC606S; không tự thay thế tên model hoặc giả định tính năng giống nhau.
- Môi trường lập trình, SDK/API, thư viện và khả năng giao tiếp HMI của đúng phiên bản.
- Model servo motor/drive, kiểu kết nối, chế độ điều khiển và dữ liệu phản hồi có thể sử dụng.
- Với cấu hình Y1-Y2: phương án đồng bộ, hiệu chỉnh hai phía, giám sát sai lệch và phản ứng khi một phía lỗi; cần kiểm chứng bằng phản hồi thực tế và thử nghiệm có kiểm soát.
- Phản hồi vị trí lấy từ encoder motor hay có thêm thước tuyến tính trên đầu chấn.
- Cách xác định, đo hoặc ước lượng lực chấn và giới hạn tải.
- Phương án giữ đầu chấn, xử lý dừng và mất nguồn phù hợp cơ cấu thực tế.

### 8.2. Cấu hình sản phẩm và phần mềm

- Chiều dài chấn, hành trình, bước vít me, truyền động, độ chính xác và năng suất mục tiêu.
- Số lượng và cách bố trí các trục cữ sau hoặc cơ cấu phụ.
- Kích thước, độ phân giải, hướng màn hình và thiết bị nhập liệu thực tế. Mẫu UI CybTouch 15PS Win chưa phải quyết định chọn màn hình phần cứng 15 inch.
- Ngôn ngữ giao diện, đơn vị sử dụng và cách quản lý dữ liệu.
- Danh sách màn hình/chức năng bắt buộc cho bản đầu; phạm vi 2D, mô phỏng, tự động tính thứ tự chấn và nhập CAD.
- Tiêu chí đánh giá mức độ bám sát UI và tính đúng của từng hành vi.
- Đã xác định thư mục project là E:\DEV_CONTEXT_PROJECTs\pressbrake và hồ sơ nằm trong docs; còn cần xác định repository, nền tảng phần mềm và cách quản lý phiên bản. Chưa xác định notebook NotebookLM của dự án trong phiên trao đổi này.

## 9. Hướng tiến hành để thảo luận tiếp

1. Hoàn thiện bộ nguồn: xác định đúng model Leadshine, thu thập manual/SDK và giữ cố định phiên bản manual UI.
2. Kiểm kê UI CybTouch: tạo catalogue màn hình, ảnh tham chiếu, thành phần và luồng điều hướng.
3. Phân tích chức năng: lập bảng yêu cầu, bổ sung từ Delem khi cần và đánh dấu các khoảng trống.
4. Chốt phạm vi bản đầu và nền tảng phần mềm theo cấu hình máy thực tế.
5. Dựng prototype UI với dữ liệu mô phỏng, kiểm tra cả hình thức lẫn hành vi đã xác định.
6. Nghiên cứu, mô phỏng và kiểm chứng phần motion riêng trước các bước thử nghiệm trên phần cứng có kiểm soát.

Đây là thứ tự đề xuất, chưa phải kế hoạch triển khai chi tiết hoặc yêu cầu chạy máy thật.

## 10. Hướng dẫn cho Codex khi tiếp nhận project sau này

- Đọc tài liệu này và các cập nhật mới hơn trước khi yêu cầu người dùng nhắc lại bối cảnh.
- Giữ nguyên các quyết định trong mục 2-3, trừ khi người dùng thay đổi.
- Phân biệt quyết định đã chốt, lựa chọn dự kiến, đề xuất và điểm chưa xác minh.
- Đọc PDF gốc bằng cả văn bản và hình ảnh; mở xem những hình được dùng làm căn cứ cho UI.
- Ghi nguồn cho màn hình, hành vi và quy tắc nghiệp vụ. Khi chưa có bằng chứng, ghi nhận khoảng trống thay vì tự xem suy luận là yêu cầu.
- Xác minh đúng tài liệu và phiên bản trước khi sử dụng SDK/API hoặc viết phần liên quan phần cứng.
- Từ manual UI chỉ suy ra yêu cầu quan sát được; các thuật toán servo, đồng bộ và chức năng an toàn cần thiết kế và kiểm chứng riêng.
- Chỉ thực hiện công việc nằm trong yêu cầu hiện tại của người dùng. Việc đọc bản thảo này chưa phải yêu cầu tự triển khai toàn bộ project hoặc vận hành máy thật.

## 11. Lịch sử bản thảo

| Phiên bản | Ngày | Nội dung |
| --- | --- | --- |
| v0.1 | 08/11/2026 | Tổng hợp trao đổi ban đầu: cơ cấu máy, hai cấu hình tải trọng/trục, controller dự kiến, lựa chọn mẫu UI, tài liệu tham khảo và các điểm còn mở |
| v0.2 | 08/11/2026 | Xác định thư mục docs của project; vai trò R01/R02, vị trí và nhận diện hai PDF; quy trình đọc hình, lập catalogue, dùng reference khi coding và kiểm tra UI |
| v0.3 | 08/11/2026 | Rà soát các phần dữ liệu của hai manual; thêm hướng dẫn đóng góp dữ liệu của người dùng, mẫu mô tả và liên kết tài liệu bổ sung |
