# Part correction — tổng kết khảo sát behavior

## Latest — held gesture recorded; questions still open

2026-11-18. [R03 queue](REMAINING-BRANCHES-20261118-R03.md) /
[native report](../native-evidence/PC-held-ctrl-deviation-return-pass-20261118.md).
**BASELINE_RECORDED / PARTIAL_GATED**, two questions remain. PC-06 three fixed
held-Ctrl gestures confirm OS modifier down/up; boundary no visible effect,
unsplit/interior picks create splits, per-split Undo. No reverse established;
tooling timing is no longer the blocker for this gesture. PC-12 effective1/20
repair manual errors with fresh No interference; pristine leftZ45 end also
No interference/zero Auto. Natural swing remains fixture-gated. No full-branch,
algorithm/producer/Qt/approval acceptance. Helper39 tests OK; prior PC-05/13/G08
results retained. Final165 originals only, pathOFF/wizard80/80/R5/L200/t2/Z0
restored; next Undo older Add — DO NOT UNDO. Prior summaries below historical.

## Historical — modifier return-pass; two questions remain

2026-11-18. **BASELINE_RECORDED / PARTIAL_GATED**, full branch survey unfinished.
[Native report](../native-evidence/PC-modifier-return-pass-20261118.md) /
[current queue](REMAINING-BRANCHES-20261118-R02.md). Helper design user-approved,
implemented/TDD32 tests OK. PC-13 Shift add/delete plus Confirm/Cancel/reopen/Undo
and PC-05 matched Shift alternate route RECORDED_BOUNDED. PC-06 Ctrl attempted,
semantics unresolved; PC-12-G05 natural Deviation fixture-gated after additional
unedited U/C/C-narrow negative qualification. G08 same-group result retained.
Only these two finite behavior questions remain; older four-question/tool-gate
statements below are historical. No algorithm/producer/Qt acceptance upgrade.
Final12221:44:43.604+07, original R0/R5/R5 current/checksOFF/no modal/mode;
scratch undone, processing pathOFF, wizard80/80/R5/L200/t2/Z0 restored. No input
after121. Next Undo older Add standard part: DO NOT UNDO. Fresh observe first.

## Historical — earlier closure record

Updated: 2026-11-18, Asia/Bangkok. **BASELINE_RECORDED / PARTIAL_GATED**.

**Latest return-pass:** [PC-12-G08](../native-evidence/PC-12-same-group-return-pass-20261118.md)
đã RECORDED_BOUNDED cho scope nhìn thấy: một Current trên B sửa A/B cùng group,
C khác group vẫn collision; một Undo trả A/B collision. Internal ownership vẫn
OPEN. Còn **bốn nhánh** theo [bảng hiện hành](REMAINING-BRANCHES-20261118-R01.md).
Thiết kế helper Shift/Ctrl đang chờ review, chưa sửa helper. Final11220:47:42.021+07
ở run pc-remaining-branches-20261118-r01; phần final184/G08 isolation ở dưới là
lịch sử sequential trước return-pass, không phải cursor hiện hành.

Đã có manual/native behavior card cho **13/13 mục PC-01…PC-13**, tương ứng
**14 command hiển thị** vì PC-03 gồm Rotate section và Re-rotate. PC-14 là
transaction boundary của LaserTubeCam, không phải function thứ 14 của TubeKit.
Không còn function nào trong danh mục chưa được khảo sát ở mức cơ bản.
**Chưa thể chốt toàn bộ nhánh behavior**: PC-05/06/12/13 còn các gate dưới đây.

“Recorded bounded” nghĩa là đã ghi workflow/kết quả trên fixture nêu rõ;
không có nghĩa native parity, đã biết thuật toán hoặc đã có producer.
Chín mục có baseline bounded, bốn mục có baseline nhưng còn nhánh bị gate;
đây là phân loại phạm vi khảo sát, không phải tỷ lệ nghiệm thu sản phẩm.

## Bảng function và kết quả

