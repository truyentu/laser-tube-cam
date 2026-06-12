# Spec 01: Data Model — TubeDocument & Core Types

---

## 1. Core Enums & Primitives (trong `core/types.h`)

Tất cả types sau KHÔNG depend bất kỳ module nào khác. Nằm trong `core/`.

```cpp
// core/types.h

enum class ContourDirection {
    CW,         // clockwise (nhìn từ mặt ngoài ống, signed area > 0 trong Y-up 2D)
    CCW,        // counter-clockwise (signed area < 0 trong Y-up 2D)
    Unknown
};

enum class OffsetSide {
    Left,       // offset bên trái theo chiều đi
    Right,      // offset bên phải theo chiều đi
    None        // không offset
};

enum class SurfaceType {
    Cylindrical,
    Planar,
    Conical,
    BSpline,
    Other
};

// Result type (thay cho std::expected C++23 — dùng cho C++20)
template<typename T, typename E>
class Result {
    std::variant<T, E> data_;
public:
    static Result ok(T value) { return Result{std::move(value)}; }
    static Result err(E error) { return Result{std::move(error)}; }
    
    bool isOk() const { return std::holds_alternative<T>(data_); }
    bool isErr() const { return std::holds_alternative<E>(data_); }
    const T& value() const { return std::get<T>(data_); }
    const E& error() const { return std::get<E>(data_); }
    T&& takeValue() { return std::get<T>(std::move(data_)); }
};
```

---

## 2. Core Geometry Types (trong `core/math_types.h`)

Xem spec-02 section 2 cho Vec2, Vec3, Matrix4x4, BBox2D, BBox3D, Plane, Cylinder.

**Bổ sung — types dùng chung giữa nhiều modules:**

```cpp
// core/contour.h — NẰM TRONG core/, KHÔNG phải geometry/api/
// Vì CutFeature (core) cần Contour2D, và geometry/api depends core

struct Contour2D {
    std::vector<Vec2> points;
    bool              isClosed;
    ContourDirection  direction;
    
    // Convenience
    Vec2 startPoint() const { return points.front(); }
    Vec2 endPoint() const { return points.back(); }
    double signedArea() const;  // shoelace formula
};

// EdgeChain3D = discretized 3D edge sequence trên bề mặt ống
struct EdgeChain3D {
    std::vector<Vec3> points;   // ordered, continuous
    bool              isClosed; // last point == first point (within tolerance)
    
    Vec3 startPoint() const { return points.front(); }
    Vec3 endPoint() const { return points.back(); }
    double totalLength() const;
};
```

---

## 3. TubeDocument

Central data object chứa toàn bộ state của 1 project. Mọi pipeline stage đọc/ghi vào đây.

```cpp
class TubeDocument {
public:
    // --- Geometry ---
    TubeProfile         profile;        // tube shape definition
    
    // --- Input data ---
    ImportedGeometry    importedGeom;   // raw geometry từ STEP/DXF (xem section 4)
    
    // --- Recognition results ---
    FeatureList         features;       // recognized cut features
    
    // --- Toolpath ---
    ToolpathSet         toolpaths;      // CL points (surface coords)
    
    // --- Machine output ---
    MachineToolpathSet  machinePaths;   // machine axis coords (post-kinematics)
    
    // --- Process parameters ---
    ProcessParams       params;         // kerf, lead-in, speeds...
    
    // --- Per-feature overrides ---
    std::map<int, FeatureOverride> featureOverrides;
    
    // --- Machine ---
    MachineConfig       machine;        // axis config, limits
    
    // --- Output ---
    GCodeProgram        gcode;          // final output
    
    // --- Project metadata ---
    ProjectInfo         info;           // name, date, notes
    
    // --- State tracking ---
    PipelineState       pipelineState;  // which stages are valid/dirty
    
    // --- Pipeline orchestration ---
    void rebuildFrom(PipelineStage stage);  // xem section 12
    void save(const std::filesystem::path& path);
    static TubeDocument load(const std::filesystem::path& path);
};
```

---

## 4. ImportedGeometry

