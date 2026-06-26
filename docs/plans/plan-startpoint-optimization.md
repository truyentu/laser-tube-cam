# Start Point Selection Optimization — Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Improve StartPointSelector with hard corner constraint and thermal-aware scoring criterion.

**Architecture:** Add hard constraint (reject candidates < 2mm from corners) + new thermal scoring criterion (bonus for distance from previous feature end). OrderingStage saves previous feature end UV after sorting; ToolpathStage passes it to selector on subsequent Generate runs.

**Tech Stack:** C++17, Qt6, Google Test

## Global Constraints

- Namespace: `ltc::`
- Float comparison: use `core/tolerances.h` constants
- No exceptions — use optional/Result
- Commit: `type(scope): description`
- Tests: Google Test, run via `ctest -C Debug`
- Build: `cmake --build build` from project root

---

### Task 1: Add `prevFeatureEndUV` to CutFeature

**Files:**
- Modify: `src/core/cut_feature.h:11-45`
- Test: `tests/test_ordering.cpp` (existing — verify no regression)

**Interfaces:**
- Produces: `CutFeature::prevFeatureEndUV` (Vec2), `CutFeature::hasPrevFeatureEnd` (bool) — used by Task 3

- [ ] **Step 1: Add fields to CutFeature struct**

In `src/core/cut_feature.h`, add after `ContourDirection direction = ContourDirection::Unknown;`:

```cpp
    // Thermal: end position of previous feature in cutting sequence (set by OrderingStage)
    Vec2            prevFeatureEndUV = {0.0, 0.0};
    bool            hasPrevFeatureEnd = false;
```

- [ ] **Step 2: Build and run existing tests**

Run: `cmake --build build && cd build && ctest --output-on-failure -C Debug -R ordering_tests`
Expected: PASS (no regression — new fields are default-initialized)

- [ ] **Step 3: Commit**

```bash
git add src/core/cut_feature.h
git commit -m "feat(core): add prevFeatureEndUV to CutFeature for thermal-aware start point"
```

---

### Task 2: OrderingStage sets `prevFeatureEndUV` after sorting

**Files:**
- Modify: `src/ordering/OrderingStage.cpp`
- Test: `tests/test_ordering.cpp`

**Interfaces:**
- Consumes: `CutFeature::prevFeatureEndUV`, `CutFeature::hasPrevFeatureEnd` from Task 1
- Produces: Features in `FeatureList` have `prevFeatureEndUV` populated after `execute()` — used by Task 3

- [ ] **Step 1: Write failing test**

Add to `tests/test_ordering.cpp`:

```cpp
TEST(OrderingTest, SetsPrevFeatureEndUV) {
    // Create 3 features at known positions
    FeatureList features;
    CutFeature f1; f1.id = 1; f1.axialPosition = 100; f1.angularPosition = 0;
    f1.boundary2D.points = {{90,0},{110,0},{110,10},{90,10}};
    f1.boundary2D.isClosed = true; f1.isClosed = true;
    f1.type = FeatureType::CircularHole;
    
    CutFeature f2; f2.id = 2; f2.axialPosition = 200; f2.angularPosition = 45;
    f2.boundary2D.points = {{190,7},{210,7},{210,17},{190,17}};
    f2.boundary2D.isClosed = true; f2.isClosed = true;
    f2.type = FeatureType::CircularHole;
    
    CutFeature f3; f3.id = 3; f3.axialPosition = 300; f3.angularPosition = 90;
    f3.boundary2D.points = {{290,14},{310,14},{310,24},{290,24}};
    f3.boundary2D.isClosed = true; f3.isClosed = true;
    f3.type = FeatureType::CircularHole;
    
    features.features = {f1, f2, f3};

    // Create matching toolpaths
    ToolpathSet paths;
    for (const auto& f : features.features) {
        Toolpath tp;
        tp.featureId = f.id;
        CLPoint cl; cl.x = f.axialPosition; cl.a = f.angularPosition;
        cl.pointType = CLPoint::Cut; cl.feedrate = 3000; cl.power = 1000;
        tp.points = {cl, cl, cl};  // dummy points
        paths.paths.push_back(tp);
    }

    ProcessParams params;
    MachineConfig machine;
    double perimeter = 251.327;  // R=40

    OrderingStage stage;
    auto result = stage.execute(paths, features, params, machine, perimeter);
    ASSERT_TRUE(result.success);

    // After ordering, features should have prevFeatureEndUV set
    // First feature in sequence should NOT have prev (or hasPrevFeatureEnd=false)
    // Subsequent features should have prev = end of previous feature's toolpath
    bool foundFirst = false;
    for (const auto& path : result.orderedPaths.paths) {
        const CutFeature* f = features.findById(path.featureId);
        if (!foundFirst) {
            EXPECT_FALSE(f->hasPrevFeatureEnd);
            foundFirst = true;
        } else {
            EXPECT_TRUE(f->hasPrevFeatureEnd);
        }
    }
}
```

