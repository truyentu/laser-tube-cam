# Implement Plan: Vẽ part parametric (Phase E)

**Spec:** `docs/spec-draw-part.md`
**Cơ sở:** Research E-R (OCCT API verify), DECISIONS ADR-001/002/003
**Cách làm:** TDD từng task — test trước → fail → implement → pass → build → ctest → commit (khi user yêu cầu).
**Phạm vi đợt đầu:** ống tròn + CN rỗng, lỗ tròn + CN. (oval/thép/V-groove/array = mục 12 spec, đợt sau)

---

## Nguyên tắc xuyên suốt
- OCCT chỉ trong `geometry/occt/*.cpp`. Interface `geometry/api/`. Tạo qua `GeometryFactory`. KHÔNG leak `TopoDS_Shape` ra core/ui.
- Mỗi task: viết test → build-test (USE_OCCT=ON) → chạy → pass mới sang task sau.
- KHÔNG sửa Recognition/Unwrap/Toolpath/Kinematics/PostProcess (tái dùng pipeline).
- Chunk nhỏ: mỗi task ≤ 1 file chính + test.

---

## Task 1 — Data model `PartDrawSpec` (core/, KHÔNG OCCT)
**File:** `src/core/part_draw_spec.h` (+ `.cpp` nếu cần isValid phức tạp)
**Nội dung:** struct `HoleSpec` (kind Round/Rect, x, a, diameter/width/height, through) + `PartDrawSpec` (profile: TubeProfile, holes: vector<HoleSpec>, isValid()).
**Test:** `tests/test_part_draw_spec.cpp`
- isValid: profile hợp lệ (R>0 hoặc W,H>0; wall<R; length>0)
- isValid false: lỗ x ngoài [0,length], wall≥R
**Verify:** build-test (không cần OCCT) → ctest pass.
**CMake:** thêm test target vào `tests/CMakeLists.txt`.

## Task 2 — Interface `IPartBuilder` (geometry/api/)
**File:** `src/geometry/api/IPartBuilder.h`
**Nội dung:**
```cpp
class ITubeAnalyzer;
class IPartBuilder {
public:
    virtual ~IPartBuilder() = default;
    virtual Result<bool,std::string> buildInto(const PartDrawSpec&, ITubeAnalyzer&) = 0;
};
```
+ `GeometryFactory::createPartBuilder()` khai báo + impl trong `GeometryFactoryImpl.cpp` (`make_unique<OcctPartBuilder>()`, guard `#ifdef LTC_HAS_OCCT` — nếu không có OCCT trả nullptr hoặc stub).
**Test:** chưa (interface thuần).

## Task 3 — OcctPartBuilder: dựng solid ống rỗng
**File:** `src/geometry/occt/OcctPartBuilder.{h,cpp}`
**Nội dung (API verify E-R):**
- Ống tròn: `MakeCylinder(axis, R, L)` ngoài − `MakeCylinder(axis, R-wall, L)` trong → `BRepAlgoAPI_Cut`
- Ống CN: `MakeBox` ngoài − trong; nếu cornerRadius>0 → `BRepFilletAPI_MakeFillet` cạnh dọc
- axis: `gp_Ax2(gp_Pnt(0,0,0), gp_Dir(1,0,0), gp_Dir(0,1,0))` (khớp convention TubeViewerWidget:268)
- `BRepCheck_Analyzer(shape).IsValid()` sau mỗi bước
- Chưa khoét lỗ (task 4). buildInto tạm chỉ dựng ống + inject.
**Test:** `tests/test_part_builder.cpp` (USE_OCCT=ON)
- Ống tròn rỗng → shape valid, volume ≈ π(R²−(R-w)²)·L (tol)
- Ống CN rỗng → valid
- Ống CN cornerRadius>0 → valid, có mặt bo
- wall≥R → Result::err (không crash)
**CMake:** `geometry/occt/CMakeLists.txt` thêm `OcctPartBuilder.cpp` + link `TKPrim`, `TKBO`, `TKFillet`. Thêm part_builder_tests target (chỉ khi USE_OCCT).

