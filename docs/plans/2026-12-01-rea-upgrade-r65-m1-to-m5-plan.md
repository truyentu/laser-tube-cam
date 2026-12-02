# Kế hoạch Triển khai `r65` (`r65-M1 → r65-M5`) từ Ma trận Đối chiếu Thực chứng `REA ↔ r64`

- **Ngày lập kế hoạch:** `2026-12-01` (`Asia/Bangkok`)
- **Tài liệu nguồn được duyệt:** [2026-12-01-rea-vs-r64-upgrade-gap-matrix.md](../reviews/qt-wave10/2026-12-01-rea-vs-r64-upgrade-gap-matrix.md)
- **Đích nhị phân mới:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r65.exe` (`-DLTC_UI_OUTPUT_NAME=laser-tube-cam-ui-r65`, bảo toàn nguyên vẹn từng byte toàn bộ `59` nhị phân lịch sử `r49..r64.exe`, `BUILD_MACHINE_MODE=OFF` theo `ADR-001`).
- **Cổng hồi quy bắt buộc:** `100% PASS` toàn bộ `920` CTest hiện hữu (không chỉnh sửa hay làm yếu bất kỳ CTest cũ nào) + bộ kiểm thử mới `ReaUpgradeR65.*` + `inspire.mjs verify` đạt `16/16 PASS`.

---

## 1. Đối chiếu Hợp đồng Kiểm thử Hiện hữu (`920/920` CTest) & Giải pháp Kiến trúc Sạch

1. **`test_dxf_reader.cpp:110` (`ImportCircle`) & `test_cam_curve_provenance.cpp:272` (`BulgedPolylineIsNotSilentlyConvertedToStraightSegments`):**
   - Giữ chế độ mặc định của `DxfReader{}` (36 điểm preview thô trên `DxfEntity::points`) và `DxfImportStage{}` (strict provenance không tự động giải mã bulge khi chưa bật cờ) để bảo toàn `100%` CTest cũ.
   - Bổ sung `DxfReader(double arcSagittaMm)` / `setArcSagittaMm(0.005)`, lưu đầy đủ `rawVertices` + `vertexBulges` trong `DxfEntity`, giải mã chính xác phân đoạn `LWPOLYLINE` có `bulge != 0` thành `SourceArc2D` + chia cung thích nghi `sagitta <= 0.005 mm` ($\Delta\theta = 2\arccos(1 - 0.005/R)$) qua `DxfImportStageOptions{.decodeBulgedPolylines = true, .arcSagittaMm = 0.005}` nối trực tiếp vào `WrappingPartDialog` (`parseAndMeasureWrappingDxf`) và `TwoDEditingDialog` (`importDxfFromPath` / `openImportDxfInto2D`).
2. **`test_g3_reconstruction.cpp:242` & `test_cam_curve_provenance.cpp:51,84,293` vs `C4-01` (`Exterior Chirality`):**
   - Luồng import provenance mức thấp `prepareDxf` (`hasEndCutoffs == false` & `compensateExteriorChirality == false`) giữ nguyên tọa độ biểu đồ gốc `(x, s)` để bảo toàn `G3Dxf.*`, `CamCurve.*` và 3 gói UI baseline (`Craft Viewport V1`, `G4 Export`, `View Group`).
   - Luồng bọc ống thực tế `WrappingPartDialog` / `createWrappingPart` (`hasEndCutoffs == true`) và cờ `ImportedGeometry::compensateExteriorChirality = true`, cùng `generateDrawTextGlyphContours` (`PC-04`) và `buildVectorTextContours2D` (`QuickCreatePart`) áp dụng `camSurfaceExteriorChirality(profile, face) ∈ {+1, -1}` (lật `s' = 2·s_center - s` khi `chirality < 0`, bảo toàn tọa độ dọc `X` để `DxfWrapTest.WrapWithAlignment` giữ `avgX == 205.0`).
3. **`test_part_draw_spec.cpp:215,327` vs `C4-04` (`SmartSharpVGroove`):**
   - Rãnh cắt thật (`!v->isMark`) bắt buộc `bottomClearanceMm >= 0.2 mm` (giữ bản lề uốn an toàn không đứt rời bụng ống), trong khi nét khắc dấu `v->isMark == true` giữ `bottomClearanceMm >= 0.0 mm` (bảo toàn `ValidSharpVGroovePlaneCutAndArcEnd`).
   - Mở biên `leftAngleDeg`, `rightAngleDeg` lên `<= 86.0°` (và `vAngleDeg <= 172.0°` cho `Round`/`CutBottom`/`BottomReleaseHole`, giữ `< 160.0°` trên `Sharp` khớp `test_part_draw_spec.cpp:327`), siết `bendKFactor ∈ (0.0, 1.0]`.
