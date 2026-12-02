# PC-09 — Tổng hợp behavior và backlog khảo sát

Updated: 2026-11-18, Asia/Bangkok. PC-09: **E1_NATIVE_PARTIAL** overall;
**finite core behavior C01–C05 RECORDED BOUNDED**.
[G02 evidence](../native-evidence/PC-09-split-long-hole-positive-boundary-20261118.md)
adds7/7 fixed-tolerance probes: Equal44.9/45/45.1→4/3/3 visible portions;
Equal135/136 and Max135/136 keep H135 whole. Effective inputs preserved after
Tab, H145 control whole; Max40 positive control and per-mutation Undo recorded.
C04/G02 now recorded alongside C03/G01. P2 G03–G06 and research R01–R05 stay
OPEN; no global formula, producer or Qt/design/implementation upgrade.
Original consolidation17 had B01–B15/S01–S16; G01 adds B16/S17 and G02 adds
B17/S18. This is a fresh bounded app survey, no production code/build/test or
LaserTubeCam QA. [Behavior card](PC-09-split-long-hole.md),
[G02 DOC-QA](../../../debug_output/pc09-g02-boundary-20261118/DOC-QA.json).

## 1. Phạm vi đã hiểu

**MANUAL:** Split long hole chia một lỗ dài theo OEM Y thành các phần để dùng
C-type common-edge cutting, giảm thao tác kéo ngược phôi theo Y. Người dùng
chọn application scope, Equal parts hoặc Max length, Segment length và
Tolerance. Phần dư ngắn hơn tolerance được nhập vào phần trước; process cũ có
thể mất. Nguồn: [TubeKit.pdf](../../raytools/TubeKit.pdf), physical/printed57–58,
section6; text và full PNG được mở lại trong lượt tổng hợp này.

**OBSERVED:** có successful branch trên rectangular tube80×80/R0/t2/L200,
các lỗ chữ nhật rộng10 mm, chiều dài fixture120/125/135/145 mm. Đây là phạm vi
fixture đã kiểm; chưa phải quy tắc eligibility cho mọi tube/hole/profile.
Source Z, OEM Y và developed2D Y là các hệ khác nhau; không gộp chúng thành
một frame đã xác minh.

## 2. Bảng behavior đã có bằng chứng

Mỗi dòng dưới đây là một kết luận có giới hạn. OBSERVED không có nghĩa đã biết
implementation nội bộ; MANUAL và INFERRED không được nâng thành OBSERVED.

