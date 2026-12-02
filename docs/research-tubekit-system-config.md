# TubeKit System/ — Phân tích từng file config

**Nguồn:** `C:\RayToolSoftWare\TubeKit\System\` (11 file)
**Ngày:** 2026-07-30
**Mục đích:** Hiểu kiến trúc tổng thể TubeKit (CAM) qua từng file cấu hình, tham chiếu cho pipeline CAM project laser_asking.
**Cách làm:** Đọc lần lượt từng file, ghi lại chức năng, cập nhật dần.

---

## Tổng quan 11 file

| # | File | Kích thước | Nhóm chức năng | Trạng thái |
|---|------|-----------|----------------|-----------|
| 1 | SystemLanguageParameter.xml | 102 B | Ngôn ngữ hệ thống | ✅ đọc |
| 2 | ReportSettingParameter.xml | 217 B | Cấu hình báo cáo | ✅ đọc |
| 3 | UserParameter.xml | 917 B | Tham số người dùng / CAM | ✅ đọc |
| 4 | GcodeParameter.xml | 3.4 KB | Sinh G-code | ✅ đọc |
| 5 | CamPrecisionHelperParameter.xml | 2 KB | Tolerances CAM | ✅ đọc |
| 6 | CuttingHeadConfigParameter.xml | 18 KB | Đầu cắt | ⏳ |
| 7 | CreatePartParameter.xml | 15 KB | Tạo part | ⏳ |
| 8 | TubeKitSystemParameter.xml | 34 KB | Tham số hệ thống chính | ⏳ |
| 9 | AboutTranslation.xml | 13 KB | Dịch phần About | ⏳ |
| 10 | CamLanguageTranslation.xml | 2.8 MB | Dịch UI CAM (tên nút/menu) | ✅ đã trích tên nút |
| 11 | NestLanguageTranslations.xml | 424 KB | Dịch phần nesting | ⏳ |

---

## 1. SystemLanguageParameter.xml (102 B)

**Chức năng:** Lưu ngôn ngữ giao diện đang chọn.
```xml
<LanguageParameter>
  <LanguageType>en_US</LanguageType>
</LanguageParameter>
```
- Chỉ 1 field `LanguageType`. Đổi ngôn ngữ toàn app qua đây, khớp với các file dịch (CamLanguageTranslation, NestLanguageTranslations).
- **Project mình:** tương đương QSettings lưu locale nếu làm đa ngôn ngữ.

---

## 2. ReportSettingParameter.xml (217 B)

**Chức năng:** Cấu hình báo cáo (report) sau nesting.
```xml
<ReportSettingParameter>
  <reportUserTemplate />
  <PricingUnitPara>
    <pricingUnitsUser />
    <SelectPricingUnit>CNY</SelectPricingUnit>
  </PricingUnitPara>