4. **`test_full_product_rc_burnin_r64.cpp:441`, `test_merge.cpp:119`, `test_manual_merge_ui.cpp:82,166,173`, `test_view_pseudo.cpp:35,117` vs `C3-05` (`AutoMerge` NC Export):**
   - Mặc định `PostProcessorOptions::enableMergedResultExport = false` giữ nguyên thông báo chặn trên `buildResultExportSummary` / `buildJobPreview` mặc định để bảo toàn `100%` các CTest cũ và frozen baseline `Manual Merge`.
   - Khi bật `enableMergedResultExport = true` (tích hợp checkbox trong `PostProcessorDialog` và `compileG4Gcode`), `buildJobPreview` / `assembleCamJob` / `CustomPostProcessor::generateFromCamJob` biên dịch đầy đủ `ResultMergeGroup`: gắn `MicrojointGap` + `cutoffLayerId` lên mọi `internalCutoffs` giữ dính các chi tiết ngắn và dời đường Cutoff cắt đứt cuối nhóm xuống cuối cùng của nhóm.

---

## 2. Năm Milestones Thực thi Theo Chu trình TDD (`RED → GREEN → REFACTOR`)

- **`r65-M1`:** `QSurfaceFormat` an toàn iGPU (`main.cpp`), singleton `Aspect_DisplayConnection` + `OpenGl_GraphicDriver`, chặn `MustBeResized`/`Redraw` khi `width() < 2 || height() < 2 || isMinimized()` (`pendingResize_`), tái sử dụng `AIS_Shape` trong `applyDynamicSimulationPose`, liên kết `TKDEIGES` + `IGESControl_Reader` nạp mỏ cắt `.igs`/`.iges`.
- **`r65-M2`:** Chuẩn hóa toàn bộ `34/34` model đầu cắt Raytools trong `system_config.cpp` khớp `< 1e-6 mm` với `CuttingHeadConfigParameter.xml`; mở rộng quét đa tầng nón cụt & trần làm mượt pháp tuyến `smoothMaxAngleDeg = 30.0°` trong `PartCorrectionProducer.cpp` / `cam_surface.cpp` cho toàn bộ tiết diện thép hình hở (`Channel`, `HotRolledChannel`, `CSteel`, `Angle`, `TSteel`, `HBeam`).
- **`r65-M3`:** Cài đặt `camSurfaceExteriorChirality` trên đủ `13/13` tiết diện cho `DxfWrapStage`, `DrawText` (`PC-04`) và `QuickCreatePart`; chia cung DXF `sagitta <= 0.005 mm` + giải mã `LWPOLYLINE` `bulge != 0` -> `SourceArc2D` + sửa ánh xạ trục `(x_dxf -> sMm, y_dxf -> xMm)` trong `TwoDEditingDialog::importDxfFromPath`; chặn biên cánh dốc `HotRolledChannel` (`cam_surface.cpp:51`); cập nhật biên V-Notch (`>= 0.2 mm`, `<= 86°`, `bendKFactor <= 1.0`) và `tol::chordEngrave = 0.01`.
- **`r65-M4`:** Cổng an toàn máy tiền xuất G-code trong `CustomPostProcessor::generateFromCamJob` (`ChuckAvoid` `headChuckDeadZoneMm`/`tailChuckDeadZoneMm`, `enableRotaryAngleLimit` `[-360°, +360°]` + `autoUnwindAtSafeY`, `AxisLimits` `maxVerticalY`/`maxAxialX`, kẹp tốc độ góc `maxRotaryDegPerSec`), `PostControllerDialect` (`Standard4AxisXYZA` vs `Empower4AxisYXZU` + `rotarySign`), lọc trùng sau lượng tử hóa `10^-decimals` (`GCodeFilterSamePoint = 0.001 mm`), nén điểm thẳng hàng 4D (`GCodeFilterByLineAcc = 1e-6 mm`), tùy chọn `enableFlyCutFastSync` / `enableFlyMicrojoint` / `emitNoRetraceM311` / `perBarProbingMacro`, và xuất NC cho `ResultMergeGroup` (`enableMergedResultExport`).
- **`r65-M5`:** Tích hợp tĩnh `HiGHS v1.9.0` (MIT, `EXCLUDE_FROM_ALL`, `threads = 1`, `random_seed = 0`, `time_limit = 0.50s`) + tiền tính ma trận bước tiến `SegsInfo` và Pricing DP có `TailSlot`, khởi tạo warm-start bằng nghiệm FFD của `r64` trong `src/core/nest_solver_highs.{h,cpp}` & `result_workflow.cpp`.
