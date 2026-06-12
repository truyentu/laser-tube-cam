# Phase 1: Core — Build System & Math Types (Part 3/3)

> Continues from [plan-phase1-core-part2.md](plan-phase1-core-part2.md)

---

## Task 6: CutFeature & FeatureList

**Files:**
- Create: `src/core/cut_feature.h`
- Create: `src/core/cut_feature.cpp`
- Create: `tests/test_cut_feature.cpp`
- Modify: `src/core/CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`

- [ ] **Step 1: Write tests for CutFeature and FeatureList**

Create `tests/test_cut_feature.cpp`:
```cpp
#include <gtest/gtest.h>
#include <core/cut_feature.h>

using namespace ltc;

TEST(CutFeature, IsEndCut) {
    CutFeature f{};
    f.type = FeatureType::StraightEndCut;
    EXPECT_TRUE(f.isEndCut());

    f.type = FeatureType::AngledEndCut;
    EXPECT_TRUE(f.isEndCut());

    f.type = FeatureType::CompoundEndCut;
    EXPECT_TRUE(f.isEndCut());

    f.type = FeatureType::CircularHole;
    EXPECT_FALSE(f.isEndCut());
}

TEST(CutFeature, IsInner) {
    CutFeature f{};
    f.parentId = -1;
    EXPECT_FALSE(f.isInner());

    f.parentId = 5;
    EXPECT_TRUE(f.isInner());
}

TEST(CutFeature, StartEndPoint2D) {
    CutFeature f{};
    f.boundary2D.points = {{1.0, 2.0}, {3.0, 4.0}, {5.0, 6.0}};

    EXPECT_DOUBLE_EQ(f.startPoint2D().x, 1.0);
    EXPECT_DOUBLE_EQ(f.startPoint2D().y, 2.0);
    EXPECT_DOUBLE_EQ(f.endPoint2D().x, 5.0);
    EXPECT_DOUBLE_EQ(f.endPoint2D().y, 6.0);
}

TEST(FeatureList, FindById) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 10;
    f1.type = FeatureType::CircularHole;

    CutFeature f2{};
    f2.id = 20;
    f2.type = FeatureType::RectSlot;

    CutFeature f3{};
    f3.id = 30;
    f3.type = FeatureType::Engrave;

    list.features = {f1, f2, f3};

    auto* found = list.findById(20);
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->type, FeatureType::RectSlot);

    auto* notFound = list.findById(99);
    EXPECT_EQ(notFound, nullptr);
}

TEST(FeatureList, ThroughFeatures) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 1;
    f1.isThrough = true;

    CutFeature f2{};
    f2.id = 2;
    f2.isThrough = false;

    CutFeature f3{};
    f3.id = 3;
    f3.isThrough = true;

    list.features = {f1, f2, f3};

    auto throughs = list.throughFeatures();
    EXPECT_EQ(throughs.size(), 2);
    EXPECT_EQ(throughs[0]->id, 1);
    EXPECT_EQ(throughs[1]->id, 3);
}

TEST(FeatureList, EngraveFeatures) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 1;
    f1.type = FeatureType::CircularHole;

    CutFeature f2{};
    f2.id = 2;
    f2.type = FeatureType::Engrave;

    CutFeature f3{};
    f3.id = 3;
    f3.type = FeatureType::Mark;

    list.features = {f1, f2, f3};

    auto engraves = list.engraveFeatures();
    EXPECT_EQ(engraves.size(), 1);
    EXPECT_EQ(engraves[0]->id, 2);
}

TEST(FeatureList, EndCuts) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 1;
    f1.type = FeatureType::StraightEndCut;

    CutFeature f2{};
    f2.id = 2;
    f2.type = FeatureType::CircularHole;

    CutFeature f3{};
    f3.id = 3;
    f3.type = FeatureType::AngledEndCut;

    list.features = {f1, f2, f3};

    auto endCuts = list.endCuts();
    EXPECT_EQ(endCuts.size(), 2);
    EXPECT_EQ(endCuts[0]->id, 1);
    EXPECT_EQ(endCuts[1]->id, 3);
}

TEST(FeatureList, InnerFeatures) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 1;
    f1.parentId = -1;

    CutFeature f2{};
    f2.id = 2;
    f2.parentId = 1;

    CutFeature f3{};
    f3.id = 3;
    f3.parentId = -1;

    list.features = {f1, f2, f3};

    auto inners = list.innerFeatures();
    EXPECT_EQ(inners.size(), 1);
    EXPECT_EQ(inners[0]->id, 2);
}
```