| ID / card | Behavior đã ghi từ manual/app | Trạng thái khảo sát hiện hành |
|---|---|---|
| [PC-01 — R corner adjust](PC-01-r-corner-adjust.md) | Radius nhập là effective radius tuyệt đối; nominal drawing/name giữ nguyên. R0/nonzero, Cancel/reopen/Undo/Redo. Mới: R5→2.5; nhập−0.1 cho R0; từ R0,3.001 no-op còn2.999 thành công | RECORDED_BOUNDED; clamp/giới hạn quanh radius hiện tại có mức suy luận, không phải comparator/solver đã biết |
| [PC-02 — Mirror](PC-02-mirror.md) | Yes xác nhận Mirror YOZ làm đổi marker trên fixture bất đối xứng; No không đổi. Current Part không cần tick row. Mới: single Undo/Redo phục hồi/áp lại trạng thái nhìn thấy | RECORDED_BOUNDED; exact plane/frame/model coordinates OPEN |
| [PC-03 — Rotate / Re-rotate](PC-03-rotate-rerotate.md) | Rectangle bị từ chối, irregular fixture được nhận. Staging góc/CW/CCW/Confirm/Cancel; Re-rotate là mutation trực tiếp. Mới: hai lần Re-rotate có history riêng; kích thước phù hợp30→60→90°, Undo/Redo; mở lại Angle/Total0 | RECORDED_BOUNDED; total hay additional angle được tái dùng chưa phân biệt |
| [PC-04 — Draw text](PC-04-draw-text.md) | Font/text/height/layer/Rotate90, Confirm rồi placement, Cancel/no-op/Undo. Disrupt OFF giữ BO8 thành group; ON cho tám contour pick độc lập, cùng outlines nhìn thấy | RECORDED_BOUNDED; không chứng minh tự tạo bridge/gap; actual Bridge là follow-on riêng |
| [PC-05 — Drawing wrapping line](PC-05-wrapping-line.md) | Hai điểm, preview, same/cross-face, tạo lặp, background miss; Escape/right-click giữ line đã hoàn tất; Undo theo line. Tip đổi hướng Shift có hiển thị | BASELINE_RECORDED / ROUTING_UNVERIFIED cho Shift direction |
| [PC-06 — Curve segment](PC-06-curve-segment.md) | Pick trực tiếp chia curve; fragment pick độc lập, chia lặp, end/open-line, miss/no-op; exit giữ kết quả, Undo theo split. Ctrl reverse mới có instruction | BASELINE_RECORDED / TOOL_GATED cho Ctrl+click |
| [PC-07 — Merge connecting line](PC-07-merge-connecting-line.md) | Same/mixed-layer và path-only; gap thẳng nominal5:4.9 không nối,5/5.1 nối. Mới: offset3/gap4,4.9 không nối,5.1 nối chain giữ hai spans lệch và thêm đoạn xiên; whole-chain pick, single Undo | RECORDED_BOUNDED; Euclidean metric chỉ INFERRED từ nominal geometry, chưa đo native endpoints |
| [PC-08 — Break up the curve](PC-08-break-curve.md) | L→2,U→3,H→4 outputs; direct command/no-op/independent pick/Undo. Mới: hot-rolled Angle50×50/t5,r1=10/r2=2,L100; chọn hai đầu→bốn outputs, single Undo/Redo cho cả hai | RECORDED_BOUNDED; rounded fixture eligible; arc ownership/trim và oblique cutoff OPEN |
| [PC-09 — Split long hole](PC-09-split-long-hole.md) | Equal/Max/tolerance/count/boundaries, C-edge/internal2D coordinates, visible process reset/Undo; Current/Part/Nest Selected/All, placements, source↔nest non-propagation, Lock/overlap. Zero/negative length/tolerance→0.01 khi Tab | FINITE_CORE_RECORDED; [summary](PC-09-BEHAVIOR-SUMMARY.md); không mở lại permutations thiếu câu hỏi phân biệt |
| [PC-10 — Replace as line](PC-10-replace-as-line.md) | Threshold/single/mixed/no-match/Cancel/scope. Lỗ10×0.20 tại maximum0.201: native2D góc X279.9/280.1,Y120/130→line(280,120)…(280,130), Length10; Undo khôi phục bốn góc | MEASURED_NATIVE / RECORDED_BOUNDED; giữ chiều dài và centerline trên ca đã đo |
| [PC-11 — Quick set special toolpath](PC-11-special-toolpath.md) | R0 được nhận: selected end→bốn sublabels/markers, grouped side pick, Undo. Native R5 được nhận: một command→Command+Cancel, không special labels/visible delta/warning | RECORDED_BOUNDED cho cặp thử; khác nguồn dựng/side features nên chưa suy ra mọi R>0 ineligible |
| [PC-12 — Auto anti-collision](PC-12-auto-anti-collision.md) | Manual distortion→Interference; Auto sửa→fresh No interference; Undo trả collision. Current/All khác ở hai group; All sửa group không tick. No-selection/lower-input normalization đã ghi. G08 return-pass: Current trên B240 sửa A200/B240 cùng group, C khác group vẫn collision; Undo trả A/B collision, current viewport đã xác minh | G08 RECORDED_BOUNDED cho scope nhìn thấy; natural Deviation FIXTURE_GATED; internal ownership OPEN; overall E1_NATIVE_PARTIAL |
| [PC-13 — Manual modify contour vector](PC-13-manual-contour-vector.md) | Trong Toolpath anti-collision: plain node drag, interference detection/head envelope, Restore default, Confirm/reopen/reversal. Shift-left add/Shift-right delete mới có instruction | BASELINE_RECORDED / TOOL_GATED cho modifier node add/delete |