</ReportSettingParameter>
```
- `reportUserTemplate`: template báo cáo tùy biến (rỗng = mặc định)
- `SelectPricingUnit`: đơn vị tiền tệ báo giá (CNY) — báo cáo TubeKit có **tính giá** (vật liệu, thời gian cắt)
- **Project mình:** nút "Nesting report" trong ribbon → khi làm cần tính năng report kèm pricing.

---

## 3. UserParameter.xml (917 B) — QUAN TRỌNG

**Chức năng:** Tham số CAM cấp người dùng — nhiều giá trị ảnh hưởng trực tiếp pipeline geometry/toolpath.

| Field | Giá trị | Ý nghĩa |
|-------|---------|---------|
| `LinkLineAcc` | 0.09 | Tolerance nối đường (link line) |
| `SamePathAcc` | 0.1 | Tolerance nhận đường trùng |
| `MinLengthInSamePath` | 1 | Độ dài tối thiểu trong path trùng |
| `NoLinePointCount` | 100 | Số điểm khi không phải line (rời rạc hóa cong) |
| `MinEdgeLength` | 0.1 | Độ dài cạnh tối thiểu |
| `CircleTubePointAngle` | 2 | Góc rời rạc hóa ống tròn (2°/điểm) |
| `EnableNodePointSnap` | true | Bắt điểm node |
| `IsPartGroupByThickness` | true | Nhóm part theo độ dày |
| `IsCirclePipeDiameterDisplay` | true | Hiển thị đường kính ống tròn |
| `SizeUnitType` | Mm | Đơn vị (mm) |
| `IsBeforeSimStartCheck` | true | Kiểm tra trước khi mô phỏng |
| **`EnableBevelCutting`** | **false** | **Bật cắt vát mép (bevel)** |
| **`AAxisTiltLimit`** | **45** | **Giới hạn nghiêng trục A (±45°) cho bevel** |
| `AAxisSwingLength` | 0 | Chiều dài swing trục A |
| `MapLayerNum` | 8 | Số layer (khớp 8 layer màu trong LayerPanel!) |

**Phát hiện quan trọng:**
- **Bevel cutting** (cắt vát) điều khiển qua trục A nghiêng ±45° — khớp với phân tích TubeHMI (trục A = pendulum). Project mình chưa có.
- `MapLayerNum=8` → xác nhận hệ thống **8 layer** (LayerPanel mình đang có 10 màu, TubeKit dùng 8).
- `CircleTubePointAngle=2` → rời rạc hóa ống tròn 2°/điểm — tham chiếu cho stage Unwrap/Toolpath.

**Đối chiếu tolerances.h project mình:**
- `SamePathAcc=0.1`, `LinkLineAcc=0.09`, `MinEdgeLength=0.1` — các giá trị TubeKit dùng, có thể so với `ltc::tol::*`.

---

## 4. GcodeParameter.xml (3.4 KB)

**Chức năng:** Cấu hình sinh G-code (stage PostProcess). Chi tiết đã phân tích trong `research-tubeHMI-architecture.md` phần G.
Tóm tắt cho TubeKit:
- Trục: X Y Z U A (CurvatureName D)
- LinuxCNC: macro `o<...> call`, G64 blending
- M-code: M62/M63 (laser), M64/M65 (flycut), M180 P0
- Arc fitting: `IsEnableArcFit=true`, `FitArcAcc=0.1`
- Chuck avoid, tìm tâm ống nhiều mặt (single/two/three face center)

---

## 5. CamPrecisionHelperParameter.xml (2 KB)

**Chức năng:** Tolerances nội bộ CAM (không lộ cho user). Đã phân tích session trước.
Các nhóm tolerance: Chop, Weld, Nesting, Simulation, GCode filter, Offset intersect.
Giá trị chính: `AnalysisSamePointAcc=0.001` (= coincident), `GCodeFilterSamePoint=0.001`, `WeldSamePointAcc=0.005`, `SimMinLength=0.5`.

---

## 6. CuttingHeadConfigParameter.xml (18 KB)

**Chức năng:** Thư viện cấu hình đầu cắt (cutting head/nozzle) — dùng cho kiểm tra va chạm.

**Cấu trúc:**
```xml
<CuttingHeadConfigParameter>
  <CurCuttingHeadIndex>0</CurCuttingHeadIndex>   <!-- đầu cắt đang chọn -->
  <CuttingHeadParameters>
    <CuttingHeadParameter>
      <CuttingHeadName>BC.BM03E.1002</CuttingHeadName>
      <CuttingHeadSizes>
        <CuttingHeadSize>
          <BottomDiameter>78</BottomDiameter>
          <TopDiameter>78</TopDiameter>
          <Height>50</Height>
        </CuttingHeadSize>
        ... (nhiều tầng)
      </CuttingHeadSizes>
    </CuttingHeadParameter>
    ... (nhiều đầu cắt)
  </CuttingHeadParameters>
