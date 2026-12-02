# Part correction — khảo sát khả thi sơ bộ với OCCT 7.9.0

**Steering 2026-11-19:** user ưu tiên khảo sát các nhóm TubeKit tiếp theo sau
feasibility sơ bộ. [Roadmap hiện hành](../../plans/2026-11-19-tubekit-behavior-survey-sequence.md).
Phần đề xuất PoC/F01/F02/F03 dưới đây được giữ làm lịch sử/candidate **DEFERRED**,
không còn là immediate next task. Source/API findings và giới hạn vẫn giữ nguyên.

Ngày: 2026-11-18, Asia/Bangkok.
Trạng thái: **DOCUMENTATION_REVIEWED / CANDIDATES_IDENTIFIED / RUNTIME_NOT_TESTED**.

## Mục tiêu và kết luận

User muốn kiểm tra nền tảng OpenCascade trước khi tiếp tục mở rộng khảo sát
TubeKit. Lượt này đối chiếu 13 function cards với SDK, source/API và ví dụ
chính thức để biết có đường triển khai hợp lý hay không. Chưa chọn thuật toán
cuối cùng, chưa viết producer, PoC hoặc thay đổi UI.

**Đánh giá kỹ thuật: nên tiếp tục đánh giá OCCT làm nền hình học, kết hợp logic
CAM riêng của LaserTubeCam.** API hiện có đủ thành phần cho transform,
curve/edge/wire, intersection, glyph geometry, surface evaluation và distance.
Chưa có bằng chứng runtime cho native parity. Đặc biệt, collision correction
và route qua nhiều mặt chưa thể kết luận khả thi đầy đủ chỉ từ danh sách API.

Không có bằng chứng mới xác định TubeKit dùng OCCT hay cùng thuật toán với
OCCT. Hướng này nhằm tái tạo behavior cần thiết, không tái dựng source OEM.

## Phạm vi và mức bằng chứng

- **OBSERVED_SOURCE:** đọc header trong SDK OCCT **7.9.0** đang dùng; phiên bản
  từ `Standard_Version.hxx`. Cache `windows-cam` có `USE_OCCT=ON`, trỏ đúng SDK.
- **OFFICIAL_SOURCE:** tải 12 tài liệu/source tại tag **V7_9_0** của repository
  chính thức; tất cả HTTP200. Chín header tải từ tag khớp SDK sau chuẩn hóa CRLF.
  Đã đọc tutorial MakeBottle, source text builder và các đoạn guide liên quan.
- **ENGINEERING_ASSESSMENT:** mapping API và mức khả thi bên dưới là nhận định
  từ tài liệu/source, chưa phải geometry test hoặc implementation acceptance.
- **PROPOSED / NOT_RUN:** các phép thử cuối tài liệu chưa được thiết kế chi tiết
  hoặc chạy. Không tăng trạng thái capability LaserTubeCam từ lượt đọc này.
- **OPEN:** PC-06 Ctrl reverse và PC-12 Deviation vẫn theo
  [R03](../behavior-survey/REMAINING-BRANCHES-20261118-R03.md). Không cần xóa hay
  đánh PASS các câu hỏi đó để thực hiện khảo sát thư viện sơ bộ.

NotebookLM/Tavily/Deep Research không có callable tools trong session; dùng
repository OCCT chính thức và SDK địa phương. Không cài thêm thư viện hoặc
phục hồi kết nối/credentials cũ.

Evidence: [SOURCES.json](../../../debug_output/pc-occt-feasibility-20261118/SOURCES.json)
ghim URL/tag, thời điểm, hash và 34 header snapshots;
[QA.json](../../../debug_output/pc-occt-feasibility-20261118/QA.json) kiểm integrity.

## Matrix 13 function

“Thuận lợi” nghĩa là phép toán hình học cơ bản được API hỗ trợ trực tiếp.
“Có điều kiện” nghĩa là có primitives nhưng logic chính cần xây dựng/kiểm chứng.
“Chưa xác nhận” dành cho end-to-end behavior còn thiếu mô hình hoặc solver.
Tất cả các mức đều chưa có PoC trong lượt này.

