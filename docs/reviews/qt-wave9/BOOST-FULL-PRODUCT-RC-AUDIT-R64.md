# Full-Product Release Candidate Audit (`r64`) — Cross-Subsystem Burn-In, 4-Axis G4/Post-Processor Pre-Hardware Gate & Large-Batch Stress

- **Ngày thực hiện:** `2026-11-29` → hoàn tất đồng bộ nghiệm thu `2026-12-01` (`Asia/Bangkok`)
- **Thiết kế kiến trúc đối chiếu:** [2026-11-29-full-product-rc-burnin-and-g4-post-gate-r64-plan.md](../../plans/2026-11-29-full-product-rc-burnin-and-g4-post-gate-r64-plan.md)
- **Kế thừa trực tiếp:** [BOOST-CONFIG-AND-REPORTS-1TO1-AUDIT.md](../qt-wave8/BOOST-CONFIG-AND-REPORTS-1TO1-AUDIT.md) (`r63`, đóng 100% `QT-G06` cùng toàn bộ `QT-G01..G04`, `QT-G07..G08`, `QT-G10`)
- **Ranh giới cơ khí & an toàn:** `BUILD_MACHINE_MODE=OFF` (`ADR-001` thuần 4 trục `XYZA`: đầu cắt thẳng đứng theo `+Y_cam`, cấm phát sinh lệnh nghiêng 5 trục `B`/`C`/`U`/`V`/`W`, thỏa `|pt.normal.x| < 1e-9` trên 100% mẫu xuất `.ltcp` G4, quỹ đạo mô phỏng và chương trình NC 4 trục).

---

## 1. Binary, Baseline & CTest Gate Summary

| Hạng mục | Giá trị xác thực thực tế | Kết quả |
| --- | --- | --- |
| **Release Candidate Binary (`r64`)** | `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r64.exe` · **`16,794,624` bytes** · SHA-256 `35CFA9D8A430236D2809450CF233CA4F5657F9B5F32F9C5A9F76850DE5A38A69` | **BUILT & VERIFIED** |
| **Baseline Binary (`r63` bảo toàn byte-for-byte)** | `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r63.exe` · **`16,292,352` bytes** · SHA-256 `B982F856FC7F1A5CA5D1C743F0F2AB19C5BE6C40AC42C29154A3527BA5F8EA6C` (cùng toàn bộ `r49..r62`, tổng `59` file `r*.exe` lịch sử nguyên vẹn) | **UNTOUCHED PASS** |
| **`BUILD_MACHINE_MODE`** | `out/build/windows-cam/CMakeCache.txt:21` → `BUILD_MACHINE_MODE:BOOL=OFF` | **PASS (`ADR-001`)** |
| **Full Repository CTest (`windows-cam`, Debug)** | `ctest --test-dir out/build/windows-cam -C Debug --output-on-failure` → **`920/920 PASS`** (`0` failed), bao gồm bộ kiểm thử RC mở rộng `RcBurnInR64.*` (**`7/7 PASS`**) | **100% PASS** |
| **Frozen UI Inspire Baselines (`16/16`)** | `node C:\Users\admin\.agents\skills\inspire\scripts\inspire.mjs verify --project .` → `"status": "PASS", "errors": []` trên toàn bộ `16/16` gói `docs/approved/**` | **16/16 PASS** |
| **Reference App & Process Hygiene** | Không can thiệp `TubeKit.exe` của user; khôi phục `Metric`/`Diameter` mặc định trong `QSettings`; `0` tiến trình `laser-tube-cam*`/`ctest*`/`*_tests*` còn chạy sau nghiệm thu | **CLEAN PASS** |

---

## 2. Root-Cause Findings & Cross-Subsystem Hardening Implemented (`Milestones 1 → 3`)

### 2.1. Milestone 1 — Cross-Feature Hardening Trên Toàn Bộ 13 Tiết Diện Chuẩn (`Closed` + `Open Profiles`)
1. **OCCT Seam-Crossing & Opposing Radial Rectangular Hole Classification (`src/geometry/occt/OcctTubeAnalyzer.cpp`):**
   - *Phát hiện:* Trên ống `Round` và `Ellipse` có lỗ chữ nhật xuyên tâm (`HoleSpec::Rect`) cắt qua đường sinh periodic seam `a = 0°` (kể cả lỗ rộng làm cung `U < 6.0 rad` hoặc hai lỗ đối xứng `a = 0°` & `180°` làm `U < π`), thành bên phẳng dọc trục ống (`|normal.X()| <= tol::parallel`) bị `classifyFaces()` gán nhầm thành `FaceClass::InnerTube` thay vì `FaceClass::HoleWall`.
   - *Khắc phục:* Kiểm tra chính xác tính đồng trục `GeomAbs_Cylinder` / `GeomAbs_Ellipse` quanh trục `X` kết hợp `!hasOuterBoundingPlane` trong `OcctTubeAnalyzer::classifyFaces()`, bảo đảm nhận diện chuẩn mọi lỗ rộng/đối xứng cắt qua seam trên cả `Round` và `Ellipse`.