- [ ] **Step 2: Run test to verify it fails**

Run: `cmake --build build && cd build && ctest --output-on-failure -C Debug -R ordering_tests`
Expected: FAIL — `hasPrevFeatureEnd` is always false

- [ ] **Step 3: Implement — set prevFeatureEndUV in OrderingStage::execute**

In `src/ordering/OrderingStage.cpp`, find where `orderedPaths` is assembled at the end of `execute()`. After ordering is done and paths are in final sequence, add:

```cpp
    // Set prevFeatureEndUV for thermal-aware start point selection
    // (used on next Generate run by ToolpathStage)
    double perim = tubePerimeter;
    for (size_t i = 0; i < result.orderedPaths.paths.size(); i++) {
        CutFeature* feat = const_cast<CutFeature*>(
            features.findById(result.orderedPaths.paths[i].featureId));
        if (!feat) continue;

        if (i == 0) {
            feat->hasPrevFeatureEnd = false;
        } else {
            const auto& prevPath = result.orderedPaths.paths[i - 1];
            if (!prevPath.points.empty()) {
                const auto& lastPt = prevPath.points.back();
                feat->prevFeatureEndUV = {lastPt.x, lastPt.a / 360.0 * perim};
                feat->hasPrevFeatureEnd = true;
            }
        }
    }
```

Note: `execute` takes `const FeatureList&` — need to change signature to non-const, or store in a separate output. The simplest approach: OrderingStage already receives non-const features in the pipeline (PipelineRunner passes `doc.features`). Change the `execute` parameter from `const FeatureList&` to `FeatureList&`.

Update `OrderingStage.h`:
```cpp
    OrderingOutput execute(const ToolpathSet& compensatedPaths,
                           FeatureList& features,  // non-const now
                           const ProcessParams& params,
                           const MachineConfig& machine,
                           double tubePerimeter);
```

- [ ] **Step 4: Run test to verify it passes**

Run: `cmake --build build && cd build && ctest --output-on-failure -C Debug -R ordering_tests`
Expected: PASS

- [ ] **Step 5: Commit**

```bash
git add src/ordering/OrderingStage.h src/ordering/OrderingStage.cpp tests/test_ordering.cpp
git commit -m "feat(ordering): set prevFeatureEndUV after sorting for thermal start point"
```

---

### Task 3: StartPointSelector — hard constraint + thermal criterion

**Files:**
- Modify: `src/toolpath/StartPointSelector.h`
- Modify: `src/toolpath/StartPointSelector.cpp`
- Create: `tests/test_startpoint.cpp`

**Interfaces:**
- Consumes: `CutFeature::prevFeatureEndUV`, `CutFeature::hasPrevFeatureEnd` (from Task 1/2)
- Produces: `StartPointSelector::selectStartPoint(contour, profile, previousEndPoint, thermalMinDist)` — used by Task 4

- [ ] **Step 1: Write failing tests**

Create `tests/test_startpoint.cpp`:

```cpp
#include <gtest/gtest.h>
#include <toolpath/StartPointSelector.h>
#include <cmath>

using namespace ltc;

namespace {

Contour2D makeSquare(double cx, double cy, double size) {
    double h = size / 2.0;
    Contour2D c;
    c.isClosed = true;
    // 40 points: 10 per side, corners at indices 0, 10, 20, 30
    for (int i = 0; i < 10; i++) c.points.push_back({cx - h + size * i / 10.0, cy - h});
    for (int i = 0; i < 10; i++) c.points.push_back({cx + h, cy - h + size * i / 10.0});
    for (int i = 0; i < 10; i++) c.points.push_back({cx + h - size * i / 10.0, cy + h});
    for (int i = 0; i < 10; i++) c.points.push_back({cx - h, cy + h - size * i / 10.0});
    return c;
}

TubeProfile makeRoundProfile() {
    TubeProfile p;
    p.type = ProfileType::Round;
    p.outerRadius = 40.0;
    p.length = 500.0;
    return p;
}

} // namespace

TEST(StartPointSelectorTest, HardConstraintAvoidsCorners) {
    // Square contour: corners at indices 0, 10, 20, 30
    Contour2D square = makeSquare(100.0, 50.0, 20.0);
    TubeProfile profile = makeRoundProfile();

    StartPointSelector selector;
    int idx = selector.selectStartPoint(square, profile);

    // Should NOT be at or adjacent to corners (0, 10, 20, 30 ± 1)
    std::vector<int> cornerZones = {0, 1, 9, 10, 11, 19, 20, 21, 29, 30, 31, 39};
    bool atCorner = std::find(cornerZones.begin(), cornerZones.end(), idx) != cornerZones.end();
    EXPECT_FALSE(atCorner) << "Start point index " << idx << " is too close to a corner";
}

TEST(StartPointSelectorTest, ThermalBonusFavorsDistantPoint) {
    // Contour with uniform geometry (circle-like) — all points equally good geometrically
    Contour2D circle;
    circle.isClosed = true;
    int n = 36;
    double R = 10.0;
    double cx = 200.0, cy = 50.0;
    for (int i = 0; i < n; i++) {
        double a = 2.0 * M_PI * i / n;
        circle.points.push_back({cx + R * std::cos(a), cy + R * std::sin(a)});
    }
    TubeProfile profile = makeRoundProfile();

    // Previous feature ended far to the left (x=50, y=50)
    Vec2 prevEnd{50.0, 50.0};

    StartPointSelector selector;
    int idxWithThermal = selector.selectStartPoint(circle, profile, &prevEnd, 8.0);

    // The selected point should be far from prevEnd (rightmost side of circle, near x=210)
    double selectedX = circle.points[idxWithThermal].x;
    EXPECT_GT(selectedX, cx) << "Thermal criterion should favor points far from prevEnd";
}

TEST(StartPointSelectorTest, NoPrevEndFallsBackToGeometric) {
    Contour2D square = makeSquare(100.0, 50.0, 20.0);
    TubeProfile profile = makeRoundProfile();

    StartPointSelector selector;
    int idx1 = selector.selectStartPoint(square, profile);
    int idx2 = selector.selectStartPoint(square, profile, nullptr, 8.0);

    // With no previousEnd, result should be same as geometric-only
    EXPECT_EQ(idx1, idx2);
}
```

- [ ] **Step 2: Register test in CMakeLists**

Find the test CMakeLists (likely `tests/CMakeLists.txt`) and add:

```cmake
add_executable(startpoint_tests test_startpoint.cpp)
target_link_libraries(startpoint_tests PRIVATE toolpath core GTest::gtest_main)
add_test(NAME startpoint_tests COMMAND startpoint_tests)
```

- [ ] **Step 3: Run tests to verify they fail**

Run: `cmake --build build && cd build && ctest --output-on-failure -C Debug -R startpoint_tests`
Expected: FAIL — new overload doesn't exist yet

- [ ] **Step 4: Update StartPointSelector header**

Replace `src/toolpath/StartPointSelector.h`:

```cpp
#pragma once

#include <core/contour.h>
#include <core/tube_profile.h>
#include <core/math_types.h>

namespace ltc {

class StartPointSelector {
public:
    // Geometric-only selection (Pass 1 — no thermal info)
    int selectStartPoint(const Contour2D& contour, const TubeProfile& profile);

    // Thermal-aware selection (uses previous feature end position)
    int selectStartPoint(const Contour2D& contour, const TubeProfile& profile,
                         const Vec2* previousEndPoint, double thermalMinDist);

private:
    double localCurvature(const Contour2D& contour, int idx) const;
    bool isOnFlatFace(double arcY, const TubeProfile& profile) const;
    double arcDistance(const Contour2D& contour, int a, int b) const;
    bool isNearCorner(const Contour2D& contour, int idx, double minDist) const;

    static constexpr double MIN_CORNER_DIST = 2.0;       // mm arc-length
    static constexpr double CORNER_CURV_THRESHOLD = 0.5;  // 1/mm
};

} // namespace ltc
```