- [ ] **Step 2: Run tests — verify they fail**

```powershell
cmake --build build --config Debug
```

Expected: FAIL — `core/cut_feature.h` not found.

- [ ] **Step 3: Implement src/core/cut_feature.h**

```cpp
#pragma once

#include "types.h"
#include "math_types.h"
#include "contour.h"
#include <vector>
#include <string>

namespace ltc {

struct CutFeature {
    int             id = -1;
    FeatureType     type = FeatureType::FreeformCutout;
    FeatureOrigin   origin = FeatureOrigin::FromSTEP;

    // Geometry — 3D edge chain on tube surface
    EdgeChain3D     boundary3D;

    // Unwrapped 2D representation (filled by Unwrap stage)
    Contour2D       boundary2D;

    // Position on tube (computed from boundary2D)
    double          axialPosition = 0.0;    // X center (mm along tube)
    double          angularPosition = 0.0;  // A center (degrees)
    BBox2D          bbox2D;

    // Classification
    bool            isThrough = true;
    bool            isClosed = true;
    ContourDirection direction = ContourDirection::Unknown;

    // Nesting
    int             parentId = -1;          // -1 if top-level
    std::vector<int> childIds;

    // Convenience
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

    CutFeature* findById(int id);
    const CutFeature* findById(int id) const;

    std::vector<const CutFeature*> throughFeatures() const;
    std::vector<const CutFeature*> engraveFeatures() const;
    std::vector<const CutFeature*> endCuts() const;
    std::vector<const CutFeature*> innerFeatures() const;
};

} // namespace ltc
```

- [ ] **Step 4: Implement src/core/cut_feature.cpp**

Create `src/core/cut_feature.cpp`:
```cpp
#include "cut_feature.h"

namespace ltc {

CutFeature* FeatureList::findById(int id) {
    for (auto& f : features) {
        if (f.id == id) return &f;
    }
    return nullptr;
}

const CutFeature* FeatureList::findById(int id) const {
    for (const auto& f : features) {
        if (f.id == id) return &f;
    }
    return nullptr;
}

std::vector<const CutFeature*> FeatureList::throughFeatures() const {
    std::vector<const CutFeature*> result;
    for (const auto& f : features) {
        if (f.isThrough) result.push_back(&f);
    }
    return result;
}

std::vector<const CutFeature*> FeatureList::engraveFeatures() const {
    std::vector<const CutFeature*> result;
    for (const auto& f : features) {
        if (f.type == FeatureType::Engrave) result.push_back(&f);
    }
    return result;
}

std::vector<const CutFeature*> FeatureList::endCuts() const {
    std::vector<const CutFeature*> result;
    for (const auto& f : features) {
        if (f.isEndCut()) result.push_back(&f);
    }
    return result;
}

std::vector<const CutFeature*> FeatureList::innerFeatures() const {
    std::vector<const CutFeature*> result;
    for (const auto& f : features) {
        if (f.isInner()) result.push_back(&f);
    }
    return result;
}

} // namespace ltc
```

- [ ] **Step 5: Update src/core/CMakeLists.txt**

```cmake
add_library(core STATIC
    math_types.cpp
    contour.cpp
    tube_profile.cpp
    cut_feature.cpp
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_compile_features(core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(core PRIVATE /W4)
endif()
```