</CuttingHeadConfigParameter>
```

**Các model đầu cắt tìm thấy:** BC.BM03E.1002, BD08K, BM1100012, BMH111036A... (mỗi cái là 1 loại nozzle thương mại).

**Cách mô tả hình học:** mỗi đầu cắt = chuỗi các tầng `{BottomDiameter, TopDiameter, Height}` — vẽ thành **profile hình nón nhiều tầng** (từ thân trên ~Ø78 thu nhỏ dần xuống đầu nozzle ~Ø3.2). Đây là biên dạng xoay tròn quanh trục Z.

**Công dụng:** Dùng để **kiểm tra va chạm nozzle với phôi** (collision detection) — chính là tính năng **"Toolpath anti-collision"** trong ribbon CAM. Khi đầu cắt nghiêng (bevel) hoặc cắt gần thành ống, profile nón này kiểm tra có đâm vào phôi không.

**Đối chiếu project mình:**
- Chưa có thư viện đầu cắt. Nếu làm anti-collision → cần model đầu cắt dạng profile nón này.
- Liên quan `defaultStandoff` trong MachineConfig hiện tại (khoảng cách nozzle-phôi).

---

## 7. CreatePartParameter.xml (15 KB)

**Chức năng:** Template mặc định khi **tạo part mới** (vẽ ống chuẩn không cần import model). Cho biết TubeKit hỗ trợ những **loại tiết diện ống/thép** nào.

**Cấu trúc:** `<createMainPart>` → `<createPartType>MainTubeCircle</createPartType>` + template cho từng loại:

| Loại (tag) | Tiết diện | Tham số riêng |
|-----------|-----------|---------------|
| `cyclePart` | Ống tròn | `CircleRadius=30` |
| `recPart` | Ống chữ nhật | `PartWidth=60, PartHeight=40, CornorRadius=3` |
| `waistPart` | Ống oval/waist | `PartWidth=40, PartHeight=20` |
| `ellispePart` | Ống elip | `LongAxisLength=40, ShortAxisLength=20` |
| `angleSteelPart` | **Thép góc (L)** | `PartWidth=200, PartHeight=100` |
| `channelPart` | **Thép U (channel)** | `PartWidth=100, PartHeight=200` |
| `hotRollAngleSteelPart` | **Thép góc cán nóng** | `HotRollRadius1=20, HotRollRadius2=5` |
| `hotRollChannelPart` | **Thép U cán nóng** | `WingEdgeSlope=0.1, AverageLegThickness=10` |

**Trường chung mỗi part:** `PartThickness` (độ dày), `PartLength` (chiều dài), `bOneOff` (part đơn), `bRecognizeBevel` (nhận diện vát mép), `bHideFeature`, `PartDes` (mô tả).

**Phát hiện quan trọng:**
- TubeKit hỗ trợ **8 loại tiết diện**, KHÔNG chỉ ống — mà cả **thép hình kết cấu** (L, U, thép cán nóng). Đây là phạm vi rộng hơn nhiều so với project mình (round + rect).
- `bRecognizeBevel` xuất hiện lại → bevel là tính năng xuyên suốt.
- Đây khớp với các nút "Add standard part" trong PartsListWidget.

**Đối chiếu project mình:**
- `TubeProfile` hiện chỉ round + rect. Nếu mở rộng → tham chiếu 8 loại này (đặc biệt L-steel, U-channel cho kết cấu thép).
- Empty-state PartsListWidget có nút "Add standard part" → cần dialog tạo part với các template này.

---

## 8. TubeKitSystemParameter.xml (34 KB) — QUAN TRỌNG NHẤT

**Chức năng:** Kho tham số hệ thống chính — lưu **tất cả cấu hình mặc định của mọi tính năng CAM**. File lớn nhất, xác nhận toàn bộ feature set của TubeKit. Chia thành 3 nhóm section lớn:

### 8.1 `<ImportFileParameter>` — tham số khi import model
| Field | Ý nghĩa |
|-------|---------|
| `IsPreview` | Xem trước khi import |
| `IsProfileSteel` | Là thép hình (không phải ống) |
| `IsOneCut` | Cắt một lần |
| `LeadInLength/LeadOutLength` | Chiều dài lead mặc định |
| `IsAnalysisNestedHole` | Phân tích lỗ lồng nhau |
| `IsRecognizeBevel` | Nhận diện vát mép |
| `LayerMap` | Ánh xạ layer |
| `IsOnlyAnalysisOuterShape` | Chỉ phân tích biên ngoài |

→ Tương ứng stage **Import + Recognition** của project mình.

### 8.2 `<MainViewParameter>` — hiển thị 3D viewport
- `DisplayParameter`: ~20 toggle hiển thị (ShowShapeNum, ShowShapeStart, ShowWorkPath, ShowNormalVector, ShowSection, **ShowCube**, ShowCoordinateGrid, ShowHighlightLeadIn, ShowUnclosedShapeRed...) — chính là menu dropdown "Display" trong ribbon View.
- `AdvanceSelectParameter`: chọn nâng cao theo **10 layer** (`IsSelectLayer1..10`), theo loại (Crops/Holes/Points), theo kích thước (Min/MaxShapeLength).
- `SortByFaceParameter`: `SubsectionFlyLength=100`.

→ **Phát hiện:** hệ thống hỗ trợ **10 layer** (khớp LayerPanel 10 màu của mình), dù `MapLayerNum=8` mặc định. "Display" dropdown mình đang có menu tạm → nên map theo các toggle thật này.

### 8.3 `<CraftParameter>` — THAM SỐ GIA CÔNG (lõi CAM)
Đây là phần giá trị nhất — cấu hình mặc định cho từng tính năng ribbon Graphic Process/Part Correction:

| Section | Tham số chính | Ánh xạ ribbon |
|---------|--------------|---------------|
| `LeadInParameterCommon` | LeadInType=Line, Angle=90, LineLength=3, ArcRadius=3, StartPointBatchPriority=Near | Leadin ▾ |
| `LeadOutParameterCommon` | tương tự lead-in | Leadin ▾ |
| `LeadInParameterBoardOut` / `LeadOutParameterBoardOut` | lead khi ra ngoài biên (Angle=180) | Leadin ▾ |
| `OffsetParameter` | OffsetSize, OffsetType=Auto, OffsetConner=RightAngle, IsMaxCutting | Compensate |
| `OverCutParamter` | Length=2 | Overcut |
| `GridChopParameter` | XCount/YCount, OffsetDis | Cutoff (chop lưới) |
| `FlyCutCircleParamter` | MaxDistance=50, CircleFitAcc=0.001, IsFlyByFace | Flycut (lỗ tròn) |
| `FlyCutStraightParamter` | DistanceOffset=20, MaxDistance=50 | Flycut (thẳng) |
| `FlyCutRectangleParameter` | DeviationDistance=1 | Flycut (chữ nhật) |
| `BatchMicroConnectivityParameter` | MicroConnectCount=5, MicroConnectSize=1, MicroConnectInterval=10, byCount/byDistance | Microjoint ▾ (batch) |
| `MicroConnectivityParameter` | MicroConnectLength=2, Type=Common | Microjoint |
| `GapCutParameter` | Length=2 | (khe cắt) |
| `CornerChopParameter` | NCount, CornerDis | (chop góc) |
| `FindCenterParameter` / `FindSingleFaceCenterParameter` / `FindLevelParameter` | tìm tâm ống, tìm mặt phẳng | (căn chỉnh máy) |
| `StartPointBatchParameter` | SameAcc=0.1, IsAvoidConner, IsAvoidVertex, priority | Starting point ▾ (batch) |
| `MaleFlmaleSplicingParameter` | Male/Female, ThicknessOverCut=1 | (ghép mộng đực/cái) |
| `BridgeConnectionParameter` | MaxDistance=200, BridgeWidth=10 | Bridge ▾ |
| `AutoCombinePartParameter` | EndCombinePartLength=500, auto microjoint | Merge part |
| `CombineShapeParameter` | CombineAcc=0.1 | (gộp shape) |
| `SplitLongHoleParameter` | SegmentLength=20, SplitType | (chia lỗ dài) |
| `ReplaceWithLineParameter` | MaxWidth=0.1 | (thay bằng line) |
| **`HSteelSectionOptimizationParameter`** | GrooveCutting, WebBevelAngle, LeaveRoot, V/X/Y-groove | **Tối ưu cắt thép H (vát mép/groove)** |
| `FixedHeightOffsetParameter` | OffsetSize=4, PriorityFall | (bù chiều cao cố định) |
| `ClearFixedHeightLabelParameter` | scope current/part/nesting | (xóa nhãn chiều cao) |

**Phát hiện quan trọng nhất:**
- **Xác nhận đầy đủ feature set CAM** của TubeKit — mỗi nút ribbon đều có block tham số tương ứng ở đây. Đây là "spec ngầm" cho từng tính năng project mình cần làm.
- **Flycut có 3 loại riêng**: circle / straight / rectangle — mỗi loại thuật toán khác nhau.
- **Microjoint**: theo count HOẶC theo distance, có auto-modify start point.
- **Thép H (`HSteelSectionOptimizationParameter`)**: hỗ trợ groove cutting, vát mép web/wing, V/X/Y-groove — tính năng cắt vát mép kết cấu thép rất phức tạp, khớp với `EnableBevelCutting`.
- **StartPoint batch**: tránh góc (IsAvoidConner), tránh đỉnh (IsAvoidVertex), theo priority.
- Nhiều tính năng project mình CHƯA có: Male/Female splicing, split long hole, H-steel groove, fixed height offset, find center/level (căn máy).

**Đối chiếu project mình:** File này là **bản đồ tính năng CAM đầy đủ**. Khi làm dialog Process Settings (nút Settings ⚙) → tham chiếu cấu trúc các section này. Giá trị mặc định (LineLength=3, MicroConnectSize=1, BridgeWidth=10...) có thể dùng luôn.

---

## 9. AboutTranslation.xml (13 KB)

**Chức năng:** Bản dịch đa ngôn ngữ cho dialog "About" (Giới thiệu).
- ID dạng `TubeNesting.<zh>`, nhiều ngôn ngữ (en/zh/ru/vi/ko/es/de/fr/ja/tr/nl/it/cs/pt/pl)
- Nội dung xác nhận danh tính sản phẩm:
  - `TubeNesting.产品`: "**RAYTOOLS Tube cutting CAM software-TubeKit**" (nhà sản xuất RAYTOOLS/嘉强 Jiaqiang)
  - `TubeNesting.关于`: "About" / vi: "Giới thiệu"
- Chứa thông tin bản quyền, phiên bản, liên hệ.

→ **Xác nhận:** TubeKit là phần mềm CAM cắt ống của **RAYTOOLS**. Project mình inspire từ đây.

---

## 10. CamLanguageTranslation.xml (2.8 MB)

**Chức năng:** Bản dịch UI CAM chính — 2104 mục, đa ngôn ngữ (gồm vi-VI).
- ID dạng `TubeNesting.<zh>` → chứa **tên chính xác mọi nút/menu CAM** + thông báo.
- Đã trích danh sách tên nút/menu chuẩn (session trước) → dùng để đặt nhãn ribbon + submenu chuẩn cho project.

→ Đây là nguồn đặt tên UI chuẩn (đã áp vào RibbonToolbar).

---

## 11. NestLanguageTranslations.xml (424 KB)

**Chức năng:** Bản dịch riêng cho module **nesting** (sắp xếp phôi) và quản lý dữ liệu.
- ID dạng `PublicDataManager.<zh>` (khác prefix `TubeNesting` của CAM chính) → module tách riêng.
- Nội dung: thông báo nesting + quản lý file/vật liệu, ví dụ:
  - "Import" / vi: "Nhập vào"
  - "No table size or sheet size" / vi: "Chưa nhập kích thước bàn hoặc kích thước vật liệu bản"
  - "The dimensions of the plates must be less than the size of the table"

→ **Phát hiện:** Nesting là **module riêng** (`PublicDataManager`) — quản lý bàn máy/kích thước vật liệu/tối ưu xếp phôi. Project mình có `NestingResultsWidget` cơ bản.

---

## TỔNG KẾT KIẾN TRÚC TUBEKIT (qua System/)

TubeKit (RAYTOOLS) là **CAM offline** cho cắt ống/thép hình, kiến trúc suy ra từ config:

### Các subsystem
1. **Import** (`ImportFileParameter`): STEP/model → nhận diện feature, bevel, nested hole, layer map
2. **View/Display** (`MainViewParameter`): 3D viewport với ~20 toggle hiển thị, chọn nâng cao theo 10 layer
3. **Craft/CAM** (`CraftParameter`): lõi — lead in/out, offset/compensate, overcut, flycut (3 loại), microjoint, bridge, gap cut, corner chop, start point batch, combine part, split hole, **H-steel groove**, find center/level
4. **Cutting head** (`CuttingHeadConfigParameter`): thư viện nozzle dạng profile nón → collision check
5. **G-code** (`GcodeParameter`): LinuxCNC, X Y Z U A, M62/M63/M64/M65, arc fit, chuck avoid
6. **Nesting** (`NestLanguageTranslations` = module `PublicDataManager` riêng): xếp phôi, quản lý vật liệu/bàn máy
7. **Report** (`ReportSettingParameter`): báo cáo + tính giá (pricing)
8. **Precision** (`CamPrecisionHelperParameter`, `UserParameter`): tolerances

### Loại vật liệu hỗ trợ (từ CreatePartParameter)
Round, Rectangle, Ellipse, Waist(oval), **Angle steel (L), Channel (U), Hot-roll variants** — 8 loại, rộng hơn nhiều so với chỉ "ống".

### Điểm khác biệt lớn với project laser_asking
| Tính năng | TubeKit | Project mình |
|-----------|---------|-------------|
| Trục | X Y Z U A | X Y A |
| Bevel cutting (trục A nghiêng ±45°) | Có | Chưa |
| Loại tiết diện | 8 (gồm thép hình) | 2 (round, rect) |
| Flycut | 3 loại (circle/straight/rect) | Cơ bản |
| H-steel groove | Có | Không |
| Collision check (nozzle profile) | Có | Không |
| Nesting module | Đầy đủ + pricing | Cơ bản |
| Find center/level (căn máy) | Có | Không |

### Giá trị tham chiếu chính
1. `TubeKitSystemParameter.xml` = **spec ngầm cho từng tính năng CAM** — dùng khi làm dialog Process Settings + giá trị mặc định.
2. `UserParameter.xml` + `CamPrecisionHelperParameter.xml` = **tolerances chuẩn** để đối chiếu `tolerances.h`.
3. `CamLanguageTranslation.xml` = **tên UI chuẩn** (đã áp).
4. `GcodeParameter.xml` = **spec PostProcessor** (M-code, trục, LinuxCNC).
5. `CreatePartParameter.xml` = **template tạo part** cho PartsListWidget "Add standard part".