```cpp
// core/imported_geometry.h

enum class ImportSource {
    STEP,
    DXF,
    None
};

struct ImportedGeometry {
    ImportSource        source;
    std::filesystem::path originalFile;  // path file gốc
    
    // --- STEP data ---
    // Geometry handle: opaque ID referencing shape trong geometry engine
    // KHÔNG phải OCCT type — geometry engine internal
    int                 shapeHandle;     // -1 = no shape loaded
    
    // --- DXF data ---
    std::vector<Contour2D>  dxfCutContours;
    std::vector<Contour2D>  dxfEngraveContours;
    std::vector<Contour2D>  dxfMarkContours;
    std::vector<std::pair<int,int>> dxfNesting;  // (parent_idx, child_idx)
    
    // --- Wrap alignment (DXF only) ---
    WrapAlignment       wrapAlignment;
    TilingParams        tiling;
    
    // State
    bool hasGeometry() const { return source != ImportSource::None; }
    bool isSTEP() const { return source == ImportSource::STEP; }
    bool isDXF() const { return source == ImportSource::DXF; }
};

struct WrapAlignment {
    double xOffset = 0;     // mm — shift dọc trục
    double yOffset = 0;     // mm — shift quanh chu vi
    double rotation = 0;    // degrees
    double scale = 1.0;
};

struct TilingParams {
    bool    enabled = false;
    double  repeatSpacing = 0;  // mm
    int     repeatCount = 0;    // 0 = auto-fill
};
```

---

## 5. TubeProfile

```cpp
enum class ProfileType {
    Round,          // tròn
    Rectangular,    // chữ nhật (W ≠ H)
    Square          // vuông (W = H)
};

struct TubeProfile {
    ProfileType type;
    double      outerRadius;     // R cho round, 0 cho rect
    double      width;           // W cho rect/square, 0 cho round
    double      height;          // H cho rect, = W cho square, 0 cho round
    double      cornerRadius;    // r cho rect/square corners, 0 cho round
    double      wallThickness;   // bề dày thành ống
    double      length;          // chiều dài ống (mm), max 6000
    
    // Derived
    double perimeter() const;    // chu vi
    bool   isRound() const { return type == ProfileType::Round; }
    bool   isRectangular() const { return type == ProfileType::Rectangular || type == ProfileType::Square; }
};
```

---

## 6. Feature Types

```cpp
enum class FeatureType {
    // Through-cut features
    CircularHole,       // lỗ tròn xuyên
    OvalHole,           // lỗ oval (2 arcs + 2 lines)
    RectSlot,           // rãnh chữ nhật
    Keyhole,            // lỗ khóa (circle + slot)
    FreeformCutout,     // contour tự do (default cho DXF closed cut contours)
    
    // Intersection features
    CopeCut,            // saddle / cope (giao 2 ống)
    MiterCut,           // cắt vát đầu ống (plane intersection)
    
    // End cuts
    StraightEndCut,     // cắt thẳng đầu ống
    AngledEndCut,       // cắt nghiêng đầu
    CompoundEndCut,     // cope + miter kết hợp
    
    // Non-through features
    Engrave,            // khắc (không cắt xuyên)
    Mark                // đánh dấu (power thấp)
};

enum class FeatureOrigin {
    FromSTEP,           // nhận diện từ 3D STEP file
    FromDXF             // wrap từ 2D DXF pattern
};

struct CutFeature {
    int                 id;             // unique ID, stable (không phải vector index)
    FeatureType         type;
    FeatureOrigin       origin;
    
    // Geometry — 3D edge chain trên bề mặt ống
    EdgeChain3D         boundary3D;
    
    // Unwrapped 2D representation (filled bởi Unwrap stage)
    Contour2D           boundary2D;
    
    // Position on tube (computed từ boundary2D)
    double              axialPosition;   // X center (mm along tube)
    double              angularPosition; // A center (degrees)
    BBox2D              bbox2D;          // bbox trong unwrapped space
    
    // Classification
    bool                isThrough;       // cắt xuyên hay khắc?
    bool                isClosed;        // contour kín?
    ContourDirection    direction;       // CW/CCW
    
    // Nesting relationship
    int                 parentId;        // -1 nếu top-level
    std::vector<int>    childIds;        // features nằm bên trong
    
    // Convenience accessors
    Vec2 startPoint2D() const { return boundary2D.startPoint(); }
    Vec2 endPoint2D() const { return boundary2D.endPoint(); }
    bool isInner() const { return parentId >= 0; }
    bool isEndCut() const { 
        return type == FeatureType::StraightEndCut || 
               type == FeatureType::AngledEndCut || 
               type == FeatureType::CompoundEndCut; 
    }
};

struct FeatureList {
    std::vector<CutFeature> features;
    
    // Lookup by ID (NOT by index)
    CutFeature* findById(int id);
    const CutFeature* findById(int id) const;
    
    // Queries
    std::vector<const CutFeature*> throughFeatures() const;
    std::vector<const CutFeature*> engraveFeatures() const;
    std::vector<const CutFeature*> endCuts() const;
    std::vector<const CutFeature*> innerFeatures() const;
};
```

