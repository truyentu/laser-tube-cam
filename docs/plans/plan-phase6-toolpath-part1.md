# Phase 6: Toolpath Generation (Part 1/2) — Discretization & Direction

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Convert feature boundary2D into CL points — discretized polyline with direction assignment and start point selection.

**Architecture:** `toolpath/` module depends only on `core/`. Takes boundary2D (already in unwrapped 2D space), assigns direction, picks start point, converts to CLPoint sequence.

**Tech Stack:** C++20, core types only (no geometry interfaces needed — working in 2D)

**Specs:** spec-06 (full)

**Depends on:** Phase 5 complete (boundary2D populated)

---

## File Structure

```
src/
├── toolpath/
│   ├── CMakeLists.txt
│   ├── ToolpathStage.h
│   ├── ToolpathStage.cpp
│   ├── DirectionAssigner.h
│   ├── DirectionAssigner.cpp
│   ├── StartPointSelector.h
│   └── StartPointSelector.cpp
tests/
└── test_toolpath.cpp
```

---

## Task 1: ToolpathStage + DirectionAssigner

**Files:**
- Create: `src/toolpath/CMakeLists.txt`
- Create: `src/toolpath/ToolpathStage.h`
- Create: `src/toolpath/ToolpathStage.cpp`
- Create: `src/toolpath/DirectionAssigner.h`
- Create: `src/toolpath/DirectionAssigner.cpp`
- Modify: `CMakeLists.txt`

- [ ] **Step 1: Create src/toolpath/CMakeLists.txt**

```cmake
add_library(toolpath STATIC
    ToolpathStage.cpp
    DirectionAssigner.cpp
    StartPointSelector.cpp
)
target_include_directories(toolpath PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(toolpath PUBLIC core)
```

- [ ] **Step 2: Update top-level CMakeLists.txt**

```cmake
add_subdirectory(src/toolpath)
```

- [ ] **Step 3: Implement DirectionAssigner.h**

```cpp
#pragma once

#include <core/cut_feature.h>
#include <core/contour.h>
#include <core/types.h>

namespace ltc {

class DirectionAssigner {
public:
    // Determine correct direction for a feature
    ContourDirection desiredDirection(const CutFeature& feature) const;

    // Detect current direction of contour
    ContourDirection detectDirection(const Contour2D& contour) const;

    // Ensure contour has correct direction (reverses if needed)
    void ensureDirection(Contour2D& contour, ContourDirection desired);
};

} // namespace ltc
```

- [ ] **Step 4: Implement DirectionAssigner.cpp**

```cpp
#include "DirectionAssigner.h"
#include <algorithm>

namespace ltc {

ContourDirection DirectionAssigner::desiredDirection(const CutFeature& feature) const {
    // Engrave/Mark: direction doesn't matter
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark) {
        return ContourDirection::CW;  // arbitrary
    }

    // Inner feature (hole, inside another): CW
    // Outer feature (external cut): CCW
    if (feature.isInner()) return ContourDirection::CW;

    // Through-cut with no parent: use signed area rule
    // CW = inner feature convention (kerf offset left = into slug)
    return ContourDirection::CW;
}

ContourDirection DirectionAssigner::detectDirection(const Contour2D& contour) const {
    double area = contour.signedArea();
    if (area > 0) return ContourDirection::CW;
    if (area < 0) return ContourDirection::CCW;
    return ContourDirection::Unknown;
}

void DirectionAssigner::ensureDirection(Contour2D& contour, ContourDirection desired) {
    if (desired == ContourDirection::Unknown) return;

    ContourDirection current = detectDirection(contour);
    if (current != ContourDirection::Unknown && current != desired) {
        std::reverse(contour.points.begin(), contour.points.end());
        contour.direction = desired;
    } else {
        contour.direction = current;
    }
}

} // namespace ltc
```

- [ ] **Step 5: Implement ToolpathStage.h**

```cpp
#pragma once

#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <geometry/api/ISurfaceMapper.h>
#include <string>
#include <vector>

namespace ltc {

struct ToolpathStageOutput {
    bool                success = false;
    std::string         errorMessage;
    ToolpathSet         toolpaths;
    std::vector<std::string> warnings;
};

class ToolpathStage {
public:
    ToolpathStageOutput execute(const FeatureList& features,
                                const TubeProfile& profile,
                                const ProcessParams& params,
                                ISurfaceMapper& mapper);

private:
    Toolpath generateToolpath(const CutFeature& feature,
                              const TubeProfile& profile,
                              const CuttingParams& cutParams);

    std::vector<CLPoint> contourToCLPoints(const Contour2D& contour,
                                            const TubeProfile& profile,
                                            CLPoint::PointType type,
                                            double feedrate, double power);
};

} // namespace ltc
```

