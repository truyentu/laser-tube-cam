# TubeKit Manual — Workflow & Tính năng CAM đầy đủ

**Nguồn:** `docs/raytools/tubekit_full_text.txt` (manual 77 trang, RAYTOOLS/嘉强 Jiaqiang)
**Ngày:** 2026-07-30
**Kết hợp với:** `research-tubekit-system-config.md` (config XML), `research-tubeHMI-architecture.md`
**Mục đích:** Nắm workflow người dùng + toàn bộ feature CAM để định hướng pipeline & UI project laser_asking.

> TubeKit = phần mềm **套料 (nesting/CAM) 3D** cho hệ máy cắt laser ống của Jiaqiang, làm việc cặp với **TubeHMI** (phần điều khiển máy). Xuất file **.epf** (gia công, mở bằng TubeHMI) và **.eedf** (bản vẽ, mở lại bằng TubeKit).

---

## 1. WORKFLOW CHÍNH (6 bước) — mục 1.2

```
Thêm zero (Add part) → Sửa part (Edit) → Đặt công nghệ (Craft) → Nesting (排样) → Sắp xếp (排序 Sort) → Xuất (Export .epf)
```

1. **Thêm part**: nút "+" ở sidebar trái → "Từ file" (STEP/eedf). Thép hình (góc/U/工字) phải tick **<片钢/型钢>** (sheet/profile steel) khi import.
2. **Sửa part**: xoay tiết diện, sửa vector đường viền, chia đường cong, vẽ đường bao (包覆线).
3. **Đặt công nghệ**: lead, compensate, microjoint + công nghệ đặc biệt (焊缝补偿 weld comp, 相贯孔 intersect hole).
4. **Nesting**: đặt số lượng mỗi part → auto/manual nesting → kết quả hiện panel dưới (số part, số lần gia công, tỉ lệ tận dụng).
5. **Sort**: auto (theo Y / theo mặt) hoặc manual.
6. **Export**: chọn folder → lưu .epf (hoặc "Export processing task package" = gộp tất cả vào 1 .epf để quản lý + đếm).

---

## 2. UI LAYOUT (mục 1.1) — xác nhận cấu trúc project mình đang làm

```
┌─ Title bar
├─ Toolbar (ribbon)
├──────────┬──────────────────────┬─────────┐
│ Part     │   3D viewport        │ Layer   │
│ sidebar  │                      │ tools   │
│ (trái)   │                      │ (phải)  │
├──────────┴──────────────────────┴─────────┤
│ Nesting results  |  Log (dưới)             │
└────────────────────────────────────────────┘
```
- Double-click part thumbnail ở sidebar → chuyển giữa các part. Part có viền xanh = đang hiển thị.
- Part có **icon bút xanh** (蓝笔) = do TubeKit vẽ → click để vào lại màn hình vẽ sửa.

→ Khớp chính xác layout project mình (PartsListWidget trái, LayerPanel phải, NestingResults dưới).

---

## 3. NHÓM "VIEW" (查看) — mục 2.1

| Nút | Chức năng |
|-----|-----------|
| **选择 Select** ▾ | Dropdown: 全选(all)/反选(invert)/chọn theo mặt. Ngoài ra sidebar part có nút select riêng (all/none/invert) |
| **显示 Display** ▾ | Dropdown bật/tắt marker: **渲染模式 render mode**, 显示序号 số thứ tự, **显示法向量 normal vector** (= hướng đầu cắt), 显示路径起点 start point, skin sáng/tối |
| **调整视图 View** ▾ | 正视图/左视图/右视图... (front/left/right view) |

**Thao tác chuột (quan trọng cho viewport project mình):**
- Xoay quanh Y: **Shift + giữa chuột** kéo
- Pan: **Ctrl + giữa chuột** kéo
- Xoay 3D tự do: giữa chuột kéo
- Fit all: chuột phải → 缩放 → 查看全部

→ Project mình cần map đúng: LMB rotate hiện tại KHÁC TubeKit (TubeKit dùng middle-button). **Normal vector = hướng đầu cắt** — liên quan trực tiếp bug cone hướng cắt đã gặp trước đó.

---

## 4. THÊM PART (添加零件) — mục 2.2 — 6 cách