- [ ] **Step 5: Implement StartPointSelector**

Replace `src/toolpath/StartPointSelector.cpp`:

```cpp
#include "StartPointSelector.h"
#include <cmath>
#include <algorithm>
#include <vector>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

int StartPointSelector::selectStartPoint(const Contour2D& contour,
                                          const TubeProfile& profile) {
    return selectStartPoint(contour, profile, nullptr, 8.0);
}

int StartPointSelector::selectStartPoint(const Contour2D& contour,
                                          const TubeProfile& profile,
                                          const Vec2* previousEndPoint,
                                          double thermalMinDist) {
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return 0;

    struct Candidate {
        int index;
        double score;
        bool eligible;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(n);

    double perimeter = profile.perimeter();

    for (int i = 0; i < n; i++) {
        double score = 0.0;
        bool eligible = true;

        // Hard constraint: reject if too close to corner
        if (isNearCorner(contour, i, MIN_CORNER_DIST)) {
            eligible = false;
        }

        // Criterion 1: Low curvature (straight segment) — max 40 points
        double curv = localCurvature(contour, i);
        score += (1.0 / (1.0 + curv * 100.0)) * 40.0;

        // Criterion 2: Away from seam (y=0 or y=perimeter) — max 15 points
        double seamDist = std::min(
            std::abs(contour.points[i].y),
            std::abs(contour.points[i].y - perimeter)
        );
        score += std::min(seamDist / 10.0, 1.0) * 15.0;

        // Criterion 3: On flat face for rect tube — max 15 points
        if (profile.isRectangular() && isOnFlatFace(contour.points[i].y, profile)) {
            score += 15.0;
        }

        // Criterion 4: Long adjacent segments — max 30 points
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;
        double segLen = (contour.points[next] - contour.points[prev]).length();
        score += std::min(segLen / 5.0, 1.0) * 30.0;

        // Criterion 5: Thermal — distance from previous feature end — max 25 points
        if (previousEndPoint) {
            double dx = contour.points[i].x - previousEndPoint->x;
            double dy = contour.points[i].y - previousEndPoint->y;
            double dist = std::sqrt(dx * dx + dy * dy);
            score += std::min(dist / thermalMinDist, 1.0) * 25.0;
        } else {
            score += 25.0;  // no previous → full bonus
        }

        candidates.push_back({i, score, eligible});
    }

    // First try: pick best among eligible candidates
    int bestIdx = -1;
    double bestScore = -1.0;
    for (const auto& c : candidates) {
        if (c.eligible && c.score > bestScore) {
            bestScore = c.score;
            bestIdx = c.index;
        }
    }

    // Fallback: if all rejected (tiny contour), pick best score regardless
    if (bestIdx < 0) {
        for (const auto& c : candidates) {
            if (c.score > bestScore) {
                bestScore = c.score;
                bestIdx = c.index;
            }
        }
    }

    return (bestIdx >= 0) ? bestIdx : 0;
}

double StartPointSelector::localCurvature(const Contour2D& contour, int idx) const {
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return 0.0;

    int prev = (idx - 1 + n) % n;
    int next = (idx + 1) % n;

    Vec2 d1 = (contour.points[idx] - contour.points[prev]).normalized();
    Vec2 d2 = (contour.points[next] - contour.points[idx]).normalized();

    double cross = d1.x * d2.y - d1.y * d2.x;
    double segLen = (contour.points[next] - contour.points[prev]).length();

    return (segLen > 1e-10) ? std::abs(cross) / segLen : 0.0;
}

bool StartPointSelector::isOnFlatFace(double arcY, const TubeProfile& profile) const {
    if (!profile.isRectangular()) return true;

    double W = profile.width;
    double H = profile.height;
    double r = profile.cornerRadius;
    double perim = profile.perimeter();

    double y = std::fmod(arcY, perim);
    if (y < 0) y += perim;

    double flatW = (r > 0) ? (W - 2*r) : W;
    double flatH = (r > 0) ? (H - 2*r) : H;
    double cornerArc = (r > 0) ? (M_PI * r / 2.0) : 0.0;

    double pos = 0;
    if (y < flatW) return true;
    pos += flatW;
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    if (y < pos + flatH) return true;
    pos += flatH;
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    if (y < pos + flatW) return true;
    pos += flatW;
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    if (y < pos + flatH) return true;

    return false;
}

double StartPointSelector::arcDistance(const Contour2D& contour, int a, int b) const {
    // Arc-length distance along contour between indices a and b
    int n = static_cast<int>(contour.points.size());
    if (n < 2) return 0.0;

    double dist = 0.0;
    int lo = std::min(a, b);
    int hi = std::max(a, b);
    for (int i = lo; i < hi; i++) {
        dist += (contour.points[i+1] - contour.points[i]).length();
    }
    // Also consider wrapping (shorter path)
    if (contour.isClosed) {
        double totalLen = 0.0;
        for (int i = 0; i < n - 1; i++)
            totalLen += (contour.points[i+1] - contour.points[i]).length();
        totalLen += (contour.points[0] - contour.points[n-1]).length();
        double wrapDist = totalLen - dist;
        dist = std::min(dist, wrapDist);
    }
    return dist;
}

bool StartPointSelector::isNearCorner(const Contour2D& contour, int idx, double minDist) const {
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return false;

    // Check nearby points for high curvature (corners)
    // Search within a window that covers minDist arc-length
    for (int offset = -5; offset <= 5; offset++) {
        if (offset == 0) continue;
        int j = (idx + offset + n) % n;
        double curv = localCurvature(contour, j);
        if (curv > CORNER_CURV_THRESHOLD) {
            double dist = arcDistance(contour, idx, j);
            if (dist < minDist) return true;
        }
    }
    return false;
}

} // namespace ltc
```

