# Phase 2: Geometry Engine — Interfaces & OCCT Implementation (Part 1/4)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Define OCCT-free geometry interfaces in `geometry/api/` and implement them with OpenCascade in `geometry/occt/`. All other modules communicate ONLY through these interfaces using core types.

**Architecture:** Interface-based isolation. `geometry/api/` contains pure virtual classes using only `core/` types. `geometry/occt/` implements them with OCCT calls. A `GeometryFactory` creates concrete instances. Only `geometry/occt/` links OCCT libraries.

**Tech Stack:** C++20, OpenCascade 8.x (find via CMake), Google Test, Core types from Phase 1

**Specs:** spec-02 (full), spec-00 §4 (module map), spec-00 §6 (dependency flow)

**Depends on:** Phase 1 complete (core types compiled and tested)

---

## Prerequisites

Before starting Phase 2, ensure:
1. OpenCascade 8.x installed on system (e.g. `C:/OpenCASCADE-8.0.0/`)
2. Environment variable `CASROOT` set OR pass `-DOpenCASCADE_DIR=...` to CMake
3. Phase 1 build passes all tests

---

## File Structure

```
src/
├── core/                       ← from Phase 1 (unchanged)
├── geometry/
│   ├── api/
│   │   ├── CMakeLists.txt      ← header-only interface library
│   │   ├── ITubeAnalyzer.h     ← tube analysis interface
│   │   ├── ISurfaceMapper.h    ← 3D↔2D mapping interface
│   │   ├── ICurveOperations.h  ← curve/contour operations interface
│   │   ├── IStepReader.h       ← STEP file reader interface
│   │   ├── IDxfReader.h        ← DXF file reader interface
│   │   └── GeometryFactory.h   ← factory (forward-declares create functions)
│   └── occt/
│       ├── CMakeLists.txt      ← links OpenCASCADE libs
│       ├── OcctTubeAnalyzer.h
│       ├── OcctTubeAnalyzer.cpp
│       ├── OcctSurfaceMapper.h
│       ├── OcctSurfaceMapper.cpp
│       ├── OcctCurveOperations.h
│       ├── OcctCurveOperations.cpp
│       ├── OcctStepReader.h
│       ├── OcctStepReader.cpp
│       ├── DxfReader.h         ← custom DXF parser (no OCCT)
│       ├── DxfReader.cpp
│       └── GeometryFactoryOcct.cpp
tests/
├── test_surface_mapper.cpp     ← tests mapper with known geometry
├── test_curve_operations.cpp
└── test_dxf_reader.cpp
```

---

## Task 1: CMake Integration for OpenCASCADE

**Files:**
- Create: `src/geometry/api/CMakeLists.txt`
- Create: `src/geometry/occt/CMakeLists.txt`
- Modify: `CMakeLists.txt` (top-level)

- [ ] **Step 1: Update top-level CMakeLists.txt**

Add geometry subdirectories (insert after `add_subdirectory(src/core)`):
```cmake
# Geometry interfaces (header-only, always available)
add_subdirectory(src/geometry/api)

# Geometry OCCT implementation (requires OpenCASCADE)
if(USE_OCCT)
    add_subdirectory(src/geometry/occt)
endif()
```

- [ ] **Step 2: Create src/geometry/api/CMakeLists.txt**

```cmake
# geometry_api is INTERFACE (header-only) — no .cpp files
add_library(geometry_api INTERFACE)

target_include_directories(geometry_api INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..   # allows: #include <api/ITubeAnalyzer.h>
    ${CMAKE_CURRENT_SOURCE_DIR}/../..  # allows: #include <geometry/api/ITubeAnalyzer.h>
)

target_link_libraries(geometry_api INTERFACE core)
```

- [ ] **Step 3: Create src/geometry/occt/CMakeLists.txt**