| Cách | Mô tả | Tiết diện hỗ trợ |
|------|-------|------------------|
| 从文件添加 From file | Import STEP (UG/SolidWorks, hướng ép phải trùng X/Y/Z) hoặc .eedf | Auto nhận tiết diện |
| 添加标准零件 Standard part | Vẽ nhanh part chuẩn | Hạn chế nhưng nhanh |
| 绘制包覆零件 Wrapping part | Bọc hình phẳng lên mặt ống (hoa văn/nghệ thuật) | Tròn/vuông/CN/elip/oval |
| **绘制零件 Draw part** | Vẽ đầy đủ | **Tròn, CN, oval, elip, thép góc L, thép U, thép dẹt, 工字 H-steel** |
| 添加栏杆零件 Railing part | Part lan can cầu thang (có/không lỗ) | Tròn, CN |
| 快速创建零件 Quick create | Model đục lỗ nhanh theo tham số | Tròn, vuông |
| 楼梯栏杆拆单 Stair railing | 1 click ra bộ part lan can cầu thang | — |

**Import (2.2.1) — tham số quan trọng:**
- **截面类型 Section type**: nhận dạng tiết diện (sai → không đọc được bản vẽ)
- **拉伸方向 Extrusion direction**: Auto/thủ công (sai → thành "异型管 profiled tube")
- **分面切割 Face cutting**: bắt buộc tick cho thép hình (L/U/H/C/dẹt) → nhận tiết diện đúng + tự cấp special toolpath
- **嵌套孔 Nested hole**: cắt part dạng tấm trên phế liệu ống
- **图层映射 Layer map**: 识别打标图层 phân biệt lỗ xuyên vs lỗ khắc (marking)

**Draw part chi tiết (2.2.4):** 主管(main tube) + 支管(branch = lỗ). Lỗ: tròn/CN/oval/elip, array X/Y, xoay X/Y/Z. Tick 打标(marking) → lỗ không xuyên thủng.
- **V-groove**: 尖角V(nhọn)/圆角V(bo)/左右90°V/底部释放孔(release hole) — để gập tạo hình
- **切断/圆弧管头**: mặt cắt / đầu ống cung tròn

---

## 5. NHÓM "GRAPHIC PROCESS" (图形工艺) — mục 2.3 — CỐT LÕI CAM

| # | Tính năng (zh / en) | Chi tiết | Ánh xạ config |
|---|---------------------|----------|---------------|
| 2.3.1 | **起点 Starting point** | Vị trí bắt đầu cắt (điểm trắng). Đặt closure/gap/overcut. Batch: near (gần Y=0) / far | `StartPointBatchParameter` |
| 2.3.2 | **引刀线 Lead** | Đưa start point ra vùng phế. Type: 直线(line) / 直线+圆弧(line+arc). Có 引线/引出线, 板外引入 (off-board, cho thép hình), **检查引线 check lead** (kiểm tra giao cắt) | `LeadInParameterCommon/BoardOut` |
| 2.3.3 | **补偿 Compensate** | Bù bề rộng khe cắt (~½ kerf). 内缩(inner shrink cho lỗ) / 外扩(outer expand cho cắt đứt) / auto. **Làm TRƯỚC nesting** | `OffsetParameter` |
| 2.3.4 | 补偿拓展样式 Compensate ext | 最大切割 max cut (boolean union) / 最小切割 min cut (boolean diff) — cho lỗ nghiêng lắp support | — |
| 2.3.5 | **微连 Microjoint** | Chừa đoạn nhỏ không cắt để part không rơi. Theo số lượng / khoảng cách | `BatchMicroConnectivityParameter` |
| 2.3.6 | **切碎 Chop** | Cắt vụn phế trong lỗ. 网格切碎(grid)/拐角切碎(corner)/手动. Đường xanh, cắt trước lỗ | `GridChopParameter`, `CornerChopParameter` |
| 2.3.7 | **反向 Reverse** | Đổi chiều cắt CW↔CCW. Part reverse xoay 180° | — |
| 2.3.8 | **飞行切割 Flycut** | Nối các lỗ đều nhau cắt liền tăng tốc. **圆弧飞切(circle)** / **方孔飞切(rect)**. 分段飞切 subsection cho part dài | `FlyCutCircle/Straight/Rectangle` |
| 2.3.9 | 微移 Move | Dịch hình theo X/Y | — |
| 2.3.10 | **桥接 Bridge** | Nối chữ rỗng để lỗ trong chữ không rơi. Cần tick 打散文字 nếu vẽ chữ bằng TubeKit | `BridgeConnectionParameter` |
| 2.3.11 | 删除 Delete | Xóa part khỏi kết quả nesting | — |
| 2.3.12 | **清除 Clear** ▾ | Xóa công nghệ đã đặt: 清除引入线/补偿/微连... | (nhiều Clear*) |

