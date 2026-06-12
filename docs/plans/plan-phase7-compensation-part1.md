# Phase 7: Compensation & Ordering (Part 1/2) — Kerf Offset & Lead-In/Out

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Apply kerf compensation (offset contour), add lead-in/lead-out paths, and order cuts optimally.

**Architecture:** Two separate stages: `compensation/` (stage 4: kerf + lead-in) and `ordering/` (stage 5: cut sequence + rapids). Both depend on `core/` + `geometry/api/` (ICurveOperations for offset).

**Tech Stack:** C++20, core types, ICurveOperations interface

**Specs:** spec-07 (full)

**Depends on:** Phase 6 complete (toolpaths generated)

---

## File Structure

```
src/
├── compensation/
│   ├── CMakeLists.txt
│   ├── CompensationStage.h
│   └── CompensationStage.cpp
├── ordering/
│   ├── CMakeLists.txt
│   ├── OrderingStage.h
│   └── OrderingStage.cpp
tests/
├── test_compensation.cpp
└── test_ordering.cpp
```

---

## Task 1: CompensationStage

**Files:**
- Create: `src/compensation/CMakeLists.txt`
- Create: `src/compensation/CompensationStage.h`
- Create: `src/compensation/CompensationStage.cpp`
- Create: `tests/test_compensation.cpp`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Create src/compensation/CMakeLists.txt**

```cmake
add_library(compensation STATIC
    CompensationStage.cpp
)
target_include_directories(compensation PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(compensation PUBLIC core geometry_api)
```

- [ ] **Step 2: Update top-level CMakeLists.txt**

```cmake
add_subdirectory(src/compensation)
add_subdirectory(src/ordering)
```

- [ ] **Step 3: Write tests for CompensationStage**

Create `tests/test_compensation.cpp`:
```cpp
#include <gtest/gtest.h>
#include <compensation/CompensationStage.h>
#include <geometry/api/GeometryFactory.h>
#include <cmath>

using namespace ltc;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class CompensationTest : public ::testing::Test {
protected:
    std::unique_ptr<ICurveOperations> curveOps;
    TubeProfile profile;
    ProcessParams params;

    void SetUp() override {
        curveOps = GeometryFactory::createCurveOperations();
        profile.type = ProfileType::Round;
        profile.outerRadius = 30.0;
        profile.length = 1000.0;
        params.kerf.width = 0.2;
        params.kerf.autoDirection = true;
        params.leadInOut.leadInType = LeadInOutParams::Arc;
        params.leadInOut.leadInRadius = 3.0;
        params.leadInOut.overcut = 1.0;
    }

    Toolpath makeCirclePath(double cx, double cy, double r, int featureId) {
        Toolpath path;
        path.featureId = featureId;
        int N = 36;
        for (int i = 0; i <= N; i++) {
            double a = 2.0 * M_PI * i / N;
            CLPoint pt;
            pt.x = cx + r * std::cos(a);
            pt.a = (cy + r * std::sin(a)) / profile.perimeter() * 360.0;
            pt.feedrate = 3000.0;
            pt.power = 1000.0;
            pt.pointType = CLPoint::Cut;
            path.points.push_back(pt);
        }
        return path;
    }
};

TEST_F(CompensationTest, AppliesKerfOffset) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    f.type = FeatureType::CircularHole;
    f.isThrough = true;
    f.parentId = -1;
    // boundary2D: circle R=10 at (100, 50)
    int N = 36;
    for (int i = 0; i < N; i++) {
        double a = 2.0 * M_PI * i / N;
        f.boundary2D.points.push_back({100 + 10*std::cos(a), 50 + 10*std::sin(a)});
    }
    f.boundary2D.isClosed = true;
    features.features.push_back(f);

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.compensatedPaths.paths.size(), 1);
    EXPECT_TRUE(result.compensatedPaths.paths[0].isCompensated);
}

TEST_F(CompensationTest, AddsLeadIn) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    f.type = FeatureType::CircularHole;
    f.isThrough = true;
    f.isClosed = true;
    f.parentId = -1;
    for (int i = 0; i < 36; i++) {
        double a = 2.0 * M_PI * i / 36;
        f.boundary2D.points.push_back({100 + 10*std::cos(a), 50 + 10*std::sin(a)});
    }
    f.boundary2D.isClosed = true;
    features.features.push_back(f);

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.compensatedPaths.paths[0].hasLeadIn);
    // First points should be LeadIn type
    bool hasLeadInPoint = false;
    for (const auto& pt : result.compensatedPaths.paths[0].points) {
        if (pt.pointType == CLPoint::LeadIn) { hasLeadInPoint = true; break; }
    }
    EXPECT_TRUE(hasLeadInPoint);
}

TEST_F(CompensationTest, SkipsKerfForEngrave) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    f.type = FeatureType::Engrave;
    f.isThrough = false;
    f.boundary2D.points = {{10,20}, {50,20}};
    f.boundary2D.isClosed = false;
    features.features.push_back(f);

    ToolpathSet toolpaths;
    Toolpath path;
    path.featureId = 1;
    path.points = {{10, 20.0/profile.perimeter()*360, 5000, 300, CLPoint::Engrave},
                   {50, 20.0/profile.perimeter()*360, 5000, 300, CLPoint::Engrave}};
    toolpaths.paths.push_back(path);

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    EXPECT_TRUE(result.success);
    // Engrave should NOT be compensated
    EXPECT_FALSE(result.compensatedPaths.paths[0].isCompensated);
}
```

