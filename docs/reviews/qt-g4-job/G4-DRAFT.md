# G4 — Contract đề xuất cho đường CAM và cam-job

Status: **PROPOSED / CHƯA DUYỆT**. Ngày: 2026-11-14.
Đây là engineering contract để review, không phải kết quả engine hay native TubeKit.
User đã yêu cầu lập plan G4; chưa có quyết định G4 thay thế fence của R43.

Liên quan: [Plan27](../../plans/qt-cam/27-g4-job-production.md),
[preflight](PREFLIGHT.md), [G0 đã duyệt](../../decisions/2026-11-13-qt-r5-g0-persistence.md),
[ADR-002/003](../../DECISIONS.md), [integration spec](../../spec-qt-cam-workflow-integration.md).

## 1. Kết quả cần đạt và lựa chọn kiến trúc

G4 tạo `.ltcp` **machine-neutral cam-job** có đường CAM thật, normal và primitive
arc có nghĩa xác định, đúng source/contour/layer/order/placement/repeats. Nó là đầu
vào cho consumer CAM/Machine về sau; không phải G-code hoặc chương trình chạy máy.
Không thay `cam-project`, không tự chạy toàn pipeline khi edit/Open/Export.

| Cách làm | Hệ quả | Đề xuất |
| --- | --- | --- |
| Typed CAM model riêng, producer từ nguồn thật, consumer tham chiếu headless | Giữ được primitive/provenance; tách CAM khỏi machine/postprocessor; cần thêm tests hình học | Chọn |
| Thêm vài field vào CLPoint và dùng full PipelineRunner | Vẫn mất analytic arc; mapper đang bị bỏ qua; pipeline đi tới Kinematics/PostProcess; live document có thể bị worker sửa | Không chọn |
| Ghi sampled preview/DTO hiện tại thành job | Nhanh nhưng không chứng minh normal/arc/offset, không đủ G4 | Chỉ giữ experimental fixture/review cũ |

Typed model mới nằm cạnh legacy CLPoint. Không xóa legacy hoặc refactor cả engine.
`io` chỉ phụ thuộc `core`; không phụ thuộc Qt, OCCT, Machine hay PostProcessor.

## 2. Frame, curve space và units — quyết định cần duyệt

- Part-local frame thuận tay phải: +X dọc ống; Round góc 0 ở +Y, tăng về +Z.
  Frame nguồn phải được chuẩn hóa đúng một lần trước sinh path.
- Canonical curve space là developed chart **(x,s), đơn vị mm/mm**. `s` là chiều
  dài có hướng quanh chu vi, được giữ unwrapped qua seam và nhiều vòng.
  Không dựng circle/arc trong mặt phẳng trộn mm với degree.
- `aDeg = 360*s/perimeterMm` là tọa độ chart tương đương dùng khi evaluate x/a.
  Với Rectangle, `aDeg` không phải góc quay vật lý của trục máy. G4 bổ sung chart
  này cho G0; không âm thầm đổi nghĩa x/a hoặc format project.
- Round: `theta = s/R + seamDeg*pi/180`;
  `position=(x,R*cos(theta),R*sin(theta))`, `normal=(0,cos(theta),sin(theta))`.
- Sharp Rectangle: width W theo Z, height H theo Y, chu vi P=2(W+H), seam0 ở
  `(Y=-H/2,Z=-W/2)`. Với `u = positive_mod(s,P)`, bốn khoảng chart là:

| Khoảng u | Y | Z | Outward normal / face |
| --- | --- | --- | --- |
| [0,W] | -H/2 | -W/2+u | (0,-1,0), Bottom |
| [W,W+H] | -H/2+(u-W) | W/2 | (0,0,1), Right |
| [W+H,2W+H] | H/2 | W/2-(u-W-H) | (0,1,0), Top |
| [2W+H,P] | H/2-(u-2W-H) | -W/2 | (0,0,-1), Left |

Tại cạnh sắc, split segment theo face; cùng vị trí có hai one-sided normals.
Không lấy trung bình, không chọn face bằng `abs(Y)>=abs(Z)`. Square là W=H.
Nonzero rectangular seam và rounded profile giữ UNSUPPORTED trong G4 này.

Units cố định: length/chart/arc radius/offset **mm**; angle/sweep **deg**;
feed **mm/min**; power **W**; pierce **ms**. Power lấy đúng optional `powerW` từ
assigned layer; không lấy giá trị legacy “W or %”, không đoán %→W, không điền
missing=0. G4 không thêm estimated machining time nếu chưa có producer timing.