---

## 6. NHÓM "SPECIAL / PART CORRECTION" — mục 2.4 & 2.5

### 特殊工艺 Special (2.4)
| Tính năng | Chi tiết |
|-----------|----------|
| **相贯孔 Intersect hole** | Cắt vuông góc mặt cong (trục xoay KHÔNG quay). 3 loại: 普通(normal, ⊥ mặt hình) / 水平(horizontal, ⊥ YOZ) / 竖直(vertical, ⊥ XOY) |
| **内轮廓切割 Inner contour** | Đổi toolpath từ đường viền ngoài → trong (cho mặt cắt nghiêng) |
| **焊缝补偿 Weldseam compensation** | Cắt vát mép thành ống (坡口/bevel groove) để lắp ghép khít. "补偿所有截面" = bù tất cả mặt cắt |
| **公母拼接 Male/Female splicing** | Ghép chữ L ống CN. "公+母" hoặc "母+母" ghép được, "公+公" không. Có 半焊缝半公母, 壁厚过切 (wall thickness overcut) |

### 零件修正 Part Correction (2.5)
| Tính năng | Chi tiết |
|-----------|----------|
| **截面修正 Section correction** | R角微调(R-corner ±3mm), 镜像(mirror qua YOZ — sửa khi motor quay ngược làm part bị gương), 旋转截面(rotate section, cho ống dị hình) |
| **曲线工具 Curve tool** | 绘制文字(text), 绘制包覆线(wrap line), 曲线分割(split), 合并相连线(merge), 打散曲线(explode cho thép hình), 分割长孔(split long hole → C-common-edge), 细长条替换为线(thin strip→line), **一键特殊刀路(one-key special toolpath cho ống CN倒角0)**, 使曲线独立(make independent) |
| **刀路防撞 Toolpath anti-collision** | 自动防撞(auto): cần **切割头配置(cutting head config)** + 跟随高度(follow height ~1mm) + 偏摆距离(swing dist). 手动修改轮廓向量(manual edit contour vector kéo node) |

→ **XÁC NHẬN:** "刀路防撞 Toolpath anti-collision" LÀ tính năng thật (dù không có trong file dịch en), dùng **切割头配置** (chính là `CuttingHeadConfigParameter.xml` — profile nón nozzle). Nút mình giữ lại là đúng.
→ **焊缝补偿 = bevel groove** dùng trục A nghiêng (khớp `EnableBevelCutting`, `AAxisTiltLimit=45` trong UserParameter).

---

## 7. NESTING (排样) — mục 2.6

- **共边 Common edge**: 全等共边(congruent, 2 cắt đứt trùng khít) / 孤岛共边(island: 连割/三刀切/单零件切割)
- **自动排样 Auto nesting**: tham số:
  - 管材长度 tube length, **尾料长度 tail length** (chuck grip → đầu cắt), 零件间距 part spacing
  - 圆管旋转任意角度 (ống tròn xoay bất kỳ để tiết kiệm), 禁止Z/Y轴旋转, 尾部放入 (tail insert cho zero-tail)
- **手动排样 Manual nesting**: tạo ống trống → chọn part → xếp vào. Điều chỉnh: tiến/lùi/xoay/lật Z 180°
- **合并零件 Merge part** (2.6.4): gộp part ngắn thành part dài (cho máy có auto-avoid yêu cầu part cuối > độ dài tối thiểu, hoặc下料 unload cần part đủ dài). Auto/manual, undo/redo được

→ **Merge part thuộc Nest** (khớp việc mình chuyển Merge part sang nhóm Nest). Tail length = chuck grip trong project mình.

---

## 8. SORT (排序) — mục 2.7

