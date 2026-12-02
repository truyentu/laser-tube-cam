# Checkpoint — Part correction / OCCT feasibility sơ bộ

**Cursor superseded2026-11-19:** xem
[survey-first checkpoint](CHECKPOINT-TUBEKIT-SURVEY-FIRST-20261119.md).
User muốn tiếp tục khảo sát các nhóm TubeKit, nên proposed PC-10 PoC next step
ở cuối checkpoint này hiện DEFERRED. Findings OCCT và native gaps vẫn giữ nguyên.

Ngày2026-11-18, Asia/Bangkok. Phase: **PRELIMINARY_ENGINEERING_RESEARCH**.

User steering: kiểm tra sơ bộ OpenCascade, tìm API/hàm có thể tái hiện các
behavior đã khảo sát, dùng tính khả thi để quyết định khảo sát TubeKit tiếp.
Đây là scope mới cho library research; không phải approval cho implementation.

## Đã làm

- [Research/matrix13 function](../part-correction/research/OCCT-PRELIMINARY-FEASIBILITY-20261118.md).
- Xác nhận SDK7.9.0 và `windows-cam USE_OCCT=ON` từ header/cache/source.
- 34 installed header snapshots;12 nguồn chính thức tagV7_9_0 tải HTTP200;
  chín header khớp installed sau chuẩn hóa CRLF. Đã đọc MakeBottle, text builder,
  các đoạn Modeling Algorithms guide và signatures/comments API liên quan.
- [Sources/hash](../../debug_output/pc-occt-feasibility-20261118/SOURCES.json) /
  [integrity QA](../../debug_output/pc-occt-feasibility-20261118/QA.json).
- Nhận định: OCCT là nền hợp lý cho geometry; phải ghép với domain logic.
  Mirror/Rotate và primitive curve edits thuận lợi; wrapping có điều kiện;
  Auto correction end-to-end chưa xác nhận. Header existence không phải runtime.
- Đọc source thấy rectangular `OcctPartBuilder` vẫn TODO cornerRadius>0;
  mapper/curve operations có phần analytic tự viết. Không suy từ tên class hoặc
  profile metadata ra kernel use/geometry/capability đã kiểm chứng.

## Những gì giữ nguyên

Native survey **BASELINE_RECORDED / PARTIAL_GATED**,13/13 cards/14 commands.
[R03](../part-correction/behavior-survey/REMAINING-BRANCHES-20261118-R03.md):
PC-06 Ctrl reverse SEMANTICS_UNRESOLVED; PC-12 Deviation FIXTURE_GATED.
Prior [native checkpoint](CHECKPOINT-PC-R01-E1-HELD-CTRL-20261118.md) giữ nguyên.

Không source production/helper/tests/UI/SDK/CMake change; không compile/link,
PoC, test, GUI input/capture/launch/close, Save/Export hoặc hardware run mới.
Qt-G07/missing producers/PC target NOT_REVIEWED không đổi. Không sửa approved/
prepared bytes hoặc registry. NotebookLM/Tavily/Deep Research tools không có;
official OCCT repository được fetch trực tiếp, không install/config change.

## App/process boundary

Chưa quan sát lại app bằng ảnh trong lượt research. Last native scene vẫn là
final16523:30:04.256+07 từ prior checkpoint, không phải ảnh hiện hành mới.
Không dùng lại HWND/coordinates/snapshot để input. Next older Undo vẫn cấm.
Hai user apps TubeKit22932 và LaserTubeCam R51 PID22856 được giữ, không có GUI
process do lượt này tạo. Inventory read-only được lưu trong SOURCES.json.

## Bước tiếp theo đề xuất

1. Đọc report, sources/QA và current capability; không mở rộng native permutations
   chỉ để đóng mọi OPEN trước khi đánh giá thư viện.
2. Viết/review contract và design PoC offline **PC-10** trên fixture đã đo;
   compile/link, numerical checks và source immutability là bước riêng chưa chạy.
3. Kế đó xét probe PC-05 surface routing và PC-12 detection/head-envelope để
   đánh giá các rủi ro khác; thành công PC-10 không chứng minh toàn vùng khả thi.
4. Chỉ quay lại TubeKit cho câu hỏi cụ thể mà thiết kế cần. Ctrl và Deviation
   chưa giải được không được thay bằng suy đoán `Reverse()` hoặc collision solver.

Đây là báo cáo sơ bộ và đề xuất bước sau; user chưa duyệt design/code PoC cụ thể.
Không tuyên bố TubeKit dùng OCCT, OCCT-only là tối ưu mọi function, native parity
hoặc CAM/hardware acceptance.
