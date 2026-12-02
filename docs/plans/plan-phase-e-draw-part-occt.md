# Plan Phase E: Vẽ/tạo part mới bằng OCCT (parametric)

**Cơ sở:** `research-tubekit-manual-workflow.md` §12 (cách TubeKit vẽ ống), `DECISIONS.md` ADR-001
**Mục tiêu:** Cho phép tạo part ống mới trong CAM project mà KHÔNG cần import STEP, dùng OpenCascade trực tiếp (không AnyCAD).
**Nguyên tắc cốt lõi:** "Vẽ ống" = sinh ra `TopoDS_Shape` tương đương output STEP import → tái dùng 100% pipeline hiện có.

---

## 1. TubeKit vẽ bằng AnyCAD — bản chất thật

Dù dùng AnyCAD, TubeKit vẽ ống theo mô hình **parametric primitive + boolean feature**, KHÔNG phải sketch tự do cho profile:
```
Tham số ống (điền form) → primitive solid → boolean cut lỗ/cắt → B-Rep
Lấy đường cắt = giao tuyến (section) giữa mặt ống & khối cắt
```
AnyCAD chỉ **bọc** các thao tác này thành API cấp cao (Tube.Data, Feature.Kernel), bên dưới vẫn gọi **chính OpenCascade** (TKBRep, TKBool, TKPrim). → AnyCAD không làm gì mà OCCT không làm được, chỉ tiện hơn.

## 2. Ánh xạ AnyCAD → OCCT (mình tự code)

| TubeKit (AnyCAD) | OCCT trực tiếp | Header OCCT |
|------------------|----------------|-------------|
| Ống tròn (ngoài−trong) | Cylinder ngoài − Cylinder trong | `BRepPrimAPI_MakeCylinder` |
| Ống CN | Box + bo góc R | `BRepPrimAPI_MakeBox`, `BRepFilletAPI_MakeFillet` |
| Thành ống rỗng | Shell hóa hoặc cut ngoài−trong | `BRepOffsetAPI_MakeThickSolid` / `BRepAlgoAPI_Cut` |
| Lỗ tròn/CN (branch) | Khối cắt đặt vị trí+góc → cut | `BRepAlgoAPI_Cut` + `gp_Trsf` |
| Cắt đứt (mặt cắt) | Half-space/box lớn → cut | `BRepAlgoAPI_Cut` |
| V-groove | Prism → cut | `BRepPrimAPI_MakePrism` |
| Array lỗ | Transform lặp → cut | `gp_Trsf` + `BRepBuilderAPI_Transform` |
| **Lấy toolpath (đường cắt)** | **Section giữa mặt & khối cắt → TopoDS_Edge** | `BRepAlgoAPI_Section` |

## 3. Insight kiến trúc — TÁI DÙNG PIPELINE

Project **đã có sẵn nửa việc:**
- `OcctTubeAnalyzer` đã trích edge/loop từ B-Rep (dùng cho STEP import)
- `TubeViewerWidget` đã dùng `MakeCylinder`/`MakeBox`

Nên "vẽ part mới" **KHÔNG cần sketch solver**. Chỉ cần:
```
1. ProfileBuilder(tham số)  → TopoDS_Solid          ← parametric, dễ với OCCT
2. FeatureCutter(lỗ/cắt)    → BRepAlgoAPI_Cut
3. Kết quả = TopoDS_Shape GIỐNG output STEP import
        ▼
4. Đưa vào pipeline Recognition đang có → tự trích edge → toolpath → G-code
   (Recognition, Unwrap, Toolpath, Kinematics, PostProcess KHÔNG cần sửa)
```
**Điểm mấu chốt:** part vẽ ra chỉ cần là một `TopoDS_Shape` hợp lệ → toàn bộ pipeline sau đó tái dùng nguyên vẹn.

## 4. Ranh giới parametric vs sketch

| Loại | Khả thi OCCT | Ghi chú |
|------|:-:|---------|
| **Parametric** (tròn/CN + lỗ tròn/CN + cắt đứt + V-groove + array) | ✅ Làm được, không khó | Trọng tâm Phase E |
| **Sketch tự do** (vẽ đường bao/chữ tay có ràng buộc, kéo node) | ❌ Khó | OCCT KHÔNG có constraint solver. Cần tự xây (rất khó) hoặc lib ngoài (planegcs/SolveSpace). **Để sau/skip** |

→ Parametric đủ cho phần lớn nhu cầu cắt ống. Sketch tự do là thứ duy nhất AnyCAD hơn — nhưng mình import contour có sẵn nên ít cần.

---

## 5. Kế hoạch triển khai (đề xuất — chưa code)

### Task E1 — ProfileBuilder (parametric solid)
File mới: `src/geometry/occt/OcctProfileBuilder.{h,cpp}` (OCCT chỉ trong occt/)
- Input: loại tiết diện (Round/Rect) + tham số (R / W,H,cornerR) + length + wallThickness
- Output: `TopoDS_Shape` ống rỗng
- Bắt đầu: Round + Rect (khớp TubeProfile hiện có). Oval/elip/thép hình để sau.
- API: interface `IProfileBuilder` trong `geometry/api/` (giữ OCCT isolation theo CLAUDE.md)

### Task E2 — FeatureCutter (lỗ/cắt đứt)
File mới: `src/geometry/occt/OcctFeatureCutter.{h,cpp}`
- Lỗ tròn/CN: tạo khối cắt (cylinder/box) → `gp_Trsf` đặt vị trí (x dọc, góc quanh chu vi) + xoay → `BRepAlgoAPI_Cut`
- Cắt đứt: half-space/box lớn → cut
- Array: lặp transform

### Task E3 — Data model tham số part
File: mở rộng `src/core/*.h`
- Struct `PartDrawSpec`: profile type + params + list of features (hole/cut/groove với vị trí)
- Đây là "template" giống `CreatePartParameter.xml` của TubeKit

### Task E4 — Nối vào pipeline
- `PartDrawSpec` → ProfileBuilder + FeatureCutter → `TopoDS_Shape` → `ImportedGeom` (như STEP)
- Đưa vào PipelineRunner tại stage Import (nhánh "vẽ" thay vì "đọc file")
- **Verify: part vẽ ra chạy hết pipeline → sinh G-code như STEP import**

### Task E5 — UI dialog vẽ part
- Nối các nút stub trong PartsListWidget: "Draw part", "Add standard part", "Quick create"
- Dialog điền form (đường kính/rộng/cao/dài + lỗ) → tạo PartDrawSpec
- Tham chiếu UI TubeKit Draw part (manual §2.2.4)

---

## 6. Verification
- [ ] ProfileBuilder tạo Round + Rect solid hợp lệ (BRepCheck)
- [ ] FeatureCutter đục lỗ tròn/CN đúng vị trí + góc
- [ ] Part vẽ ra đưa vào pipeline → Recognition trích đúng edge → toolpath → G-code
- [ ] So sánh: part vẽ vs part STEP tương đương cho cùng kết quả cắt

## 7. Ưu tiên & rủi ro
- **Ưu tiên:** parametric Round/Rect + lỗ trước (đủ dùng nhất). Oval/elip/thép hình/V-groove sau.
- **Rủi ro:** boolean cut OCCT có thể fail với hình học phức tạp (lỗ tiếp tuyến, giao nhiều) → cần BRepCheck + xử lý lỗi.
- **KHÔNG làm sketch tự do** trong Phase E — tách riêng nếu cần sau.
- Giữ OCCT trong `geometry/occt/` theo CLAUDE.md (interface ở `geometry/api/`).
