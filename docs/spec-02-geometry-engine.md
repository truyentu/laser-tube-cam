# Spec 02: Geometry Engine — OCCT Isolation

---

## 1. Nguyên tắc Isolation

OCCT types (TopoDS_Shape, gp_Pnt, Handle(Geom_Surface)...) KHÔNG được xuất hiện bên ngoài module `geometry/`.

Tất cả module khác giao tiếp qua interfaces trong `geometry/api/` sử dụng các types thuần C++ (Vec3, Matrix4x4, đã define trong `core/`).

```
┌──────────────────────────────────────────────┐
│  import/ recognition/ unwrap/ toolpath/ ...  │
│         (consumers — OCCT-free)              │
├──────────────────────────────────────────────┤
│              geometry/api/                    │
│  ITubeAnalyzer, ISurfaceMapper, ICurveOps    │
├──────────────────────────────────────────────┤
│              geometry/occt/                   │
│  OcctTubeAnalyzer, OcctSurfaceMapper, ...    │
│         (OCCT headers & libs here)           │
└──────────────────────────────────────────────┘
```

**Lý do:**
- Compile time: chỉ geometry/occt/ link OCCT → rebuild nhanh hơn
- Testability: mock geometry interfaces cho unit test
- Future-proof: nếu cần swap kernel (hiện tại không plan, nhưng không lock-in)

---

## 2. Core Math Types (trong `core/`)

```cpp
// core/math_types.h — KHÔNG depend OCCT

struct Vec3 {
    double x, y, z;
    // operators: +, -, *, dot, cross, length, normalized
};

struct Vec2 {
    double x, y;
};

struct Matrix4x4 {
    double m[4][4];
    Vec3 transform(const Vec3& p) const;
    Matrix4x4 inverse() const;
    static Matrix4x4 identity();
};

struct Plane {
    Vec3 origin;
    Vec3 normal;
    Vec3 xDir;  // local X direction on plane
};

struct Cylinder {
    Vec3   origin;    // point on axis
    Vec3   axis;      // unit vector along axis
    double radius;
};

struct BBox3D {
    Vec3 min, max;
};

struct BBox2D {
    Vec2 min, max;
};
```

---

## 3. Geometry API Interfaces

### 3.1 ITubeAnalyzer — Phân tích ống từ BRep

```cpp
// geometry/api/ITubeAnalyzer.h

struct TubeInfo {
    ProfileType profileType;
    Cylinder    mainCylinder;       // cho round
    double      width, height;      // cho rect
    double      cornerRadius;
    double      length;
    Vec3        startPoint;         // đầu ống
    Vec3        endPoint;           // cuối ống
};

struct FaceInfo {
    int         faceId;
    SurfaceType surfaceType;    // Cylindrical, Planar, Conical, BSpline, Other
    BBox3D      bbox;
    bool        isMainTubeFace;
};

struct WireLoopInfo {
    int         loopId;
    int         parentFaceId;
    bool        isOuter;        // outer wire = face boundary, inner = feature
    double      area;           // signed: CW negative, CCW positive
    BBox3D      bbox;
};

class ITubeAnalyzer {
public:
    virtual ~ITubeAnalyzer() = default;
    
    // Load shape từ file (STEP/BREP)
    virtual bool loadFromFile(const std::filesystem::path& path) = 0;
    
    // Phân tích tube
    virtual std::optional<TubeInfo> analyzeTube() = 0;
    
    // List all faces
    virtual std::vector<FaceInfo> getFaces() = 0;
    
    // Tìm inner loops trên main tube face
    virtual std::vector<WireLoopInfo> getInnerLoops(int faceId) = 0;
    
    // Extract edge chain từ wire loop → sequence of 3D points
    virtual std::vector<Vec3> discretizeLoop(int loopId, double chordError) = 0;
    
    // Lấy surface type info cho face
    virtual SurfaceType getSurfaceType(int faceId) = 0;
    
    // Lấy adjacent faces cho 1 edge
    virtual std::pair<int, int> getAdjacentFaces(int edgeId) = 0;
};
```

### 3.2 ISurfaceMapper — Mapping 3D ↔ 2D

```cpp
// geometry/api/ISurfaceMapper.h

class ISurfaceMapper {
public:
    virtual ~ISurfaceMapper() = default;
    
    // Initialize cho tube profile cụ thể
    virtual void setTubeProfile(const TubeProfile& profile) = 0;
    
    // 3D surface point → 2D unwrapped (x_axial, y_arclength)
    virtual Vec2 to2D(const Vec3& point3D) = 0;
    
    // 2D unwrapped → 3D surface point
    virtual Vec3 to3D(const Vec2& point2D) = 0;
    
    // Surface normal at point
    virtual Vec3 surfaceNormal(const Vec3& point3D) = 0;
    
    // Arc length between 2 points on surface
    virtual double arcLength(const Vec3& from, const Vec3& to) = 0;
    
    // Batch operations (performance)
    virtual std::vector<Vec2> batchTo2D(const std::vector<Vec3>& points) = 0;
    virtual std::vector<Vec3> batchTo3D(const std::vector<Vec2>& points) = 0;
};
```

