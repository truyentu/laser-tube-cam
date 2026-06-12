# Phase 5: Unwrap & DXF Wrapping (Part 1/2) — UnwrapStage & DxfWrapStage

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Fill boundary2D for all features (3D→2D mapping) and wrap DXF contours onto tube surface (2D→3D). Both use ISurfaceMapper.

**Architecture:** `unwrap/` module uses ISurfaceMapper to convert boundary3D→boundary2D. `wrapping/` module uses ISurfaceMapper to create boundary3D from DXF 2D contours. Both produce CutFeatures.

**Tech Stack:** C++20, core types, ISurfaceMapper interface

**Specs:** spec-05 (full), spec-01 §11 (stage mapping)

**Depends on:** Phase 4 complete (features have boundary3D)

---

## File Structure

```
src/
├── unwrap/
│   ├── CMakeLists.txt
│   ├── UnwrapStage.h
│   └── UnwrapStage.cpp
├── wrapping/
│   ├── CMakeLists.txt
│   ├── DxfWrapStage.h
│   └── DxfWrapStage.cpp
tests/
├── test_unwrap.cpp
└── test_dxf_wrap.cpp
```

---

## Task 1: UnwrapStage

**Files:**
- Create: `src/unwrap/CMakeLists.txt`
- Create: `src/unwrap/UnwrapStage.h`
- Create: `src/unwrap/UnwrapStage.cpp`
- Create: `tests/test_unwrap.cpp`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Create src/unwrap/CMakeLists.txt**

```cmake
add_library(unwrap STATIC
    UnwrapStage.cpp
)
target_include_directories(unwrap PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(unwrap PUBLIC core geometry_api)
```

- [ ] **Step 2: Update top-level CMakeLists.txt**

Add after recognition:
```cmake
add_subdirectory(src/unwrap)
add_subdirectory(src/wrapping)
```

- [ ] **Step 3: Write tests for UnwrapStage**

Create `tests/test_unwrap.cpp`:
```cpp
#include <gtest/gtest.h>
#include <unwrap/UnwrapStage.h>
#include <geometry/api/GeometryFactory.h>
#include <cmath>

using namespace ltc;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class UnwrapTest : public ::testing::Test {
protected:
    std::unique_ptr<ISurfaceMapper> mapper;

    void SetUp() override {
        mapper = GeometryFactory::createSurfaceMapper();
        TubeProfile tube;
        tube.type = ProfileType::Round;
        tube.outerRadius = 30.0;
        tube.length = 1000.0;
        mapper->setTubeProfile(tube);
        mapper->setSeamAngle(0.0);
    }
};

TEST_F(UnwrapTest, FillsBoundary2D) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    // Circle at axial=100mm, angle=90° on R=30 tube
    // Points on cylinder at 90°: y=0, z=30
    double R = 30.0;
    int N = 36;
    for (int i = 0; i < N; i++) {
        double a = 2.0 * M_PI * i / N;
        double holeR = 5.0;
        // Hole center at (100, 0, 30) = 90° on tube
        double px = 100.0 + holeR * std::cos(a);
        double py = -holeR * std::sin(a) * 0.0;  // simplified: on cylinder surface
        double angle = M_PI / 2.0 + holeR * std::sin(a) / R;
        double pz = R * std::sin(angle);
        double pyy = R * std::cos(angle);
        f.boundary3D.points.push_back({px, pyy, pz});
    }
    f.boundary3D.isClosed = true;
    features.features.push_back(f);

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;
    profile.length = 1000.0;

    UnwrapStage stage;
    auto result = stage.execute(features, *mapper, profile);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(features.features.size(), 1);
    EXPECT_FALSE(features.features[0].boundary2D.points.empty());
    EXPECT_TRUE(features.features[0].boundary2D.isClosed);
    // Axial center should be ~100mm
    EXPECT_NEAR(features.features[0].axialPosition, 100.0, 5.0);
}

TEST_F(UnwrapTest, ComputesBBox2D) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    // Simple 4-point square on cylinder surface
    double R = 30.0;
    f.boundary3D.points = {
        {50.0, R, 0.0},   // angle=0
        {60.0, R, 0.0},   // angle=0
        {60.0, R * std::cos(0.1), R * std::sin(0.1)},
        {50.0, R * std::cos(0.1), R * std::sin(0.1)}
    };
    f.boundary3D.isClosed = true;
    features.features.push_back(f);

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = R;
    profile.length = 1000.0;

    UnwrapStage stage;
    stage.execute(features, *mapper, profile);

    EXPECT_GT(features.features[0].bbox2D.width(), 0);
    EXPECT_GT(features.features[0].bbox2D.height(), 0);
}
```