2. **Disjoint Open-Profile Co-Edge (`Identical` & `Island`), Chống Cắt Phạm Phôi Chung Cạnh & Đồng Bộ Pháp Tuyến `PC-12..13` (`src/core/cam_surface.{h,cpp}`, `src/pipeline/PartCorrectionProducer.cpp`, `src/core/result_scene.cpp`, `src/ui/SimulationTrajectory.cpp`, `src/core/cam_job_consumer.cpp`):**
   - *Khắc phục:* Mở rộng `canCoEdgeJoin`, `canIslandCoEdgeJoin`, `facingCutoffLocalIds` và nội suy khoảng cách ngang gần nhất `normalizedLocalEndBoundsAt` cho biên dạng thép hình hở nhiều đoạn rời rạc (`HBeam` 3 đoạn/đầu, `TSteel` 2 đoạn/đầu, `Angle`, `HotRolledAngle`, `Channel`, `HotRolledChannel`, `CSteel`, `FlatSteel`); chặn gộp cạnh chung khi có bù mạch `Compensation > 0` và lược bỏ `LeadIn`/`LeadOut` trên cạnh phải đối diện phôi chung cạnh để tuyệt đối không cắt lẹm sang chi tiết kế tiếp; bổ sung `PC-12` chống va chạm cánh trên cho `TSteel` và hợp nhất `evaluateOpenProfileVectorNormal` cho toàn bộ 8 biên dạng hở xuyên suốt Simulation, G4 `.ltcp` và 4-Axis NC.
3. **Nested Hole Containment (`parentId`) & Thứ Tự Cắt `Mark (L8) -> Inner Hole -> Hole -> Outer Cutoff` (`src/geometry/occt/OcctPartBuilder.cpp`, `src/pipeline/SourceGeometry.cpp`, `src/ordering/ResultOrderOptimizer.cpp`):**
   - *Khắc phục:* Bổ sung kiểm tra bao hình đa giác 2D trải phẳng (kể cả lỗ lớn chiếm `> 50%` chu vi ống kín periodic) trong `SmartDraw` & `2D editing`, đồng thời nâng `LayerIntent::Engrave` (`L8`) lên `tier = 0` (`Mark`) trong `ResultOrderOptimizer.cpp` để lệnh `Sort` luôn bảo toàn nghiêm ngặt `Mark (L8) -> Inner Hole -> Hole -> Outer Cutoff`.
4. **Quy Đổi Đơn Vị `Imperial`/`Radius` Toàn Bộ `7/7 Add Part` + `Nest`/`AutoMerge`, Lưu `authoredAccuracy` Theo Từng Part & Tính Khả Nghịch `Part Thickness Differentiation` (`DrawPartDialog`, `CreateNestedHolesDialog`, `TwoDEditingDialog`, `ProfileSteelDialog`, `WrappingPartDialog`, `QuickCreatePartDialog`, `AddRailingPartDialog`, `StairRailingDialog`, `NestDialog`, `AutoMergeDialog`, `cam_path_scene.cpp`, `TubeViewerWidget.cpp`):**
   - *Khắc phục:* Hoàn tất nối `SystemConfig` (`Imperial`/`Radius`, nới nhãn `"inch"` không cắt chữ) trên trọn bộ hộp thoại tạo/sửa phôi & xếp phôi gồm `DrawPartDialog`, `CreateNestedHolesDialog`, `TwoDEditingDialog`, `ProfileSteelDialog`, `WrappingPartDialog`, `QuickCreatePartDialog`, `AddRailingPartDialog` (`RS-01`), `StairRailingDialog` (`RS-02` cả BOM trang 4), `NestDialog` và `AutoMergeDialog`; đồng bộ pháp tuyến nghiêng `PC-13` trên Part 3D preview (`CamPathScene`); phân biệt chuẩn `Identical` vs `Island co-edge` cho `HBeam` lật `flipZ`, vát ngắn `45°` và khác chiều dày khi `Part thickness differentiation = OFF`; lưu `authoredAccuracy` theo từng chi tiết để đổi `AlgorithmAccuracyConfig` giữa phiên vẫn round-trip `.ltcp` G3 lossless 100%; bọc an toàn vòng đời WGL `Standard_Failure` trong `TubeViewerWidget`.