| ID | Behavior | Phân loại và giới hạn | Nguồn |
|---|---|---|---|
| B01 | Part correction → Curve tool → Split long hole mở Long hole segmentation; ba scope checkboxes có Selected/all, Equal/Max, length/tolerance, Confirm/Cancel và cảnh báo process loss | OBSERVED UI; sample manual60/5 và các entry đã thấy không chứng minh factory defaults | S01, S04, S07 |
| B02 | Cùng STEP Z-long: Auto hiện Flat steel; chọn Tube extension Z nhận rectangular80×80/R0/t2/L200 và có Split thành công | OBSERVED cho file này; classification không giải thích mọi no-op cũ | S04 |
| B03 | H120 Equal60/tol0.1 tạo hai phần; H125 Equal60/tol4.9,5.0,5.1 cũng hai phần | OBSERVED số phần; chiều dài60+60 hoặc62.5+62.5 là INFERRED từ fixture/raster | S04 |
| B04 | H135 Equal40/tol0.10 tạo bốn phần có selection độc lập; H145 có pattern bốn labels. H135 ởtol0.01 trong lượt khác cũng có bốn selection | OBSERVED theo từng ca; ceil-compatible chỉ là INFERRED cho H135, chưa có global count formula | S05, S06 |
| B05 | H125 Max60: ba phần tạitol4.9, hai phần tạitol5.0/5.1 | OBSERVED ngưỡng nominal remainder5; MANUAL nói smaller than, còn app cho inclusive-looking nominal boundary. Exact comparator/epsilon OPEN | S04 |
| B06 | H135 Equal40/tol0.01: ba selection C/U và terminal selection bốn cạnh; dividers73.75→portion4,107.5→5,141.25→6 | OBSERVED selection ownership; terminal closed-looking không chứng minh closed flag; không mô tả cả bốn phần là C/U | S06 |
| B07 | Native snapped2D: internal dividersY73.75/107.5/141.25, width10, internal pitch33.75 mm | OBSERVED readback; complete outer spans/global frame, topology và actual CAM cut order OPEN | S06 |
| B08 | H135 gán yellow + Lead/Lead-out Line90°/3 mm và Microjoint2 mm: sau Split mất gap/Lead geometry cũ, replacement paths green; H145 control giữ marks | OBSERVED visible loss/reset; Undo phục hồi/Redo lặp lại. Không suy ra tất cả field bị xóa hay layer ID từ màu | S07 |
| B09 | Current/Selected chỉ sửa lỗ được chọn; trên ba placements chỉ P1 H135 đổi, năm lỗ khác whole. Current/All với result checks OFF sửa cả sáu lỗ | OBSERVED; labels phía sau có thể renumber, phải tách khỏi geometry changes | S08, S13, S14 |
| B10 | Part/Selected dùng part-tree checks; Part/All tới được unchecked eligible C. Nest/Selected sửa checked C và giữ active A; Nest/All sửa cả A+C | OBSERVED trên distinct eligible containers; active highlight khác checkbox và contour selection | S08, S09 |
| B11 | Nest/Selected trên N2 không lan thấy được sang source/N1; source-only Part/Selected cũng không cập nhật hai nest đã tạo. Revisit giữ kết quả ở target | OBSERVED hai chiều trong ca một placement/nest; copy-on-write/deep-copy/internal identity OPEN | S10, S11 |
| B12 | Một source, ba placements trong một nest: Nest/Selected sửa cả sáu lỗ, một Undo khôi phục | OBSERVED enumeration; exact instance data/transform policy/error atomicity OPEN | S12 |
| B13 | Nest locked+checked Selected và locked+unchecked All vẫn Split; unlocked control tương tự; Lock được giữ | OBSERVED ba ca; không suy ra mọi locked/stale/busy context đều được sửa | S15 |
| B14 | Current/All + Nest/Selected trên cùng checked unlocked nest cho geometry/labels giống Current/All-only control; ba geometry crops và label/start crop pixel-identical | OBSERVED không thêm subdivision/labels trong ca này; internal dedup/invocation count, coincident vectors và CAM no-repeat OPEN | S16 |
| B15 | Các successful submissions có per-command Undo; có Redo ở precision/process slices. Empty/nonmatching/short-hole và Part/Selected không check có ca no-op; form Cancel không thêm Split | OBSERVED bounded branches. Reopen form chỉ chứng minh session memory, không phải disk persistence hay error atomicity | S01, S04, S07, S08, S16 |
| B16 | Equal/Max: nhập length0/−1 hoặc tolerance0/−1 được hiển thị khi focus, sau Tab đổi thành0.01 mm; Confirm vẫn khả dụng, không thấy error modal. Equal40/0.01 và Max40/normalized-tolerance0.01 split H135, giữ H145; một Undo mỗi ca; Cancel sau nhập length0 không thêm Split | OBSERVED editor normalization trong8 probes; không chạy Split với invalid length hoặc length0.01, không suy ra toàn range/step/backend policy | S17 |
| B17 | H135/tol0.01: Equal44.9→4 portions/3 dividers,45/45.1→3/2; Equal135/136 và Max135/136 giữ whole/0, Command rồi Cancel log; H145 whole. Max40 control→4/3; mỗi mutation một Undo | OBSERVED bounded7 probes + control; đếm visible portions/dividers/labels, không reselect mọi output hoặc suy ra global formula/native exact length | S18 |

**Điểm cần tránh khi nghiên cứu sau:** H125/60 có ratio≈2.083 và cho hai phần
ởtol4.9–5.1; H135/40 có ratio3.375 và cho bốn phần ởtol0.10. Hai nhóm có
tolerance khác nhau. Không đủ bằng chứng để dùng `ceil(L/segment)` cho mọi
input, cũng không đủ để chọn công thức khác. G02 giữ tolerance0.01 và bổ sung triplet4/3/3 quanh ratio3; chỉ
là bounded observation. Không biến suy luận từ vài ca thành thuật toán OEM.

