# Qt/CAM workflow integration — engineering design

2026-11-10. **DESIGN_PROPOSED / IMPLEMENTATION_NOT_STARTED**. User yêu cầu lập kế hoạch data model, explicit stages, dirty/stale và Save/Open `.ltcp`. B01–B07 target UI đã duyệt theo [registry](APPROVALS.md); thiết kế kỹ thuật và hợp đồng đĩa dưới đây là đề xuất để review, không ghi thêm design approval vào registry. Không cần intake TubeKit mới cho bước planning này.

## 1. Quyết định đã có và phần mới

**Sequencing update 2026-11-10:** [Roadmap delivery](ROADMAP-tubekit-cam-delivery.md) theo trình tự user đã đồng ý đặt [Settings/Layers source + UI review](plan-tubekit-settings-layers-v1.md) trước code phụ thuộc. Layer catalogue trong persisted model dưới đây là proposal; contour assignment/default/metadata-versus-process revision sẽ được bổ sung qua R1 handoff. B07 active layer vẫn view-only. Technical G0 bên dưới chưa được câu đồng ý về roadmap tự động đóng.

ADR-002/003 trong [DECISIONS](DECISIONS.md) chọn nlohmann/json, core-level `src/io/`, output sau Ordering/trước Kinematics, G-code chỉ preview/test nội bộ và thao tác stage do user chủ động. Các đoạn cũ trong LTCP draft đề xuất QJsonDocument/auto-first bị quyết định này supersede. Không suy luận kiến trúc OEM từ các ADR lịch sử.

| Nguồn đã duyệt | Hợp đồng phải giữ |
| --- | --- |
| B07 Main/Circle F01…F14 | Append/Cancel, staging/validation, context/checks/selection độc lập, demand0..9999, view-only settings |
| B02 I01…I05/P21…P25 | Import/options/recognition boundary, profile recipes; không coi approved schematic là engine đã hỗ trợ đủ hình học |
| B03 C01…C10 | Per-contour Craft intent, selected/all + cutoff/hole filters, Apply/Cancel; geometry acceptance riêng |
| B04 N01…N06 + B07 W02 | Demand khác placements×repeats, stock/gap/tail/remnant, atomic Nest, retain eligible locked, reject locked over-demand/stale Craft |
| B05 S01…S05 + B07 W01 | Stable geometry IDs khác ordinal, staged manual order, result simulation selected/all, Stop giữ progress |
| B06 E01…E05 + B07 W04/W05 | Save/Discard/Cancel, independent current/checked/all, stale/empty/name guards; B07 snapshot giữ Craft/revisions/order |

B06/B07 chỉ duyệt tab-only `.review.json` và export summary. Save/Open đĩa, versioning, asset packaging, codec/atomic persistence là **phần mở rộng kỹ thuật mới**, không diễn giải lại frozen SPEC thành đã duyệt file format.

## 2. Ba phương án và lựa chọn đề xuất

1. **Một envelope `.ltcp`, hai `kind`**: `cam-project` cho authoring/Save/Open, `cam-job` cho ordered machine-neutral exchange. Reuse IDs/units/codecs; Machine reader từ chối project. **Chọn cho plan này**, đáp ứng yêu cầu lưu/đọc `.ltcp` mà phân biệt rõ hai mục đích.
2. Project extension riêng + `.ltcp` job: boundary dễ nhận qua filename, nhưng cần thay UX/file naming user vừa yêu cầu. Không chọn trong plan.
3. Một payload vừa project vừa job, tất cả optional: ít API nhưng khó phân biệt thiếu source hay thiếu paths, dễ mở nhầm bản export làm authoring. Không chọn.

Đề xuất `formatVersion: "2.0"`; bản1.0 hiện là draft chưa có reader/writer/file thực tế được xác nhận. Không claim backward compatibility. Reader trả `UnsupportedVersion` cho1.x; migration chỉ thêm sau khi có fixture thật và quy tắc đầy đủ. Chốt envelope này khi duyệt plan trước tasks I/O; không tự sửa ADR-002/003 hay spec LTCP cũ.

## 3. Ownership và module boundary

```mermaid
flowchart LR
  UI[Qt widgets / dialogs] --> DC[DocumentController: command + commit]
  DC --> P[CamProject: persisted authoring state]
  DC --> V[WorkspaceState: transient context / checks / playback]
  DC --> R[RuntimeCaches: per-part TubeDocument worksets]
  DC --> W[Worker: immutable request / value result]
  W --> E[Existing geometry / CAM stages]
  DC --> C[Core LTCP codec / validation]
  C --> A[Injected atomic file store]
  A --> F[Project or job .ltcp]
```