### 2.2. Milestone 2 — G4 `.ltcp` & 4-Axis G-Code Post-Processor Pre-Hardware Gate
1. **Continuous Rotary `A` Unwrapping, Gas/Flycut/Microjoint Gate & Multi-Bar/Multi-Repeat `M0` Park (`src/machine/KinematicsStage.{h,cpp}`, `src/postprocessor/custom/CustomPostProcessor.{h,cpp}`):**
   - Sửa `unwrapAngles` dùng `std::remainder(diff, 360.0)` nối tiếp góc `A`; gia cố `CustomPostProcessor::generateFromCamJob`:
     - Chặn **fail-closed** mọi trục ngoài `{"X","Y","Z","A"}` (`ADR-001`), mọi tọa độ `NaN`/`Inf`, hoặc `|normal.x| >= 1e-9`.
     - Nội suy cung góc cắt `G1` `<= 5°`/bước (sai số dây cung `< 0.03 mm` ở góc lượn) và chia nhỏ chuyển động quay nhanh `G0` ở `SafeY` thành các bước `<= 45°` (triệt tiêu bước nhảy đối tâm `180°` mơ hồ chiều quay).
     - Tách riêng mã đóng khí khắc `gasMarkOffCode` (`M63 P2`) và khí cắt `gasOffCode` (`M63 P1`); chặn đục lỗ đứng yên `G4 P...` tại điểm thoát lỗ trước trên đoạn nối đầu `Flycut` (`startsWithGap`); bảo toàn ngắt/bật tia `MicrojointGap` bên trong cả đường cắt dư `Island co-edge`; dừng an toàn `M0` tại tư thế mâm cặp dựng thẳng `0° (mod 360°)` giữa các lần nạp thanh phôi lặp (`repeats > 1`) và khi chuyển thanh phôi khác (`results > 1`).
2. **Hộp Thoại Kiểm Định & Xuất NC 4 Trục Trực Quan (`src/ui/dialogs/PostProcessorDialog.{h,cpp}`, `src/ui/JobExportFlow.cpp`, `src/ui/MainWindow.cpp`):**
   - Bổ sung bộ chọn phạm vi `Export scope:` (`All fresh results` mặc định cho toàn đơn hàng đa thanh phôi / `Current result` / `Selected results`), sửa tiêu đề thoát ký tự `&&` hiển thị đúng `"G4 4-Axis NC Pre-Hardware Verification & Export"`, tự làm mới preview khi đổi tham số và bảo toàn rollback `QSettings` khi bấm `Cancel`.

### 2.3. Milestone 3 — Large-Batch Order Stress (`>= 100` Chi Tiết) & 3-Cycle G3 Lossless Gate
1. **Tối Ưu Tải Lớn Hình Học & Giao Diện (`src/pipeline/SourceGeometry.cpp`, `src/ui/DocumentController.cpp`, `src/ui/PartsListWidget.cpp`, `src/ui/dialogs/QuotationConfigDialog.cpp`):**
   - Bỏ bước dựng khối đặc 3D OCCT thừa trong `buildParametricSource` đối với phôi thẳng không lỗ (vốn chỉ dùng trích xuất đường cắt phẳng); chặn bão tín hiệu bằng `QSignalBlocker` khi nạp lô lớn trong `createCompiledAuthoringParts`; bỏ sao chép $O(N^2)$ `doc_.library` trong `appendSource`; giới hạn lịch sử Undo ở `64` bản ghi (`kMaxUndoHistoryEntries = 64`).
   - Tiền tính bảng `placedByPart` trong $O(N + R)$, lưu cache `QPixmap` tiết diện, chuyển CSS `#partRow` lên widget cha và tháo rời widget con khỏi `QScrollArea` trong lúc dựng danh sách hàng loạt, giảm thời gian cập nhật UI danh sách 120 loại chi tiết xuống mức mili-giây (`< 50 ms`).