- [ ] **Step 6: Update tests/CMakeLists.txt**

```cmake
add_executable(core_tests
    test_math_types.cpp
    test_result.cpp
    test_contour.cpp
    test_tube_profile.cpp
    test_cut_feature.cpp
)

target_link_libraries(core_tests PRIVATE
    core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(core_tests)
```

- [ ] **Step 7: Run tests — verify pass**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R CutFeature\|FeatureList
```

Expected: 8 tests PASS.

- [ ] **Step 8: Commit**

```powershell
git add src/core/cut_feature.h src/core/cut_feature.cpp tests/test_cut_feature.cpp
git add src/core/CMakeLists.txt tests/CMakeLists.txt
git commit -m "feat(core): add CutFeature and FeatureList types"
```

---

## Task 7: Toolpath & Process Parameter Types

**Files:**
- Create: `src/core/toolpath.h`
- Create: `src/core/process_params.h`

Đây là header-only structs (chỉ data, không có logic phức tạp cần test riêng — test sẽ cover khi dùng trong pipeline stages sau).

- [ ] **Step 1: Create src/core/toolpath.h**

```cpp
#pragma once

#include "math_types.h"
#include <vector>
#include <string>

namespace ltc {

struct CLPoint {
    double x = 0.0;        // axial position on tube (mm)
    double a = 0.0;        // angular position on tube (degrees)
    double feedrate = 0.0; // mm/min (0 = rapid)
    double power = 0.0;    // laser power (W or %)

    enum PointType {
        Rapid,
        Pierce,
        Cut,
        LeadIn,
        LeadOut,
        Engrave
    };
    PointType pointType = Rapid;
};

struct Toolpath {
    int                  featureId = -1;
    std::vector<CLPoint> points;

    double              totalLength = 0.0;
    double              estimatedTime = 0.0;
    bool                isCompensated = false;
    bool                hasLeadIn = false;
    bool                hasLeadOut = false;
};

struct ToolpathSet {
    std::vector<Toolpath> paths;

    double totalCutLength() const {
        double sum = 0.0;
        for (const auto& p : paths) sum += p.totalLength;
        return sum;
    }
    double estimatedTotalTime() const {
        double sum = 0.0;
        for (const auto& p : paths) sum += p.estimatedTime;
        return sum;
    }
};

// --- Machine axis coordinates (post-kinematics) ---

struct MachinePoint {
    double X = 0.0;    // feed axis (mm)
    double A = 0.0;    // rotation axis (degrees, continuous)
    double Y = 0.0;    // head height (mm, for rect tube)
    double Z = 0.0;    // standoff (mm)
    double F = 0.0;    // feedrate (mm/min), 0 = rapid
    double P = 0.0;    // power (W or %)
    CLPoint::PointType type = CLPoint::Rapid;
};

struct MachineToolpath {
    int                         featureId = -1;
    std::vector<MachinePoint>   points;
    double                      totalLength = 0.0;
    double                      estimatedTime = 0.0;
};

struct MachineToolpathSet {
    std::vector<MachineToolpath> paths;

    double totalTime() const {
        double sum = 0.0;
        for (const auto& p : paths) sum += p.estimatedTime;
        return sum;
    }
};

struct GCodeProgram {
    std::string     content;
    std::string     postName;
    int             lineCount = 0;
    double          estimatedTime = 0.0;

    bool isEmpty() const { return content.empty(); }
};

} // namespace ltc
```

- [ ] **Step 2: Create src/core/process_params.h**

```cpp
#pragma once

#include "types.h"
#include <optional>
#include <string>

namespace ltc {

struct KerfParams {
    double      width = 0.2;            // kerf width (mm)
    bool        autoDirection = true;
    OffsetSide  defaultSide = OffsetSide::Left;
};

struct LeadInOutParams {
    enum LeadType { Arc, Line, None };

