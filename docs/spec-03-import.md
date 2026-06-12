# Spec 03: Import Pipeline — STEP & DXF

---

## 1. Import Stage Overview

```
User chọn file
    │
    ├── .step/.stp ──→ STEP Pipeline
    │                    │
    │                    ├── [1] Parse file → TopoDS_Shape
    │                    ├── [2] Identify tubes trong assembly
    │                    ├── [3] Extract tube profile (type, R, W, H, length)
    │                    ├── [4] Heal topology (gaps, duplicates)
    │                    └── [5] Output: TubeProfile + loaded shape in analyzer
    │
    └── .dxf ──→ DXF Pipeline
                     │
                     ├── [1] Parse entities (LINE, ARC, CIRCLE, LWPOLYLINE, SPLINE)
                     ├── [2] Detect units (mm/inch)
                     ├── [3] Classify layers (cut/engrave/mark/reference)
                     ├── [4] Close gaps (tolerance-based)
                     ├── [5] Remove duplicates
                     ├── [6] Build contours (connect entities → closed/open loops)
                     └── [7] Output: list of Contour2D + layer purpose
```

---

## 2. STEP Import Pipeline

### 2.1 Parse & Load

```cpp
class StepImportStage {
public:
    struct Result {
        bool success;
        std::string error;
        TubeProfile profile;
        // Analyzer holds loaded geometry internally
    };
    
    Result execute(const std::filesystem::path& stepFile, ITubeAnalyzer& analyzer);
};
```

### 2.2 Tube Identification trong Assembly

Khi STEP chứa assembly (nhiều solids):

1. Duyệt tất cả solids trong compound
2. Với mỗi solid, tìm face trụ (cylindrical) lớn nhất
3. Nếu face trụ chiếm >60% tổng diện tích bề mặt → solid là ống tròn
4. Nếu solid có 4 planar faces song song từng đôi + 4 cylindrical corners → ống vuông/chữ nhật
5. Nếu nhiều ống → user chọn ống nào là main tube

**Heuristics:**
- Main tube = solid dài nhất (max extent along 1 axis)
- Branch tubes = solids nhỏ hơn giao với main tube
- Fixtures/clamps = solids không có dạng ống → bỏ qua

### 2.3 Profile Extraction

Từ main tube face:

| Profile | Detection | Extract |
|---------|-----------|---------|
| Round | Largest face = GeomAbs_Cylinder | radius từ BRepAdaptor_Surface::Cylinder() |
| Rect/Square | 4 planar faces, normals vuông góc từng đôi | width/height từ face extents |
| Corner radius | Cylindrical faces giữa 2 planar faces, radius nhỏ | radius từ connecting cylinder face |

### 2.4 Topology Healing

Healing được thực hiện BÊN TRONG `geometry/occt/` — `import/` module chỉ gọi interface method:

```cpp
// Gọi từ import stage:
analyzer.healTopology(0.001);  // tolerance = 1 micron

// IStepReader::import() nội bộ gọi healing trước khi trả kết quả
// Implementation bên trong geometry/occt/ dùng ShapeFix_Shape (OCCT internal)
```

**Healing thực hiện (internal, trong geometry/occt/):**
- Close gaps nhỏ giữa edges (< tolerance)
- Remove degenerate edges (length ≈ 0)
- Fix face orientations
- Merge duplicate vertices

Import module KHÔNG include bất kỳ OCCT header nào — chỉ dùng IStepReader + ITubeAnalyzer interfaces.

### 2.5 Units Detection

STEP files có unit info trong header:
```
FILE_DESCRIPTION((''), '2;1');
FILE_SCHEMA(('AUTOMOTIVE_DESIGN'));
...
DIMENSIONAL_EXPONENTS(1., 0., 0., 0., 0., 0., 0.);
LENGTH_MEASURE(1.E-003);  ← nếu có: file dùng mm, giá trị chia 1000
```

Fallback: nếu không detect được → assume mm. Nếu tube radius > 500 → có thể là inch → warning cho user.

---

## 3. DXF Import Pipeline

### 3.1 Entity Parsing

Support entities cho MVP:

| Entity | Discretization |
|--------|---------------|
| LINE | 2 points (start, end) |
| ARC | Sample theo chord error (adaptive), giữ nguyên R, center cho kerf sau |
| CIRCLE | = ARC 360°, sample ~72 points |
| LWPOLYLINE | Các segments + bulge → arcs |
| SPLINE | Evaluate bằng De Boor, sample adaptive |
| ELLIPSE | Sample adaptive theo curvature |
| POINT | Bỏ qua (reference only) |
| TEXT/MTEXT | Bỏ qua trong MVP (text-to-contour là feature sau) |

### 3.2 Layer Classification

Auto-detect từ tên layer (case-insensitive, partial match):

| Layer name patterns | Purpose |
|--------------------|---------|
| "cut", "cutting", "profile", "through" | Cut |
| "engrave", "etch", "mark", "score" | Engrave |
| "ref", "reference", "construction", "guide" | Reference (bỏ qua) |
| Khác | Default = Cut (có thể user override) |

### 3.3 Gap Closing & Duplicate Removal

```cpp
struct ContourBuilder {
    double gapTolerance = 0.01;     // mm — khoảng cách max để nối 2 endpoints
    double dupTolerance = 0.001;    // mm — 2 entities trùng nhau

    // Algorithm:
    // 1. Remove duplicates: entities có cùng start+end (within dupTolerance) → giữ 1
    // 2. Build adjacency graph: endpoint A gần endpoint B (< gapTolerance) → connect
    // 3. Traverse graph → extract closed loops + open chains
    // 4. Closed loop = contour kín → cut/engrave feature
    // 5. Open chain = contour hở → engrave line hoặc error (warning user)
    
    std::vector<Contour2D> buildContours(const std::vector<DxfEntity>& entities);
};
```

### 3.4 Output: Clean Contours

```cpp
struct DxfImportOutput {
    std::vector<Contour2D>      cutContours;        // closed, for cutting
    std::vector<Contour2D>      engraveContours;    // closed or open, for engraving
    std::vector<Contour2D>      markContours;       // for marking
    
    // Nesting info (đã detect)
    std::vector<std::pair<int,int>> nesting;  // (parent_idx, child_idx)
    
    // Stats for user
    int     totalEntities;
    int     closedGaps;
    int     removedDuplicates;
    int     openChains;     // warnings
};
```

---

## 4. User Interaction Points

Import không phải fully automatic — một số chỗ cần user confirm:

| Situation | Action |
|-----------|--------|
| STEP có nhiều solids | Show list, user chọn main tube |
| Units ambiguous | Hiện dialog: "File có vẻ dùng inch. Convert sang mm?" |
| Layer purpose unclear | Hiện layer list, user assign purpose |
| Open chains found | Warning: "3 contours không đóng kín — bỏ qua hoặc treat as engrave?" |
| Tube profile detect fail | User nhập manual: type + dimensions |

---

## 5. Error Handling

```cpp
enum class ImportError {
    FileNotFound,
    ParseFailed,            // file corrupt hoặc unsupported version
    NoTubeFound,            // không tìm thấy solid nào là ống
    MultipleTubes,          // cần user chọn (không phải error thật)
    HealingFailed,          // topology quá hỏng
    UnitAmbiguous,          // cần user confirm
    EmptyDxf,               // DXF không có entity nào
    AllContoursOpen,        // không có contour kín nào
};

// Import trả về Result<T, ImportError> pattern
```
