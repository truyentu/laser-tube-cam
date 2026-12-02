# Qt Settings/Layers — font nhỏ và Library glyphs R04

Direct Qt candidate, Debug / Machine OFF. Implementation acceptance **OPEN**;
strict whole-dialog/full-workspace visual gate **FAIL** cho các residual dưới đây.
Design authority vẫn là [registry](../../APPROVALS.md) chọn
[SL-R02-P1](../../approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json), SHA256
`2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Approved/prepared bytes không đổi. R04 là evidence implementation, không phải design revision mới.

Binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`, SHA256
`a2981a5c6b73525498a94ce3b5128ab59398e1ef5cdde39a992835f83522dc07`.
Không sửa product source sau final03. [Evidence](EVIDENCE.json) ghim source/captures/checks;
[review](REVIEW.html) chứa exact pairs/triplets; [desktop](DESKTOP.html) chứa actual app PNGs.

## Sửa trực tiếp và nguyên nhân

`src/ui/LayerContextWidget.cpp`: dùng `PreferVerticalHinting` và draw origin
`(0.25, -0.25)` cục bộ cho live context text. Probe Windows font backend trên
800 variants / 5 strings cho thấy lựa chọn này cải thiện cả 5. Giữ nguyên wrapping,
line boxes, QLabel text/accessibility, disclosure và selection/readiness guards.
Probe offscreen ban đầu chỉ hiện ô vuông do font backend đã bị loại; không dùng
kết quả đó làm bằng chứng font match.

`src/ui/PartsListWidget.cpp`: Chromium platform-font inspection trên unchanged
frozen HTML xác định fullwidth `＋` dùng Microsoft YaHei, `▰` dùng Cambria Math,
arrow và small `+` dùng Segoe UI. Chỉ định các font cục bộ; stock small plus là
label riêng; chỉnh vị trí/kích thước theo target. Child labels transparent với
mouse; QToolButton vẫn sở hữu input/focus/capability và có accessible names.
Không dùng screenshot pixels trong product, không thêm font/dependency hoặc đổi OS.

Inline review diff so archived0c9 và đọc code layout/guards: không tìm thấy behavior
blocker mới trong hai file sửa. Font family phụ thuộc font cài trên Windows máy này;
chưa xác minh deployment trên máy thiếu Microsoft YaHei/Cambria Math. Không có delegated review.

## Đối chiếu đã xem

9 actual full clients cuối ở **1366×768 client / DPR1**, 5 exact frozen dialog pairs,
2 context triplets, 2 toolbar triplets và 2 full-workspace pairs đã mở trong ongoing run.
Hai OCCT framebuffer PNG riêng cũng đã mở; chúng hiển thị diagnostic D100 cylinder,
khác capture-only schematic. Đây không chứng minh production geometry/solver result.

| Vùng | OBSERVED ở candidate | Gate còn lại |
| --- | --- | --- |
| Part Current context | Width/edges các dòng nhỏ gần R02 hơn; labels, swatches, preview wrapping và disclosure giữ vị trí | Fine glyph raster, triangle shape/placement và scrollbar end pixels còn khác |
| Result Current context | Placements/repeats/order và small text gần source hơn | Export/Sort vẫn disabled theo capability thật trong khi frozen demo enabled; full state chưa cùng capability |
| Library tools | Fullwidth plus và stock/result glyph shapes/positions gần R02 hơn | Result glyph màu disabled; fine stock-plus/edge raster chưa trùng tuyệt đối |
| Editor / Engrave / Invalid | 8 rows, fields, protected Engrave, invalid red field/message và footer giữ hierarchy | Small text weights/raster, minor control edges; Invalid Qt có caret do focus. Không tự bỏ qua toàn dialog |
| Assign / No selection | Radio, chevron, summaries, actions và disabled states giữ hierarchy | Fine caption/footer glyph/control raster vẫn khác |
| Inherited shell / Results / footer | Ribbon groups, panels, playback, columns và layer strip tồn tại | Checkbox rendering, text/column edges và footer Select/Sort arrows còn lệch/đè chữ; status/log presentation khác reference |
| Viewport schematic | Cùng profile/contour bindings/selection/result context chẩn đoán | Qt/SVG curve edges khác; real OCCT cần nghiệm thu riêng |