| ID | Function / behavior đầu vào | API ứng viên đã kiểm tra trong 7.9.0 | Phần LaserTubeCam cần tự quyết định/xây dựng | Đánh giá sơ bộ và phép thử phân biệt |
|---|---|---|---|---|
| PC-01 | R corner adjust; effective processing radius, giữ nominal drawing | `Geom2dGcc_Circ2d2TanRad`, `GC_MakeArcOfCircle`; `BRepFilletAPI_MakeFillet2d::AddFillet/ModifyFillet/RemoveFillet` trên planar face phù hợp [S04] | Tách processing geometry khỏi source; nhận dạng góc, chọn nghiệm tiếp tuyến/trim, radius0, giới hạn và remap đường cắt | **Có điều kiện.** Thử R5→4→2.5→0 trên processing representation; kiểm tiếp tuyến, endpoints và source không đổi. Chưa coi generic solid fillet là function tương đương |
| PC-02 | Mirror YOZ trên part bất đối xứng | `gp_Trsf::SetMirror(const gp_Ax2&)`, `BRepBuilderAPI_Transform` [S01/S10] | OEM→normalized frame; chọn plane, cập nhật hướng contour/vector, identity và process references | **Thuận lợi cho transform.** Thử tọa độ bất đối xứng, mirror hai lần và kiểm orientation. Ví dụ MakeBottle dùng axial symmetry, không chứng minh plane YOZ của TubeKit |
| PC-03 | Rotate/Re-rotate; axis, CW/CCW và góc lặp | `gp_Trsf::SetRotation(const gp_Ax1&, angleRadians)`, `BRepBuilderAPI_Transform` [S01/S10] | Chuẩn trục/dấu, đổi degree→radian, góc incremental/total, staging, eligibility và transaction | **Thuận lợi cho transform.** Thử 30→60→90 và inverse; behavior tái dùng góc của OEM vẫn cần hợp đồng rõ |
| PC-04 | Text glyphs, rotation, surface placement; Disrupt group/independent contours | `StdPrs_BRepFont`, `StdPrs_BRepTextBuilder::Perform`; topology traversal và surface mapping [S05] | Font selection/height semantics, grouping/layer/placement, mapping contour lên ống và bridge nếu là scope riêng | **Có điều kiện.** API có vector glyph BRep, không chỉ rendered text. Thử BO8/inner counters với font cố định; Disrupt là ownership/grouping logic, không mặc định tạo bridge |
| PC-05 | Hai điểm trên ống, route qua mặt/corner, Shift route khác | `BRepBuilderAPI_MakeEdge(Geom2d_Curve, Geom_Surface)`, `BRepLib::BuildCurves3d`; `BRepProj_Projection` chỉ là projection ứng viên [S02/S08/S10] | Tube surface atlas hoặc mapping theo perimeter; chọn winding/Shift, seam/face transitions, clip theo trimmed faces và giữ độ liên tục | **Có điều kiện, ưu tiên kiểm rủi ro.** Cùng hai điểm qua seam/corner phải có hai route hợp lệ. Projection không tự chọn wrap route/geodesic hoặc Shift policy |
| PC-06 | Pick chia curve thành fragment độc lập | `GeomAPI_ProjectPointOnCurve::LowerDistanceParameter`, `Geom_TrimmedCurve`, `BRepBuilderAPI_MakeEdge(curve,u1,u2)` [S02] | Pick tolerance, bounded parameter, periodic seam, fragment identity/process, per-split Undo | **Thuận lợi cho split cơ bản.** Thử line/arc/periodic edge và bảo toàn hình học. Không map Ctrl prompt sang `Reverse()` khi native semantics còn OPEN |
| PC-07 | Merge chain và Max distance; thêm connector khi gap | `BRepBuilderAPI_MakeEdge`, `BRepBuilderAPI_MakeWire::Add`, `BRepTools_WireExplorer` [S02/S03] | Endpoint pairing/metric, orientation, tạo connector rõ ràng, nhánh graph và layer/path-only rules | **Thuận lợi có logic nối riêng.** Lặp offset3/gap4 với threshold4.9/5.1. MakeWire chỉ ghép các edge connectable; không tự nối gap5mm. Không tăng vertex tolerance để giả thành connector |
| PC-08 | Tách end path của L/U/H thành các path độc lập | `TopExp_Explorer`, `BRepTools_WireExplorer`, `BRepBuilderAPI_MakeEdge/MakeWire` | Semantic profile regions; chia theo flange/web/face và xử lý rounded junction; không dùng mỗi CAD edge như một output CAM | **Có điều kiện.** Kiểm L→2/U→3/H→4, rounded Angle và hai đầu. CAD topology edge count không tự bằng số path của TubeKit |
| PC-09 | Equal/Max, OEM-Y/tolerance, C-edge, scope và process reset | `Geom2dAPI_InterCurveCurve`, trimmed curves/MakeEdge/MakeWire; `BRepAlgoAPI_Section` hoặc `BRepAlgoAPI_Splitter` khi thực sự cần cắt shape [S02/S06] | Chọn không gian tọa độ; count/remainder policy; dựng C/U boundaries/common-edge; ownership, scope, placement và process reset | **Có điều kiện.** Splitter là splitter hình học tổng quát, không phải Split long hole OEM. Thử H135/H145, threshold đã khảo sát, geometry không trùng, đúng scope. Không thay OEM-Y bằng arc length chỉ vì OCCT có hàm length |
| PC-10 | Lỗ hẹp10×0.20, threshold0.201 → centerline dài10 | `BRepAdaptor_Curve::GetType`, `GCPnts_AbscissaPoint::Length`, `BRepBuilderAPI_MakeEdge(P1,P2)` [S02] | Nhận dạng rectangular narrow loop, width/length/axis/centerline, threshold tolerance và process mapping | **Thuận lợi cho pilot giới hạn.** Phần centerline chủ yếu là analytic/domain geometry; OCCT dựng/đọc/kiểm edge. Thử ca native đã đo, rotated copy, square/no-match và source không đổi; không có API ReplaceAsLine được chứng minh trong review này |
| PC-11 | R0 selected end → bốn subpaths và grouping | `BRepAdaptor_Surface::GetType/D1`, `BRepLProp_SLProps::Normal`, trim/MakeEdge/MakeWire | Nhận dạng góc/side, entry/exit/extension, ordering, grouping và eligibility; normal không tự suy ra special toolpath | **Có điều kiện.** Thử R0 đã qualify và đối chứng R5; cần thêm contract về endpoint/extension. Native pair khác nguồn dựng nên chưa đủ quy tắc mọi R>0 |
| PC-12 | Head-dependent collision detection/correction; early swing, Current/All | `BRepExtrema_DistShapeShape::Value/InnerSolution`, `BRepAlgoAPI_Common`, `BRepClass3d_SolidClassifier`, transform và surface properties [S07] | Head/nozzle envelope, follow/allowance, pose candidate generation, lựa chọn hướng liên tục, Deviation policy và kiểm toàn quỹ đạo | **Chưa xác nhận correction end-to-end.** Có thành phần kiểm distance/intersection; không phải solver tránh va chạm. Cần head envelope và một ca collision đủ điều kiện, sau đó thử detection trước, correction sau. Khoảng cách không thay thế mọi kiểm penetration; sampling rời rạc có thể bỏ sót va chạm giữa mẫu |
| PC-13 | Thêm/xóa/kéo node của contour vector, Detect/Restore/Confirm | Surface evaluation/normal, `gp_Quaternion` cho biểu diễn rotation; primitives collision của PC-12. `GeomAPI_Interpolate` chỉ là ứng viên nếu thực sự cần nội suy vị trí [S09] | Mô hình node gắn theo contour, nội suy hướng, normalization, local support, confirm/cancel/undo và collision validation | **Có điều kiện.** Editor dữ liệu có thể làm riêng; nội suy vector/hướng cần thiết kế. Spline đi qua points và tangent constraints của `GeomAPI_Interpolate` không mặc định là trường hướng head. Thử add8→9/delete9→8 và reopen; chưa ép mọi node thành BSpline |

