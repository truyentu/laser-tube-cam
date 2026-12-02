# Spec Design: Vẽ part parametric (Draw Part)

**Trạng thái:** Draft — chờ duyệt
**Cơ sở research:** Phase E-R (OCCT API đã verify), `plan-phase-e-draw-part-occt.md`, `research-B5-B6` (snippet BRepAlgoAPI)
**Mục đích:** Cho phép tạo part ống mới (parametric) trong CAM mà không cần import STEP. Dùng OpenCascade trực tiếp, giữ OCCT isolation.

---

## 1. Mục tiêu & phạm vi (đợt đầu)

**Trong phạm vi:**
- Ống **tròn** (R, wall, length) + ống **CN** (W, H, cornerRadius, wall, length)
- Lỗ **tròn** + lỗ **CN** trên bề mặt ống, đặt theo (vị trí dọc x, góc quanh chu vi a)
- Kết quả = `TopoDS_Shape` tương đương STEP import → tái dùng pipeline

**Ngoài phạm vi (đợt sau):**
- Oval/elip/thép L/U/H, V-groove, cắt đứt, array lỗ, lỗ nghiêng, sketch tự do

## 2. Nguyên tắc kiến trúc (từ research E-R)

1. **OCCT isolation:** mọi API OCCT chỉ trong `geometry/occt/*.cpp`. Interface ở `geometry/api/`. Tạo qua `GeometryFactory`. Không leak `TopoDS_Shape` ra core/ui.
2. **Tái dùng pipeline:** part vẽ ra = `TopoDS_Shape` giống STEP import → Recognition→Unwrap→...→PostProcess chạy nguyên vẹn, KHÔNG sửa.
3. **Data spec ở core (không OCCT):** tham số vẽ lưu trong `PartDrawSpec` (core/), OCCT chỉ đọc spec để dựng shape.

## 3. Data model (core/, KHÔNG OCCT)

File mới: `src/core/part_draw_spec.h`
```cpp
struct HoleSpec {
    enum Kind { Round, Rect };
    Kind    kind = Round;
    double  x = 0.0;          // vị trí dọc ống (mm)
    double  a = 0.0;          // góc quanh chu vi (deg)
    double  diameter = 0.0;   // Round
    double  width = 0.0;      // Rect
    double  height = 0.0;     // Rect
    bool    through = true;   // xuyên thành (true) / khắc (false)
};

struct PartDrawSpec {
    TubeProfile          profile;    // tiết diện + wall + length (đã có sẵn struct)
    std::vector<HoleSpec> holes;
    bool isValid() const;            // profile hợp lệ + holes trong phạm vi ống
};
```
→ `ImportedGeometry` thêm `std::optional<PartDrawSpec> drawSpec;` + `ImportSource::Drawn`.

## 4. Interface (geometry/api/)

File mới: `src/geometry/api/IPartBuilder.h`
```cpp
class ITubeAnalyzer;  // forward

class IPartBuilder {
public:
    virtual ~IPartBuilder() = default;
    // Dựng shape từ spec, inject thẳng vào analyzer (giống IStepReader::transferToAnalyzer).
    // KHÔNG trả TopoDS_Shape (giữ isolation).
    virtual Result<bool, std::string> buildInto(const PartDrawSpec& spec,
                                                 ITubeAnalyzer& analyzer) = 0;
};
```
`GeometryFactory` thêm: `static std::unique_ptr<IPartBuilder> createPartBuilder();`

## 5. Impl (geometry/occt/) — API đã verify

File mới: `src/geometry/occt/OcctPartBuilder.{h,cpp}`

