# G4 R44 — scoped visual QA

2026-11-14. Exact authority: registry-selected **QT-G4-EXPORT-010 /
G4-EXPORT-R01-P3**,9 states/5 functions đã APPROVED/FROZEN. Không sửa baseline.
[Viewer](REVIEW.html), [source→control mapping](UI-DELTA.md),
[structured evidence](EVIDENCE.json).

Final captures: `debug_output/qt-workspace-r02/g4-r44-final-*-d01/`, hash binary
`6e1ed6d98838cb7290ac5fb34f19553bf8e3728ef3f4e667fc571cda0daf9869`.
App-owned QWidget/OCCT capture: client1366×768, DPR1. So sánh là modal crop không
scale, không mask controls; approved PNG là full1366×768 ở `screens-v3/`.
Desktop window thực có client1366×705 do work area; không dùng nó để claim
full1366×768 capture. Native frame được giữ riêng trong desktop evidence.

| State | Native modal | Findings sau khi mở actual cạnh approved | Kết luận |
| --- | --- | --- | --- |
| form | 620×400 | Results/filename/info, Build review preview/Cancel/Close; đúng groups và placement | PASS scoped layout/state |
| preview | 820×488 | Read-only summary; Export nằm trái Done; Cancel/Close; no-write notice | PASS scoped layout/state |
| all | 820×488 | Hai Results, placements/repeats/order/stock; summary scroll; footer giữ vị trí | PASS scoped layout/state |
| write-error | 820×488 |48px error dưới summary, retry/Done/Cancel; actual begin error thay fixture commit error, cùng semantics | PASS scoped layout/state |
| success | 820×488 | Exact file/bytes; Wrote…;48px receipt có scrollbar khi path dài; desktop cuộn thấy Bytes7203 | PASS scoped layout/state/usability |
| context-changed | 820×488 | Error/reopen trong body; Export disabled; exits vẫn khả dụng | PASS scoped layout/state |
| unsupported | 620×456 | Qualified `/parts/part-1: /source/curves` error, form vẫn còn; không vào partial preview | PASS scoped layout/state |
| busy | 820×488 | Writing…; Export/Done/Cancel/Close đều disabled. Dùng `busy-before-write.png`, không lấy after-write frame | PASS scoped layout/state |
| unchecked | 620×456 | Checked results, explicit empty-selection error, không preview/write | PASS scoped layout/state |

Từng cặp ở `debug_output/g4-r44-comparisons-d01/` đã được mở/kiểm lại trong lượt
resume. `comparisons.json` của utility giữ nhãn REQUIRES_VISUAL_INSPECTION tại
thời điểm tạo; kết quả review sau đó nằm trong file này/EVIDENCE.json. Không
chỉnh lại ảnh nguồn hoặc coi nhãn utility là review outcome.

Các giá trị fixture/dynamic được ghi riêng: real result IDs và qualified order
dài hơn HTML sample ordinal1→2; tên manual/fresh, actual error detail, file path
và byte count khác sample. Text wrap/scroll đọc được, không che footer/control.
Scrollbar native/chevron/icon và typography **ACCEPTED_COSMETIC**. Chưa dùng
pixel-percent threshold để tự chấp nhận.

Inherited B03/B06/B07/SL vẫn có manifest/PNG pins trong UI-DELTA-INPUTS.json;
không có approval mới cho shell. Full workspace là **CONTEXT_MISMATCH**, còn
QT-G08 OPEN; real CAD/stock khác static composite nên không PASS toàn màn. QA
engine và9 modal không thay thế same-fixture whole-workspace comparison.