## 3. Gap còn khảo sát được trên app

Hai nhóm P1 **G01 và G02 đều RECORDED BOUNDED**; không còn P1 core-survey
probe chưa chạy theo exit gates hiện tại. P2 là mở rộng có mục tiêu khi cần;
không tự mở thêm scope permutations hay bắt đầu nghiên cứu thuật toán.

| Gap | Ưu tiên | Câu hỏi cần trả lời / đầu ra quan sát | Điều kiện dừng |
|---|---|---|---|
| PC-09-G01 — Numeric validation | P1, RECORDED BOUNDED | Đủ8 probes:0/−1 ở cả hai field/mode →0.01 mm sau Tab; không error modal, Confirm vẫn khả dụng. Valid Equal/Max40/0.01, Cancel/Undo có evidenceS17 | C03 đã ghi nhận trong phạm vi editor/after-Tab; không coi invalid requested number là giá trị đã submit |
| PC-09-G02 — Positive boundary/count | P1, RECORDED BOUNDED | Đủ7 probes cùng H135/tol0.01: Equal44.9/45/45.1→4/3/3 visible portions;135/136 Equal/Max→whole. Effective inputs giữ nguyên sau Tab; H145 whole; Max40 control/Undo có S18 | C04 đã ghi nhận; no-op không Undo; global formula/exact native length/topology không nằm trong claim |
| PC-09-G03 — Save/Open | P2 | Scratch save mới → reopen có giữ segmentation, visible process reset và source/nest isolation? Parameter persistence phải ghi riêng với geometry persistence | Một supported round-trip có file/hash + fresh reopened geometry; nếu route chưa hỗ trợ thì giữ OPEN, không giả định |
| PC-09-G04 — Geometry/readback bổ sung | P2 | Complete outer endpoints/spans trong developed view; một controlled placement orientation nếu cần so local/global frame | Một ca có snapped readback hoặc blocker cụ thể; không đoán tọa độ từ raster/Auto placement |
| PC-09-G05 — Eligibility/scope mở rộng | P2 | Mixed qualifying/nonqualifying, hidden items, profile/face khác, các scope combinations hoặc Lock contexts khác | Chọn một câu hỏi cụ thể khi có nhu cầu; không chạy mọi tổ hợp để chứng minh internal dedup |
| PC-09-G06 — Process/dependency mở rộng | P2 | Max-mode visible process behavior, process class khác, UI báo Result/CAM stale/regeneration nếu có | Một process hoặc dependency observable mỗi lượt; internal fields/cache không đọc được giữ research OPEN |

### G01 — ma trận đã khảo sát, 2026-11-18

Fixture đã có: H135/H145 trên rectangular80×80/R0/t2/L200, import Z.
Chỉ chọn H135, Current/Selected only; H145 là control. Baseline hợp lệ:
Segment length40 mm/Tolerance0.01 mm. Geometry whole ở đầu các probes; chỉ thay
một numeric field, counterpart giữ nguyên. Negative length thay field vừa
normalize trong cùng form; length được khôi phục40 trước các ca tolerance/
submission. Scope Current/Selected only; xemS17 cho Cancel/reopen chọn lại scope.

| Probe | Mode | Giá trị thử nhập | Field còn lại |
|---|---|---|---|
| G01-01 | Equal | Segment length0 | Tolerance0.01 |
| G01-02 | Equal | Segment length−1 | Tolerance0.01 |
| G01-03 | Equal | Tolerance0 | Segment length40 |
| G01-04 | Equal | Tolerance−1 | Segment length40 |
| G01-05 | Max | Segment length0 | Tolerance0.01 |
| G01-06 | Max | Segment length−1 | Tolerance0.01 |
| G01-07 | Max | Tolerance0 | Segment length40 |
| G01-08 | Max | Tolerance−1 | Segment length40 |

