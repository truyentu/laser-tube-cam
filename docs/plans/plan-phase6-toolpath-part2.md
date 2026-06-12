# Phase 6: Toolpath Generation (Part 2/2) — StartPointSelector & Tests

> Continues from [plan-phase6-toolpath-part1.md](plan-phase6-toolpath-part1.md)

---

## Task 2: StartPointSelector (Full Implementation)

**Files:**
- Modify: `src/toolpath/StartPointSelector.h`
- Modify: `src/toolpath/StartPointSelector.cpp`
- Create: `tests/test_toolpath.cpp`

- [ ] **Step 1: Write tests**

Create `tests/test_toolpath.cpp`:
```cpp
#include <gtest/gtest.h>
#include <toolpath/ToolpathStage.h>
#include <toolpath/StartPointSelector.h>
#include <toolpath/DirectionAssigner.h>
#include <core/cut_feature.h>
#include <cmath>

using namespace ltc;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// --- DirectionAssigner ---

TEST(DirectionAssigner, InnerFeatureGetsCW) {
    DirectionAssigner da;
    CutFeature f;
    f.parentId = 5;  // inner
    EXPECT_EQ(da.desiredDirection(f), ContourDirection::CW);
}

TEST(DirectionAssigner, DetectsCW) {
    DirectionAssigner da;
    Contour2D c;
    c.points = {{0,0}, {0,10}, {10,10}, {10,0}};  // CW (positive area)
    EXPECT_EQ(da.detectDirection(c), ContourDirection::CW);
}

TEST(DirectionAssigner, ReverseIfNeeded) {
    DirectionAssigner da;
    Contour2D c;
    c.points = {{0,0}, {10,0}, {10,10}, {0,10}};  // CCW
    da.ensureDirection(c, ContourDirection::CW);
    EXPECT_EQ(da.detectDirection(c), ContourDirection::CW);
}

// --- StartPointSelector ---

TEST(StartPointSelector, PrefersLowCurvature) {
    StartPointSelector sel;
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.length = 1000.0;

    // Contour with obvious straight segment and sharp corner
    Contour2D c;
    // Sharp corner at index 0, straight run from index 2-5
    c.points = {{0,0}, {1,5}, {5,5}, {10,5}, {15,5}, {20,5}, {20,0}};
    c.isClosed = true;

    int idx = sel.selectStartPoint(c, tube);
    // Should pick somewhere in the straight segment (indices 2-5)
    EXPECT_GE(idx, 2);
    EXPECT_LE(idx, 5);
}

// --- ToolpathStage ---

TEST(ToolpathStage, GeneratesPathFromFeature) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    f.type = FeatureType::CircularHole;
    f.isThrough = true;
    f.isClosed = true;
    f.parentId = -1;
    // Circle in 2D unwrapped space
    int N = 36;
    double cx = 100.0, cy = 50.0, r = 5.0;
    for (int i = 0; i < N; i++) {
        double a = 2.0 * M_PI * i / N;
        f.boundary2D.points.push_back({cx + r * std::cos(a), cy + r * std::sin(a)});
    }
    f.boundary2D.isClosed = true;
    features.features.push_back(f);

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;
    profile.length = 1000.0;

    ProcessParams params;
    params.cutting.feedrate = 3000.0;
    params.cutting.power = 1000.0;

    ToolpathStage stage;
    auto result = stage.execute(features, profile, params);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.toolpaths.paths.size(), 1);
    EXPECT_EQ(result.toolpaths.paths[0].featureId, 1);
    EXPECT_GT(result.toolpaths.paths[0].points.size(), N);  // closed = N+1
    EXPECT_GT(result.toolpaths.paths[0].totalLength, 0);
}

TEST(ToolpathStage, EngraveUsesEngravePower) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    f.type = FeatureType::Engrave;
    f.isThrough = false;
    f.isClosed = false;
    f.boundary2D.points = {{10, 20}, {50, 20}};
    f.boundary2D.isClosed = false;
    features.features.push_back(f);

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;
    profile.length = 1000.0;

    ProcessParams params;
    params.cutting.power = 1000.0;
    params.engrave.power = 300.0;
    params.engrave.feedrate = 5000.0;

    ToolpathStage stage;
    auto result = stage.execute(features, profile, params);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.toolpaths.paths.size(), 1);
    EXPECT_DOUBLE_EQ(result.toolpaths.paths[0].points[0].power, 300.0);
    EXPECT_EQ(result.toolpaths.paths[0].points[0].pointType, CLPoint::Engrave);
}

TEST(ToolpathStage, EmptyFeaturesReturnsError) {
    FeatureList features;
    TubeProfile profile;
    ProcessParams params;

    ToolpathStage stage;
    auto result = stage.execute(features, profile, params);

    EXPECT_FALSE(result.success);
}
```