2. **Kiểm Chứng Tải Xưởng Thực Tế (`RcBurnInR64.LargeBatchWorkshopOrderStressAndThreeCycleG3LosslessGate`):**
   - Đơn hàng **120 chi tiết** thuộc đủ **12 biên dạng** (`repeats > 1`, đa tiền tệ `EUR`, báo cáo `.xlsx` OpenXML + `.pdf` đa trang, xuất `.ltcp` G4 + G-code 4 trục, và **3 chu kỳ Save -> Open `.ltcp` G3 liên tiếp**): hoàn tất toàn trình mượt mà, khớp tuyệt đối 100% số lượng chi tiết, thanh phôi, thứ tự cắt, đơn giá báo giá và chữ ký G4 qua cả 3 vòng đóng/mở.

---

## 3. Live `1366×768` E2E Smoke & Exported Artifacts Manifest (`Milestone 4c`)

Thực thi tuần tự 1 luồng Computer Use duy nhất trên `laser-tube-cam-ui-r64.exe` (`PID 18040`, đã đóng sạch sau kiểm thử) tại độ phân giải chuẩn `1366×768` (`debug_output/boost-rc-burnin-r64/`):

### 3.1. Bộ Ảnh Chụp Nghiệm Thu Giao Diện Trực Tiếp (`1366×768`, Zero Clipping/Occlusion)
- `01b-active-shell-1366x768.png`: Khung làm việc trống `r64.exe` ở `1366×768`, trục `+Y` xanh lá hướng thẳng đứng lên trên (`+Y_cam`), không cắt chữ hay tràn mép phải.
- `02g-quick-create-ready-count4.png`: Hộp thoại `Quick create part` tạo `4× Part1#` (`Rect 50×50×t1 L100`) kèm 3 lỗ tròn `Dia 10` + nhãn khắc chữ `PART1` trên `Layer 8` (`Mark`).
- `03h-draw-part-hbeam-preview.png` & `03-parts-authored-mixed-sections.png`: Thiết kế 3D `H steel 100×100×t8` trong `Draw part` (`SmartDraw`) và nạp vào dự án hỗn hợp ống kín + thép hình hở (`4× Square` + `3× H-beam`).
- `04b-auto-anti-collision-modal.png` & `04-craft-and-anti-collision.png`: Chạy `Toolpath anti-collision -> Auto anti-collision` (`PC-12`, đầu cắt `BC.BM03E.1002`) thành công trực tiếp trên biên dạng hở `H-beam 100x100`.
- `05b-nest-identical-checked.png` & `05-nest-coedge-and-4axis-sim.png`: `Auto nest` bật `Identical co-edge` cho cả 2 nhóm tiết diện (`Remnant 5600 mm` trên `4× Square L100` và `Remnant 5700 mm` trên `3× H-beam L100` — triệt tiêu hoàn toàn khe cách `2 mm`), `Sort along Y axis` xếp đúng thứ tự `6..14 (Mark L8) -> 3..5 (Hole) -> 1..2 (Outer Cutoff)`, và chạy `Simulate` 3D đầu cắt 4 trục thẳng đứng theo `+Y_cam`.
- `06d-quotation-both-prices.png` & `06-quotation-and-reports.png`: Định giá `USD` (`Part1# = $12.50`, `H-beam 100x100 = $28.00` → `Grand total: 134 $`) hiển thị chính xác trong `Nesting report` và xuất thành công `.xlsx` + `.pdf`.
- `07-g4-ltcp-export.png` & `07i-g4-ltcp-written.png`: Kiểm tra preview và ghi gói gia công `.ltcp` G4 (`All results: 2`, `2,570,650` bytes) không làm bẩn trạng thái lưu dự án G3.
- `08-4axis-postprocessor-dialog.png` & `08c-export-ngc-done.png`: Hộp thoại `4-Axis G4 PostProcessor Settings` hiển thị gọn sạch tại `1366×768` với kết quả **`PASS · Contours: 53 · Samples: 20900 · Lines: 21576 · max|nx|=0.00e+00 · max ΔA=12.86° · Co-edge suppressed=3 / island=0`**, xác nhận `M62 P2` (khí khắc `Layer 8`) chạy đầu tiên và nhấc an toàn `G0 Y55.355` trước khi xoay trục `A`.
- `09-hbeam-coedge-result-view.png` & `09f-g3-project-saved.png`: Xác nhận trực quan trên thanh `H-beam 100x100` (`3 placements`, `Used 300 mm`) toàn bộ 6 đường cắt đối diện nội bộ đã được triệt tiêu chung cạnh chuẩn xác, và lưu dự án G3 `Project saved`.
- `11a-rebuilt-r64-launch.png`..`11n-import-closed.png` & `11o-hardened-postprocessor-all-bars-1366x768.png`: Nghiệm thu tại `1366×768`: tiêu đề `"G4 4-Axis NC Pre-Hardware Verification & Export"` hiển thị đúng dấu `&`, trường `Mark Gas OFF: M63 P2` và `Export scope: All fresh results` biên dịch trọn vẹn cả 2 thanh phôi (`Square` + `H-beam`, **`PASS · Contours: 65 · Samples: 21460 · Lines: 13794 · max|nx|=0.00e+00 · max ΔA=4.29° · Co-edge suppressed=9 / island=0`**).
- `12a-live-r64-final-shell-1366x768.png`..`12y-after-postprocessor-close.png` & `13-final-clean-handoff-r64.png`: Nghiệm thu trực tiếp trên đúng bản build cuối cùng `laser-tube-cam-ui-r64.exe` (`16,794,624` B · SHA-256 `35CFA9D8A430236D2809450CF233CA4F5657F9B5F32F9C5A9F76850DE5A38A69`) với chế độ `Imperial + Radius` (`H-beam W3.937×H3.937·t0.315` + `Circle R1.969·t0.079·L3.937 inch`), hộp thoại `Auto nest` đơn vị `inch`, `4-Axis G4 PostProcessor Settings` (`12x`: **`PASS · Contours: 14 · Samples: 878 · Lines: 1106 · max|nx|=0.00e+00 · max ΔA=2.28° · Co-edge suppressed=6 / island=0`**, nhấc `G0 Y90.711`), và màn hình sau khi đóng sạch tiến trình QA (`0` tiến trình `laser-tube-cam*`).