`core` không phụ thuộc Qt/JSON/OCCT. `io` phụ thuộc core+nlohmann; không geometry/ui/Qt. Qt persistence adapter dùng QSaveFile và implement interface do io định nghĩa. `pipeline` tiếp tục chứa engine adapters; Machine preview giữ code riêng, không chạy từ Import/Nest/Export. Không rewrite toàn bộ UI hoặc thêm framework.

### Persisted model

| Record | Fields/ownership bắt buộc |
| --- | --- |
| CamProject | project ID, info, parts, stock results, last Nest config, layer intent, monotonic ID allocators; chỉ nguồn của document content |
| PartDefinition | stable PartId, name, complete profile/end/source recipe, demand, contour inventory/topology epoch, per-contour Craft intent, geometry/Craft revisions |
| SourceDefinition | Parametric recipe hoặc imported STEP/DXF asset ID+hash+options; source bytes nằm trong asset table; original path chỉ provenance |
| ProfileDefinition | Circle/Square/Rectangle/Ellipse/Stadium recipe theo B02/B07; không ép Ellipse/Stadium thành Round/Rect khi engine thiếu capability |
| ContourRef | PartId + topology epoch + local contour ID; không dùng row index hay displayed ordinal làm identity |
| StockResult | ResultId, profile key, stock length, gap, reserved tail, repeats, lock, placements, captured part stamps, default/committed order, validity reason |
| Placement | PlacementId, PartId, local axial offset mm, rotation deg; không nhân demand thành stock repeats |
| ResultContourRef | PlacementId + ContourRef; order là permutation các reference đang có, không di chuyển geometry |
| PartArtifacts / ResultArtifacts | Input stamp + engine signature + CAM paths/order caches nếu có; không serialize shapeHandle/QObject/G-code machine coordinates |

Giữ `TubeDocument` hiện có làm **workset một part của engine**, không biến nó thành library bằng cách thêm các vector cạnh profile cũ. `DocumentController::doc()` là compatibility view read-only của active workset trong giai đoạn chuyển đổi. Thay mọi UI `docMutable()` write bằng commands; các test pipeline cũ vẫn chạy qua workset/legacy preview adapter.

`WorkspaceState`: current Part/Result, library checks, result checks, current-context contour selection, active view layer, camera/overlays, staged dialogs/manual order và playback. Các checks/selection/playback không dirty và không lưu. B07 current context được lưu như optional `resumeContext`, restore nếu ID còn hợp lệ; khi scope không chứa ID đó, fallback rõ ràng. Camera/overlays được coi session preference; không gán process layer qua thao tác view-only.

Topology rebuild thay inventory: tăng topology epoch; invalidate refs/Craft bindings/order cũ. Không rebind một số feature mới vào Craft cũ chỉ vì int ID trùng; unresolved intent phải hiện trạng thái cần review. Demand/Craft edit không thay topology epoch. Reorder rows giữ ID. Rebuild unlocked results tạo ResultId/PlacementId mới; locked retained giữ ID.

## 4. Dirty, stale và transaction

`contentRevision` tăng sau committed content change; `savedRevision` chỉ cập nhật sau atomic **project Save** thành công. `isDirty = contentRevision != savedRevision`. New empty tạo clean document mới; Open valid tạo saved marker mới sau replace. Generate/Prepare/Craft/Nest/Sort/Export không tự coi project đã lưu. Không dùng PipelineState::firstDirtyStage để suy unsaved state.

`InputStamp`: geometryRevision, craftRevision, topologyEpoch, preparation/engine signature; result thêm demandRevision + Nest config revision + placement/order revision khi thích hợp. Theo B07, append/demand edit conservatively stale Nest; Craft edit stale các result có part đó. Lưu reason riêng: DemandChanged, CraftChanged, GeometryChanged, PlacementChanged, EngineMismatch, MissingSource. Save không xóa stale.

| Action | Content dirty | Derived effect |
| --- | --- | --- |
| Import/Create Confirm | Có, append một part | Invalidate affected/required caches và B07 Nest scope; không chạy future stage |
| Craft Apply | Có nếu dữ liệu thực đổi | Bump Craft revision, stale affected Nest/order/export; demand giữ nguyên |
| Demand edit | Có nếu giá trị đổi | Stale results theo B07; không tự Nest |
| Nest Confirm / manual placement / repeats | Có | Atomic result replacement/edit; default natural order mới; preview cũ invalid |
| Sort Finish | Có nếu order đổi | Replace order only; reset playback/preview, giữ geometry/placement IDs |
| View/current/checks/selection/seek/play | Không | Chỉ WorkspaceState; selection/context reset playback đúng B05 |
| Cancel/validation fail/worker error | Không commit | Existing project, results, order và saved marker giữ nguyên |
| Project Save success | Reset marker cho revision đã ghi | Không làm stale trở thành fresh |
| Job Export / internal preview | Không reset dirty | Snapshot/read-only output, không implicit process |

