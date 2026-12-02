# UI fidelity incident — R01 drift và implementation gap

2026-11-10, Asia/Bangkok. User báo UI khác draft/approved và yêu cầu dùng Computer Use hoặc tương đương để so sánh. **VISUAL_REGRESSION_CONFIRMED; SL-R01-P1_REQUIRES_REVISION; QT_VISUAL_UNVERIFIED.** Đây là audit, không approval hoặc tuyên bố đã sửa UI.

[So sánh ảnh](COMPARISON.html), [evidence pins](EVIDENCE.json), [fidelity gate](../../../ui-inspire/UI-FIDELITY.md).

## Đã xác minh trực tiếp

Ảnh user gửi là HTML **Settings/Layers R01 review fixture**: nhãn Layers review/NOT REVIEWED/Review fixtures và controls khớp prototype trong package SL-R01-P1. Không phải bằng chứng Qt đã triển khai Settings/Layers. Lượt trước không sửa `src/`; không có exact approval cho R01.

Đã mở riêng ảnh **approved B07 part-context** và **R01 workspace**, cả hai1366×768, cùng màn shell nhưng khác fixture/context. Vì vậy so sánh này xác nhận shell drift; không phải same-state scene/pixel acceptance. Registry chọn TK-MAIN-001-B07-R01-P1; part-context thuộc chín Main states đã duyệt. B07 exact empty layout vẫn excluded/OPEN.

| Vùng | Approved B07 đã nhìn / CSS | R01 đã nhìn / CSS | Kết luận |
| --- | --- | --- | --- |
| Ribbon | View / Part correction / Graphic process / Nest / Sort / Process / File / Help; 105px | Selection / Parts fixture / Project settings / Explicit stages / Snapshot; 99px | FAIL: thay shell/group/order ngoài scope Settings/Layers |
| Library | 296px, Add/stock tools, part cards/demand, context inspector | 266px, header/list/context/bindings cards; mất tools/quantity placement cũ | FAIL: thay hierarchy và geometry |
| Layers | Narrow27px; compact swatches | 78px; labels/header/View only/settings | FAIL: width/presentation bị thiết kế lại. Catalogue10→8 riêng là user choice, không gây quyền thay shell |
| Center/bottom | Viewport có playback strip; Results/Log bên dưới127px, approved columns stock/remnant/utilization | Không playback strip; bottom152px, table columns/state mới và Messages | FAIL: mất controls, đổi placement/columns ngoài delta |
| Icons/scene | Existing SVG ribbon/contour-only schematic/selected indicators | Unicode glyph ribbon, shaded slab/colored feature schematic | FAIL ở chrome/icon; scene khác fixture không dùng làm pixel verdict |

Các số trên lấy từ CSS pinned và ảnh đã mở; không phải measurement Qt. Không coi metadata content khác của fixture là lỗi engine.

## Qt code audit và Computer Use

Đã đọc MainWindow/RibbonToolbar/RibbonToolbarLayout/LayerPanelWidget/LayoutDiagnostics và Qt binding plan. Code hiện có: extra native File/Edit/View/Tools/Help menu; startup maximise; adaptive ribbon có thể collapse Graphic process; left dock260, right dock34; swatches18×18 và palette khác approved; Results dock120 và log tab. Chúng cần mapping/verification, không tự chứng minh exact Qt pixels từ code. `LayoutDiagnostics.cpp` chỉ ghi geometry JSON, không snapshot hoặc baseline assertion. Existing plan Q7 đã nhắc screenshot comparison cuối kỳ, nhưng chưa có per-state gate/region mapping chống drift ngay từng slice.

Computer Use `@oai/sky` initialized và list apps/windows thành công. Trước launch không có Qt CAM window; Chrome đang mở Settings/Layers R01, TubeKit vẫn tồn tại. Đã launch **pre-existing** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui.exe`, chọn đúng title laser_asking từ returned window objects. Binary last-write **2026-11-08 02:54:47 local**, không phải build mới; cache BUILD_UI=ON, BUILD_MACHINE_MODE=OFF. Có main window và process console. Không build hoặc nhập/click app.

Hai `get_window_state(include_screenshot:true)` attempts, lần hai sau fresh `list_windows/get_window`, đều lỗi **`window capture timed out: timed out waiting on channel`**. Không có usable Qt PNG hoặc screenshot ID để input. Dừng route capture theo recovery guidance; không fake screenshot, không dùng stale handles để thao tác, không đổi security/UAC/helper/provider. Bản Qt mới mở được để lại, chưa có user data hoặc native app commands gửi qua agent; không force-close. Không auto-review rejection. Đây là capability failure, không permission denial.

Không thao tác TubeKit; last historical frame28 vẫn22:07:09. Không native source observation mới. B06 Documents export giữ nguyên. Actual Qt visual/scene/menu/modal behavior **UNVERIFIED**; không được dùng bảng code audit làm bằng chứng đã khớp.

## Root cause và biện pháp đã áp dụng

1. R01 được author như một fixture shell mới, chưa kế thừa B07 markup/styles/groups. “Preserve hierarchy” trong authoring plan không chuyển thành explicit unchanged-region assertions.
2. QA48model/24scenario/13pointer tập trung behavior/guards/overflow. Các checks đó vẫn có giá trị nhưng không kiểm unchanged chrome/placement đối với approved target. Source images gần nhất không thay thế approved-to-candidate comparison.
3. Qt implementation trước UI Inspire chưa được nâng cấp theo selected baselines; kế hoạch mới và HTML QA không phải proof của Qt.

Đã bổ sung local AGENTS + runbook + Qt binding handoff bằng [UI fidelity gate](../../../ui-inspire/UI-FIDELITY.md). Tách behavior/hash/visual/engine verdict; yêu cầu same viewport/DPI/fixture, executable/baseline pins, images actually viewed, per-region/control mapping và fix→recapture trước UI completion. Không cho global pixel score tự pass hoặc update approved PNG để che drift. Mark R01 cần revision ở mutable entry/checkpoint; prepared/approved bytes giữ nguyên.

Trang COMPARISON đã render bằng existing Chrome helper ở1600×1000,6actions PASS (warning/findings và range input20→50), errors0/broken images0; screenshot [COMPARISON.png](COMPARISON.png) đã mở riêng. Đây là QA của trang audit, không phải bằng chứng Qt hoặc R01 fidelity PASS. Trang scroll chủ đích; ảnh B07/R01 original1366×768 được link trực tiếp để đọc chi tiết, không sửa bytes nguồn. Historical input pin của `docs/plans/qt-cam/04-qt-bindings.md` thay đổi có chủ đích do thêm gate; original pins/report không regenerate. Fresh integrity và intentional delta ghi riêng trong EVIDENCE.json.

**Next concrete correction:** R02 Settings/Layers bắt đầu từ selected B07 shell, chỉ thêm scoped editor/Assign/catalogue8; shell comparison trước editor regression suite. Sau exact review, Qt sửa theo từng mapped slice và chạy visual gate. Lượt audit này chưa dựng R02 hoặc sửa Qt; không tuyên bố UI đã khớp. Yêu cầu tìm cơ chế so sánh được xử lý bằng evidence comparison + acceptance policy; repair work được ghi riêng, không lẫn với QA cũ.