Regional mean RGB delta giảm như sau; đây chỉ là diagnostic, không có acceptance threshold:

| Region | Prior0c9 | Final a298 |
| --- | ---: | ---: |
| Part context | 5.7128 | 2.1263 |
| Result context | 6.6763 | 2.6386 |
| Library toolbar | 8.5082 | 4.1940 |

Exact frozen `workspace.png` vẫn là authority. Closed-rB comparison là supplementary
rendering từ unchanged frozen HTML, **không phải newly approved PNG/state**.
Không sửa screenshots, mask controls hoặc tăng tolerance để cho qua.

## Behavior, fixture và desktop

Final03 build exit0 và **60/60 relevant CTests PASS** trong ongoing run;
[test log](../../../debug_output/qt-layers-edge-r01/TEST03.log).
[COMMON-CONTEXT03](../../../debug_output/qt-layers-edge-r01/COMMON-CONTEXT03.json)
kiểm tra lại 4 workspace states: D100/t2/L100, pA/pB, selected c1 hoặc none/rB,
c1L1/c2L2/c3L8, active viewL1, clean/content revision0, Fresh placements1/2/2,
rA locked; all interaction checks pass. Fixture data/guards PASS không là pixel/engine PASS.

Final-hash desktop: **20 actual PNGs / 18 guarded receipts / 1 native literal filename input**.
Mỗi PNG thành công đã mở. Số ảnh/receipts không bằng số scenarios.

- Project layers mở 8 layer; Cancel trả về clean empty main có cùng PNG hash trước mở.
- Existing QA DXF import 1 L1 hole; identity expanded hiện Craft0; collapse hoạt động.
- Selected0 disabled Apply; All1/L1 no-op; đủ 8 targets; L2 preview 1 change.
- Apply L1→L2; disclosure giữ collapse qua refresh; mở identity thấy Craft1.
- Reopen Assign, All hiển thị BeforeL2/pendingL1; Cancel giữ L2/Craft1.

Không lặp positive-selected/filter/stale/locked desktop branches hoặc post-Apply
no-op/disabled-click; tests và evidence binary trước giữ riêng. Native sky screenshot
timeout **NOT_FIXED**; đang dùng Pillow/GDI. `sky` hỗ trợ launch/list và literal filename.
Accessibility focus báo owned dialog; caret/focus filename được kiểm bằng ảnh GDI.

Recovery: Process input13 đã gửi nhưng after-capture bị guard từ chối vì popup109×28
quá nhỏ. Fresh list → main capture14 có pinned popup → popup input15 mở Assign.
Giữ failed receipt; không replay click, đổi guard/security hoặc ACL.

## App cuối và resume

Ảnh cuối [desktop24](../../../debug_output/qt-layers-edge-r01/desktop-24-final-cancel.png),
**2026-11-11T23:16:25.834292+07:00**. App để mở: dirty agent QAtriangle,
1 checked part/demand1, 1holeL2, 0 selected, viewL1, Craft1, 0results, identity
expanded, stopped/no modal/job/previewdata. Không có input sau24. Fresh list/capture/view
trước input tiếp; không relink khi QA app còn chạy.

Bước correction tiếp theo trong scope: footer Select/Sort arrows và inherited
Results/shell text/control edges, đo exact R02 từng vùng trước sửa. Giữ disabled
capabilities trung thực. Mọi hash mới cần build/test/capture/inspection/desktop QA riêng.
Multi-part/demand/persistence/result adapters, Save/Open/dirty coordinator/LTCP,
normal-arc/Reports/advanced Craft và engine acceptance là scope riêng, chưa bắt đầu.
Không solver/hardware/export, agents, commit/worktree, cleanup/delete/move hoặc system changes.