**DXF Feature Type Mapping Rule:**
- DXF closed cut contour → `FreeformCutout` (default) + `isThrough = true`
- DXF closed engrave contour → `Engrave` + `isThrough = false`
- DXF open contour (engrave layer) → `Engrave` + `isClosed = false`
- DXF mark layer → `Mark` + `isThrough = false`

---

## 7. Toolpath Types — Surface Coordinates (Pre-Kinematics)

```cpp
// CLPoint = Cutter Location point, trong SURFACE coordinate space
// X, A biểu thị vị trí trên bề mặt ống (CHƯA phải machine axis values)
struct CLPoint {
    double x;           // vị trí dọc trục ống (mm) — surface axial
    double a;           // góc trên ống (degrees) — surface angular
    double feedrate;    // mm/min (surface speed)
    double power;       // laser power (W hoặc %)
    
    enum PointType {
        Rapid,          // di chuyển nhanh (laser off)
        Pierce,         // xuyên thủng (bắt đầu cắt)
        Cut,            // đang cắt
        LeadIn,         // đường vào
        LeadOut,        // đường ra
        Engrave         // khắc (power thấp)
    };
    PointType pointType;
};

struct Toolpath {
    int                 featureId;      // link back to CutFeature by ID
    std::vector<CLPoint> points;
    
    // Metadata
    double              totalLength;    // mm (surface distance)
    double              estimatedTime;  // seconds
    bool                isCompensated;  // kerf đã apply?
    bool                hasLeadIn;
    bool                hasLeadOut;
};

struct ToolpathSet {
    std::vector<Toolpath> paths;        // đã ordered
    
    double totalCutLength() const;
    double totalRapidLength() const;
    double estimatedTotalTime() const;
};
```

---

## 8. Machine Toolpath Types — Machine Axis Coordinates (Post-Kinematics)

```cpp
// MachinePoint = actual machine axis positions (output of kinematics stage)
struct MachinePoint {
    double X;           // feed axis (mm)
    double A;           // rotation axis (degrees, continuous — có thể > 360)
    double Y;           // head height (mm, cho ống vuông)
    double Z;           // standoff (mm)
    double F;           // feedrate (mm/min), 0 = rapid
    double P;           // power (W or %)
    CLPoint::PointType type;
};

struct MachineToolpath {
    int                     featureId;
    std::vector<MachinePoint> points;
    double                  totalLength;
    double                  estimatedTime;
};

struct MachineToolpathSet {
    std::vector<MachineToolpath> paths;  // ordered, includes rapids
    
    double totalCutTime() const;
    double totalRapidTime() const;
    double totalTime() const;
};
```

---

## 9. Process Parameters

```cpp
struct KerfParams {
    double              width = 0.2;    // bề rộng mạch cắt (mm)
    bool                autoDirection = true;
    OffsetSide          defaultSide = OffsetSide::Left;  // khi autoDirection = false
};

struct LeadInOutParams {
    enum LeadType { Arc, Line, None };
    
    LeadType            leadInType = Arc;
    double              leadInRadius = 3.0;   // mm (cho Arc)
    double              leadInAngle = 30.0;   // degrees (cho Line)
    double              leadInLength = 3.0;   // mm (cho Line)
    
    LeadType            leadOutType = None;
    double              overcut = 1.0;        // mm overlap
};

struct CuttingParams {
    double              feedrate = 3000;    // mm/min
    double              power = 1000;       // W
    double              pierceTime = 200;   // ms
    double              piercePower = 1200; // W
    double              frequency = 0;      // Hz (0 = CW mode)
    double              dutyCycle = 100;    // %
};

struct ProcessParams {
    KerfParams          kerf;
    LeadInOutParams     leadInOut;
    CuttingParams       cutting;
    CuttingParams       engrave;       // params riêng cho engrave
    
    // Ordering
    bool                insideFirst = true;
    bool                optimizeTravel = true;
    bool                endCutLast = true;
    double              thermalMinDist = 0;  // mm, 0 = disable
};

struct FeatureOverride {
    std::optional<double>           feedrate;
    std::optional<double>           power;
    std::optional<LeadInOutParams>  leadIn;
    std::optional<int>              priority;   // manual ordering override
};
```