- **按Y从小到大 Sort along Y**: Y = hướng dọc ống. Từ mặt đầu → cuối, cùng Y thì theo CW. Kết quả như lò xo cuộn vòng.
- **按面排序 Sort by face**: cho ống CN/vuông (và tròn coi vùng góc nhỏ là 1 mặt). Ưu tiên hết 1 mặt rồi xoay mặt khác → giảm số lần xoay. Cần **分段长度 subsection length**. Đường空移 space path tối ưu hình "S".
- **手动排序 Manual sort**: click theo thứ tự mong muốn.

→ Khớp `SortByFaceParameter.SubsectionFlyLength=100`. Project mình OrderingStage nên hỗ trợ 2 chiến lược này.

---

## 9. EXPORT & REPORT — mục 2.8, 2.9

- **导出加工任务包**: gộp tất cả nesting result → 1 file .epf → TubeHMI mở tự vào giao diện kế hoạch gia công (hiện "已加工/总次数", tự chuyển result kế tiếp)
- **导出单个零件**: .epf (1 part, TubeHMI mở) hoặc .eedf (bản vẽ, TubeKit mở lại)
- **排样报告 Nesting report**: 简易(simple) / 详细(detailed: part info, tube info, tổng hợp, danh sách). Giá part đặt ở **报价配置 pricing config** (khớp `ReportSettingParameter`)

---

## 10. MÔ PHỎNG (模拟 Simulate) — mục 3.1

- Động (dynamic): mô phỏng đầu cắt chạy trên ống — thấy thứ tự, hướng cắt. Chỉnh tốc độ, kéo tiến độ, dừng.
- Tĩnh (static): điều chỉnh thứ tự part.
- **工字钢/异形管: mô phỏng làm 干涉检测 (interference/collision detection)**

→ Khớp AnimationController + nút Simulate + play-nav + speed slider mình đã làm. Cone marker = đầu cắt mô phỏng.

---

## 11. ĐỐI CHIẾU TỔNG THỂ VỚI PROJECT laser_asking

### Khớp tốt (project đang đi đúng)
- Layout UI (part sidebar / viewport / layer / nesting-log) ✅
- Pipeline: Import → Recognition → ... → PostProcess ✅ khớp workflow 6 bước
- Ribbon groups (View, Part Correction, Graphic Process, Nest, Sort, File) ✅
- Simulate + animation ✅
- Merge part thuộc Nest ✅

### Thiếu / cần bổ sung (theo độ ưu tiên CAM)
| Tính năng | Độ khó | Ghi chú |
|-----------|--------|---------|
| Lead check (kiểm tra giao cắt引线) | TB | An toàn toolpath |
| Compensate inner/outer/auto | TB | Đã có CompensationStage cơ bản |
| Microjoint by count/distance | TB | |
| Flycut 3 loại (circle/rect/subsection) | Cao | Tăng tốc cắt |
| Bridge (chữ rỗng) | TB | |
| Chop (grid/corner) cắt vụn phế | TB | |
| **相贯孔 Intersect hole** (3 loại) | Cao | Cắt ⊥ mặt cong, trục xoay đứng yên |
| **焊缝补偿 Weld/bevel groove** | Rất cao | Cần trục A nghiêng |
| **刀路防撞 Anti-collision** | Cao | Cần cutting head profile (nón) |
| Common edge nesting | Cao | Tiết kiệm vật liệu |
| Sort by face | TB | Giảm số lần xoay |
| Thép hình L/U/H/dẹt | Rất cao | Mở rộng ngoài "ống" |
| Railing/stair (lan can) | Cao | Tính năng ngành xây dựng |
| Nesting report + pricing | TB | |

### Convention quan trọng rút ra (liên quan bug đã gặp)
- **法向量 Normal vector = hướng đầu cắt** khi cắt hình đó → dùng verify hướng cone marker.
- **相贯孔**: khi cắt lỗ mặt cong, trục xoay U quay làm đường kính trong/ngoài khác nhau. Muốn cắt vuông góc → trục xoay đứng yên (đây là lý do vật lý của việc cone hướng).
- Chuột: TubeKit dùng **middle-button** rotate/pan (project mình đang LMB) — nếu muốn giống thì đổi.

---

## 12. CÁCH TUBEKIT VẼ/TẠO ỐNG — Parametric vs Sketch