## 3. Normal, line/arc và độ chính xác

**Normal** là outward unit normal của mặt ngoài stock tại điểm path trên profile
hoặc phần kéo dài của profile. Nó không phải bevel/head/tool axis, cut-edge normal
hay lệnh định hướng máy. Normal endpoint được ghi tường minh; interior được
evaluate bằng profile/chart law đã khai báo, không nội suy tuyến tính endpoint.
Normal zero/NaN/sai hướng hoặc không khớp face/law bị reject.

Segment là tagged union `line-chart` hoặc `arc-chart`. Mỗi endpoint giữ x/s và
normal local; Rectangle giữ face. Arc giữ center(x,s), radius>0, signed sweep
trong (-360,360] độ, khác0; + là CCW theo chart x/s. Full circle canonical +360;
muốn CW full circle dùng hai arc -180. Endpoint/radius/sweep phải nhất quán;
không suy sweep bằng shortest-angle khi qua seam hoặc major arc. Mọi segment giữ
ContourRef, role và process intent. Lead arc là arc thật, không ghi tag arc cho line.

Chart arc quấn lên Round nói chung **không phải circular arc trong XYZ**. Consumer
phải evaluate law này. Không quảng cáo nó là XYZ G2/G3 hoặc giảm thành line ngầm.

- DXF LINE/ARC/CIRCLE và analytic leads phải giữ primitive trước bước flattening.
  Transform/scale/rotation/tiling phải biến đổi cả center/radius/sweep/provenance.
- STEP/parametric intersection không analytic trong chart có thể xuất line samples
  **chỉ khi** producer có bounded approximation từ curve thật, metadata nguồn và
  max deviation. Không fit lại samples rồi gọi là arc/lossless.
- `lossless round-trip` nghĩa codec giữ nguyên segment kind, fields, face và
  unwrapped sweep/coordinates ở precision double; không đồng nghĩa STEP→path exact.
- Dùng central tolerances: `tol::roundTrip=.001 mm`, `tol::chordCut=.01 mm`,
  `tol::chordEngrave=.05 mm`, `tol::maxSegment=2 mm`, `tol::parallel=1e-6`.
  Normal: `abs(norm-1)<=1e-6` và `1-dot(n,expected)<=tol::parallel`.
  Sampling consumer phải kiểm cả chord error trong XYZ và max segment length.
  Không tăng tolerance hoặc chỉ test samples với chính interpolator của producer.

## 4. Ma trận bắt buộc và phần từ chối

Các dòng REQUIRED là điều kiện đóng **G4 trong supported scope**. Một dòng thiếu
chỉ được báo PARTIAL, không tự đổi nó thành optional để đóng milestone.

| Producer / intent | Disposition trong G4 |
| --- | --- |
| Straight Round/Circle, sharp Square/Rectangle | REQUIRED raw contour paths và face-aware normals |
| Parametric through-hole đã được G3 hỗ trợ | REQUIRED từ actual geometry; inner/outer contour identity không lẫn |
| Embedded hollow Round STEP / accepted import options | REQUIRED portable actual edges, bounded sampling, không reread original path |
| DXF Round/Square/Rectangle, supported wrap transforms và axial tiling | REQUIRED qualified LINE/ARC/CIRCLE; giữ source primitive/layer/identity qua Open |
| Closed Cut contour; open/closed Engrave contour | REQUIRED; contour enable và assigned layer được tôn trọng |
| Không có Craft intent | REQUIRED raw path; không tự dùng kerf/lead mặc định của ProcessParams |
| Start Angle / Priority, avoidCorner/avoidVertex | REQUIRED cho closed nondegenerate contour; tie-break deterministic; không đổi contour identity |
| Lead None/Straight/Arc, section/hole placement options | REQUIRED cho simple supported closed contours; tangent/angle/length/radius theo công thức và fixture chốt ở T06 |
| Compensation Inward/Outward/Automatic | REQUIRED cho simple closed contours có offset hợp lệ; distance0 là no-op; Automatic dùng outer/hole semantics đã xác minh |
| Microjoint Count/Interval, range filter và moveStart | REQUIRED trên closed Cut sau compensation; gap có chiều dài thật và beam-off role |
| Unsupported recipes của G3 | REJECT: Ellipse/Stadium, angled ends, rounded parametric corners, marking-hole solids, nonzero rectangular seam, arbitrary/Rectangle STEP recognition |
| Offset self-intersection/collapse, degenerate/ambiguous contours; Craft closed-only đặt lên open Engrave; lead không có vị trí hợp lệ | REJECT có code + ContourRef; không bỏ Craft hoặc tự đổi type |
| Advanced Draw/arrays, bevel, collision optimization, Y/Face Sort, timing/simulation | Ngoài scope; không thêm UI hoặc ghi producer giả |