- [ ] **Step 4: Implement CompensationStage.h**

```cpp
#pragma once

#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <geometry/api/ICurveOperations.h>
#include <string>
#include <vector>

namespace ltc {

struct CompensationOutput {
    bool                success = false;
    std::string         errorMessage;
    ToolpathSet         compensatedPaths;
    std::vector<std::string> warnings;
};

class CompensationStage {
public:
    CompensationOutput execute(const ToolpathSet& rawPaths,
                               const FeatureList& features,
                               const ProcessParams& params,
                               const TubeProfile& profile,
                               ICurveOperations& curveOps);

private:
    Toolpath compensatePath(const Toolpath& raw, const CutFeature& feature,
                            const ProcessParams& params, const TubeProfile& profile,
                            ICurveOperations& curveOps,
                            std::vector<std::string>& warnings);

    void addLeadIn(Toolpath& path, const CutFeature& feature,
                   const LeadInOutParams& leadParams, const TubeProfile& profile,
                   ICurveOperations& curveOps);

    void addLeadOut(Toolpath& path, const LeadInOutParams& leadParams);
};

} // namespace ltc
```

- [ ] **Step 5: Implement CompensationStage.cpp**

```cpp
#include "CompensationStage.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

CompensationOutput CompensationStage::execute(const ToolpathSet& rawPaths,
                                               const FeatureList& features,
                                               const ProcessParams& params,
                                               const TubeProfile& profile,
                                               ICurveOperations& curveOps) {
    CompensationOutput output;

    for (const auto& raw : rawPaths.paths) {
        const CutFeature* feature = features.findById(raw.featureId);
        if (!feature) {
            output.warnings.push_back("Feature " + std::to_string(raw.featureId) + " not found");
            output.compensatedPaths.paths.push_back(raw);
            continue;
        }

        auto compensated = compensatePath(raw, *feature, params, profile,
                                           curveOps, output.warnings);
        output.compensatedPaths.paths.push_back(compensated);
    }

    output.success = true;
    return output;
}

Toolpath CompensationStage::compensatePath(const Toolpath& raw,
                                            const CutFeature& feature,
                                            const ProcessParams& params,
                                            const TubeProfile& profile,
                                            ICurveOperations& curveOps,
                                            std::vector<std::string>& warnings) {
    Toolpath result = raw;

    // Skip compensation for engrave/mark
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark) {
        result.isCompensated = false;
        return result;
    }

    // Apply kerf offset to boundary2D, then regenerate CLPoints
    if (feature.boundary2D.isClosed && feature.boundary2D.points.size() >= 3) {
        OffsetSide side = OffsetSide::Left;  // default: into slug
        if (!params.kerf.autoDirection) {
            side = params.kerf.defaultSide;
        }

        double offsetDist = params.kerf.width / 2.0;
        auto offsetContour = curveOps.offset(feature.boundary2D, offsetDist, side);

        if (offsetContour.points.size() >= 3) {
            // Rebuild CL points from offset contour
            double perim = profile.perimeter();
            result.points.clear();
            for (const auto& p : offsetContour.points) {
                CLPoint cl;
                cl.x = p.x;
                cl.a = p.y / perim * 360.0;
                cl.feedrate = raw.points.empty() ? 3000.0 : raw.points[0].feedrate;
                cl.power = raw.points.empty() ? 1000.0 : raw.points[0].power;
                cl.pointType = CLPoint::Cut;
                result.points.push_back(cl);
            }
            // Close
            if (!result.points.empty()) {
                result.points.push_back(result.points.front());
            }
            result.isCompensated = true;
        } else {
            warnings.push_back("Feature " + std::to_string(feature.id) +
                " too small for kerf offset");
        }
    }

    // Add lead-in/out
    if (feature.isClosed && result.points.size() >= 3) {
        addLeadIn(result, feature, params.leadInOut, profile, curveOps);
        addLeadOut(result, params.leadInOut);
    }

    return result;
}

void CompensationStage::addLeadIn(Toolpath& path, const CutFeature& feature,
                                   const LeadInOutParams& leadParams,
                                   const TubeProfile& profile,
                                   ICurveOperations& curveOps) {
    if (leadParams.leadInType == LeadInOutParams::None) return;
    if (path.points.size() < 2) return;

    // Entry point = first cut point
    Vec2 entry{path.points[0].x,
               path.points[0].a / 360.0 * profile.perimeter()};
    Vec2 next{path.points[1].x,
              path.points[1].a / 360.0 * profile.perimeter()};
    Vec2 tangent = (next - entry).normalized();

    std::vector<Vec2> leadPts;
    if (leadParams.leadInType == LeadInOutParams::Arc) {
        leadPts = curveOps.generateArcLeadIn(entry, tangent,
            leadParams.leadInRadius, 90.0);
    } else {
        leadPts = curveOps.generateLineLeadIn(entry, tangent,
            leadParams.leadInLength, leadParams.leadInAngle);
    }

    // Convert lead-in points to CLPoints and prepend
    double perim = profile.perimeter();
    std::vector<CLPoint> leadCL;
    for (const auto& p : leadPts) {
        CLPoint cl;
        cl.x = p.x;
        cl.a = p.y / perim * 360.0;
        cl.feedrate = path.points[0].feedrate * 0.5;  // slower lead-in
        cl.power = path.points[0].power;
        cl.pointType = CLPoint::LeadIn;
        leadCL.push_back(cl);
    }

    // Pierce point = first lead-in point
    if (!leadCL.empty()) {
        leadCL.front().pointType = CLPoint::Pierce;
    }

    // Prepend lead-in to path
    path.points.insert(path.points.begin(), leadCL.begin(), leadCL.end());
    path.hasLeadIn = true;
}

void CompensationStage::addLeadOut(Toolpath& path, const LeadInOutParams& leadParams) {
    if (leadParams.overcut <= 0) return;
    if (path.points.size() < 3) return;

    // Find where cut starts (after lead-in)
    int cutStart = 0;
    for (int i = 0; i < (int)path.points.size(); i++) {
        if (path.points[i].pointType == CLPoint::Cut) {
            cutStart = i;
            break;
        }
    }

    // Overcut: copy a few points from start of cut contour
    double accumulated = 0;
    int idx = cutStart + 1;
    while (accumulated < leadParams.overcut && idx < (int)path.points.size()) {
        double dx = path.points[idx].x - path.points[idx-1].x;
        double da = path.points[idx].a - path.points[idx-1].a;
        accumulated += std::sqrt(dx*dx + da*da);

        CLPoint pt = path.points[idx];
        pt.pointType = CLPoint::LeadOut;
        path.points.push_back(pt);
        idx++;
    }
    path.hasLeadOut = true;
}

} // namespace ltc
```

- [ ] **Step 6: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R Compensation
```

Expected: All compensation tests PASS.

- [ ] **Step 7: Commit**

```powershell
git add src/compensation/ tests/test_compensation.cpp CMakeLists.txt
git commit -m "feat(compensation): implement kerf offset and lead-in/out"
```

---

> Continues in [plan-phase7-compensation-part2.md](plan-phase7-compensation-part2.md) — OrderingStage.