Mỗi command validate input và preconditions → compute candidate riêng → validate candidate invariants → commit một lần trên GUI thread. Worker request mang `projectGeneration` (runtime-only, đổi mỗi New/Open), request ID và captured content revision; completion mismatch bị discard. Không chuyền mutable live `TubeDocument*` sang worker. Chặn editing/New/Open trong busy operation ở UI, vẫn kiểm tra stamp ở controller.

## 5. Explicit command boundaries

Các command public: Import/Create Confirm, ApplyCraft(tool,scope,params), AutoNest(config,partScope), AddManualStock, EditPlacement, Sort(strategy/manualFinish), Simulate, SaveProject, OpenProject, ExportJob, PreviewGcode. Mỗi command chỉ chạy operation đã chọn và các tính toán nội bộ cần thiết, không chain sang command sau.

Input confirmation được phép phân tích profile/topology để hiện part; internal `PreparePart` chỉ Recognition/Unwrap/raw path compilation khi operation yêu cầu, không auto-apply Craft defaults, Sort, Nest, Kinematics hoặc PostProcess. Không thêm nút “Prepare” mới vào approved UI chỉ để khớp enum engine; controller đặt ranh giới backend và test bằng fake stage executor. Raw paths và crafted paths là caches khác nhau để Apply lần2 không double-compensate.

Retain `PipelineStage` tám giá trị để tránh phá serialized assumptions/tests cũ; thêm `CamOperation`/bounded executor ở module pipeline. Worker chỉ emit progress cho operation thật; stage failure không đặt valid=true. Giữ legacy `PipelineRunner::rebuildFrom` cho internal preview/tests trong thời gian chuyển đổi, không expose nó từ primary CAM actions.

Nest1D đầu tiên chỉ same-profile, zero-rotation, no common-line/merge. `usedSpan=sum(length)+(n-1)*gap`, tail không tính utilization, `remnant=stock-usedSpan` bao gồm reserved tail. Placement phải fit vùng stock-tail. Locked assigned pieces = placements×repeats; nếu vượt demand hoặc captured Craft/geometry stale thì reject trước replace. Confirm thay **tất cả unlocked results**, kể cả manual/outside checked scope, đúng B04. Không biến lock thành blanket edit lock: B04 cho manual edit locked row; edit làm đổi revision và invalidate downstream. Unknown geometric collision/rotation không được báo solved.

Sort manual commit permutation; auto Y/Face cần adapter outcome rõ, không lấy natural fixture order làm geometric optimizer. Default traversal tạo bởi Nest là natural committed order, không phải ngầm chạy Sort optimization; explicit Sort là tùy chọn. Result simulation đọc machine-neutral ordered samples, không bắt buộc Kinematics; G-code/kinematics preview là command riêng. Stop/progress và selected/all theo B05/B07, không claim collision/time acceptance.

## 6. LTCP envelope và Save/Open

```json
{
  "formatVersion": "2.0",
  "kind": "cam-project",
  "units": {"length":"mm","angle":"deg","feedrate":"mm/min","power":"W","pierceTime":"ms","estimatedTime":"s"},
  "generator": {"name":"laser_asking-cam","version":"0.1.0","engineSignature":"declared-by-build"},
  "project": {"id":"project-1","name":"Tube job","notes":""},
  "parts": [],
  "assets": [],
  "results": [],
  "layers": [],
  "resumeContext": null
}
```

Đây là valid **empty project** fixture, không phải valid job. Codec dùng `kind` discriminator; enum/required fields kiểm tra trước dùng dữ liệu. JSON numbers phải finite; ID là string để giữ exact identity, không dựa double53-bit. Unknown major version/kind/required capability là error có JSON path. Optional extension fields được giữ trong extension map của DTO, không ép vào core JSON dependency. Duplicate JSON keys/IDs, dangling references, order thiếu/lặp, invalid counts/units/stamps phải bị reject; integer bool/float/string không được coerce thành demand/repeats.