    LeadType    leadInType = Arc;
    double      leadInRadius = 3.0;     // mm (for Arc)
    double      leadInAngle = 30.0;     // degrees (for Line)
    double      leadInLength = 3.0;     // mm (for Line)

    LeadType    leadOutType = None;
    double      overcut = 1.0;          // mm overlap
};

struct CuttingParams {
    double      feedrate = 3000.0;      // mm/min
    double      power = 1000.0;         // W
    double      pierceTime = 200.0;     // ms
    double      piercePower = 1200.0;   // W
    double      frequency = 0.0;        // Hz (0 = CW mode)
    double      dutyCycle = 100.0;      // %
};

struct ProcessParams {
    KerfParams          kerf;
    LeadInOutParams     leadInOut;
    CuttingParams       cutting;
    CuttingParams       engrave;        // separate params for engrave

    // Ordering
    bool                insideFirst = true;
    bool                optimizeTravel = true;
    bool                endCutLast = true;
    double              thermalMinDist = 0.0;   // mm, 0 = disable
};

struct FeatureOverride {
    std::optional<double>           feedrate;
    std::optional<double>           power;
    std::optional<LeadInOutParams>  leadIn;
    std::optional<int>              priority;
};

// --- Machine ---

struct AxisLimits {
    double maxVelocity = 0.0;   // mm/min or deg/min
    double maxAccel = 0.0;      // mm/s² or deg/s²
    double minPosition = 0.0;
    double maxPosition = 0.0;
};

struct MachineConfig {
    MachineType     type = MachineType::XYA;
    AxisLimits      xAxis;
    AxisLimits      aAxis;
    AxisLimits      yAxis;
    AxisLimits      zAxis;

    double          chuckGripLength = 80.0;     // mm
    double          tailstockOffset = 0.0;      // mm
    double          defaultStandoff = 1.0;      // mm
};

} // namespace ltc
```

- [ ] **Step 3: Verify build compiles**

```powershell
cmake --build build --config Debug
```

Expected: Build succeeds (headers not yet included anywhere except by future code).

- [ ] **Step 4: Commit**

```powershell
git add src/core/toolpath.h src/core/process_params.h
git commit -m "feat(core): add Toolpath, ProcessParams, MachineConfig types"
```

---

## Task 8: PipelineState

**Files:**
- Create: `src/core/pipeline_state.h`
- Create: `tests/test_pipeline_state.cpp`
- Modify: `tests/CMakeLists.txt`

- [ ] **Step 1: Write tests for PipelineState**

Create `tests/test_pipeline_state.cpp`:
```cpp
#include <gtest/gtest.h>
#include <core/pipeline_state.h>

using namespace ltc;

TEST(PipelineState, InitiallyAllInvalid) {
    PipelineState state;
    for (int i = 0; i < 8; i++) {
        EXPECT_FALSE(state.isValid(static_cast<PipelineStage>(i)));
    }
}

TEST(PipelineState, InvalidateFromMiddle) {
    PipelineState state;
    // Mark all valid
    for (int i = 0; i < 8; i++) state.stageValid[i] = true;

    state.invalidateFrom(PipelineStage::Toolpath);  // stage 3

    EXPECT_TRUE(state.isValid(PipelineStage::Import));       // 0
    EXPECT_TRUE(state.isValid(PipelineStage::Recognition));  // 1
    EXPECT_TRUE(state.isValid(PipelineStage::Unwrap));       // 2
    EXPECT_FALSE(state.isValid(PipelineStage::Toolpath));    // 3
    EXPECT_FALSE(state.isValid(PipelineStage::Compensate));  // 4
    EXPECT_FALSE(state.isValid(PipelineStage::Ordering));    // 5
    EXPECT_FALSE(state.isValid(PipelineStage::Kinematics));  // 6
    EXPECT_FALSE(state.isValid(PipelineStage::PostProcess)); // 7
}