```cmake
# Find OpenCASCADE
find_package(OpenCASCADE REQUIRED)

add_library(geometry_occt STATIC
    OcctTubeAnalyzer.cpp
    OcctSurfaceMapper.cpp
    OcctCurveOperations.cpp
    OcctStepReader.cpp
    DxfReader.cpp
    GeometryFactoryOcct.cpp
)

target_include_directories(geometry_occt PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${OpenCASCADE_INCLUDE_DIR}
)

target_link_libraries(geometry_occt PUBLIC
    geometry_api
    core
)

# Link required OCCT libraries
target_link_libraries(geometry_occt PRIVATE
    # Foundation
    TKernel
    TKMath
    TKG2d
    TKG3d

    # Modeling
    TKBRep
    TKGeomBase
    TKGeomAlgo
    TKTopAlgo
    TKShHealing
    TKBool
    TKBO
    TKPrim
    TKOffset

    # Data Exchange
    TKSTEP
    TKSTEPBase
    TKSTEPAttr
    TKSTEP209
    TKXCAF
    TKXSBase
)

# Copy OCCT DLLs to output for runtime (Windows)
if(WIN32)
    file(GLOB OCCT_DLLS "${OpenCASCADE_BINARY_DIR}/*.dll")
    foreach(dll ${OCCT_DLLS})
        add_custom_command(TARGET geometry_occt POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${dll} $<TARGET_FILE_DIR:geometry_occt>)
    endforeach()
endif()
```

- [ ] **Step 4: Create placeholder .cpp files for build test**

Create all 6 `.cpp` files with minimal content:

`src/geometry/occt/OcctTubeAnalyzer.cpp`:
```cpp
#include "OcctTubeAnalyzer.h"
// Implementation in Task 5
```

`src/geometry/occt/OcctSurfaceMapper.cpp`:
```cpp
#include "OcctSurfaceMapper.h"
// Implementation in Task 6
```

`src/geometry/occt/OcctCurveOperations.cpp`:
```cpp
#include "OcctCurveOperations.h"
// Implementation in Task 7
```

`src/geometry/occt/OcctStepReader.cpp`:
```cpp
#include "OcctStepReader.h"
// Implementation in Task 8
```

`src/geometry/occt/DxfReader.cpp`:
```cpp
#include "DxfReader.h"
// Implementation in Task 9
```

`src/geometry/occt/GeometryFactoryOcct.cpp`:
```cpp
#include <geometry/api/GeometryFactory.h>
// Implementation in Task 10
```