- [ ] **Step 6: Run tests**

Run: `cmake --build build && cd build && ctest --output-on-failure -C Debug -R startpoint_tests`
Expected: PASS (all 3 tests)

- [ ] **Step 7: Run full test suite to check no regression**

Run: `cd build && ctest --output-on-failure -C Debug`
Expected: 96/97 pass (recognition_tests pre-existing failure)

- [ ] **Step 8: Commit**

```bash
git add src/toolpath/StartPointSelector.h src/toolpath/StartPointSelector.cpp tests/test_startpoint.cpp tests/CMakeLists.txt
git commit -m "feat(toolpath): hard corner constraint + thermal criterion in StartPointSelector"
```

---

### Task 4: Wire thermal info — ToolpathStage passes prevEnd to selector

**Files:**
- Modify: `src/toolpath/ToolpathStage.cpp:62-64`
- Test: existing pipeline_tests (no regression)

**Interfaces:**
- Consumes: `CutFeature::prevFeatureEndUV`, `CutFeature::hasPrevFeatureEnd` (Task 1/2), `StartPointSelector::selectStartPoint` with thermal overload (Task 3)
- Produces: toolpaths with optimized start points on 2nd+ Generate

- [ ] **Step 1: Update ToolpathStage::generateToolpath to pass thermal info**

In `src/toolpath/ToolpathStage.cpp`, change the start point selection block:

```cpp
    // Select start point and rotate
    if (contour.isClosed && contour.points.size() >= 3) {
        const Vec2* prevEnd = feature.hasPrevFeatureEnd ? &feature.prevFeatureEndUV : nullptr;
        int startIdx = startSelector.selectStartPoint(contour, profile, prevEnd, 8.0);
        if (startIdx > 0) {
            std::rotate(contour.points.begin(),
                        contour.points.begin() + startIdx,
                        contour.points.end());
        }
    }
```

- [ ] **Step 2: Build and run tests**

Run: `cmake --build build && cd build && ctest --output-on-failure -C Debug -R "pipeline_tests|compensation_tests"`
Expected: PASS

- [ ] **Step 3: Commit**

```bash
git add src/toolpath/ToolpathStage.cpp
git commit -m "feat(toolpath): wire prevFeatureEndUV to StartPointSelector for thermal awareness"
```