## Các giới hạn API cần giữ khi thiết kế

1. **Source solid / processing contours / head-vector field là các đối tượng
   khác nhau.** Nhiều command là edit cut paths hoặc metadata, không cần Boolean
   lại solid. R corner adjust không mặc định đổi nominal source solid.
2. **Planar fillet có điều kiện.** Header MakeFillet2d nêu planar face, chỉ
   straight segments/circular arcs, không BSpline; Add/Modify radius phải >0.
   Vì TubeKit nhận radius0, cần nhánh remove/rebuild phù hợp, không gọi AddFillet0.
3. **UV không mặc định là mm.** Trên cylinder, U có thể là angle; unwrap perimeter
   phải dùng đúng scale/radius. Nhiều mặt phải xử lý seam/period và trimming.
4. **Transform cần policy identity.** Transform có thể dùng Location hoặc copy
   geometry tùy determinant/copy flags. Chưa chọn policy bảo toàn source/process
   identity; không mặc định mirror có cùng orientation semantics với rotation.
5. **Không dùng tolerance kernel làm tham số nghiệp vụ.** Max distance, tolerance
   remainder và pick tolerance khác với vertex/curve tolerance và numerical epsilon.
6. **Explorer không là semantic parser.** WireExplorer có thể không đi hết malformed/
   branching wire; phải kiểm coverage. L/U/H segmentation cần profile logic riêng.
