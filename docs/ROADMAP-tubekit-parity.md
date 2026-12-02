# ROADMAP bổ sung — Đạt tương đương TubeKit (CAM parity)

> Cập nhật authority 2026-11-09: đây là backlog kỹ thuật lịch sử để đối chiếu dependency; status, ưu tiên và giả định OEM cần được kiểm tra lại trước khi code. Áp dụng ADR-002/003 trong [DECISIONS.md](DECISIONS.md) và trạng thái ở [PROJECT_STATUS.md](PROJECT_STATUS.md). Khảo sát/review UI hiện tại đi theo [TubeKit Inspire roadmap](ROADMAP-tubekit-inspire.md); tên tính năng trong backlog không đồng nghĩa target đã được duyệt hoặc OEM internals đã được xác minh.

**Ngày:** 2026-07-30
**Cơ sở:** Tổng hợp từ khảo sát TubeKit/TubeHMI thực tế:
- [research-tubekit-system-config.md](research-tubekit-system-config.md) — config/tham số CAM
- [research-tubekit-manual-workflow.md](research-tubekit-manual-workflow.md) — workflow + tính năng (manual 77 trang)
- [research-tubeHMI-architecture.md](research-tubeHMI-architecture.md) — kiến trúc điều khiển máy
- [research-gcode-convert-flow.md](research-gcode-convert-flow.md) — luồng G-code + đối chiếu PostProcessor

**Mục đích:** Danh sách hạng mục bổ sung để CAM của laser_asking tiệm cận TubeKit, xếp theo phase ưu tiên. KHÔNG thay thế ROADMAP.md gốc — đây là phần mở rộng dựa trên reference thực tế.

---

## Trạng thái hiện tại (baseline)

**Đã có (core pipeline 8 stage hoạt động):**
- Import STEP/DXF → Recognition → Unwrap → Toolpath → Compensate → Ordering → Kinematics → PostProcess
- UI ribbon theo TubeKit (View, Part Correction, Graphic Process, Nest, Sort, File, Help) + icon
- AnimationController + Simulate
- CustomPostProcessor (LinuxCNC, M62/M63/M67, pierce, corner slow, microjoint)
- Trục X Y A; tiết diện round + rectangle

**Khác biệt kiến trúc với TubeKit:**
- TubeKit dùng AnyCAD SDK (bọc OCCT); mình dùng OCCT trực tiếp → gọn, không phí license, nhưng phải tự xây sketch/feature modeling
- TubeKit: X Y Z U A + bevel; mình: X Y A

---

## PHASE A — Chất lượng G-code (ưu tiên cao nhất, ảnh hưởng cắt thực tế)

Nhỏ, rõ ràng, tác động lớn đến chất lượng cắt. Làm trước.

| # | Hạng mục | File | Độ khó | Ghi chú |
|---|----------|------|--------|---------|
| A1 | Thêm `G64 P0.065 Q0.00001` (path blending) vào header | CustomPostProcessor.cpp | Dễ | Tránh giật góc cạnh |
| A2 | Arc output G02/G03 (thay vì chỉ G1) | ToolpathStage/Kinematics/PostProcessor | Cao | Cần giữ thông tin cung; file gọn + cắt mượt |
| A3 | `G92` set gốc tọa độ | CustomPostProcessor.cpp | Dễ | Nhất quán gốc |
| A4 | **Normal vector per-point** (hướng đầu cắt) | Recognition/Unwrap/Toolpath/Kinematics + data model | Cao | Xem chi tiết kỹ thuật §"Normal Vector Gap" bên dưới. Nền cho A2, C1, verify cone |
| A5 | **Robust loop chaining** (biên dạng phức tạp) | OcctTubeAnalyzer.cpp | TB | Xem §"Loop Chaining Gap" bên dưới. Greedy first-match dễ nối sai; isConcaveEdge chưa bật |

---

## PHASE B — Craft/Toolpath còn thiếu (tính năng gia công)

Bổ sung các công nghệ TubeKit có trong Graphic Process/Special.

| # | Hạng mục (zh / en) | Config tham chiếu | Độ khó |
|---|--------------------|-------------------|--------|
| B1 | Lead check 检查引线 (kiểm tra giao cắt) | CheckLeadCross* | TB |
| B2 | Compensate inner/outer/auto đầy đủ | OffsetParameter | TB |
| B3 | Microjoint by count/distance | BatchMicroConnectivityParameter | TB |
| B4 | Chop 切碎 (grid/corner) cắt vụn phế | GridChopParameter, CornerChopParameter | TB |
| B5 | Flycut 飞行切割 3 loại (circle/rect/subsection) | FlyCutCircle/Straight/Rectangle | Cao |
| B6 | Bridge 桥接 (chữ rỗng) | BridgeConnectionParameter | TB |
| B7 | Overcut 过切 | OverCutParamter | Dễ |
| B8 | Reverse 反向 (đổi chiều CW/CCW) | — | Dễ |