### 5.1 Dựng solid ống (bám pattern TubeViewerWidget.cpp:268-278)
```cpp
// Ống tròn rỗng = trụ ngoài − trụ trong
gp_Ax2 axis(gp_Pnt(0,0,0), gp_Dir(1,0,0), gp_Dir(0,1,0));  // trục X = chiều dài
TopoDS_Shape outer = BRepPrimAPI_MakeCylinder(axis, R,        length).Shape();
TopoDS_Shape inner = BRepPrimAPI_MakeCylinder(axis, R-wall,   length).Shape();
TopoDS_Shape tube  = BRepAlgoAPI_Cut(outer, inner).Shape();  // TKBO

// Ống CN rỗng = box ngoài − box trong (+ bo góc nếu cornerRadius>0)
TopoDS_Shape outerBox = BRepPrimAPI_MakeBox(...).Shape();
// BRepFilletAPI_MakeFillet cho cạnh dọc nếu cornerRadius>0 (TKFillet)
TopoDS_Shape tube = BRepAlgoAPI_Cut(outerBox, innerBox).Shape();
```

### 5.2 Khoét lỗ (BRepAlgoAPI_Cut + gp_Trsf)
```cpp
for (const HoleSpec& h : spec.holes) {
    // 1. Tạo khối cắt (cylinder/box) đủ dài xuyên thành
    TopoDS_Shape cutter = makeCutter(h);   // trục hướng tâm ống
    // 2. Đặt vị trí: xoay quanh trục X theo góc a + tịnh tiến dọc x
    gp_Trsf place;
    place.SetRotation(gp_Ax1(gp_Pnt(0,0,0), gp_Dir(1,0,0)), h.a*M_PI/180.0);
    gp_Trsf move; move.SetTranslation(gp_Vec(h.x, 0, 0));
    cutter = BRepBuilderAPI_Transform(cutter, move.Multiplied(place), true).Shape();
    // 3. Cut
    tube = BRepAlgoAPI_Cut(tube, cutter).Shape();
}
```

### 5.3 Inject vào analyzer
Giống `OcctStepReader::transferToAnalyzer`: `dynamic_cast<OcctTubeAnalyzer*>(&analyzer)->setShape(tube);`

### 5.4 Validate
- `BRepCheck_Analyzer(tube).IsValid()` sau mỗi bước boolean.
- Cut fail (lỗ ngoài ống, tiếp tuyến) → `Result::err`.

## 6. Nối pipeline (điểm nối từ research E-R mục D)

`PipelineRunner::rebuildFrom` stage Import — thêm nhánh thứ 3:
```cpp
if (doc.importedGeom.isSTEP()) { ... }
else if (doc.importedGeom.isDXF()) { ... }
else if (doc.importedGeom.isDrawn()) {          // MỚI
    auto builder = GeometryFactory::createPartBuilder();
    auto r = builder->buildInto(*doc.importedGeom.drawSpec, *analyzer);
    if (r.isOk()) { analyzer->healTopology(tol::healing);
                    RecognitionStage().execute(*analyzer, doc.profile); }
}
```
→ Recognition/Unwrap/Toolpath/Kinematics/PostProcess KHÔNG đổi.

## 7. CMake (từ research E-R mục F)
`src/geometry/occt/CMakeLists.txt` thêm:
- Source: `OcctPartBuilder.cpp`
- Link: `TKPrim` (MakeCylinder/Box), `TKBO` (Cut — OCCT 7.x), `TKFillet` (bo góc)
- (OCCT version = occt-vc144 → 7.x → TKBO đúng, không phải TKBool)

## 8. UI (đợt sau, tách riêng)
Nút "Draw part"/"Quick create" trong PartsListWidget → dialog điền form (profile + holes) → tạo `PartDrawSpec` → set vào doc → chạy pipeline. Spec UI viết riêng khi backend xong.

## 9. Test (TDD — Phase E-C)
| Test | Kỳ vọng |
|------|---------|
| Ống tròn rỗng | shape valid (BRepCheck), volume ≈ π(R²−(R-w)²)·L |
| Ống CN rỗng | shape valid, bo góc đúng khi cornerRadius>0 |
| Khoét 1 lỗ tròn | shape valid, có thêm mặt/cạnh (lỗ tạo giao tuyến) |
| Lỗ ngoài phạm vi ống | Result::err (không crash) |
| Part vẽ → pipeline | Recognition trích được loop, toolpath sinh ra, G-code không rỗng |

