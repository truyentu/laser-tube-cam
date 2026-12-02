# Nguồn tham chiếu TubeKit / TubeHMI cho Inspire

Khảo sát ngày 2026-11-09, Asia/Bangkok. Phạm vi: đánh giá tài liệu sẵn có, nguồn hãng và giá trị của việc chạy ứng dụng tham chiếu. Chưa tải/cài bộ ứng dụng hoặc thử khả năng chạy offline/license/controller.

## Tài liệu local đã kiểm tra

| File | Số trang PDF vật lý | Vai trò |
| --- | ---: | --- |
| [TubeKit.pdf](raytools/TubeKit.pdf) | 77 | CAM: UI, tạo/import part, công nghệ, nesting, sorting, export và simulation |
| [XC4000T2.0.pdf](raytools/XC4000T2.0.pdf) | 105 | Hướng dẫn sử dụng hệ cắt ống, UI ứng dụng vận hành 3DCutAhead2.0 |
| [XC4000T2.0-zh-ts.pdf](raytools/XC4000T2.0-zh-ts.pdf) | 131 | Commissioning/configuration, điều kiện phần cứng và các nhóm tham số |

Các file TXT trong cùng thư mục là bản trích nội dung; không coi là nguồn độc lập bổ sung.

Đã render và thực sự mở TubeKit physical PDF5/printed5 cùng XC4000T2 physical PDF9/printed5. Ảnh và provenance nằm trong debug_output/raytools-reference-survey/. Quan sát TubeKit có toolbar phía trên, parts bên trái, viewport 3D ở giữa, công cụ layer bên phải và kết quả/log bên dưới. Trang XC4000T2 cho thấy UI vận hành khác với toolbar, viewport, bảng điều khiển phía phải và log. Chỉ hai trang này được xem ảnh trong đợt khảo sát; không tuyên bố đã kiểm tra trực quan toàn bộ các manual.

## Nguồn chính thức đã mở

- [Trang bộ cài hãng](https://www.empower.cn/download-2/): liệt kê XC4000T TubeKit V2.0.0.53437 và XC4000T V2.4.3.53448, cùng một số bản lịch sử. Đây là tên build trên trang tại thời điểm kiểm tra; chưa xác minh bộ cài, license hay khả năng chạy không có phần cứng.
- [Trang manual hệ cắt ống](https://www.empower.cn/AT-guanqie/): có manual nesting, operating 2.0 và commissioning 2.0. Tên TubeHMI có thể không xuất hiện trong tên tải về; cần đối chiếu XC4000T, 3DCutAhead2.0 và version thực tế khi khảo sát.
- [TubeKit PDF hiện được liên kết](https://file.empower.cn/ebook/TubeKit.pdf): web PDF parser báo 82 trang vật lý, khác bản local 77 trang.
- [XC4000T2 operating PDF hiện được liên kết](https://file.empower.cn/ebook/XC4000T2.0-zh.pdf): web PDF parser báo 107 trang vật lý; trang revision có V2.0-2026-6-8 / V2.0-50468. Bản local có 105 trang. Không suy manual này khớp hoàn toàn với build phần mềm 53448.
- [TubeKit PDF trên đường dẫn upload 2025](https://www.empower.cn/uploads/upload/20250522/TubeKit%E7%AE%A1%E6%9D%90%E5%A5%97%E6%96%99%E8%BD%AF%E4%BB%B6%E7%94%A8%E6%88%B7%E6%89%8B%E5%86%8C.pdf): parser báo 65 trang. Điều này cho thấy tồn tại nhiều bộ tài liệu; số trang không tự xác định phiên bản hoặc mức độ đầy đủ.

Các PDF remote được mở qua web để kiểm tra metadata/text; chưa tải về project, chưa đối chiếu hash với bản local và chưa xem ảnh remote. Không dùng nguồn mirror để khẳng định tính năng. NotebookLM không có tool khả dụng trong phiên này; đã dùng nguồn hãng trực tiếp.

## Giá trị của ứng dụng chạy trực tiếp

Đề xuất dùng app + manual + file mẫu theo cùng version. Nếu ứng dụng mở và thao tác offline được, có thể ghi nhận menu đầy đủ, popup/tooltip, trạng thái selection/unavailable, input validation, Apply/OK/Cancel, Undo/Redo, lưu/mở lại và trình tự workflow. Screenshot/video của từng state cung cấp bằng chứng mà manual tĩnh thường không thể bao quát. File mẫu giúp lặp lại cùng kịch bản và kiểm tra tác động dữ liệu quan sát được.

Mọi kết quả quan sát phụ thuộc version, license và profile. Không khẳng định TubeHMI mở đầy đủ UI khi thiếu controller/dongle. Dùng demo/offline với dữ liệu thử, không kết nối máy thật trong khảo sát UI. Không suy thuật toán, realtime runtime hoặc safety behavior chỉ từ UI/config/DLL; các suy luận OEM cũ trong research-tubeHMI-architecture.md đã có đính chính ngày 2026-11-08.

Helper capture hiện có trong Inspire dành cho HTML/Chrome. Chụp và điều khiển ứng dụng Windows cần công cụ desktop phù hợp; phải kiểm tra thực tế sau khi app mở được, không hứa khả năng này chỉ từ việc đã cài skill.

## Thứ tự thực hiện đề xuất

1. Ưu tiên TubeKit vì phạm vi project hiện tại là CAM; ghi build/About, ngôn ngữ, license mode, viewport/DPI và manual revision của reference được chọn.
2. Kiểm tra chạy offline và khả năng chụp/điều khiển desktop. Tạo file mẫu đơn giản, khảo sát Import/Create part → craft → nesting → sorting → export → save/reopen.
3. Lập catalogue screen/state/action và bảng thiếu bằng chứng. Bổ sung manual đúng build, bundled Help, release notes, sample projects và video đào tạo hãng theo từng khoảng trống.
4. Khảo sát TubeHMI riêng cho màn vận hành/điều kiện trạng thái cần thiết; giữ ranh giới CAM/Machine của project.
5. Dùng Inspire dựng HTML từng nhóm màn, ghi nguồn app/manual riêng, trình user review rồi freeze phạm vi được duyệt. Tài liệu hiện có đủ để bắt đầu inventory/draft, chưa đủ để coi toàn bộ chức năng hay semantics đã xác minh.

Paper về thuật toán sẽ hữu ích khi triển khai geometry, nesting, toolpath hoặc kinematics. Đối với việc lấy cảm hứng UI/workflow lúc này, manual đúng phiên bản và khảo sát app có ưu tiên cao hơn.