---

## PHASE C — Special/Correction (nâng cao, cần trục U/A)

Tính năng phức tạp, một số cần mở rộng trục học.

| # | Hạng mục | Ghi chú | Độ khó |
|---|----------|---------|--------|
| C1 | 相贯孔 Intersect hole (3 loại: normal/horizontal/vertical) | Cắt ⊥ mặt cong, trục xoay đứng yên | Cao |
| C2 | 内轮廓切割 Inner contour cut | Đổi toolpath ngoài→trong | TB |
| C3 | 焊缝补偿 Weldseam/bevel groove | Cần trục A nghiêng ±45° | Rất cao |
| C4 | 公母拼接 Male/Female splicing (ống CN chữ L) | MaleFlmaleSplicingParameter | Cao |
| C5 | 刀路防撞 Anti-collision (nozzle profile) | Cần cutting head config (profile nón) | Cao |
| C6 | 截面修正 Section correction (R角/mirror/rotate) | — | TB |
| C7 | Mở rộng trục: U (xoay riêng), Z, A pendulum | KinematicsStage đã có Z/U fields | Cao |

---

## PHASE D — Nesting & Sort (tối ưu vật liệu)

| # | Hạng mục | Ghi chú | Độ khó |
|---|----------|---------|--------|
| D1 | Sort by face 按面排序 (giảm số lần xoay) | SubsectionFlyLength | TB |
| D2 | Common edge 共边 (全等/孤岛) | Tiết kiệm vật liệu | Cao |
| D3 | Merge part 合并零件 (auto/manual) | AutoCombinePartParameter | TB |
| D4 | Nesting tail length + part spacing | — | TB |
| D5 | Nesting report + pricing 排样报告 | ReportSettingParameter | TB |

---

## PHASE E — Modeling / vẽ part (tính năng khó nhất)

TubeKit làm được nhờ AnyCAD Sketch/Feature. Mình dùng OCCT trực tiếp → phải tự xây.

| # | Hạng mục | Ghi chú | Độ khó |
|---|----------|---------|--------|
| E1 | Draw part 绘制零件 (tròn/CN/oval/elip) | Cần feature modeling OCCT | Rất cao |
| E2 | Standard part / Quick create | Template CreatePartParameter | Cao |
| E3 | Thép hình L/U/H/dẹt (profile steel) | Recognition + toolpath riêng | Rất cao |
| E4 | V-groove (gập tạo hình) | — | Cao |
| E5 | Railing/stair 栏杆 (lan can cầu thang) | Tính năng ngành xây dựng | Rất cao |
| E6 | Wrapping part 包覆 (bọc hình lên ống) | — | Cao |

> **Lưu ý:** Phase E là phần AnyCAD đóng gói sẵn cho TubeKit. Nếu project chỉ cần import contour có sẵn (STEP/DXF), có thể bỏ qua hoặc làm sau cùng. Cân nhắc dùng thư viện sketch solver / feature modeling mã nguồn mở nếu quyết làm.

---

## PHASE F — Machine Mode (theo TubeHMI, khi kết nối máy thật)

Xem chi tiết trong [research-tubeHMI-architecture.md](research-tubeHMI-architecture.md).

| # | Hạng mục | Ghi chú | Độ khó |
|---|----------|---------|--------|
| F1 | Alarm theo EtherCAT slave number + solution DB | CNCAxisServoWarning | TB |
| F2 | Cutting head config (thư viện nozzle) | CuttingHeadConfigParameter | TB |
| F3 | Tool table nhiều chế độ cắt (PrePierce/Film/Marking) | LinuxNestingConfigV7.ini | Cao |
| F4 | Pallet loader (4 loại: hydro/motor/horaxis/PX) | PalletStatus* | Rất cao |
| F5 | Find center/level (căn máy) | FindCenterParameter | Cao |

---

## Chi tiết kỹ thuật — Normal Vector Gap (A4 + C1)

**Phát hiện từ kiểm tra code thực tế (2026-07-30):** Project trích toolpath ĐÚNG cách TubeKit (edge/wire từ B-Rep), NHƯNG **hoàn toàn không lưu normal vector (hướng đầu cắt) cho mỗi điểm toolpath**. Đây là gap nền tảng cho A2 (arc), A4 (verify cone), C1 (相贯孔).

### Hiện trạng (đã verify)