- [ ] **Step 4: Implement UnwrapStage.h**

```cpp
#pragma once

#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <geometry/api/ISurfaceMapper.h>
#include <string>
#include <vector>

namespace ltc {

struct UnwrapOutput {
    bool success = false;
    std::string errorMessage;
    std::vector<std::string> warnings;
};

class UnwrapStage {
public:
    // Fills boundary2D, bbox2D, axialPosition, angularPosition for all features
    UnwrapOutput execute(FeatureList& features, ISurfaceMapper& mapper,
                         const TubeProfile& profile);

private:
    void unwrapFeature(CutFeature& feature, ISurfaceMapper& mapper,
                       const TubeProfile& profile);
    void computePosition(CutFeature& feature);
    void handleSeamCrossing(Contour2D& contour, double perimeter);
};

} // namespace ltc
```

- [ ] **Step 5: Implement UnwrapStage.cpp**

```cpp
#include "UnwrapStage.h"
#include <cmath>
#include <algorithm>
#include <numeric>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

UnwrapOutput UnwrapStage::execute(FeatureList& features, ISurfaceMapper& mapper,
                                   const TubeProfile& profile) {
    UnwrapOutput output;

    for (auto& feature : features.features) {
        if (feature.boundary3D.points.empty()) {
            output.warnings.push_back("Feature " + std::to_string(feature.id) +
                " has no boundary3D");
            continue;
        }
        unwrapFeature(feature, mapper, profile);
    }

    output.success = true;
    return output;
}

void UnwrapStage::unwrapFeature(CutFeature& feature, ISurfaceMapper& mapper,
                                 const TubeProfile& profile) {
    // Map 3D points to 2D
    auto points2D = mapper.batchTo2D(feature.boundary3D.points);

    // Handle seam crossing
    double perimeter = profile.perimeter();
    Contour2D contour;
    contour.points = points2D;
    contour.isClosed = feature.boundary3D.isClosed;
    handleSeamCrossing(contour, perimeter);

    feature.boundary2D = contour;

    // Compute bbox
    if (!contour.points.empty()) {
        feature.bbox2D.min = contour.points[0];
        feature.bbox2D.max = contour.points[0];
        for (const auto& p : contour.points) {
            feature.bbox2D.min.x = std::min(feature.bbox2D.min.x, p.x);
            feature.bbox2D.min.y = std::min(feature.bbox2D.min.y, p.y);
            feature.bbox2D.max.x = std::max(feature.bbox2D.max.x, p.x);
            feature.bbox2D.max.y = std::max(feature.bbox2D.max.y, p.y);
        }
    }

    // Compute position
    computePosition(feature);
}

void UnwrapStage::computePosition(CutFeature& feature) {
    if (feature.boundary2D.points.empty()) return;

    double sumX = 0, sumY = 0;
    for (const auto& p : feature.boundary2D.points) {
        sumX += p.x;
        sumY += p.y;
    }
    double n = static_cast<double>(feature.boundary2D.points.size());
    feature.axialPosition = sumX / n;
    feature.angularPosition = sumY / n;  // arc length — convert if needed
}

void UnwrapStage::handleSeamCrossing(Contour2D& contour, double perimeter) {
    if (contour.points.size() < 2) return;

    // Detect wrap-around: if |y[i+1] - y[i]| > perimeter/2 → crossing
    double halfPerim = perimeter / 2.0;
    for (size_t i = 0; i + 1 < contour.points.size(); i++) {
        double dy = contour.points[i + 1].y - contour.points[i].y;
        if (dy > halfPerim) {
            // Jump down — shift subsequent points up
            for (size_t j = i + 1; j < contour.points.size(); j++) {
                contour.points[j].y -= perimeter;
            }
        } else if (dy < -halfPerim) {
            // Jump up — shift subsequent points down
            for (size_t j = i + 1; j < contour.points.size(); j++) {
                contour.points[j].y += perimeter;
            }
        }
    }
}

} // namespace ltc
```

- [ ] **Step 6: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R Unwrap
```

Expected: Tests PASS.

- [ ] **Step 7: Commit**

```powershell
git add src/unwrap/ tests/test_unwrap.cpp CMakeLists.txt
git commit -m "feat(unwrap): implement UnwrapStage (3D->2D with seam handling)"
```

---

> Continues in [plan-phase5-unwrap-part2.md](plan-phase5-unwrap-part2.md) — DxfWrapStage.