7. **Normals không là tool-vector solver.** Phải xét orientation của face, singularity,
   head geometry và continuity; sampling/distance test không đủ chứng minh safe motion.
8. **Application behavior còn riêng.** Layer/process/grouping/scope/source↔nest,
   atomic commit, Undo/Redo và Save/Open cần model/transaction của LaserTubeCam.

## Những gì source LaserTubeCam hiện đã có

Các nhận xét này là đọc source/cache, không phải lượt build hoặc app verification.

- OCCT7.9.0 đã tích hợp C++20; geometry module link các toolkit nền tảng hiện có.
  API mới cần kiểm toolkit link/deploy riêng, ví dụ text/projection/splitter.
  Việc có header không chứng minh target hiện link được mọi API.
- `OcctSourceCurves.cpp` đã duyệt ordered wire, sample edge với bound và lấy
  source edge identity. Có thể tái sử dụng sau khi review tolerance/identity.
- `Contour2D` có cả points và sourceCurves; cần chọn representation chính xác
  theo command, tránh vô tình biến analytic edge thành polyline kém chính xác.
- `OcctCurveOperations.cpp` hiện chứa nhiều phép toán polyline/analytic tự viết.
  Tên class có chữ Occt không chứng minh implementation đang gọi kernel.
- `OcctSurfaceMapper.cpp` đang có mapping analytic cho round/rect, seam/perimeter.
  Đây là candidate tái sử dụng; chưa chứng minh phù hợp mọi profile hoặc normal
  tại rounded corners. Cần round-trip và face/normal tests trước PC-05/12.
- `OcctPartBuilder.cpp` tạo hollow rectangular tube bằng box difference, còn
  TODO cho cornerRadius>0. Không dùng profile metadata R5 làm bằng chứng shape
  thật có R5. Dùng imported fixture đã kiểm hình học hoặc xây fixture đúng riêng.
- UI intent/transaction boundary hiện có không tự sinh geometry producer. Trạng
  thái Qt-G07/missing producers và target NOT_REVIEWED giữ nguyên.

## Đề xuất tiếp theo và tiêu chí quyết định

Tạm ưu tiên feasibility thay vì thêm permutations native ít phân biệt. Mỗi
function chỉ quay lại TubeKit khi mapping cần một câu trả lời cụ thể. Hai câu
hỏi PC-06/12 vẫn giữ OPEN; không cần lặp Ctrl hoặc các ca Deviation đã âm tính.