Thứ tự xử lý: source→qualified raw curves→compensation→start selection→microjoint
partition/start adjustment→lead construction→process roles. Mọi lựa chọn Craft
đang có intent phải hoặc được thực thi đúng hoặc bị từ chối rõ. Chưa đủ bằng chứng
về nghĩa angle/priority/section/hole thì đối chiếu B03 SPEC/manual/app thật trước
T06; engineering tie-break/formula được ghi trong `CRAFT-CONTRACT.md` để review.
Không tự nhận giống TubeKit bằng unit tests.

## 5. Revision, workers và cache

- Request là value-only snapshot, giữ immutable source geometry/curves, profile,
  ContourRef, captured geometry/Craft/layer revisions, `DocumentToken`, operationId
  và producer signature. Không queue `TubeDocument*` hoặc shapeHandle của live UI.
- Worker chỉ sinh candidate hoặc typed error. GUI thread commit khi generation,
  revisions, operationId và requested source vẫn match. Late/failure/cancel giữ
  cache hợp lệ cũ; cache cũ không được dùng nếu stamp đã stale.
- Raw/crafted path caches là derived runtime state, không vào `cam-project`.
  Geometry/Craft/layer edits invalidate đúng dependency; camera/checkbox không
  đổi geometry. Demand/order/placement/repeat/result changes invalidate job
  assembly token; không ép rebuild raw source path khi không cần.
- Giữ explicit commands của approved workflow. Apply Craft chuẩn bị raw path
  cần thiết rồi build candidate từ **toàn bộ** intent đề xuất; commit intent/cache
  một lần khi thành công. No-op không tăng revision; failure/Cancel không commit.
  Export được compile derived paths từ committed intent trong detached snapshot
  nếu cache thiếu; đây là tính toán nội bộ của Export, không gọi command Apply
  Craft/legacy Generate/Nest/Sort/Kinematics/PostProcess hoặc đổi authoring.
- Persisted fresh result sau Open thiếu derived paths không tự thành stale.
  Export rebuild paths nội bộ rồi kiểm stamp/capability, hoặc báo lỗi cụ thể nếu
  producer không hỗ trợ. Không thêm nút Prepare hoặc bước Generate bắt buộc.

## 6. Job identity và consumer transform

Job giữ projectId, source profile/chart/normal law, qualified contours, assigned
layers/optional suggestions, source/Craft/input stamps, engine/producer signature,
selected result IDs, stock metadata, repeats, placements và qualified order.
Chỉ source/layer/path thật sự được selected results tham chiếu mới được đưa vào.
Source provenance chỉ giữ read-only profile/Craft/contour/stamps/source kind và
digest nguồn imported; không mang full editable CamPart/source recipe/embedded
assets hay absolute-path authority vào job. Job được inspect, không Open để thay
editable project đang hoạt động.

Path luôn part-local, chưa bake placement. Mỗi order entry trỏ duy nhất
`(resultId, placementId, ContourRef)`; phải là permutation của enabled placed
contours, không duplicate/dangling/cross-part reference. Stale/empty/missing path/
unsupported combination bị reject toàn job, không silent partial export.

Consumer tham chiếu headless:

1. Lấy part-local segment theo qualified identity, evaluate curve→position/normal.
2. Áp axial `offsetMm` một lần. Round rotation là `R_X(rotationDeg)` một lần cho
   position và normal, giữ unwrapped winding; Rectangle chỉ nhận symmetry rotation
   (Rectangle 0/180, Square bội90) trong slice này; góc khác reject, không stretch.
3. Mỗi stock repeat là một **stock instance riêng**, không nối offset của các
   thanh. Giữ result order, rồi repeatIndex, rồi qualified contour order.
4. Validate complete path envelope nằm trong stock length/reserved tail theo đúng
   disposition lead; không coi length-only Nest là chứng minh collision/fit.