Test dùng `USE_OCCT=ON` (part_builder_tests target). Round-trip: vẽ ống + lỗ → pipeline → so với part STEP tương đương.

## 10. Rủi ro
- **Boolean Cut fail** với hình học suy biến (lỗ tiếp tuyến thành, lỗ chồng) → cần BRepCheck + Result::err, không crash.
- **cornerRadius fillet** có thể fail nếu R quá lớn so với cạnh → clamp + validate.
- **Inner cylinder cho ống mỏng** (wall lớn hơn R) → validate wall < R.
- **KHÔNG sửa Recognition** — nếu part vẽ ra Recognition không nhận đúng loop thì là gap A5 (loop chaining), xử lý riêng.

## 11. Quyết định cần chốt trước khi code
1. Điểm nối: nhánh `ImportSource::Drawn` (mục 6, sạch) — OK? (thay vì ghi STEP tạm)
2. Phạm vi đợt đầu: tròn+CN, lỗ tròn+CN — OK? (oval/thép/V-groove/array sau)
3. UI: làm backend trước, UI dialog sau — OK?

---

## 12. Mở rộng đợt sau (làm sau khi stage đầu xong)

Tham chiếu feature cut của TubeKit (manual 2.2.4/2.2.6/2.5.2). Nguyên tắc: mỗi mở rộng chỉ là **thêm case trong ProfileBuilder/FeatureCutter**, KHÔNG đổi kiến trúc (pipeline vẫn tái dùng nguyên).

### 12.1 Ranh giới: parametric (vẽ) vs biên dạng bất kỳ (import STEP)
| Nhu cầu | Cách xử lý | Trạng thái |
|---------|-----------|-----------|
| Hình định sẵn (tròn/CN/oval/elip/thoi...) | **Vẽ parametric** (Phase E) | tròn+CN đợt đầu, còn lại đợt sau |
| **Biên dạng cut BẤT KỲ** (hình sao, chữ, spline tự do) | **Import STEP** — CAD ngoài vẽ, pipeline trích cạnh | ✅ đã có, đã verify |
| Vẽ tự do trên mặt ống (wrap line, text) | Sketch — cần constraint solver | ❌ khó, để cuối/skip |

→ **Biên dạng phức tạp KHÔNG cần vẽ parametric** — giống TubeKit, đi qua import STEP. Vẽ parametric chỉ cho hình định sẵn khi user không muốn mở CAD.

### 12.2 Shape (tiết diện ống) mở rộng — ProfileBuilder
| Shape | zh | API OCCT | Ưu tiên |
|-------|-----|----------|---------|
| Oval/腰形 (waist) | 腰形管 | 2 nửa trụ + box giữa, fuse | TB (lan can hay dùng) |
| Elip | 椭圆管 | ellipse wire → prism | TB |
| Thép góc L | 角钢 | L-profile wire → prism | Thấp |
| Thép U | 槽钢 | U-profile wire → prism | Thấp |
| Thép H (工字) | 工字钢 | H-profile wire → prism | Thấp |
| Thép dẹt | 扁钢 | box mỏng | Thấp |

### 12.3 Lỗ (feature cut) mở rộng — FeatureCutter
| Lỗ | zh | Cách | Ưu tiên |
|----|-----|------|---------|
| Oval/腰形 | 腰形孔 | 2 trụ + box, fuse → cut | TB |
| Elip | 椭圆孔 | ellipse cutter | TB |
| Kim cương/thoi | 菱形孔 | box xoay 45° / wire thoi | Thấp |
| **Array lỗ X/Y/Z** | 阵列 | `gp_Trsf` lặp (research §13 manual) | TB — 4 chế độ: 等距/中间固定/两端固定/不相等 |
| Lỗ nghiêng | 相贯角度 | cutter nghiêng theo góc | Cao (cần normal A4) |