## Evidence mới của lượt sequential

- [PC-01 fractional/negative](../native-evidence/PC-01-fractional-negative-20261118.md).
- [PC-02 single Undo/Redo](../native-evidence/PC-02-mirror-undo-redo-20261118.md).
- [PC-03 repeat Re-rotate](../native-evidence/PC-03-repeat-rotation-20261118.md).
- [PC-07 offset gap](../native-evidence/PC-07-offset-gap-20261118.md).
- [PC-08 rounded/multiple ends](../native-evidence/PC-08-rounded-multiselect-20261118.md).
- [PC-12 no selection/numeric](../native-evidence/PC-12-empty-selection-numeric-20261118.md).
- [PC-12-G08 isolation attempt](../native-evidence/PC-12-same-group-isolation-20261118.md):
  zero Auto submissions; gate được ghi, không phải scope comparison thành công.

## Nhánh còn thiếu và điều kiện đóng

| Function / gap | Vì sao chưa đóng | Evidence cần thêm |
|---|---|---|
| PC-05 — Shift direction | Thử phím trước cho route nhìn tương tự; log focus khiến delivery tới handler chưa xác minh | Cùng pair điểm/baseline, input xác minh tới viewport; route có/không Shift phân biệt được, exit/Undo |
| PC-06 — Ctrl reverse | Native tool hiện có không giữ Ctrl đồng thời mouse click | Ctrl+click được kiểm soát trên cùng split baseline; direction/fragment state trước/sau phân biệt được, Undo |
| PC-13 — Shift thêm/xóa node | Cùng giới hạn held-modifier+mouse | Shift-left thêm/Shift-right xóa; count/shape trước/sau, Confirm/reopen/Cancel và reversal |
| PC-12-G05 — Deviation tại R-corner | R5/R2 pristine đã thử đều No interference; chưa có natural-collision control | Unedited fixture thật sự Interference; independent baseline cho hai Deviation, cùng head/height/allowance, detector/onset phân biệt được |
| PC-12-G08 — Current cùng group | Đã RECORDED_BOUNDED ở return-pass: một Current sửa A/B cùng group, C khác group vẫn collision; Undo trả A/B collision | Scope nhìn thấy đã ghi; internal ownership/shared storage/traversal còn OPEN cho nghiên cứu sau |

Đã rà hai API desktop: Sky click/drag không có held-modifier argument;
press_key là completed chord. CUA Windows native apps từ chối `key` và
`durationMs` cho mouse. Không gửi mutation qua CUA. Không đổi helper/security
hoặc dùng generic input để vượt giới hạn. Khi chưa có điều kiện mới, giữ gate
OPEN, không lặp thử mơ hồ hoặc tự đánh PASS/chuyển phase.