TEST(PipelineState, InvalidateFromStart) {
    PipelineState state;
    for (int i = 0; i < 8; i++) state.stageValid[i] = true;

    state.invalidateFrom(PipelineStage::Import);

    for (int i = 0; i < 8; i++) {
        EXPECT_FALSE(state.isValid(static_cast<PipelineStage>(i)));
    }
}

TEST(PipelineState, FirstDirtyStage) {
    PipelineState state;
    state.stageValid[0] = true;
    state.stageValid[1] = true;
    state.stageValid[2] = true;
    // 3+ are false

    EXPECT_EQ(state.firstDirtyStage(), PipelineStage::Toolpath);
}

TEST(PipelineState, FirstDirtyWhenAllValid) {
    PipelineState state;
    for (int i = 0; i < 8; i++) state.stageValid[i] = true;

    // All valid — returns last stage
    EXPECT_EQ(state.firstDirtyStage(), PipelineStage::PostProcess);
}
```

- [ ] **Step 2: Run tests — verify they fail**

```powershell
cmake --build build --config Debug
```

Expected: FAIL — `core/pipeline_state.h` not found.

- [ ] **Step 3: Implement src/core/pipeline_state.h**

```cpp
#pragma once

#include "types.h"
#include <array>

namespace ltc {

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
        for (int i = 0; i < 8; i++) {
            if (!stageValid[i]) return static_cast<PipelineStage>(i);
        }
        return PipelineStage::PostProcess;
    }
};

} // namespace ltc
```

- [ ] **Step 4: Update tests/CMakeLists.txt**

```cmake
add_executable(core_tests
    test_math_types.cpp
    test_result.cpp
    test_contour.cpp
    test_tube_profile.cpp
    test_cut_feature.cpp
    test_pipeline_state.cpp
)

target_link_libraries(core_tests PRIVATE
    core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(core_tests)
```

- [ ] **Step 5: Run tests — verify pass**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R PipelineState
```

Expected: 5 tests PASS.

- [ ] **Step 6: Run ALL tests to confirm nothing is broken**

```powershell
ctest --config Debug --output-on-failure
```

Expected: All tests PASS (tổng ~30+ tests).

- [ ] **Step 7: Commit**

```powershell
git add src/core/pipeline_state.h tests/test_pipeline_state.cpp tests/CMakeLists.txt
git commit -m "feat(core): add PipelineState with invalidation logic"
```

---

## Task 9: Create .gitignore and Final Cleanup

**Files:**
- Create: `.gitignore`

- [ ] **Step 1: Create .gitignore**

```gitignore
# Build
build/
out/
cmake-build-*/

# IDE
.vs/
.vscode/
*.user
*.suo
*.sln
*.vcxproj*
CMakeSettings.json

# OS
Thumbs.db
Desktop.ini
.DS_Store

# Debug
debug_output/
```

- [ ] **Step 2: Commit**

```powershell
git add .gitignore
git commit -m "chore: add .gitignore"
```

- [ ] **Step 3: Final full build + test**

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
cd build
ctest --config Debug --output-on-failure --verbose
```

Expected: ALL tests pass. Build clean with no warnings.

---

## Phase 1 Completion Checklist

```
[ ] CMake builds with MSVC 2022
[ ] Google Test fetched and working
[ ] All core types implemented: Vec2, Vec3, Matrix4x4, BBox2D, BBox3D, Plane, Cylinder
[ ] Result<T,E> template working
[ ] Contour2D with signedArea()
[ ] EdgeChain3D with totalLength()
[ ] TubeProfile with perimeter()
[ ] CutFeature + FeatureList with queries
[ ] Toolpath types (CLPoint, Toolpath, ToolpathSet, MachinePoint, MachineToolpath)
[ ] ProcessParams + MachineConfig
[ ] PipelineState with invalidation
[ ] All types in ltc:: namespace
[ ] No OCCT or Qt dependencies
[ ] ~30+ unit tests passing
```

**Next phase:** [plan-phase2-geometry.md](plan-phase2-geometry-part1.md) — Geometry engine interfaces + OCCT implementation.