---

## 10. Machine Config

```cpp
enum class MachineType {
    XA,         // 2-axis: feed + rotation (round tube only)
    XYA,        // 3-axis: + head height (rect tube)
    XYZA        // 4-axis: + standoff (any profile)
};

struct AxisLimits {
    double maxVelocity;     // mm/min hoặc deg/min
    double maxAccel;        // mm/s² hoặc deg/s²
    double minPosition;     // mm hoặc deg
    double maxPosition;     // mm hoặc deg
};

struct MachineConfig {
    MachineType         type = MachineType::XYA;
    AxisLimits          xAxis;      // feed
    AxisLimits          aAxis;      // rotation
    AxisLimits          yAxis;      // head height (XYA, XYZA)
    AxisLimits          zAxis;      // standoff (XYZA)
    
    double              chuckGripLength = 80;   // mm
    double              tailstockOffset = 0;    // mm
    double              defaultStandoff = 1.0;  // mm
};
```

---

## 11. Pipeline State Tracking

```cpp
enum class PipelineStage {
    Import      = 0,    // STEP/DXF import
    Recognition = 1,    // Feature recognition (STEP) hoặc DXF wrapping
    Unwrap      = 2,    // 3D → 2D mapping (boundary2D)
    Toolpath    = 3,    // Discretization, direction, start point
    Compensate  = 4,    // Kerf offset + lead-in/out
    Ordering    = 5,    // Cut ordering optimization
    Kinematics  = 6,    // Surface coords → machine axis coords
    PostProcess = 7     // Machine coords → G-code
};
```

**Stage mapping cho 2 input paths:**
- **STEP path:** Import(0) → Recognition(1) → Unwrap(2) → Toolpath(3) → ...
- **DXF path:** Import(0) → Recognition(1, wraps DXF→3D) → Unwrap(2, 3D→2D verify) → Toolpath(3) → ...

Stage 1 "Recognition" thực hiện:
- STEP input: topology analysis → extract boundary3D cho mỗi feature
- DXF input: wrap 2D contours → tạo boundary3D trên ống

Stage 2 "Unwrap" thực hiện:
- Với MỌI feature (cả STEP và DXF): boundary3D → boundary2D qua ISurfaceMapper
- Cũng tính bbox2D, axialPosition, angularPosition
- Đây là nơi DUY NHẤT fill boundary2D

**Invalidation rules:**
- Thay đổi tube profile → invalidate từ Import
- Thay đổi wrap alignment/tiling (DXF) → invalidate từ Recognition
- Thay đổi seam angle → invalidate từ Unwrap
- Thay đổi chord error → invalidate từ Toolpath
- Thay đổi kerf/lead-in → invalidate từ Compensate
- Thay đổi ordering params → invalidate từ Ordering
- Thay đổi machine config → invalidate từ Kinematics
- Thay đổi post-processor → invalidate từ PostProcess

```cpp
struct PipelineState {
    std::array<bool, 8> stageValid = {};  // all false initially
    
    void invalidateFrom(PipelineStage stage) {
        for (int i = static_cast<int>(stage); i < 8; i++)
            stageValid[i] = false;
    }
    bool isValid(PipelineStage stage) const {
        return stageValid[static_cast<int>(stage)];
    }
    PipelineStage firstDirtyStage() const {
        for (int i = 0; i < 8; i++)
            if (!stageValid[i]) return static_cast<PipelineStage>(i);
        return PipelineStage::PostProcess;
    }
};
```

---

## 12. Pipeline Orchestration — rebuildFrom()