### 12.4 Cắt thân ống mở rộng
| Feature | zh | Cách |
|---------|-----|------|
| Cắt đứt (mặt cắt) | 切断 | half-space/box lớn → cut |
| Đầu ống cung | 圆弧管头 | trụ cắt cong |
| V-groove | V槽 | prism tam giác → cut (尖角/圆角/90°/底部释放孔) |

### 12.5 Lưu ý khi mở rộng
- Mỗi shape/lỗ mới = 1 case trong builder, thêm field vào `PartDrawSpec`/`HoleSpec`. Pipeline KHÔNG đổi.
- Lỗ nghiêng (相贯角度) phụ thuộc **normal vector (gap A4)** — làm sau khi A4 xong.
- V-groove/thép hình cần wire profile phức tạp hơn — research thêm API `BRepBuilderAPI_MakePolygon`/`MakeWire` khi làm.
- Array lỗ: implement 4 chế độ chia lỗ như TubeKit Quick create (research-tubekit-manual-workflow §13).

---

## 13. Workflow cut biên dạng trên shape (TubeKit) — bối cảnh

Giải thích vì sao feature vẽ part CHỈ cần lo giai đoạn 1 (tạo shape), còn craft→kinematics→g-code đã có sẵn trong pipeline.

### 13.1 Workflow đầy đủ của TubeKit (manual 2.2-2.5)
```
① Có biên dạng cut (2 đường vào)
   Đường A (vẽ parametric): 主管 + 支管 (lỗ định sẵn) → boolean cut
   Đường B (import STEP):   CAD ngoài vẽ biên dạng bất kỳ → trích cạnh
        │  (cả 2 hội tụ: biên dạng cut = edge/loop trên mặt ống)
        ▼
② Recognition — trích viền cut (外壁/内壁轮廓线), phân loại lỗ/cắt đứt/khắc
        ▼
③ Craft (图形工艺, mục 2.3) — với MỖI loop:
   起点 start → 引刀线 lead → 补偿 compensate → 微连 microjoint → 反向 reverse
   + đặc biệt: 相贯孔 / 焊缝补偿 / 内轮廓
        ▼
④ Trục xoay + Kinematics — biên dạng 2D (x, a) trên mặt cong → chuyển động máy
   trục U quay ống đưa điểm cắt lên gặp đầu cắt; 法向量 = hướng đầu cắt
challenge 相贯孔: giữ trục xoay đứng yên để cắt vuông góc
        ▼
⑤ Nesting (共边) → Sort (theo Y/mặt) → G-code
```

### 13.2 Ánh xạ workflow ↔ pipeline project (đã có)
| TubeKit workflow | Pipeline mình | Trạng thái |
|------------------|---------------|-----------|
| ① Có biên dạng | Import (STEP) + **Phase E (vẽ parametric)** | STEP ✅, vẽ ⏳ |
| ② Recognition | RecognitionStage | ✅ (verify 137/137) |
| ③ Craft | Toolpath + Compensate | ✅ cơ bản |
| ④ Trục xoay + normal | Kinematics | ✅ (thiếu normal — gap A4) |
| ⑤ Nesting/Sort/G-code | Ordering + PostProcess | ✅ cơ bản |

### 13.3 Hệ quả cho Phase E
- Feature vẽ part **CHỈ bổ sung đường A ① (tạo shape parametric)**. Bước ②③④⑤ tái dùng nguyên pipeline đã verify — KHÔNG viết mới.
- Biên dạng cut phức tạp đi **đường B (import STEP)** — cũng vào cùng workflow ②→⑤.
- Để cut biên dạng trên mặt cong **chính xác** (相贯孔, hướng đầu cắt): cần **normal vector (gap A4)** ở bước ④. Đây là lý do A4 quan trọng — nhưng độc lập với việc tạo shape (Phase E vẫn làm được trước, lỗ vuông góc thẳng OK; lỗ nghiêng cần A4).