- [ ] **Step 5: Build with OCCT enabled**

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DUSE_OCCT=ON -DOpenCASCADE_DIR="C:/OpenCASCADE-8.0.0/cmake"
cmake --build build --config Debug
```

Expected: Build succeeds (placeholders compile, OCCT found and linked).

- [ ] **Step 6: Commit**

```powershell
git add CMakeLists.txt src/geometry/api/CMakeLists.txt src/geometry/occt/CMakeLists.txt
git add src/geometry/occt/*.cpp
git commit -m "chore: add geometry module CMake with OCCT integration"
```

---

## Task 2: ITubeAnalyzer Interface

**Files:**
- Create: `src/geometry/api/ITubeAnalyzer.h`

- [ ] **Step 1: Implement ITubeAnalyzer.h**

```cpp
#pragma once

#include <core/types.h>
#include <core/math_types.h>
#include <core/tube_profile.h>
#include <vector>
#include <optional>
#include <string>
#include <filesystem>

namespace ltc {

struct TubeInfo {
    ProfileType profileType = ProfileType::Round;
    Cylinder    mainCylinder;           // for round
    double      width = 0.0;            // for rect
    double      height = 0.0;           // for rect
    double      cornerRadius = 0.0;
    double      length = 0.0;
    Vec3        startPoint;             // tube start (chuck end)
    Vec3        endPoint;               // tube end
};

struct FaceInfo {
    int         faceId = -1;
    SurfaceType surfaceType = SurfaceType::Other;
    BBox3D      bbox;
    bool        isMainTubeFace = false;
};

struct WireLoopInfo {
    int         loopId = -1;
    int         parentFaceId = -1;
    bool        isOuter = false;
    double      area = 0.0;             // signed: CW negative, CCW positive
    BBox3D      bbox;
};

class ITubeAnalyzer {
public:
    virtual ~ITubeAnalyzer() = default;

    // Load shape from file
    virtual bool loadFromFile(const std::filesystem::path& path) = 0;

    // Analyze tube geometry
    virtual std::optional<TubeInfo> analyzeTube() = 0;

    // List all faces
    virtual std::vector<FaceInfo> getFaces() = 0;

    // Find inner loops on a face
    virtual std::vector<WireLoopInfo> getInnerLoops(int faceId) = 0;

    // Discretize wire loop to 3D point sequence
    virtual std::vector<Vec3> discretizeLoop(int loopId, double chordError) = 0;

    // Get surface type for face
    virtual SurfaceType getSurfaceType(int faceId) = 0;

    // Get adjacent faces for an edge
    virtual std::pair<int, int> getAdjacentFaces(int edgeId) = 0;

    // Heal topology (close gaps, fix orientations)
    virtual bool healTopology(double tolerance) = 0;
};

} // namespace ltc
```

- [ ] **Step 2: Verify build**

```powershell
cmake --build build --config Debug
```

Expected: Compiles (header-only interface, included by placeholder .cpp).

- [ ] **Step 3: Commit**

```powershell
git add src/geometry/api/ITubeAnalyzer.h
git commit -m "feat(geometry): add ITubeAnalyzer interface"
```

---

## Task 3: ISurfaceMapper Interface

**Files:**
- Create: `src/geometry/api/ISurfaceMapper.h`

- [ ] **Step 1: Implement ISurfaceMapper.h**

```cpp
#pragma once

#include <core/math_types.h>
#include <core/tube_profile.h>
#include <vector>

namespace ltc {

class ISurfaceMapper {
public:
    virtual ~ISurfaceMapper() = default;

    // Initialize for specific tube profile
    virtual void setTubeProfile(const TubeProfile& profile) = 0;

    // Set seam angle (degrees) — where the unwrap "cut" is
    virtual void setSeamAngle(double angleDeg) = 0;

    // 3D surface point → 2D unwrapped (x=axial mm, y=arc length mm)
    virtual Vec2 to2D(const Vec3& point3D) const = 0;

    // 2D unwrapped → 3D surface point
    virtual Vec3 to3D(const Vec2& point2D) const = 0;

    // Surface normal at 3D point
    virtual Vec3 surfaceNormal(const Vec3& point3D) const = 0;

    // Batch operations (performance — avoid virtual call overhead per point)
    virtual std::vector<Vec2> batchTo2D(const std::vector<Vec3>& points) const = 0;
    virtual std::vector<Vec3> batchTo3D(const std::vector<Vec2>& points) const = 0;

    // Tube perimeter (convenience — same as profile.perimeter())
    virtual double perimeter() const = 0;

    // Tube length
    virtual double tubeLength() const = 0;
};

} // namespace ltc
```

- [ ] **Step 2: Verify build**

```powershell
cmake --build build --config Debug
```

Expected: Compiles.

- [ ] **Step 3: Commit**

```powershell
git add src/geometry/api/ISurfaceMapper.h
git commit -m "feat(geometry): add ISurfaceMapper interface"
```

---

## Task 4: ICurveOperations, IStepReader, IDxfReader, GeometryFactory

**Files:**
- Create: `src/geometry/api/ICurveOperations.h`
- Create: `src/geometry/api/IStepReader.h`
- Create: `src/geometry/api/IDxfReader.h`
- Create: `src/geometry/api/GeometryFactory.h`

- [ ] **Step 1: Implement ICurveOperations.h**

```cpp
#pragma once

#include <core/types.h>
#include <core/math_types.h>
#include <core/contour.h>
#include <vector>

namespace ltc {

class ICurveOperations {
public:
    virtual ~ICurveOperations() = default;

    // Offset contour (kerf compensation)
    virtual Contour2D offset(const Contour2D& contour, double distance,
                             OffsetSide side) = 0;

    // Generate arc lead-in points
    virtual std::vector<Vec2> generateArcLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double radius, double sweepAngleDeg) = 0;

    // Generate line lead-in points
    virtual std::vector<Vec2> generateLineLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double length, double angleDeg) = 0;

    // Detect contour direction (CW/CCW)
    virtual ContourDirection detectDirection(const Contour2D& contour) = 0;

    // Reverse contour point order
    virtual Contour2D reverse(const Contour2D& contour) = 0;

    // Point-in-contour test (closed contours only)
    virtual bool isInside(const Vec2& point, const Contour2D& closedContour) = 0;

    // Detect nesting: returns pairs (outerIdx, innerIdx)
    virtual std::vector<std::pair<int, int>> detectNesting(
        const std::vector<Contour2D>& contours) = 0;
};

} // namespace ltc
```

- [ ] **Step 2: Implement IStepReader.h**

```cpp
#pragma once

#include <core/types.h>
#include <string>
#include <vector>
#include <filesystem>

namespace ltc {

class ITubeAnalyzer;  // forward declaration

struct StepImportResult {
    bool                    success = false;
    std::string             errorMessage;
    int                     numSolids = 0;
    std::vector<int>        tubeIndices;    // which solids are tubes
    std::vector<int>        otherIndices;   // non-tube solids
};

class IStepReader {
public:
    virtual ~IStepReader() = default;

    virtual StepImportResult import(const std::filesystem::path& path) = 0;

    // Transfer loaded geometry into analyzer for further processing
    virtual void transferToAnalyzer(ITubeAnalyzer& analyzer, int solidIndex) = 0;
};

} // namespace ltc
```

- [ ] **Step 3: Implement IDxfReader.h**

```cpp
#pragma once

#include <core/math_types.h>
#include <string>
#include <vector>
#include <map>
#include <filesystem>

namespace ltc {

enum class DxfEntityType {
    Line, Arc, Circle, LWPolyline, Spline, Ellipse, Point, Text
};

struct DxfEntity {
    DxfEntityType       type = DxfEntityType::Line;
    std::string         layer;
    std::vector<Vec2>   points;     // discretized to polyline

    // Original parameters (for arc/circle)
    double              radius = 0.0;
    Vec2                center;
    double              startAngle = 0.0;   // degrees
    double              endAngle = 0.0;     // degrees
};

enum class DxfLayerPurpose {
    Cut,
    Engrave,
    Mark,
    Reference,
    Unknown
};

struct DxfImportResult {
    bool                                    success = false;
    std::string                             errorMessage;
    std::vector<DxfEntity>                  entities;
    std::map<std::string, DxfLayerPurpose>  layerMap;
    Vec2                                    extentsMin;
    Vec2                                    extentsMax;
    double                                  detectedUnit = 1.0;  // 1.0=mm, 25.4=inch
};

class IDxfReader {
public:
    virtual ~IDxfReader() = default;

    virtual DxfImportResult import(const std::filesystem::path& path) = 0;

    // Auto-detect layer purpose from name
    virtual DxfLayerPurpose classifyLayer(const std::string& layerName) = 0;
};

} // namespace ltc
```

- [ ] **Step 4: Implement GeometryFactory.h**

```cpp
#pragma once

#include <memory>

namespace ltc {

class ITubeAnalyzer;
class ISurfaceMapper;
class ICurveOperations;
class IStepReader;
class IDxfReader;

class GeometryFactory {
public:
    static std::unique_ptr<ITubeAnalyzer>    createTubeAnalyzer();
    static std::unique_ptr<ISurfaceMapper>   createSurfaceMapper();
    static std::unique_ptr<ICurveOperations> createCurveOperations();
    static std::unique_ptr<IStepReader>      createStepReader();
    static std::unique_ptr<IDxfReader>       createDxfReader();
};

} // namespace ltc
```

- [ ] **Step 5: Verify build**

```powershell
cmake --build build --config Debug
```

Expected: Compiles. Placeholder .cpp files may need include updates — fix any missing includes.

- [ ] **Step 6: Commit**

```powershell
git add src/geometry/api/ICurveOperations.h src/geometry/api/IStepReader.h
git add src/geometry/api/IDxfReader.h src/geometry/api/GeometryFactory.h
git commit -m "feat(geometry): add ICurveOperations, IStepReader, IDxfReader, GeometryFactory interfaces"
```

---

> Continues in [plan-phase2-geometry-part2.md](plan-phase2-geometry-part2.md) — OCCT implementations.
