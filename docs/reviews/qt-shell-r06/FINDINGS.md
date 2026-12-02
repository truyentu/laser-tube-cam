# Qt Results / Library — R06

Đã sửa trực tiếp Qt theo [registry](../../APPROVALS.md) chọn
[SL-R02-P1](../../approved/TK-LAYERS-008/SL-R02-P1/BASELINE.json), manifest SHA256
`2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010`.
Approved/prepared bytes giữ nguyên. R06 là evidence implementation, không phải approval mới.
[Review](REVIEW.html), [manifest](EVIDENCE.json), [app thật](DESKTOP.html),
[desktop evidence](DESKTOP-EVIDENCE.json), [plan17](../../plans/qt-cam/17-results-library-fidelity.md).

Final Debug / Machine OFF: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r06.exe`,
SHA256 `57167c493e33879402be8cc065fe64c4f5bec88ed0c3b5b86e5b0083c3c27ebc`.
Không sửa product source sau BUILD-final02. App R05 đang có dữ liệu chưa lưu;
automatic approval review chặn Close trước input. Không retry; dùng existing CMake
output-name option build R06 riêng. Executable R05/hash8212 và trạng thái app được giữ nguyên.

## Thay đổi trực tiếp

- Results: header26px, mép trái section theo border-collapse của frozen source;
  checkbox12×13/radius2.5 và offsets mới; selected Stale tag #ffe0a1, unselected #a95f19.
  Giữ native table flags/roles/selection/input, DisplayRole và tooltips.
- Library: thay ellipse/polygon bằng glyph U+25D2, Cambria Math50px, rotate−28°;
  vị trí purple bounds [37,212,72,247] khớp exact R02 trong fixture chung.
  Live QLabel text dùng15px line boxes/fractional origin; count11px và Requested width
  đo theo font giúp demand input về x156. Native quantity capability guard giữ nguyên.
- Chỉ capture fixture stale mới chọn rA table row theo controller context và hiển thị
  diagnostic Library cards; không thay core revision/stale logic hoặc engine capability.
- Desktop helper thêm explicit fixed r02/r06 selector: một invocation chỉ nhận đúng
  một executable. Old-build snapshots/foreign paths bị từ chối. Không mở rộng TubeKit scope.

[Product diff](../../../debug_output/qt-shell-r06/PRODUCT.diff) so preserved R05 và
LibraryCheckBox.h đã được đọc inline; không thấy behavior blocker mới trong states đã kiểm.
Không agents. Font availability/DPI/deployment trên máy khác chưa kiểm.

## Ảnh đã xem và residuals

Đã mở **10 actual clients1366×768/DPR1**, **5 exact dialog pairs**, **4 regional triplets**,
**2 full-workspace pairs**, selected-stale Results pair và **2 individual OCCT framebuffers**.
Exact frozen workspace.png là authority; closed-rB là supplementary unchanged frozen-source
rendering, không phải newly approved PNG. Actual OCCT diagnostic cylinder được xem riêng
với capture-only schematic; không là production solver/geometry acceptance.

| Vùng | Quan sát R06 | Còn lại |
| --- | --- | --- |
| Results | Header/row/column boundaries gần R02 hơn; Stale palette đúng intended state | Fine glyph/check outline và raster còn khác |
| Library | Thumbnail shape/placement, line heights, count và demand spacing gần exact R02 rõ rệt | Fine text/check focus edges; glyph phụ thuộc font Windows |
| 5 dialogs | Hierarchy,8layers, selected/disabled/error state giữ nguyên | Fine field/footer typography và control-edge raster chưa khớp hoàn toàn |
| Context/footer/shell | Không thay hierarchy/ribbon/panels, giữ sửa các vòng trước | Disclosure/scrollbar, small glyph/rounding và một số shell edges còn khác |
| Status/log/capabilities | Nội dung thật và capability guards được giữ | Không fake saved/solver event hoặc bật unsupported controls để khớp demo |
| Scene | Cùng diagnostic data/context, actual OCCT xem riêng | SVG/Qt scene raster khác; production result adapter chưa có |

Strict whole-dialog/full-workspace visual gate **FAIL**; implementation/engine acceptance
**OPEN**. Không sửa approved screenshots, mask controls hoặc tăng tolerance để PASS.
Mean RGB diagnostics: part-context Results9.2575→2.9997; Library8.9143→0.9680,
không dùng làm acceptance. [Metrics](../../../debug_output/qt-shell-r06/METRICS-final02.json).

## Verification và desktop

[BUILD-final02](../../../debug_output/qt-shell-r06/BUILD-final02.log) exit0;
[60/60 relevant CTests PASS](../../../debug_output/qt-shell-r06/TEST-final02.log).
Desktop-helper tests RED3→GREEN **33/33**, gồm build isolation/CLI/foreign-path guards;
[verified log](../../../debug_output/qt-shell-r06/HELPER-VERIFIED.log). Một log qua PowerShell
Tee từng báo exit1 do stderr dù unittest OK; proper subprocess run sau đó exit0.
[Common fixture](../../../debug_output/qt-shell-r06/COMMON-CONTEXT-final02.json) kiểm 4 states:
D100/t2/L100, pA/pB, c1L1/c2L2/c3L8, selection hoặc rB context, clean revision0,
placements1/2/2, rA locked. Stale fixture content/Craft1, A+B stale, C fresh.
Data/guard PASS không là pixel/capability/engine PASS.

Final-hash desktop **22 actual PNGs / 19 guarded receipts / 1 literal filename input**;
từng PNG đã mở. Editor8/Cancel; QA DXF1L1hole/Craft0; checkbox off/on;
Select all→1selection; Selected1/All1/L1 no-op/disabledApply;8targets;
L2preview1→ApplyL1toL2/Craft0to1; reopenBeforeL2/pendingL1Cancel giữ L2/Craft1.
Sort/Escape, Selected0/filter/stale/locked và postApply no-op/disabled-click desktop chưa
lặp; normalized/tests/priorhash giữ riêng. PNG17 thiếu do Process popup quá nhỏ sau
input đã gửi; fresh list/main18 phục hồi, không replay hoặc đổi guard/security.
Native screenshot timeout **NOT_FIXED**; Pillow/GDI hoạt động.

## Điểm dừng

Ảnh cuối [desktop26](../../../debug_output/qt-shell-r06/desktop-26-cancelled.png):
dirty agent QAtriangle,1checkedpart/demand1,1holeL2,1selected,viewL1,Craft1,0results,
identityexpanded,stopped/no modal/job/previewdata. Cả R05/R06 để mở; không input sau26.
Timestamp trong desktop manifest. Fresh list/capture/view trước input; không relink
executables đang chạy hoặc đóng dirty apps. Không pending build/test/capture jobs.

Tiếp theo trong scope fidelity: đối chiếu/sửa fine dialog field/footer text và control
edges, rồi disclosure/scrollbar/context pixels; giữ truthfulness/capability/scene limits
riêng. Hash mới cần build/capture/desktop QA mới. Save/Open coordinator/LTCP/Reports/
advanced Craft/production adapters chưa bắt đầu. Không commit/worktree/delete/move/
cleanup/system/provider/credentials/security/hardware/export changes.
