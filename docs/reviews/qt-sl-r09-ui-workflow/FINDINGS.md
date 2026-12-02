# R09 — UI/workflow verification, 2026-11-12

**SUPPORTED_SCOPE_VERIFIED / DEPENDENCY_OPEN.** Đã kiểm trên binary Qt thật;
không sửa source/build trong lượt này. [Review](REVIEW.html), [desktop](DESKTOP.html),
[manifest](EVIDENCE.json), [coverage](../../plans/qt-cam/settings-layers-v1-coverage.md).
Registry vẫn chọn TK-LAYERS-008-SL-R02-P1; approved bytes và report cũ giữ nguyên.

## Kết quả thực tế

- 54 desktop PNG đã mở xem;45 guarded receipts:44 có after-PNG,1 input đã gửi
 nhưng after capture bị chặn. Recovery bằng fresh inventory/exact popup, không replay.
- 6 native keyboard/text inputs qua supported sky API. GDI xác nhận focus/text/outcome;
 UIA chỉ expose modal pane. Không tạo fake modal Window hay thêm typing vào helper.
- 14 exact R02/Qt pairs cũ đã mở rà lại theo tiêu chí user hiện hành.11 vùng dialog
 đủ controls/layout, radio/chevron/disabled/error, catalogue/footer/scrollbar;
 không thấy missing controls, overlap hay clipping. Đây là regional UI result.
- Library/Results: thumbnail, Requested/demand, checkboxes, context disclosure,
 scrollbar,7Results columns, fresh/stale/locked rows và empty message đều hiện;
 hierarchy/placement giữ đúng selected shell. Font/icons được phân loại riêng.

## Desktop behavior trên hash cuối

Editor8; Name rỗng→Apply bị reject/error/focus/giữ dialog; draft tồn tại qua đổi row;
Cancel→reopen rollback; L1/L8 protected; L8 pierce disabled/unset; no-op disabled click.
Legacy DXF QA import thành công1contour. Selected0/All1/8targets/filterCutoff0/Hole1;
pendingL2 Cancel giữL1/Craft0. Selectall→1, uncheckLibrary vẫn selected1/Assign1.
Selected ApplyL1→L2/Craft0→1. ReopenBeforeL2; targetL2→changed0/disabled click;
Cancel giữL2/Craft1. SwatchL4 giữassignmentL2/Craft1 và editor mởL2 độc lập.
Metadata Name→Layer 2 QA Apply/reopen đọc lại; Craft vẫn1. LibrarySort/Escape
trên clean empty instance không dirty; không phải production geometric Sort.

Chi tiết từng check/PNG trong [desktop](DESKTOP.html). Không suy assertion dirty+1
từ dấu* đã dirty sẵn; revision/content counters sâu dựa named core/UI tests trước.
Actual mixed/multipart/locked/stale production flows chưa chạy bằng desktop.

## Disposition theo ưu tiên UI/workflow

| Vùng/finding | Kết luận mới |
| --- | --- |
| F01 font và icon tương đương | ACCEPTED_COSMETIC theo user2026-11-12; không tune tiếp. |
| F02 Intent scrollbar/width | Control đã có đúng vùng; fields thu theo scrollbar, catalogue/footer cố định; không clipping trong pair. |
| F03 Empty Results | Empty message và7columns có đủ, placement giữ đúng. |
| F04 Stale copy | Suggestions/Intent có2affectedparts/3results/1locked và will be stale. |
| F05 Library/Results hierarchy | Structural audit đạt trong diagnostic fixture; desktop checkbox/selection đã kiểm trên1part. Font/glyph/edge raster là cosmetic; không đổi screenshot chuẩn. |
| F06 workspace/empty/stale | Full-state CONTEXT_MISMATCH: capability disabled thật, review/unsaved status thật; stale dùng OCCT thay schematic result strip. Không đổi sang saved/solver giả để match ảnh. |
| F07 import/dirty/engine | DEPENDENCY_OPEN, không được miễn trừ bởi rule bỏ font. |

11dialog region results PASS chỉ cho controls/layout/states trong approved scope;
toàn17states không PASS. Import/import-blocked/dirty thiếu producers; fullV1 gateA OPEN.
Native TubeKit parity, calculation correctness, production acceptance và hardware
không được chứng minh bởi report này.

## Provenance và verification

Binary `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r09.exe`, Debug/MachineOFF,
SHA256`966f849e15bcd051d690d8aa25ddccd64653400f702e6096ce9916b625f99359`.
Baseline manifest SHA256`2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Normalized pairs là evidence có sẵn1366×768/DPR1 được inspect lại, không capture mới.
Desktop full-window1382×744 includes native frame; client/DPR chưa đo; dialog sizes
984×665 và646×502. Fixture QAtriangle1contour khác approvedpA/pB/rA/rB/rC.

Prior buildexit0/scopedCTest60/60/helper37/37 vẫn là prior exact-hash evidence;
không rerun hoặc báo là test mới trong lượt docs/QA này. Product source/helper/test
freeze được đối chiếu; mutable guide có thay đổi lifecycle rule đúng authorization.
Final verification receipts kiểm bytes/links/rendering riêng, không cấp visual approval.

## Process cuối và phạm vi còn lại

PID19316, agent-created QA-only memory document, đóng bằng Alt+F4 lúc02:52:47.634Z;
PID21000 clean supplemental Sort/Escape đóng lúc02:55:26.157Z. Sau2giây, GDIlist[]
vàGet-Process count0; không forced kill hoặc chạm user app/file. Không save/export;
QA DXF gốc giữ nguyên; chỉ có catalogue/binding trong memory của app QA thay đổi.
Native screenshot timeout không retest; GDI vẫn hoạt động. [Native record](../../../debug_output/qt-sl-r09-gdi02/NATIVE-ACTIONS.json).

DEP-01 bridge/Create/multipart, DEP-02 import mapping/mixed validation/ack,
DEP-03 dirty/snapshot/persistence, DEP-04 preview adapter, DEP-05 actual result
Nest/export/playback vẫn OPEN và có owner/master routing trong coverage.
Plan18 hoàn thành verification/review của supported slice; không tự mở rộng sang
các subsystem này, Reports hay advanced Craft. Next implementation priority là
bridge/import flow (DEP-01/02) để các màn thiếu có dữ liệu thật; cần scoped plan riêng.

## Fresh report checks

[Manifest check](../../../debug_output/qt-sl-r09-gdi02/manifest-verify.json):
274hashed files/124local links/17states PASS at03:00:28Z, before this receipt paragraph.
[Approved integrity](../../../debug_output/qt-sl-r09-gdi02/approval-verify.json):10baselines PASS.
[Browser](../../../debug_output/qt-sl-r09-gdi02/BROWSER.json):3pages/82images,
no broken images/errors/overflow;3rendered PNGs opened. Final manifest/link check
after checkpoint is recorded separately. None of these checks grants design approval.