**Outcome cả8 dòng:** requested0/−1 hiển thị0./−1. khi focus → Tab →0.01 mm;
Confirm visually enabled, không error modal. [Bảng8 cặp ảnh/S17](../native-evidence/PC-09-split-long-hole-validation-20261118.md#eight-probes)
ghi từng ca. Không submit với invalid number; không chạy length0.01. Equal và
Max controls dùng40/0.01, mỗi ca một Undo; Cancel sau nhập length0 không thêm
Split, Undo kế tiếp chỉ gỡ import. Đây là observed field normalization;
full numeric range/step, direct Confirm trước Tab và backend constraints chưa
được xác minh, không cần vét toàn domain để chốt bounded G01.

### G02 — bảy probes đã ghi nhận, 2026-11-18

Cùng whole selected H135 nominal135 mm, tolerance0.01, Current/Selected only,
Part/Nest OFF. Requested values giữ nguyên trong display sau Tab.

| Probe | Mode | Effective length mm | Visible portions / dividers | Outcome |
|---|---|---:|---|---|
| G02-01 | Equal | 44.9 | 4 / 3 | Split; một Undo20 khôi phục |
| G02-02 | Equal | 45 | 3 / 2 | Split; một Undo26 khôi phục |
| G02-03 | Equal | 45.1 | 3 / 2 | Split; một Undo32 khôi phục |
| G02-04 | Equal | 135 | 1 / 0 | Whole, Command rồi Cancel log; không Undo |
| G02-05 | Equal | 136 | 1 / 0 | Whole, Command rồi Cancel log; không Undo |
| G02-06 | Max | 135 | 1 / 0 | Whole, Command rồi Cancel log; không Undo |
| G02-07 | Max | 136 | 1 / 0 | Whole, Command rồi Cancel log; không Undo |

H145 whole trong mọi ca. Max40/0.01 control sau bốn no-op vẫn cho4/3;
Undo59 khôi phục, next Undo Add from file; Undo60 gỡ import. Không error modal.
Đây là visible count/geometry/log, không reselect mọi output path trong G02.
Nominal135 là fixture length, không phải native outer-span measurement mới.
Triplet compatible với ceiling-like count quanh3 là INFERRED; global count và
tolerance interactions vẫn R01 OPEN. Xem [S18 và bảng ảnh](../native-evidence/PC-09-split-long-hole-positive-boundary-20261118.md).

## 4. Câu hỏi để nghiên cứu/engineering sau

Những mục này vẫn OPEN nhưng **không là điều kiện buộc phải reverse-engineer
nội bộ để hoàn thành khảo sát behavior có giới hạn**.

| ID | Câu hỏi | Lý do giữ riêng |
|---|---|---|
| R01 | Global segmentation/count/tolerance policy, exact epsilon/rounding | App probes chỉ cho bounded evidence; thuật toán target cần spec/validation riêng |
| R02 | Open/closed/shared topology, stable IDs, source→fragment provenance và local/global frame model | Highlight, arrows và labels không đọc được schema dữ liệu OEM |
| R03 | Internal deduplication, invocation count/order, deep-copy/copy-on-write | Ảnh trùng và một Undo phù hợp với nhiều implementation khác nhau |
| R04 | Exact process-field inheritance/reset và cache/revision/Result invalidation | Visible gap/color/Lead chỉ xác minh phần hiển thị; cần domain/data contracts sau |
| R05 | CAM cut once/order, geometry validity và phù hợp OCCT hay thư viện khác | Cần offline engineering/CAM validation; không suy ra từ marker/raster, không có machine run trong survey |

## 5. Tiêu chí kết thúc đợt khảo sát PC-09

Đây là giới hạn công việc của hồ sơ behavior; không phải approval target UI,
producer contract, implementation acceptance hay OEM parity.

| Gate | Hiện trạng | Điều kiện |
|---|---|---|
| C01 — Nguồn và evidence classes | RECORDED | Manual text/full images, fixture/hash, successful/no-op/Cancel/reversal và giới hạn gắn nguồn |
| C02 — Core workflow/scope/process | RECORDED BOUNDED | B01–B15 có nguồn; Current/Part/Nest, Selected/All, placement, propagation, Lock và overlap không còn là missing basic branch |
| C03 — Numeric validation | RECORDED BOUNDED — G01/S17 | Tám entered→Tab→0.01 mm probes, Confirm state/no error, valid controls/Cancel/reversal có evidence; không claim Split chạy với invalid number |
| C04 — Positive boundary/count | RECORDED BOUNDED — G02/S18 | Bảy probes với tolerance cố định, count/geometry/no-op và control/reversal được ghi; không cần chốt global formula |
| C05 — Residual backlog và handoff | RECORDED | G03–G06/R01–R05 giữ OPEN riêng, có lý do và trigger; không tự mở thêm permutations hoặc bắt đầu algorithm/code |

**C01–C05 của đợt core behavior đã được ghi nhận trong phạm vi này.**
G01/C03 và G02/C04 không còn là missing P1 core probes. Overall PC-09 vẫn
E1_NATIVE_PARTIAL do residual P2/research; không đánh dấu mọi eligibility,
persistence/topology/CAM hoặc producer đã xong, không nâng Qt capability.

**Cursor update18-Nov (docs-only):** [E1 cross-function review](E1-COVERAGE-REVIEW-20261118.md)
đã ghi nhận; next **PC-05-G01 — Shift / wrapping direction**, NOT_RUN.
PC-09 core được park theo finite gates; P2/research giữ OPEN.
Không tự tiếp tục PC-09 permutations hoặc chuyển sang algorithm/code.

## 6. Source index và provenance

Manual SHA256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`;
[full57](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-057.png),
[full58](../../ui-reference/tubekit/PART-CORRECTION-R01-source/manual/TK-PC-MANUAL-pdf-058.png).
Edition/build match chưa xác minh. Sáu PNG cũ được mở lại trong lượt tổng hợp17:
hai manual pages, C-edge60, snapped2D45, process35a và overlap39; đây không phải
sáu capture mới hoặc việc re-QA toàn bộ các run cũ.

| Source | Báo cáo | Vai trò |
|---|---|---|
| S01 | [Initial UI/no-op](../native-evidence/PC-09-split-long-hole-20261116.md) | Historical no-op/first-seen values; không thay successful evidence |
| S02 | [Early return-pass](../native-evidence/PC-09-split-long-hole-returnpass-20261116.md) | Historical; classifier/remainder interpretation được S04 sửa |
| S03 | [Equal40 follow-up](../native-evidence/PC-09-split-long-hole-equal40-20261117.md) | Mutation có Undo; exact count không được nâng từ raster |
| S04 | [Recognized precision matrix](../native-evidence/PC-09-split-long-hole-precision-20261117.md) | H120/H125, correct Z import, Equal/Max/tolerance |
| S05 | [Equal ratio](../native-evidence/PC-09-split-long-hole-equal-ratio-20261117.md) | H135/H145, tol0.10; bounded count inference |
| S06 | [C-edge/coordinates](../native-evidence/PC-09-split-long-hole-cedge-20261117.md) | tol0.01, selection ownership và snapped2D readback |
| S07 | [Process loss/reset](../native-evidence/PC-09-split-long-hole-process-20261117.md) | Lead/Microjoint/color/control/Undo/Redo |
| S08 | [Application scopes](../native-evidence/PC-09-split-long-hole-scopes-20261117.md) | Ba rows, selection versus checks, no-check no-op |
| S09 | [Multiple containers](../native-evidence/PC-09-split-long-hole-scopes-multicontainer-20261117.md) | Part/Nest Selected versus All |
| S10 | [Nest→source/other nest](../native-evidence/PC-09-split-long-hole-same-source-20261117.md) | Bounded non-propagation |
| S11 | [Source→existing nests](../native-evidence/PC-09-split-long-hole-source-to-nests-20261117.md) | Reverse bounded non-propagation |
| S12 | [Three placements](../native-evidence/PC-09-split-long-hole-multiplacement-20261117.md) | Nest/Selected enumeration |
| S13 | [Current/Selected placement](../native-evidence/PC-09-split-long-hole-placement-current-selected-20261117.md) | One-hole isolation, label renumbering |
| S14 | [Current/All placements](../native-evidence/PC-09-split-long-hole-placement-current-all-20261117.md) | Six-hole control, geometry-only comparison |
| S15 | [Nest Lock](../native-evidence/PC-09-split-long-hole-nest-lock-20261117.md) | Three operation-specific Lock cases |
| S16 | [Current/All + Nest/Selected overlap](../native-evidence/PC-09-split-long-hole-overlap-current-nest-20261117.md) | No extra visible segmentation/labels; internal dedup OPEN |
| S17 | [G01 numeric validation](../native-evidence/PC-09-split-long-hole-validation-20261118.md) | Eight zero/negative entered→Tab normalization probes; Equal/Max controls, Cancel/Undo |
| S18 | [G02 positive boundary/count](../native-evidence/PC-09-split-long-hole-positive-boundary-20261118.md) | Seven fixed-tolerance probes, effective display/count, four no-ops, Max40 control/Undo |

Source IDs chỉ là locator trong bản tổng hợp, không phải thứ tự thực thi app.

Native screenshot transport các run được dẫn vẫn UNVERIFIED; evidence app
đã dùng authorized exact-app foreground Pillow/Win32 fallback. Tài liệu này
không biến fallback thành native parity, cũng không nâng ảnh cũ thành run mới.
Không chỉnh raw evidence, approved packages/prepared snapshots hoặc registry.

## 7. Boundary khi tiếp tục

**Current, G02 ngày18:** final61 lúc00:49:34+07:00, original Circle D100
L302/X1/ba results/second active/first locked/checks OFF/no scratch/no modal.
SHA256 `2D9F8574CA6118905ABBA9470856081C0499B16E30D4314D1F8AB9E2B9D5110D`.
Undo20/26/32/59 Split,60 import; no-op37/42/48/53 không Undo. Không input sau60;
**cleanup complete, next Undo older Contour vector edit: không Undo thêm**.
Last Confirm57/58 Max40/0.01, Current Selected only; không reopen sau cleanup,
không claim disk retention.61 raw app PNG/sidecars + derived62 mở;41 guarded
receipts/40 after-images/one after-title failure recovered15 no replay;16 native
field/key actions. Native capture UNVERIFIED sau3 timeouts/reset; authorized
fallback + native AX. Manual57–58 text/full PNGs mở; no code/build/test/Qt upgrade.
User-owned TubeKit19852/R51 PID22856 giữ mở; no launch/close. Fresh inventory/
capture/view trước input mới; không replay sync script hoặc one-shot receipt.

**Historical boundary G01 ngày18:** final54 lúc00:17:18+07:00; original Circle D100
L302/X1, ba results/second active/first locked/checks OFF/no scratch/no modal.
SHA256 `BAC30C31D67E457AE5CB7A2B633ED7264E53B3D2D70C98506BB32082BCE9D828`.
Undo29/48 gỡ hai Split, Cancel52 không thêm Split, Undo53 gỡ import. Không
input sau53; **next Undo là older Contour vector edit, không Undo thêm**.
Form50 last-confirmed Max/Current Selected40/0.01; sau Cancel52 chưa reopen,
không claim retention/disk. Native capture vẫn UNVERIFIED sau3 timeouts;
authorized fallback và native AX dùng cho khảo sát.54 app PNG/sidecars đã mở,
31 guarded receipts/all after-images,20 field/key actions. Manual57–58 text/full
PNGs mở lại; no code/build/test/Qt upgrade. TubeKit19852 và R51 PID22856 giữ
mở user-owned; không launch/close. Fresh inventory/capture/view trước input mới.

**Historical boundary của lượt tổng hợp17, không phải app state hiện tại:**

Last inspected visual state kế thừa từ overlap run:2026-11-17 23:17:44,
TubeKit user-owned PID19852/main HWND134390, Circle D100 L302/X1, ba original
results/second active/first locked/checks OFF, no scratch/no modal. Final38
SHA256 `447185E3B57006D7F913790E9FB72D650B2FBBC67D929E52BCA67F7EB687A160`.
Không input app trong task tổng hợp; **không Undo thêm cleanup cũ**, next Undo
là older Contour vector edit. Không coi ảnh lịch sử là trạng thái app mới.
Fresh inventory/capture/view trước input tương lai; không reuse coordinates,
handles hoặc one-shot receipts. User-owned TubeKit/LaserTubeCam giữ nguyên;
read-only process inventory cuối lượt được ghi riêng trong DOC-QA.