## Ranh giới với nghiên cứu/implementation

Exact geometry/frame/tolerance comparator, collision/head solver, internal IDs/
topology/provenance/process ownership, dedup/invocation counts, Result/CAM cache
và Save/Open persistence vẫn OPEN. Đây là phase nghiên cứu sau khảo sát có chủ
đích; không biến mọi card thành “chưa khảo sát”, cũng không chứng minh đã tái
tạo thuật toán TubeKit. Additional profile/scope/mixed-failure permutations chưa
chạy vẫn ở card, không phải native facts. Không tự bắt đầu OCCT/TDD/code.

## Nguồn, app và QA

Manual [TubeKit.pdf](../../raytools/TubeKit.pdf), SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`;
physical/printed51…61 theo card; text/full PNG đã đọc/mở trong các survey.
Lượt sequential reopen51/52/55/56/57/60 theo từng report; edition/build match
UNKNOWN. OBSERVED/MANUAL/INFERRED/OPEN giữ riêng.

Raw [sequence](../../../debug_output/pc-sequential-closure-20261118/),
[G08](../../../debug_output/pc12-g08-same-group-20261118/),
[doc/evidence QA](../../../debug_output/pc-sequential-closure-20261118/DOC-QA.json).
QA kiểm hash/sidecar/dimensions/receipts/local links/routing; không thay visual/
native verification. Missing/recovery/occluded frames được ghi riêng, không
cộng thành thành công hoặc replay input.

Evidence inventory: sequential179 PNG/143 guarded receipts/138 immediate
after-images; G08 có43 PNG/35 receipts/33 immediate after-images. Tổng222 PNG,
178 receipts,171 immediate after-images; native AX edits/plain drags có log
riêng, không cộng thành fallback receipts. Hai guard refusals trước input;
năm sent-input after-capture recovery, không replay. Các PNG hiện hữu đã được
mở trong task liên tục;31–33 có overlay và131 chưa repaint không được dùng làm
baseline/result quyết định. Final doc QA mở lại93/117/161/184; ledger
[inspected images](../../../debug_output/pc-sequential-closure-20261118/INSPECTED-IMAGES.json)
giữ riêng khỏi sidecar mặc định NOT_RECORDED.

Last actual scene: [184](../../../debug_output/pc-sequential-closure-20261118/184-final-workspace.png),
18-Nov19:15:32.958+07, SHA256
`70EF6425FA4443FA78AB94090C75B6A5514214A0DDB7805FEB4514C6E1795D55`.
User TubeKit22932/main528096, rect[2,42,1366,768], PNG1364×726, visible/not
minimized. Hai original unsaved R0/R5, R5 current, checks OFF, không dotted
selection/Results/menu/modal/editor/mode; không input sau184. Wizard80/80/R5/
L200/t2/bothZ0 reopen-verified182/183 rồi Cancel184.
Auto nhớ **Current/head BC.BM03E.1002/1/1/20**, đổi từ All bởi probe; Merge
restored0.1/selected/path-only checked. Draw part có thể nhớ Hot-rolled Angle.
**Next Undo thuộc older Add standard part — DO NOT UNDO.**

TubeKit và untouched LaserTubeCam R51 PID22856 giữ mở, không discard dữ liệu;
không GUI process mới. Owned Draw part editor đóng qua Confirm. Không explicit
project Save/Export; Draw part log Save không chứng minh disk persistence.
Không production source/build/CTest/Qt QA/hardware. Qt-G07/producers không nâng
trạng thái; target NOT_REVIEWED theo [registry](../../APPROVALS.md).
Phần đồng bộ cuối chỉ sửa docs, không app/test run mới.

Next chỉ đóng gate khi đủ input/fixture/ownership evidence mới. Không còn
qualified independent probe trong finite queue cần chạy ngay; không tự sửa
prepared package hoặc chuyển sang nghiên cứu/implementation.