**Cách trích toolpath — ĐÚNG:**
- `RecognitionStage::execute()` → `OcctTubeAnalyzer::getCutLoops()`:
  - `classifyFaces()` phân loại face (dùng normal mặt để phân loại RỒI BỎ)
  - `findCutBoundaryEdges()` tìm edge giao giữa 2 face khác class (giao tuyến lỗ↔ống)
  - `chainEdgesIntoLoops()` nối edge → wire khép kín
  - `discretizeLoop(loopId, tol::chordCut)` rời rạc hóa → `std::vector<Vec3>` (CHỈ x,y,z)
- Gán vào `feature.boundary3D.points` (RecognitionStage.cpp:94)

**Normal vector — KHÔNG có ở bất kỳ struct nào:**
| Struct | File | Field hiện có | Thiếu |
|--------|------|--------------|-------|
| `EdgeChain3D` | core/contour.h:19 | `std::vector<Vec3> points`, `bool isClosed` | normal |
| `CLPoint` | core/toolpath.h:9 | x, a, feedrate, power, pointType | normal |
| `MachinePoint` | core/toolpath.h:57 | X, A, Y, Z, F, P, type | normal, **trục U** |

**Dead code sẵn có (điểm nối dễ nhất):**
- `ISurfaceMapper::surfaceNormal(Vec3) const` — khai báo tại `geometry/api/ISurfaceMapper.h:18`, impl tại `OcctSurfaceMapper.cpp:33-49` (radial vector cho ống tròn, face-normal cho ống CN). **Đã viết đúng nhưng 0 call site** trong toàn pipeline. Grep xác nhận không nơi nào gọi.

**Cách tính góc A hiện tại (không dùng normal):**
- `ToolpathStage::contourToCLPoints()`: `rawA = p.y / perimeter * 360` (arc-length quanh chu vi)
- `KinematicsStage::convertPath()`: `mp.A = cl.a`; Y/Z = giá trị cố định (`outerRadius + defaultStandoff`)

### Hệ quả

1. **Cone marker không verify được hướng cắt thực** (gốc bug cone đã gặp): animation chỉ xoay tube đưa điểm tới +Y cố định + cone tĩnh, không nghiêng theo mặt cong.
2. **相贯孔 (C1) chưa làm được**: thiếu normal + thiếu trục U để nghiêng đầu cắt theo mặt cong cục bộ.
3. **Arc output (A2)** khó chính xác nếu không biết hướng pháp tuyến tại điểm.

### Kế hoạch bổ sung (3 bước nối tiếp)

**Bước 1 — Thêm field normal vào data model:**
```cpp
// core/contour.h — EdgeChain3D: đổi points thành cấu trúc có normal,
//   hoặc thêm vector song song:
struct EdgeChain3D {
    std::vector<Vec3> points;
    std::vector<Vec3> normals;  // MỚI: normal mặt cong tại mỗi điểm (song song points)
    bool isClosed = false;
};

// core/toolpath.h — CLPoint: thêm
struct CLPoint {
    ...
    Vec3 normal;   // MỚI: hướng đầu cắt (đơn vị) tại điểm này
};

// core/toolpath.h — MachinePoint: thêm (nếu hỗ trợ đa trục)
struct MachinePoint {
    ...
    double U = 0.0;   // MỚI: trục xoay ống riêng (tách khỏi A pendulum)
    Vec3 normal;      // MỚI: để verify + post-process
};
```

**Bước 2 — Nối `surfaceNormal()` vào luồng (dùng dead code sẵn có):**
- Tại `RecognitionStage`/discretize HOẶC `UnwrapStage`: với mỗi điểm 3D, gọi `mapper->surfaceNormal(pt)` → điền `EdgeChain3D.normals`.
- `ToolpathStage::contourToCLPoints()`: truyền normal từ boundary → `CLPoint.normal`.
- Lưu ý: normal của ống tròn tại điểm = radial (từ trục ra), đã đúng trong impl hiện có.

**Bước 3 — Kinematics dùng normal:**
- Mặc định (cắt theo mặt cong): `A` = góc arc-length như hiện tại (đầu cắt hướng tâm).
- 相贯孔 (cắt vuông góc phương cố định): giữ trục xoay đứng yên, tính góc từ normal cố định — cần trục U tách biệt.
- Cone marker animation: đọc `MachinePoint.normal` để đặt hướng cone đúng mặt cong.

**Ước lượng:** Bước 1-2 (data model + nối surfaceNormal + cone verify) = độ khó TB, không phá vỡ pipeline hiện có (thêm field, không đổi logic cũ). Bước 3 (trục U + 相贯孔) = Cao, phụ thuộc quyết định máy đích có multi-axis không.

---

## Chi tiết kỹ thuật — Loop Chaining Gap (A5)