Oracle bắt buộc: local x=10, offset302 ⇒ x=312, không614; Round normal +Y quay90
⇒ +Z; hai repeat vẫn x=312 trên hai stock instances. Hai parts cùng localId không
được lấy path của nhau. Consumer này chứng minh exchange semantics, chưa chứng
minh downstream Machine app hỗ trợ schema mới.

## 7. Envelope và strict codec

Giữ `formatVersion:"2.0"`, `kind:"cam-job"`; thêm `jobSchema:"1.0"` và required
capabilities tại root. Capability IDs đề xuất:

```json
[
  "cam-job/chart-path-v1",
  "cam-job/surface-normal-v1",
  "cam-job/arc-chart-v1",
  "cam-job/placement-once-v1"
]
```

Reader cũ R43 reject nonempty required capabilities nên không hiểu nhầm job mới.
`cam-project`2.0, embedded assets và savedRevision semantics giữ nguyên.
Existing experimental flat `LtcpJob` không được đổi `experimental=false` để vượt
gate. Codec mới nhận typed `CamJob`; IO envelope giữ extensions riêng; API và tests
riêng. Generic decode dispatch theo kind+jobSchema; variant có `CamJobDocument`
riêng, không downgrade về flat points.

Strict validation: duplicate JSON keys/IDs; exact types/enums/units; missing normal;
zero/nonfinite normal; radius/sweep/endpoint inconsistency; unknown required
capability; wrong face; bad identity/stamp/order; stale or empty job; unsupported
producer/process/frame; overflow và counts đều reject trước expose DTO.
Optional extensions giữ nguyên semantics; không chứa unknown required behavior.

Giữ limits đã duyệt: encoded128MiB, decoded budget32MiB, parts4096,
placements100000, path budget1000000, depth64, nodes1000000. Path budget tính
`max(total nodes,total segments,total evaluated samples)`; thêm checked
repeat×placement×segment expansion không vượt1000000 cho consumer. SAX preflight
đếm đúng collections mới trước DOM; không chỉ kiểm array tên `points`.

Export dùng `IAtomicFileStore`/QSaveFile hiện có, direct fallback OFF. Encode và
validate xong mới begin atomic write; short write/commit failure giữ file cũ.
Export không gọi `commitSave`, không clear dirty, không đổi project Save path.
Cancel destination/overwrite không tạo file hoặc đổi selection/checks/results.
Không dùng cùng destination với editable project đang mở; báo chọn tên khác.

## 8. Qt UI/workflow và nghiệm thu

Baseline là exact B06/B07/B03/Settings packages trong registry, không phải R43
screenshots hay HTML mới chưa duyệt. R43 là implementation starting point.
Giữ shell, groups, panels, scope selector, filename, staged preview, Cancel/Close.
Delta đề xuất: preview hợp lệ có action **Export .ltcp…** mở destination chooser,
receipt success/error; notice ghi machine-neutral, không nói “No file written”
sau success. Done chỉ đóng review. Không thêm Prepare toolbar hay workflow tự động.
Map exact controls/states trong `UI-DELTA.md` trước sửa `src/ui/`.

Nếu selected approved target chỉ có summary/no-write và không bao hàm action ghi
file mới này, cần review delta UI đó trước binding. Không dùng engineering G4
approval để tự thay approved UI bytes. Route File/ribbon/context tới cùng export
flow; legacy G-code không còn là primary CAM Export.

Đóng G4 cần tất cả: contract/required matrix được duyệt; meaningful geometry/
Craft/normal/arc tests; actual consumer offset-once; strict codec + atomic failure;
Qt Apply/Current/Checked/All/Cancel/stale/errors trên exact binary cuối; actual
và exact approved images cùng fixture/context; baseline integrity; inventory và
cleanup. Context mismatch ghi riêng, không PASS toàn màn. Fonts/equivalent icons
ACCEPTED_COSMETIC; thiếu control/clipping/sai state/workflow phải sửa.

## 9. Decision boundary

Đề nghị duyệt G4 technical contract sections2–7 và required support matrix;
UI delta section8 cần đối chiếu exact approved states theo T02/T11. Approval không
chứng minh producer, visual parity, consumer Machine compatibility hoặc hardware
acceptance. Khi chưa có approval, chỉ T01/read-only contract preparation được làm;
`RequiredCapabilityMissing` vẫn nguyên. Quyết định mới được ghi ở
`docs/decisions/2026-11-14-qt-g4-job.md` **chỉ sau khi có lời duyệt thật**.