**cam-project:** lưu đầy đủ authoring recipe/Craft/demand/stocks/results/locks/order/stale/config/resumeContext và source asset bytes có hash. Parametric recipe không cần CAD asset. Imported STEP/DXF bytes base64, original filename là provenance; không tự mở absolute path từ JSON. Asset materialization dùng digest-derived basename trong managed cache/temp, không deserialize process-local shapeHandle. Missing/changed asset là load error trước replace, hoặc explicit recovery mode không tuyên bố document fresh. Không silently dùng file cùng tên khác nội dung.

Runtime engine caches không bắt buộc lưu; restored persisted result caches chỉ fresh nếu stamp+engine signature+referential/numeric checks khớp. Không có cache hoặc signature khác thì giữ authoring data và mark reason stale, không auto-compute. Worker geometry load không thay document content/saved marker. Project Save cho phép empty/stale document; Job Export đòi fresh nonempty complete selected results.

**cam-job:** chứa đúng current/checked/all scope snapshot, stock repeat multiplicity, referenced part profile/layer/Craft provenance, part-local pre-kinematics paths và per-result placement/order refs. Không có mutable authoring/source assets/shape handles/machine axes/G-code; optional suggested process params là gợi ý. Part-local x/a được apply placement đúng **một lần** khi reader dựng job. Kinematics/PostProcess không chạy lúc encode. Machine reader chỉ nhận cam-job; CAM mở cam-job ở chế độ inspect, không coi nó là full editable project hoặc reset project đang dirty.

Reader parse+validate toàn bộ vào temporary DTO, sau đó mới replace live project. Dirty Open/Close/New có pending intent token: Cancel ở bất cứ dialog nào, Save fail hoặc Open fail đều clear pending và giữ project cũ; Save thành công mới tiếp tục đúng destination. Export fail/cancel không ảnh hưởng documentPath/savedRevision. UTF-8/non-ASCII path và basename test riêng.

Atomic store: core codec trả UTF-8 bytes; `IAtomicFileStore` được inject. Qt adapter dùng QString QSaveFile, `setDirectWriteFallback(false)`, kiểm tra write count và commit; chỉ success mới ghi saved marker. File cũ phải giữ nguyên nếu open/write/commit fail. QSaveFile là bảo vệ atomic whole-file update, không claim crash/power-loss durability trên mọi filesystem. [Qt6.8 QSaveFile](https://doc.qt.io/qt-6.8/qsavefile.html).

Limits đề xuất cho reader (configurable, test trước allocate):128MiB encoded file,32MiB decoded/asset,4096parts,100000placements,1000000path points; enforce aggregate asset/point allocation limit nữa. Codec error chứa code/path/message; UI không hiển thị stack dump hoặc engine implementation details.

## 7. Capabilities và release gates

| Gate | Điều kiện để qua |
| --- | --- |
| G0 — approve engineering design | Review hai-kind/version2.0, embedded source/restore policy và thứ tự plan; chưa được B07 approval tự động bao phủ |
| G1 — model/state | Headless ID/count/stamp/atomic Cancel tests; legacy core/pipeline tests không regression |
| G2 — explicit execution | No auto chain, no shared mutable worker doc, failure/late completion giữ state; Circle/recognized STEP supported capabilities được chứng minh |
| G3 — persistence | Full project Save/Open round-trip và injected failure recovery, validated file-kind/version/scope; parser không cần Qt/geometry |
| G4 — production job codec | A2 arc và A4 normal semantics/producers trong core/toolpath phải được chốt và có tests theo ADR-002; không fill normal giả hoặc bỏ arc. Hiện CLPoint chỉ linear samples, không normal/arc fields. Codec test fixture/experimental inspection có thể làm trước, primary production export chưa enable |
| G5 — Qt workflow | Targeted Qt tests + actual app/screens1366×768 đối chiếu selected baselines; no machine mode/network action |

Ellipse/Stadium/end-angle geometry, geometric Y/Face, real Starting Point/Microjoint và full nesting optimizer chưa được chứng minh trong engine hiện tại. Model/codec giữ intent/recipe; unsupported operations trả capability error trước mutation, controls có thông báo rõ. Foundation delivery không được gọi là hoàn thành toàn bộ56contracts/TubeKit parity. Các engine capabilities này phải có work packages riêng trước khi claim end-to-end cho chúng.

## 8. Files, validation và handoff

[Master implementation plan](plans/2026-11-10-qt-cam-workflow.md) chia thành bốn subplans; [code/tool audit](research-qt-cam-implementation-audit-2026-11-10.md) ghi current evidence, hashes và official API references. Plan dùng executing-plans inline, không agents. Không thay approved packages/registry để hợp thức hóa engineering proposal này.