**Bước gần nhất đề xuất:** viết contract và thiết kế PoC offline PC-10, theo
pilot đã có trong [DECISIONS](../DECISIONS.md). User chưa duyệt một design/code
mới trong lượt khảo sát này. PoC không gắn UI trước khi có review tương ứng.

Để đánh giá cả rủi ro rộng hơn, ngoài pilot đơn giản nên có hai probe riêng
PC-05 và PC-12; đây là thứ tự đề xuất, không phải các job đã chạy:

| Probe đề xuất | Câu hỏi | Đầu vào / bằng chứng đạt |
|---|---|---|
| F01 — PC-10 | Nhận dạng/dựng centerline có thể khớp behavior đã đo không? | Fixture10×0.20/threshold0.201 trong frame đã chuẩn hóa; chiều dài10, midpoint giữa hai cạnh dài, negative/rotated controls; output có identity và source không đổi trong tolerance của contract |
| F02 — PC-05 | Surface representation có đủ để dựng hai wrap routes không? | Round và rounded rectangle với geometry đã xác minh; cùng pair points, hai winding choices, endpoints trên mặt và continuous qua seam/face; compare native route khi có cùng fixture |
| F03 — PC-12 detection trước correction | Có mô hình head và cách phát hiện collision đáng tin cậy không? | Head/envelope dimensions và clearance định nghĩa rõ, positive/negative/near-contact controls; so reference distances/intersections, kiểm lỗi sampling. Nếu không có head thật thì ghi synthetic-only, chưa chứng minh parity |

GO ở mức này chỉ là **đáng đầu tư thiết kế/probe OCCT**. Chỉ sau compile/link
và numerical checks trên fixture cụ thể mới có thể gọi một phép toán khả thi
runtime. Chỉ sau đối chiếu native mới có thể đánh giá behavior tương ứng.
Không coi F01 thành công là bằng chứng PC-12 hoặc toàn vùng khả thi đầy đủ.

## Nguồn chính thức đã kiểm tra

- [S01 — gp_Trsf, mirror/rotation, V7_9_0](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/gp/gp_Trsf.hxx)
- [S02 — BRepBuilderAPI_MakeEdge, V7_9_0](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/BRepBuilderAPI/BRepBuilderAPI_MakeEdge.hxx)
- [S03 — MakeWire, connection/tolerance constraints](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/BRepBuilderAPI/BRepBuilderAPI_MakeWire.hxx)
- [S04 — planar fillet API và giới hạn](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/BRepFilletAPI/BRepFilletAPI_MakeFillet2d.hxx)
- [S05 — StdPrs_BRepTextBuilder](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/StdPrs/StdPrs_BRepTextBuilder.hxx)
- [S06 — generic Splitter](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/BRepAlgoAPI/BRepAlgoAPI_Splitter.hxx)
- [S07 — DistShapeShape](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/BRepExtrema/BRepExtrema_DistShapeShape.hxx)
- [S08 — conical/cylindrical Projection](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/BRepProj/BRepProj_Projection.hxx)
- [S09 — Interpolate, vị trí/tangent constraints](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/src/GeomAPI/GeomAPI_Interpolate.hxx)
- [S10 — official MakeBottle tutorial](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/samples/qt/Tutorial/src/MakeBottle.cxx): edge/wire, symmetry và 2D curves-on-cylinder + BuildCurves3d; đã đọc source, chưa chạy sample.
- [S11 — Modeling Algorithms guide V7_9_0](https://github.com/Open-Cascade-SAS/OCCT/blob/V7_9_0/dox/user_guides/modeling_algos/modeling_algos.md): các phần ProjectPointOnCurve, Edge/Wire, Planar Fillet và Transformation. Một số ví dụ guide có typo cũ; chữ ký trong header/source cùng phiên bản là authority cho code sau này.

Các API phụ trong matrix được kiểm trên 34 installed header snapshots trong
SOURCES.json; không tuyên bố đã chạy hoặc đọc toàn bộ implementation của 34 API.
Behavior TubeKit lấy từ [matrix/card hiện hành](../behavior-survey/FUNCTION-MATRIX.md),
không có lượt TubeKit/manual/app/test mới trong khảo sát OCCT này.
