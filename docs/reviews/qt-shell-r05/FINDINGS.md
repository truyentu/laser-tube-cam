# Qt footer / Results — R05

Đã sửa trực tiếp Qt. Design authority vẫn là [registry](../../APPROVALS.md) chọn
[SL-R02-P1](../../approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json), manifest SHA256
`2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Approved/prepared bytes không đổi. R05 là evidence implementation, không phải approval mới.

Binary Debug / Machine OFF:
`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe`, SHA256
`8212b477dda88fbb3f0da67db010557109207f2403e07d4741ce935243d0d37b`.
Không sửa product source sau BUILD02. [Review](REVIEW.html), [evidence](EVIDENCE.json),
[app thật](DESKTOP.html), [desktop evidence](DESKTOP-EVIDENCE.json).

## Thay đổi và nguyên nhân

- Footer: native QToolButton menu indicators đè Select/Sort vì không có vùng riêng.
  R02 chỉ có caret sau Sort. Suppress indicator và dùng live text qua painter cục bộ,
  căn Select x2 / Sort x53. QToolButton vẫn sở hữu menu, focus, keyboard và accessibility.
- Results: bỏ màu xanh sai thành #222; tách tên 10px và Fresh/Stale 9px khi paint,
  giữ full DisplayRole, stable IDs, tooltip, flags và native table selection/input.
  Cumulative rounding theo widths đo từ frozen browser làm mép cột gần reference hơn.
- Checkbox: painter cục bộ cho Library QCheckBox và table indicators, blue checked /
  rounded unchecked. Library vẫn là QCheckBox thật; không thay checked scope/model.
- Status: màu #222 theo source. Giữ wording trung thực “Review fixture / clean”,
  không đổi thành “Project saved” khi chưa save. Không sửa engine, revisions hoặc capability guards.

Product files: MainWindow.cpp, NestingResultsWidget.cpp, PartsListWidget.cpp và
LibraryCheckBox.h. [Diff](../../../debug_output/qt-shell-r05/PRODUCT.diff) so archived a298.
Inline review không thấy behavior blocker mới trong fresh states đã kiểm; không delegated review.
Windows font/DPI/deployment trên máy khác chưa kiểm.

## Đối chiếu thực tế

Đã mở đủ **9 actual clients 1366×768 / DPR1**, **5 exact dialog pairs**, 8 regional
triplets, 2 full-workspace pairs và 2 individual OCCT framebuffers. Frozen workspace.png
là authority; closed-rB reference là supplementary rendering từ unchanged frozen source,
không phải newly approved PNG/state. Normal OCCT diagnostic cylinder được xem riêng;
capture-only schematic không là production geometry hoặc solver result.

| Vùng | Kết quả quan sát | Chưa khép |
| --- | --- | --- |
| Footer | Hết caret đè chữ; có đúng Select và Sort ▾; vị trí gần R02 | Fine glyph/raster và baseline còn khác |
| Results | #222, tag nhỏ, checkboxes và columns gần source hơn; selected row giữ white text/brown background | Fine glyph/checkbox offset khoảng pixel, header/row edges; selected-stale tag palette chưa sửa/visual QA |
| Library checks | Rounded gray unchecked / blue checked gần browser; hit testing bật/tắt thật | Focus raster và subpixel edge còn khác |
| Editor / Engrave / Invalid / Assign / No selection | Hierarchy, 8 layers, controls, disabled/invalid state giữ nguyên | Fine typography/control/footer raster còn khác; chưa cho whole-dialog PASS |
| Shell / cards / context | Panel/ribbon hierarchy giữ nguyên | Thumbnail shape/placement, demand-label spacing, disclosure/scrollbar pixels và small shell rounding còn lệch |
| Status / log | Body color đúng hơn; nội dung thật được giữ | Khác fixture wording/alignment/log semantics; không fake saved/solver events để khớp PNG |
| Scene / capabilities | Shared diagnostic data; actual OCCT xem riêng | SVG/Qt curve raster khác; unavailable capabilities vẫn disabled so frozen demo enabled |

Strict whole-dialog/full-workspace visual gate **FAIL** cho residual trên;
implementation và engine acceptance **OPEN**. Không sửa screenshots, mask controls,
tăng tolerance hoặc dùng build/tests/hash để cấp visual PASS.

Mean RGB delta chỉ diagnostic: footer 8.8149→7.1916; part-context Results
7.9290→7.1560; result-context Results 9.8053→8.7206; Library check crop
7.8535→0.7549. Status metric tăng 4.0672→4.3841 do text/render/wording khác;
không chọn metric làm tiêu chuẩn nghiệm thu. [Metrics](../../../debug_output/qt-shell-r05/METRICS02.json).

## Behavior / desktop / integrity

BUILD02 exit0; **60/60 relevant CTests PASS**, [test log](../../../debug_output/qt-shell-r05/TEST02.log).
[Common context](../../../debug_output/qt-shell-r05/COMMON-CONTEXT02.json) xác minh 4 states:
D100/t2/L100, pA/pB, c1L1/c2L2/c3L8, selected c1 hoặc result rB, viewL1,
clean/content revision0, Fresh placements1/2/2 và rA locked. Data/guard PASS không là pixel/engine PASS.

Final-hash desktop **26 actual PNGs / 23 guarded receipts / 1 literal filename input**;
đã mở từng PNG. Số ảnh không bằng số scenarios.

- Select/Sort mở menu thật và Escape đóng; footer Select all tạo 1 selected contour.
- Editor 8 layers mở/Cancel; quay lại clean empty main.
- QA DXF import 1 L1 hole/Craft0. Selected1 và All1; L1 no-op/disabled Apply; đủ8 targets.
- TargetL2 preview1change; Apply L1→L2, Craft0→1, giữ1selection/viewL1.
- Reopen BeforeL2/pendingL1; Cancel giữL2/Craft1.
- New Library checkbox off/on giữ selection, binding và Craft1.

Selected0/filter/stale/locked và post-Apply no-op/disabled-click desktop branches chưa lặp;
normalized captures/tests/evidence hash trước giữ riêng. Multi-part/result adapters vẫn thiếu.
Ctrl+O không mở Open dialog; capture12 found0. Fresh main13 rồi File/Import legacy DXF
phục hồi, không replay shortcut hoặc đổi guard/security. Native screenshot timeout **NOT_FIXED**;
Pillow/GDI hoạt động. Prior Close03 đã gửi, afterPNG04 thiếu; fresh exact-app list/process absence
đã xác minh trước relink. Failed receipt giữ nguyên. Python diff stdout lỗi cp1252 sau khi ghi
PRODUCT.diff; đọc UTF8 lại thành công, không phải source Unicode corruption.

Browser wrapper QA: 3 pages / 41 images load, local links và outer overflow PASS;
đã mở 3 browser screenshots. Lần chạy browser trong sandbox bị GPU process crash /
Browser disconnected; log được giữ. Chạy lại cùng local review bằng runtime desktop
được phép ngoài sandbox đã thành công, không đổi security hoặc browser settings.
Hash/link/approval receipts nằm ở debug_output/qt-shell-r05/FINAL-GATES-R05.json.

## App cuối / bước tiếp theo

Ảnh cuối [desktop31](../../../debug_output/qt-shell-r05/desktop-31-checked.png),
**2026-11-12T00:08:44.520322+07:00**: dirty agent QA triangle, 1checked part/demand1,
1holeL2, 1selected, viewL1, Craft1, 0results, identityexpanded, stopped/no modal/job/previewdata.
App để mở, không input sau31; không relink khi còn chạy. Fresh list/capture/view trước input.

Tiếp tục đo/sửa Results header/checkbox/row pixel offsets và selected-stale tag palette,
rồi Library thumbnail/demand spacing. Mỗi hash mới cần capture/QA mới. Fine dialog/context
edges vẫn ở backlog visual. Save/Open coordinator/LTCP/Reports/advanced Craft/engine adapters
là scope riêng; chưa bắt đầu. Không agents, commit/worktree, delete/move/cleanup hoặc system changes.