### 3.3 ICurveOperations — Thao tác curve/contour

```cpp
// geometry/api/ICurveOperations.h
// Contour2D, EdgeChain3D defined in core/contour.h
// ContourDirection, OffsetSide defined in core/types.h

class ICurveOperations {
public:
    virtual ~ICurveOperations() = default;
    
    // Offset contour (kerf compensation)
    virtual Contour2D offset(const Contour2D& contour, double distance, OffsetSide side) = 0;
    
    // Generate lead-in arc
    virtual std::vector<Vec2> generateArcLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir, 
        double radius, double angle) = 0;
    
    // Generate lead-in line
    virtual std::vector<Vec2> generateLineLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double length, double angle) = 0;
    
    // Contour direction detection
    virtual ContourDirection detectDirection(const Contour2D& contour) = 0;
    
    // Reverse contour
    virtual Contour2D reverse(const Contour2D& contour) = 0;
    
    // Point-in-contour test
    virtual bool isInside(const Vec2& point, const Contour2D& closedContour) = 0;
    
    // Contour nesting: which contours are inside which
    virtual std::vector<std::pair<int,int>> detectNesting(
        const std::vector<Contour2D>& contours) = 0;
    
    // Intersection of 2 cylinders → 3D curve
    virtual std::vector<Vec3> cylinderIntersection(
        const Cylinder& main, const Cylinder& branch) = 0;
};
```

### 3.4 IStepReader — STEP file reader

```cpp
// geometry/api/IStepReader.h

struct StepImportResult {
    bool                    success;
    std::string             errorMessage;
    int                     numSolids;
    std::vector<int>        tubeIndices;    // which solids are tubes
    std::vector<int>        otherIndices;   // non-tube solids
};

class IStepReader {
public:
    virtual ~IStepReader() = default;
    
    virtual StepImportResult import(const std::filesystem::path& path) = 0;
    
    // Sau import, lấy geometry đã load vào analyzer
    virtual void transferToAnalyzer(ITubeAnalyzer& analyzer, int solidIndex) = 0;
};
```

### 3.5 IDxfReader — DXF file reader

```cpp
// geometry/api/IDxfReader.h

enum class DxfEntityType {
    Line, Arc, Circle, LWPolyline, Spline, Ellipse, Point, Text
};

struct DxfEntity {
    DxfEntityType       type;
    std::string         layer;
    std::vector<Vec2>   points;     // discretized to polyline
    // Original params (cho arc/circle giữ nguyên R, center...)
    double              radius;     // arc, circle
    Vec2                center;     // arc, circle
    double              startAngle; // arc
    double              endAngle;   // arc
};

enum class DxfLayerPurpose {
    Cut,        // cắt xuyên
    Engrave,    // khắc
    Mark,       // đánh dấu
    Reference,  // reference line (không cắt)
    Unknown
};

struct DxfImportResult {
    bool                        success;
    std::string                 errorMessage;
    std::vector<DxfEntity>      entities;
    std::map<std::string, DxfLayerPurpose> layerMap;
    Vec2                        extentsMin, extentsMax;
    double                      detectedUnit;  // 1.0 = mm, 25.4 = inch
};

class IDxfReader {
public:
    virtual ~IDxfReader() = default;
    
    virtual DxfImportResult import(const std::filesystem::path& path) = 0;
    
    // Auto-detect layer purpose từ tên layer
    virtual DxfLayerPurpose classifyLayer(const std::string& layerName) = 0;
};
```

---

## 4. OCCT Implementation Notes

File `geometry/occt/` sẽ implement các interfaces trên bằng OCCT API:

| Interface | OCCT Classes chính |
|-----------|-------------------|
| ITubeAnalyzer | TopExp_Explorer, BRepAdaptor_Surface, GeomAdaptor_Surface, BRepTools::OuterWire |
| ISurfaceMapper | ElSLib (cylinder params), gp_Cylinder, ShapeAnalysis_Surface |
| ICurveOperations | BRepOffsetAPI_MakeOffset, GCPnts_UniformAbscissa, BRepAlgoAPI_Section |
| IStepReader | STEPControl_Reader, XSControl_WorkSession |
| IDxfReader | Tự implement parser (OCCT không có DXF reader tốt) |

---

## 5. Factory Pattern

```cpp
// geometry/api/GeometryFactory.h

class GeometryFactory {
public:
    static std::unique_ptr<ITubeAnalyzer>    createTubeAnalyzer();
    static std::unique_ptr<ISurfaceMapper>   createSurfaceMapper();
    static std::unique_ptr<ICurveOperations> createCurveOperations();
    static std::unique_ptr<IStepReader>      createStepReader();
    static std::unique_ptr<IDxfReader>       createDxfReader();
};
```

Implementation trong `geometry/occt/GeometryFactoryOcct.cpp` — đây là điểm DUY NHẤT link OCCT vào system.