**Phát hiện từ verify code (2026-07-30):** Kiểm tra khả năng xử lý STEP với biên dạng cắt BẤT KỲ (sketch tự do từ CAD). Kết luận: xử lý được phần lớn, nhưng chưa robust với biên dạng phức tạp.

### Hiện trạng (đã verify code `OcctTubeAnalyzer.cpp`)

**✅ Xử lý tốt — biên dạng bất kỳ:**
- `discretizeLoop()` (dòng 347) dùng `GCPnts_UniformDeflection` + `BRepAdaptor_Curve` → rời rạc hóa MỌI loại curve (line/arc/ellipse/B-spline/NURBS). Spline tự do vẽ trong SolidWorks cũng OK.
- `getSurfaceType()` (dòng 391) nhận cả `GeomAbs_BSplineSurface`.
- `findCutBoundaryEdges()` (dòng 547) phân loại boundary theo **class của face** (OuterTube ↔ cut surface), KHÔNG theo hình dạng lỗ → lỗ hình gì cũng bắt được. Guard tốt: skip seam/degenerate edge.
- STEP chỉ lưu B-Rep (mặt/cạnh), KHÔNG lưu sketch history → mình chỉ cần trích cạnh, không quan tâm cách vẽ.

**⚠️ 3 điểm yếu với biên dạng phức tạp:**

1. **Greedy first-match chaining** (`chainEdgesIntoLoops`, dòng 665-686): vòng lặp lấy edge ĐẦU TIÊN khớp khoảng cách đỉnh rồi `break`. Đây là **Pattern 2 (first-match vs best-match)** trong known-bug-patterns. Nếu tại 1 đỉnh có >2 cạnh gặp nhau (self-intersect, hình số 8, lỗ tiếp giáp) → chọn bừa cạnh đầu → nối sai loop.
   - **Fix:** khi nhiều edge cùng khớp `tol::gapClose`, chọn edge có **góc rẽ hợp lý nhất** (best-match theo hướng tiếp tuyến) thay vì first-match.

2. **`isConcaveEdge()` chưa bật** (dòng 599-600, TODO): hàm phân biệt concave/convex đã viết đủ (dòng 607-642) nhưng comment "skip dihedral check for now". Hiện thu MỌI boundary edge → có thể false positive (bắt nhầm cạnh không phải đường cắt).
   - **Fix:** bật filter `isConcaveEdge` nếu gặp false positive; cần test với STEP thật.

3. **Không xử lý open contour** (dòng 691): chỉ nhận loop khép kín (`chain.size() >= 3` + đóng vòng). Biên dạng cắt hở (rãnh không kín) bị bỏ.
   - **Fix:** hỗ trợ open chain nếu cần cắt rãnh hở.

### Kết luận & hành động
- **Đường cong bất kỳ + lỗ đơn giản khép kín:** ✅ đã chạy tốt, không cần sửa.
- **Biên dạng phức tạp (nhánh/self-intersect):** ⚠️ cần A5 — best-match chaining + (tùy) bật isConcaveEdge.
- **Nên làm khi:** gặp STEP thật nối sai loop. Thêm logging trong `chainEdgesIntoLoops` để phát hiện đỉnh có >2 edge khớp → xác nhận có cần fix không trước khi sửa.
- Độ khó TB, khu trú trong 1 file (`OcctTubeAnalyzer.cpp`), không ảnh hưởng pipeline khác.

---

## Đề xuất thứ tự thực hiện

```
1. PHASE A (G-code quality)      ← làm ngay, tác động lớn, chi phí thấp
2. PHASE B (craft cơ bản)         ← hoàn thiện toolpath core
3. PHASE D (nesting/sort)         ← tối ưu vật liệu thực dụng
4. PHASE C (special, cần trục U/A)← khi xác định máy đích có bevel/multi-axis
5. PHASE F (machine mode)         ← khi kết nối máy thật
6. PHASE E (modeling/vẽ part)     ← cuối cùng, khó nhất, có thể skip nếu chỉ import
```

## Quyết định kiến trúc cần chốt trước khi làm sâu

1. **Máy đích có bao nhiêu trục?** X Y A (hiện tại) hay X Y Z U A + bevel như TubeKit? → ảnh hưởng Phase C, F.
2. **G-code kiểu inline (M67 analog) hay macro subroutine (o<> call)?** → hiện inline hợp lý vì chạy độc lập, không trên TubeHMI.
3. **Có cần vẽ part mới không, hay chỉ import?** → quyết định có làm Phase E không.
4. **Phạm vi vật liệu: chỉ ống, hay cả thép hình?** → ảnh hưởng Recognition + Phase E3.