- [ ] **Step 6: Implement ToolpathStage.cpp**

```cpp
#include "ToolpathStage.h"
#include "DirectionAssigner.h"
#include "StartPointSelector.h"
#include <cmath>

namespace ltc {

ToolpathStageOutput ToolpathStage::execute(const FeatureList& features,
                                            const TubeProfile& profile,
                                            const ProcessParams& params,
                                            ISurfaceMapper& /*mapper*/) {
    ToolpathStageOutput output;

    if (features.features.empty()) {
        output.success = false;
        output.errorMessage = "No features to generate toolpath";
        return output;
    }

    DirectionAssigner dirAssigner;
    StartPointSelector startSelector;

    for (const auto& feature : features.features) {
        if (feature.boundary2D.points.empty()) {
            output.warnings.push_back("Feature " + std::to_string(feature.id) +
                " has no boundary2D — skipped");
            continue;
        }

        // Choose cutting params based on feature type
        const CuttingParams& cutParams =
            (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark)
            ? params.engrave : params.cutting;

        auto path = generateToolpath(feature, profile, cutParams);
        output.toolpaths.paths.push_back(path);
    }

    output.success = true;
    return output;
}

Toolpath ToolpathStage::generateToolpath(const CutFeature& feature,
                                          const TubeProfile& profile,
                                          const CuttingParams& cutParams) {
    DirectionAssigner dirAssigner;
    StartPointSelector startSelector;

    // Copy boundary2D and fix direction
    Contour2D contour = feature.boundary2D;
    ContourDirection desired = dirAssigner.desiredDirection(feature);
    dirAssigner.ensureDirection(contour, desired);

    // Select start point and rotate
    if (contour.isClosed && contour.points.size() >= 3) {
        int startIdx = startSelector.selectStartPoint(contour, profile);
        if (startIdx > 0) {
            std::rotate(contour.points.begin(),
                        contour.points.begin() + startIdx,
                        contour.points.end());
        }
    }

    // Convert to CLPoints
    CLPoint::PointType ptType = (feature.type == FeatureType::Engrave)
        ? CLPoint::Engrave : CLPoint::Cut;

    auto points = contourToCLPoints(contour, profile, ptType,
                                     cutParams.feedrate, cutParams.power);

    // Close contour
    if (feature.isClosed && !points.empty()) {
        points.push_back(points.front());
        points.back().pointType = CLPoint::Cut;
    }

    Toolpath path;
    path.featureId = feature.id;
    path.points = points;

    // Compute total length
    double len = 0;
    for (size_t i = 1; i < points.size(); i++) {
        double dx = points[i].x - points[i-1].x;
        double da = (points[i].a - points[i-1].a) * M_PI / 180.0 * profile.outerRadius;
        len += std::sqrt(dx * dx + da * da);
    }
    path.totalLength = len;
    path.estimatedTime = (cutParams.feedrate > 0) ? (len / cutParams.feedrate * 60.0) : 0;

    return path;
}

std::vector<CLPoint> ToolpathStage::contourToCLPoints(const Contour2D& contour,
                                                       const TubeProfile& profile,
                                                       CLPoint::PointType type,
                                                       double feedrate, double power) {
    std::vector<CLPoint> points;
    points.reserve(contour.points.size());

    double perimeter = profile.perimeter();

    for (const auto& p : contour.points) {
        CLPoint cl;
        cl.x = p.x;                              // axial (mm)
        cl.a = p.y / perimeter * 360.0;          // arc length → degrees
        cl.feedrate = feedrate;
        cl.power = power;
        cl.pointType = type;
        points.push_back(cl);
    }
    return points;
}

} // namespace ltc
```

- [ ] **Step 7: Create placeholder StartPointSelector**

`src/toolpath/StartPointSelector.h`:
```cpp
#pragma once

#include <core/contour.h>
#include <core/tube_profile.h>

namespace ltc {

class StartPointSelector {
public:
    int selectStartPoint(const Contour2D& contour, const TubeProfile& profile);
};

} // namespace ltc
```

`src/toolpath/StartPointSelector.cpp`:
```cpp
#include "StartPointSelector.h"
// Full implementation in Part 2
int ltc::StartPointSelector::selectStartPoint(const Contour2D&, const TubeProfile&) {
    return 0;  // placeholder — first point
}
```

- [ ] **Step 8: Build**

```powershell
cmake --build build --config Debug
```

Expected: Compiles.

- [ ] **Step 9: Commit**

```powershell
git add src/toolpath/ CMakeLists.txt
git commit -m "feat(toolpath): implement ToolpathStage with direction assignment"
```

---

> Continues in [plan-phase6-toolpath-part2.md](plan-phase6-toolpath-part2.md) — StartPointSelector + tests.