- [ ] **Step 2: Implement full StartPointSelector.h**

```cpp
#pragma once

#include <core/contour.h>
#include <core/tube_profile.h>

namespace ltc {

class StartPointSelector {
public:
    // Select optimal start point index
    int selectStartPoint(const Contour2D& contour, const TubeProfile& profile);

private:
    double localCurvature(const Contour2D& contour, int idx) const;
    bool isOnFlatFace(double arcY, const TubeProfile& profile) const;
};

} // namespace ltc
```

- [ ] **Step 3: Implement full StartPointSelector.cpp**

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
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return 0;

    struct Candidate {
        int index;
        double score;
    };
    std::vector<Candidate> candidates;
    candidates.reserve(n);

    double perimeter = profile.perimeter();

    for (int i = 0; i < n; i++) {
        double score = 0.0;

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

        // Criterion 4: Away from contour bbox edges — max 30 points
        // (prefer center of longest segment)
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;
        double segLen = (contour.points[next] - contour.points[prev]).length();
        score += std::min(segLen / 5.0, 1.0) * 30.0;

        candidates.push_back({i, score});
    }

    auto best = std::max_element(candidates.begin(), candidates.end(),
        [](const Candidate& a, const Candidate& b) { return a.score < b.score; });

    return best->index;
}

double StartPointSelector::localCurvature(const Contour2D& contour, int idx) const {
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return 0.0;

    int prev = (idx - 1 + n) % n;
    int next = (idx + 1) % n;

    Vec2 d1 = (contour.points[idx] - contour.points[prev]).normalized();
    Vec2 d2 = (contour.points[next] - contour.points[idx]).normalized();

    // Cross product magnitude = sin(angle between directions)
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

    // Normalize to [0, perimeter)
    double y = std::fmod(arcY, perim);
    if (y < 0) y += perim;

    // Check if in corner arc regions
    double flatW = (r > 0) ? (W - 2*r) : W;
    double flatH = (r > 0) ? (H - 2*r) : H;
    double cornerArc = (r > 0) ? (M_PI * r / 2.0) : 0.0;

    // Flat segments: [0,flatW], [flatW+corner, flatW+corner+flatH], etc.
    double pos = 0;
    // bottom flat
    if (y < flatW) return true;
    pos += flatW;
    // corner 0
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    // right flat
    if (y < pos + flatH) return true;
    pos += flatH;
    // corner 1
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    // top flat
    if (y < pos + flatW) return true;
    pos += flatW;
    // corner 2
    if (y < pos + cornerArc) return false;
    pos += cornerArc;
    // left flat
    if (y < pos + flatH) return true;

    return false;  // corner 3
}

} // namespace ltc
```

- [ ] **Step 4: Update tests/CMakeLists.txt**

```cmake
add_executable(toolpath_tests
    test_toolpath.cpp
)
target_link_libraries(toolpath_tests PRIVATE
    toolpath
    core
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(toolpath_tests)
```

- [ ] **Step 5: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R toolpath_tests
```

Expected: All toolpath tests PASS.

- [ ] **Step 6: Commit**

```powershell
git add src/toolpath/StartPointSelector.h src/toolpath/StartPointSelector.cpp
git add tests/test_toolpath.cpp tests/CMakeLists.txt
git commit -m "feat(toolpath): implement StartPointSelector with scoring algorithm"
```

---

## Phase 6 Completion Checklist

```
[ ] ToolpathStage — generates CLPoints from boundary2D
[ ] DirectionAssigner — CW for inner, CCW for outer, reverses if needed
[ ] StartPointSelector — scoring (curvature, seam distance, flat face)
[ ] Contour → CLPoint conversion (arc length → degrees)
[ ] Total length and estimated time computed
[ ] Engrave uses separate params (power, feedrate)
[ ] Closed contours get closing point appended
[ ] All tests pass
[ ] No geometry/api dependency (pure 2D math on core types)
```

**Next phase:** [plan-phase7-compensation-part1.md](plan-phase7-compensation-part1.md) — Kerf + lead-in/out + ordering.