```cpp
// Pseudo-implementation of TubeDocument::rebuildFrom()
// Mỗi stage class nhận dependencies qua constructor hoặc Input struct.
// GeometryFactory cung cấp các implementations.

void TubeDocument::rebuildFrom(PipelineStage stage) {
    auto analyzer   = GeometryFactory::createTubeAnalyzer();
    auto mapper     = GeometryFactory::createSurfaceMapper();
    auto curveOps   = GeometryFactory::createCurveOperations();
    
    mapper->setTubeProfile(profile);
    
    int start = static_cast<int>(stage);
    
    if (start <= 0 && !pipelineState.isValid(PipelineStage::Import)) {
        // Stage 0: Import — usually triggered by user action, not auto-rebuild
        pipelineState.stageValid[0] = true;
    }
    
    if (start <= 1 && !pipelineState.isValid(PipelineStage::Recognition)) {
        if (importedGeom.isSTEP()) {
            auto result = RecognitionStage{}.execute({*analyzer, profile});
            features = std::move(result.features);
        } else if (importedGeom.isDXF()) {
            auto result = DxfWrapStage{}.execute({importedGeom, profile, *mapper});
            features = std::move(result.features);
        }
        pipelineState.stageValid[1] = true;
    }
    
    if (start <= 2 && !pipelineState.isValid(PipelineStage::Unwrap)) {
        // Fill boundary2D cho tất cả features
        UnwrapStage{}.execute(features, *mapper);
        pipelineState.stageValid[2] = true;
    }
    
    if (start <= 3 && !pipelineState.isValid(PipelineStage::Toolpath)) {
        auto result = ToolpathStage{}.execute({features, profile, *mapper, params});
        toolpaths = std::move(result.toolpaths);
        pipelineState.stageValid[3] = true;
    }
    
    if (start <= 4 && !pipelineState.isValid(PipelineStage::Compensate)) {
        CompensationStage{}.execute(toolpaths, features, params, featureOverrides, *curveOps);
        pipelineState.stageValid[4] = true;
    }
    
    if (start <= 5 && !pipelineState.isValid(PipelineStage::Ordering)) {
        OrderingStage{}.execute(toolpaths, features, params);
        pipelineState.stageValid[5] = true;
    }
    
    if (start <= 6 && !pipelineState.isValid(PipelineStage::Kinematics)) {
        auto result = KinematicsStage{}.execute({toolpaths, profile, machine, *mapper});
        machinePaths = std::move(result.machinePaths);
        pipelineState.stageValid[6] = true;
    }
    
    if (start <= 7 && !pipelineState.isValid(PipelineStage::PostProcess)) {
        auto post = PostProcessorRegistry::instance().create(selectedPostName);
        auto result = post->generate(machinePaths, machine, profile);
        gcode = std::move(result);
        pipelineState.stageValid[7] = true;
    }
}
```

**Key design:** ISurfaceMapper, ITubeAnalyzer, ICurveOperations được tạo bởi GeometryFactory và inject vào stages cần chúng. Stages KHÔNG tự tạo geometry objects.

---

## 13. Serialization

Project save format: JSON (human-readable, dễ debug).

```
project.ltcam/
├── project.json        ← TubeDocument metadata + params + overrides
├── geometry/
│   ├── tube.brep       ← OCCT native format (nhanh nhất load lại)
│   └── features.json   ← feature list serialized
├── toolpath/
│   └── paths.json      ← toolpath data
└── source/
    ├── original.step   ← file gốc user import (giữ reference)
    └── pattern.dxf     ← DXF gốc (nếu có)
```

File extension: `.ltcam` (Laser Tube CAM)

---

## 14. Coordinate Conventions

| Item | Convention |
|------|-----------|
| Tube axis | Trục X (dọc chiều dài) |
| Rotation | A axis, 0° = bottom, CCW positive khi nhìn từ chuck |
| Unwrap X | = tube X (axial position, mm) |
| Unwrap Y | = arc length quanh chu vi, Y=0 tại seam (bottom), tăng theo CCW |
| Signed area | Positive = CW trong unwrapped Y-up space (by shoelace formula) |
| Units | Luôn mm internally, convert khi import/export |
| Angles | Degrees externally, radians chỉ trong internal math (private scope) |
| seamAngle | Degrees (stored in TubeDocument, passed to mapper convert to rad internally) |

---

## 15. GCodeProgram

```cpp
struct GCodeProgram {
    std::string         content;        // full G-code text
    std::string         postName;       // which post-processor generated this
    int                 lineCount;
    double              estimatedTime;  // seconds
    
    bool isEmpty() const { return content.empty(); }
};

struct ProjectInfo {
    std::string         name;
    std::string         notes;
    std::string         createdDate;    // ISO 8601
    std::string         modifiedDate;
};
```