### 3.2. Bộ File Xuất Thực Tế & Mã Băm SHA-256 (`debug_output/boost-rc-burnin-r64/`)

| File xuất E2E | Dung lượng | Header / Kiểm tra cấu trúc | SHA-256 |
| --- | ---: | --- | --- |
| `e2e-rc64-report.xlsx` | `17,177` B | `PK\x03\x04` (`80,75,3,4`), `11` mục ZIP OpenXML well-formed XML | `6A9344F78D2D750AB7832FD9DF299518AB795EF0E130F19D2524825796545182` |
| `e2e-rc64-report.pdf` | `29,795` B | `%PDF` (`37,80,68,70`), `2` trang vector A4 báo giá `$134` | `1006B30CE7303DFBDCF99EEE230B9F915FA98FED5E9EEB647F48A67CFFC45228` |
| `e2e-rc64-job.ltcp` | `2,570,650` B | G4 `CamJob` (`2` kết quả, `4,438` mẫu pháp tuyến `max|nx| = 0.000E+000`) | `8CA69DEE9B3DBCDD9032D7BCBFFAEB41CDC47092454B115F481E5362AD013A8E` |
| `e2e-rc64-4axis-hardened.ngc` | `592,990` B | Đa thanh phôi (`Square` + `H-beam`, `13,794` dòng) thuần `XYZA`, `0` lệnh 5 trục, `M0` đổi phôi, `M63 P2` đóng khí khắc, `max G1 ΔA = 4.286°`, `max G0 ΔA = 45.0°` | `92164C3261126379A1D2EEC7CA921DC7E7AE669BFEE4FB429814EDE37D46BFE0` |
| `e2e-rc64-project.ltcp` | `39,429` B | G3 Editable Project (`2` loại chi tiết + báo giá `$134`) | `2FFE580736326C7AEDB5CB6D41D42A5FFFBFBE6E362FC8FB67C6FD0AD868F11C` |

---

## 4. Pre-Hardware 4-Axis CNC Trial-Cut Checklist (Danh Mục Kiểm Tra Trước Khi Ra Máy Thật)

Trước khi nạp file `.ngc` / `.ltcp` G4 từ `r64.exe` lên bộ điều khiển máy cắt laser ống 4 trục vật lý (`XYZA`), kỹ sư vận hành thực hiện tuần tự 7 bước kiểm định an toàn sau:

1. **Xác minh Hệ Trục & Chiều Quay Mâm Cặp (`Coordinate & Chuck Handedness`):**
   - Kiểm tra gốc máy và chiều dương 4 trục khớp cấu hình hậu xử lý: `X` dọc chiều cấp phôi ống, `Y` trục đứng đầu cắt (hướng lên trên rời tâm ống là `+Y`), `Z` phương ngang vuông góc `X`/`Y`, và góc `A` tuân thủ quy tắc bàn tay phải quanh trục `+X` (`0°` ứng với mặt đỉnh nằm trên tia `+Y`). Chạy lệnh jog chậm `G0 A90` không phôi để xác nhận chiều quay thực tế khớp mô phỏng 3D.
2. **Kiểm tra Cao Độ Nhấc An Toàn (`Safe Retract Height` vs Bán Kính Chéo Phôi):**
   - Xác nhận giá trị `G0 Y<safe>` đầu chương trình lớn hơn bán kính đường chéo ngoài lớn nhất của ống/thép hình cộng khoảng an toàn (`R_diag + SafeHeight`, ví dụ `55.355 mm` cho ống vuông `50×50` với `Safe = 20 mm`; `90.711 mm` cho `H-beam 100×100` với `Safe = 20 mm`) và nằm hoàn toàn trong hành trình giới hạn mềm `+Y` của trục đứng.
3. **Chạy Khô Không Tia & Tắt Cảm Biến Điện Dung Ở Độ Cao An Toàn (`Dry-Run Laser OFF`):**
   - Khóa nguồn phát laser (`Laser Enable = OFF` trên tủ nguồn), đặt `Feedrate Override = 20%`, kẹp phôi mẫu và chạy khô toàn bộ bài cắt đầu tiên (`Square` có khắc chữ `L8` + lỗ tròn + cắt đứt chung cạnh `Identical co-edge`) để quan sát trực quan khoảng hở vòi cắt khi xoay góc `A` qua các góc lượn `R` và qua biên `±180°`.
4. **Đối Chiếu Bảng Mã M-Code, Khí Phụ Trợ & Tín Hiệu Đục Lỗ (`M-Code & Assist Gas Mapping`):**
   - Đối chiếu các mã điều khiển trong `4-Axis G4 PostProcessor Settings` (`Laser ON: M62 P0`, `Laser OFF: M63 P0`, `Cut Gas ON: M62 P1`, `Mark Gas ON: M62 P2`, `Cut Gas OFF: M63 P1`, `Mark Gas OFF: M63 P2`, `Analog Power: M67 E0 Q...`, `Bar Change Pause: M0`) khớp đúng sơ đồ I/O HAL/PLC của tủ điều khiển máy thật và bộ điều khiển chiều cao bám mặt ống (`BCS100` / `CypCut` / `LinuxCNC`).
5. **Bài Cắt Thử Số 1 — Ống Kín Chuẩn & Kiểm Tra Dung Sai Chung Cạnh (`Closed-Tube Trial Cut`):**
   - Cắt thử 2 chi tiết ống vuông/chữ nhật `50×50×t1.5..2.0 mm` có lỗ lồng nhau (`Inner Hole -> Outer Hole`), khắc chữ `L8` và ghép chung cạnh `Identical co-edge`: kiểm tra chữ khắc rõ không thủng thành ống, lõi lỗ trong rơi trước vành lỗ ngoài, đường cắt chung cạnh đi đúng 1 lần không cắt lẹm chiều dài chi tiết kế tiếp, và mạch `Microjoint` giữ chi tiết vừa đủ chắc.
6. **Bài Cắt Thử Số 2 — Thép Hình Hở Có Tránh Va Chạm Đầu Cắt (`Open-Profile Anti-Collision Trial Cut`):**
   - Cắt thử thanh thép hình chữ `L`/`U`/`H` đã chạy `Auto anti-collision` (`PC-12` với đúng biên dạng vòi cắt thực tế trong `Cutting head para`): chạy bước đơn (`Single Block`) tại vùng bụng gần cánh chữ `U`/`H` ở tốc độ thấp trước khi bật tia thật, xác nhận thân vòi cắt giữ khoảng cách an toàn `>= Cutting head allowance` so với mép cánh thép hình.
7. **Kiểm Định Kẹp Mâm Cặp & Vùng Đuôi Phôi (`Chuck Dead-Zone & Remnant Tail Clearance`):**
   - Xác nhận tổng chiều dài vùng cắt (`Used span`) nhỏ hơn chiều dài phôi khả dụng trừ chiều dài ngàm kẹp chết (`Tailing length` đã khai báo đúng chiều dài ngàm mâm cặp trong `Auto nest`) để đầu cắt không bao giờ tiến vào vùng chấu kẹp kim loại ở cuối thanh phôi.