**Câu hỏi cốt lõi:** TubeKit tạo ống bằng "điền thông số có sẵn" hay "vẽ sketch → 3D như CAD (SolidWorks/Fusion)"?
**Trả lời:** CẢ HAI, nhưng nghiêng về parametric. Nó là **"CAD lai CAM chuyên biệt cho ống"**, nằm giữa parametric thuần và full-CAD sketch.

### 12.1 Hai kiểu tạo ống trong TubeKit

**Kiểu 1 — Parametric (điền thông số, KHÔNG vẽ tay):**
| Chức năng (manual) | Cách dùng |
|--------------------|-----------|
| 添加标准零件 Standard part (2.2.2) | Điền số → ra ống chuẩn nhanh |
| 快速创建零件 Quick create (2.2.6) | Điền管长/图层尺寸/间隔 → tự sinh ống + lỗ array |
| 绘制零件 Draw part (2.2.4) — phần main tube | Chọn loại (tròn/CN/oval/elip/L/U/dẹt/H) + điền tham số → preview → Apply |
- Đầu vào lấy từ template `CreatePartParameter.xml` (8 loại tiết diện).
- Đây là "wizard điền form", giống bạn nói.

**Kiểu 2 — Có yếu tố Sketch (vẽ tương tác):**
| Chức năng | Thao tác sketch-like |
|-----------|----------------------|
| Draw part — phần 支管 (branch/lỗ) | Đặt vị trí lỗ, array X/Y, xoay X/Y/Z tương tác |
| 曲线工具→绘制包覆线 Wrap line (2.5.2) | **Vẽ tự do đường cắt trên mặt ống** |
| 曲线工具→绘制文字 Draw text | Vẽ chữ lên mặt ống |
| 绘制包覆零件 Wrapping part (2.2.3) | Vẽ hình phẳng → bọc lên ống |
- Có **资源树 (resource tree)** ghi lại các bước thiết kế (manual 2.2.4: "左上角资源树显示设计步骤", right-click copy/delete/hide feature) — giống feature history của CAD.

### 12.2 Khác CAD thật (SolidWorks/Fusion) ở đâu

| | CAD thật | TubeKit |
|---|----------|---------|
| Tạo hình | Sketch 2D **tự do bất kỳ** → extrude/revolve/loft | Chọn **loại ống định sẵn** + feature định sẵn |
| Profile tiết diện | Vẽ hình thù bất kỳ | Chỉ tròn/CN/oval/elip/thép hình chuẩn |
| Feature tree | Đầy đủ parametric history | Có tree đơn giản (资源树) |
| Mục đích | Thiết kế sản phẩm 3D tổng quát | **CAM** — chuẩn bị ống để cắt laser |

→ TubeKit **giới hạn profile ở loại ống chuẩn** (không vẽ tiết diện tự do), nhưng **cho phép sketch cho lỗ/đường bao/chữ** trên mặt ống. Trải nghiệm giống "wizard tạo ống" + vẽ chi tiết, không phải "phần mềm CAD trắng".

### 12.3 Engine đảm nhận (kiến trúc)

Config CHỈ lưu tham số/template — KHÔNG phải engine. Engine dựng hình là **AnyCAD SDK**:
```
Tham số (CreatePartParameter.xml) / thao tác sketch
        ▼
AnyCAD.Tube.Data/View     — mô hình ống chuyên biệt
AnyCAD.Sketch.* + Gcs      — sketch 2D có ràng buộc (lỗ, đường bao)
AnyCAD.Feature.Kernel      — extrude cut tạo lỗ, cắt đứt, V-groove
AnyCAD.Geometry.Kernel     — dựng B-Rep
        ▼
OpenCascade (TK*.dll)      — kernel hình học bên dưới
```

### 12.4 Ý nghĩa cho project laser_asking

| Kiểu | Độ khả thi với OCCT trực tiếp (không AnyCAD) |
|------|----------------------------------------------|
| **Parametric** (điền số → ống tròn/CN + lỗ) | ✅ **Khả thi ngay** — `BRepPrimAPI_MakeCylinder/MakeBox` + boolean cut. Project đã dùng các hàm này trong TubeViewerWidget |
| **Sketch tự do** (vẽ đường bao/chữ trên mặt) | ❌ Khó — cần sketch constraint solver (phần AnyCAD đóng gói sẵn, mình phải tự xây) |