## Task 4 — OcctPartBuilder: khoét lỗ
**File:** mở rộng `OcctPartBuilder.cpp`
**Nội dung (API verify E-R):**
- `makeCutter(HoleSpec)`: lỗ tròn = cylinder Ø, lỗ CN = box; trục hướng tâm ống, đủ dài xuyên thành
- Đặt vị trí: `gp_Trsf` rotation quanh X theo góc a + translation dọc x → `BRepBuilderAPI_Transform`
- `BRepAlgoAPI_Cut(tube, cutter)` cho mỗi lỗ
- BRepCheck sau mỗi cut; cut fail → Result::err
**Test:** mở rộng test_part_builder
- Khoét 1 lỗ tròn → valid, số face tăng (lỗ tạo mặt mới)
- Khoét lỗ CN → valid
- Lỗ x ngoài ống → Result::err
- 2 lỗ → valid

## Task 5 — Nối pipeline (nhánh ImportSource::Drawn)
**Files:** `src/core/types.h` (thêm `ImportSource::Drawn`), `src/core/imported_geometry.h` (thêm `std::optional<PartDrawSpec> drawSpec` + `isDrawn()`), `src/pipeline/PipelineRunner.cpp` (nhánh thứ 3 stage Import/Recognition)
**Nội dung:**
```cpp
else if (doc.importedGeom.isDrawn()) {
    auto builder = GeometryFactory::createPartBuilder();
    auto r = builder->buildInto(*doc.importedGeom.drawSpec, *analyzer);
    if (r.isOk()) {
        analyzer->healTopology(tol::healing);
        RecognitionStage().execute(*analyzer, doc.profile);
        // (giống nhánh STEP: gán features, seamAngle)
    }
}
```
**Test:** `tests/test_pipeline.cpp` thêm `PipelineTest.DrawnPartEndToEnd`
- Tạo PartDrawSpec (ống tròn + 1 lỗ) → set vào doc → rebuildFrom(Import) → features không rỗng, toolpaths không rỗng, gcode không rỗng
- So sánh: part vẽ vs part STEP tương đương → cùng ra toolpath hợp lệ
**Verify:** ctest toàn bộ (137 + test mới) pass. Đây là verify quan trọng nhất — part vẽ đi hết pipeline.

## Task 6 — (đợt sau, tách riêng) UI dialog
**Ngoài phạm vi plan này.** Nút "Draw part"/"Quick create" trong PartsListWidget → dialog form → tạo PartDrawSpec → set doc → chạy pipeline (thủ công, theo ADR-003). Viết plan UI riêng khi backend (Task 1-5) xong.

---

## Thứ tự & checkpoint
```
Task 1 (data) ──build-test──► Task 2 (interface) ──► Task 3 (solid) ──ctest OCCT──►
Task 4 (lỗ) ──ctest──► Task 5 (pipeline) ──ctest full──► [checkpoint: part vẽ → G-code]
```
Dừng báo cáo sau Task 5 (backend xong). UI (Task 6) làm sau.

## Verification tổng (sau Task 5)
- [ ] ctest toàn bộ pass (137 cũ + test mới)
- [ ] Part vẽ (ống tròn + lỗ) → pipeline → G-code không rỗng
- [ ] BRepCheck valid cho mọi shape dựng ra
- [ ] Lỗ ngoài phạm vi → Result::err, KHÔNG crash
- [ ] KHÔNG sửa Recognition/Unwrap/Toolpath/Kinematics/PostProcess
- [ ] OCCT không leak ra core/ui (grep #include .hxx)

## Rủi ro
- Boolean Cut fail (lỗ tiếp tuyến/chồng) → BRepCheck + Result::err.
- cornerRadius fillet fail nếu R lớn → clamp + validate.
- Recognition không nhận loop từ part vẽ → có thể là gap A5 (loop chaining), xử lý riêng, KHÔNG sửa trong Phase E.
- USE_OCCT=OFF: OcctPartBuilder không build → test_part_builder chỉ chạy khi OCCT ON (giống pattern hiện có).

## Quyết định đã chốt (từ spec mục 11)
1. Điểm nối = nhánh ImportSource::Drawn (Task 5) ✅
2. Phạm vi = tròn+CN, lỗ tròn+CN ✅
3. UI = backend trước (Task 1-5), dialog sau (Task 6) ✅