**Khuyến nghị (bổ sung Phase E của roadmap):**
1. **Bắt đầu bằng parametric** — dialog điền form cho ống tròn/CN + lỗ tròn/CN, dùng OCCT trực tiếp. Đủ cho phần lớn nhu cầu cắt ống, khả thi ngay.
2. Loại phức tạp (thép L/U/H, V-groove, lỗ nghiêng array) — parametric nhưng cần nhiều công geometry hơn.
3. **Sketch tự do (vẽ đường bao/chữ)** — để cuối, hoặc skip nếu chỉ cần cắt theo contour import. Đây là phần khó nhất vì thiếu sketch solver.

**Kết luận:** TubeKit vẽ ống **chủ yếu parametric** (điền thông số loại ống định sẵn), **có thêm sketch hạn chế** (lỗ/đường bao/chữ trên mặt ống) — KHÔNG phải full-CAD sketch tự do như SolidWorks. Với project mình, parametric hoàn toàn làm được bằng OCCT trực tiếp; sketch tự do mới là phần cần đầu tư lớn.

---

## 13. LẶP LẠI — 2 MỨC: array lỗ vs quantity nesting

**Câu hỏi:** TubeKit có tính năng lặp lại part/feature giống nhau không?
**Trả lời:** Có 2 mức lặp KHÁC NHAU. KHÔNG có "linear/circular pattern part" kiểu CAD.

### 13.1 Mức 1 — Array LỖ trong 1 part (hole array)

Lặp **feature (lỗ)** trên cùng 1 ống. Nguồn manual:
- Mục 2.2.4 (Draw part): "支持孔沿X/Y 方向阵列" — array lỗ theo phương **X/Y**; array Z bằng cách kết hợp **Y-rotation**
- Mục 2.2.6 (Quick create) — `分孔模式` (chế độ chia lỗ), 4 kiểu:
  - 等距平分 — chia đều
  - 中间固定两端平分 — giữa cố định, 2 đầu chia đều
  - 两端固定中间平分 — 2 đầu cố định, giữa chia đều
  - 不相等多孔距 — khoảng cách lỗ không đều
- Tham số lỗ (2.2.6): 孔数(số lỗ), 孔距(khoảng cách), 头长/尾长(head/tail length), 相贯角度, 管面角度, 孔旋转

→ Đây là lặp hình học **trong lúc TẠO part**. Thuộc modeling.

### 13.2 Mức 2 — Quantity PART → nesting nhân bản

Lặp **nhiều bản part giống nhau**, KHÔNG phải pattern hình học:
- Mục 1.2.4: "单击零件小图**为每个零件设定数量**" — click part → đặt **số lượng**
- Rồi **auto nesting** tự xếp N bản copy lên chiều dài ống, tối ưu vật liệu
- Kết quả nesting hiện: số part / số lần gia công / tỉ lệ tận dụng (utilization)

→ Đây là lặp **để sản xuất** (quantity), xử lý qua thuật toán nesting, không phải pattern thủ công.

### 13.3 KHÔNG có linear/circular pattern part

TubeKit **không** có "pattern 1 part thành mảng đều trên ống" như SolidWorks. Việc nhân part = **nesting** (xếp tối ưu). Hợp lý vì mục đích CAM: cần tiết kiệm vật liệu, không cần pattern hình học.

### 13.4 Đối chiếu project laser_asking

| Loại lặp | TubeKit | Project mình | Ghi chú |
|----------|:-:|:-:|---------|
| **Array lỗ (X/Y/Z)** trong part | ✅ Draw part | ❌ chưa | Thuộc **Phase E — Task E2** (`gp_Trsf` + `BRepBuilderAPI_Transform` lặp → cut). Đã ghi trong plan-phase-e |
| **Quantity part → nesting** | ✅ | ⚠️ cần verify | NestingResults cơ bản — chưa rõ đã hỗ trợ set quantity + nhân bản chưa. Thuộc **Phase D — Nesting** |
| Linear/circular pattern part | ❌ (không có) | — | Không cần làm |

**Hành động:**
- Array lỗ: implement trong Phase E (FeatureCutter) — 4 chế độ chia lỗ như Quick create.
- Quantity nesting: verify OrderingStage/NestingResults hiện có set quantity chưa; nếu chưa → Phase D.
- Pattern part kiểu CAD: bỏ qua (TubeKit cũng không có).
