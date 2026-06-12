# Phase 3: Import Pipeline (Part 2/3) — ContourBuilder & DxfImportStage

> Continues from [plan-phase3-import-part1.md](plan-phase3-import-part1.md)

---

## Task 3: ContourBuilder — Gap Closing & Contour Assembly

**Files:**
- Modify: `src/import/ContourBuilder.h`
- Modify: `src/import/ContourBuilder.cpp`
- Create: `tests/test_contour_builder.cpp`

- [ ] **Step 1: Write tests for ContourBuilder**

Create `tests/test_contour_builder.cpp`:
```cpp
#include <gtest/gtest.h>
#include <import/ContourBuilder.h>
#include <core/contour.h>
#include <geometry/api/IDxfReader.h>

using namespace ltc;

TEST(ContourBuilder, SingleClosedLoop) {
    // 3 lines forming a triangle (endpoints match exactly)
    std::vector<DxfEntity> entities;
    DxfEntity e1; e1.type = DxfEntityType::Line; e1.points = {{0,0}, {10,0}};
    DxfEntity e2; e2.type = DxfEntityType::Line; e2.points = {{10,0}, {5,8}};
    DxfEntity e3; e3.type = DxfEntityType::Line; e3.points = {{5,8}, {0,0}};
    entities = {e1, e2, e3};

    ContourBuilder builder;
    auto result = builder.buildContours(entities);

    ASSERT_EQ(result.closedContours.size(), 1);
    EXPECT_TRUE(result.closedContours[0].isClosed);
    EXPECT_GE(result.closedContours[0].points.size(), 3);
    EXPECT_EQ(result.openChains, 0);
}

TEST(ContourBuilder, GapClosing) {
    // 2 lines with small gap (< tolerance)
    std::vector<DxfEntity> entities;
    DxfEntity e1; e1.type = DxfEntityType::Line; e1.points = {{0,0}, {10,0}};
    DxfEntity e2; e2.type = DxfEntityType::Line; e2.points = {{10.005,0}, {10,10}};
    DxfEntity e3; e3.type = DxfEntityType::Line; e3.points = {{10,10}, {0,0}};
    entities = {e1, e2, e3};

    ContourBuilder builder;
    builder.gapTolerance = 0.01;  // 10 micron
    auto result = builder.buildContours(entities);

    ASSERT_EQ(result.closedContours.size(), 1);
    EXPECT_EQ(result.closedGaps, 1);
}

TEST(ContourBuilder, DuplicateRemoval) {
    // Same line twice
    std::vector<DxfEntity> entities;
    DxfEntity e1; e1.type = DxfEntityType::Line; e1.points = {{0,0}, {10,0}};
    DxfEntity e2; e2.type = DxfEntityType::Line; e2.points = {{0,0}, {10,0}};
    DxfEntity e3; e3.type = DxfEntityType::Line; e3.points = {{10,0}, {0,10}};
    DxfEntity e4; e4.type = DxfEntityType::Line; e4.points = {{0,10}, {0,0}};
    entities = {e1, e2, e3, e4};

    ContourBuilder builder;
    auto result = builder.buildContours(entities);

    EXPECT_EQ(result.removedDuplicates, 1);
    ASSERT_EQ(result.closedContours.size(), 1);
}

TEST(ContourBuilder, OpenChain) {
    // Single line — cannot form closed loop
    std::vector<DxfEntity> entities;
    DxfEntity e1; e1.type = DxfEntityType::Line; e1.points = {{0,0}, {10,0}};
    entities = {e1};

    ContourBuilder builder;
    auto result = builder.buildContours(entities);

    EXPECT_EQ(result.closedContours.size(), 0);
    EXPECT_EQ(result.openContours.size(), 1);
    EXPECT_EQ(result.openChains, 1);
}

TEST(ContourBuilder, TwoSeparateContours) {
    // Two separate triangles
    std::vector<DxfEntity> entities;
    // Triangle 1
    DxfEntity a1; a1.type = DxfEntityType::Line; a1.points = {{0,0}, {5,0}};
    DxfEntity a2; a2.type = DxfEntityType::Line; a2.points = {{5,0}, {2.5,4}};
    DxfEntity a3; a3.type = DxfEntityType::Line; a3.points = {{2.5,4}, {0,0}};
    // Triangle 2
    DxfEntity b1; b1.type = DxfEntityType::Line; b1.points = {{20,20}, {25,20}};
    DxfEntity b2; b2.type = DxfEntityType::Line; b2.points = {{25,20}, {22.5,24}};
    DxfEntity b3; b3.type = DxfEntityType::Line; b3.points = {{22.5,24}, {20,20}};
    entities = {a1, a2, a3, b1, b2, b3};

    ContourBuilder builder;
    auto result = builder.buildContours(entities);

    EXPECT_EQ(result.closedContours.size(), 2);
}
```

- [ ] **Step 2: Implement ContourBuilder.h**

```cpp
#pragma once

#include <core/contour.h>
#include <core/math_types.h>
#include <geometry/api/IDxfReader.h>
#include <vector>

namespace ltc {

struct ContourBuildResult {
    std::vector<Contour2D>  closedContours;
    std::vector<Contour2D>  openContours;
    int                     closedGaps = 0;
    int                     removedDuplicates = 0;
    int                     openChains = 0;
};

class ContourBuilder {
public:
    double gapTolerance = 0.01;     // mm
    double dupTolerance = 0.001;    // mm

    ContourBuildResult buildContours(const std::vector<DxfEntity>& entities);

private:
    struct Segment {
        Vec2 start;
        Vec2 end;
        std::vector<Vec2> interior;  // points between start and end
    };

    std::vector<Segment> extractSegments(const std::vector<DxfEntity>& entities);
    int removeDuplicates(std::vector<Segment>& segments);
    bool pointsClose(const Vec2& a, const Vec2& b, double tol) const;
};

} // namespace ltc
```

- [ ] **Step 3: Implement ContourBuilder.cpp**

```cpp
#include "ContourBuilder.h"
#include <algorithm>
#include <set>

namespace ltc {

bool ContourBuilder::pointsClose(const Vec2& a, const Vec2& b, double tol) const {
    return (a - b).length() < tol;
}

std::vector<ContourBuilder::Segment> ContourBuilder::extractSegments(
    const std::vector<DxfEntity>& entities) {
    std::vector<Segment> segs;
    for (const auto& e : entities) {
        if (e.points.size() < 2) continue;
        Segment s;
        s.start = e.points.front();
        s.end = e.points.back();
        for (size_t i = 1; i + 1 < e.points.size(); i++) {
            s.interior.push_back(e.points[i]);
        }
        segs.push_back(s);
    }
    return segs;
}

int ContourBuilder::removeDuplicates(std::vector<Segment>& segments) {
    int removed = 0;
    for (size_t i = 0; i < segments.size(); i++) {
        for (size_t j = i + 1; j < segments.size();) {
            bool dup = (pointsClose(segments[i].start, segments[j].start, dupTolerance) &&
                        pointsClose(segments[i].end, segments[j].end, dupTolerance)) ||
                       (pointsClose(segments[i].start, segments[j].end, dupTolerance) &&
                        pointsClose(segments[i].end, segments[j].start, dupTolerance));
            if (dup) {
                segments.erase(segments.begin() + j);
                removed++;
            } else {
                j++;
            }
        }
    }
    return removed;
}

ContourBuildResult ContourBuilder::buildContours(const std::vector<DxfEntity>& entities) {
    ContourBuildResult result;

    auto segments = extractSegments(entities);
    result.removedDuplicates = removeDuplicates(segments);

    // Greedy chain building
    std::vector<bool> used(segments.size(), false);

    while (true) {
        // Find first unused segment
        int startIdx = -1;
        for (size_t i = 0; i < segments.size(); i++) {
            if (!used[i]) { startIdx = static_cast<int>(i); break; }
        }
        if (startIdx < 0) break;

        // Build chain from this segment
        std::vector<Vec2> chain;
        chain.push_back(segments[startIdx].start);
        for (const auto& p : segments[startIdx].interior) chain.push_back(p);
        chain.push_back(segments[startIdx].end);
        used[startIdx] = true;

        // Extend chain
        bool extended = true;
        while (extended) {
            extended = false;
            Vec2 chainEnd = chain.back();

            for (size_t i = 0; i < segments.size(); i++) {
                if (used[i]) continue;

                if (pointsClose(chainEnd, segments[i].start, gapTolerance)) {
                    if (!pointsClose(chainEnd, segments[i].start, dupTolerance))
                        result.closedGaps++;
                    for (const auto& p : segments[i].interior) chain.push_back(p);
                    chain.push_back(segments[i].end);
                    used[i] = true;
                    extended = true;
                    break;
                }
                if (pointsClose(chainEnd, segments[i].end, gapTolerance)) {
                    if (!pointsClose(chainEnd, segments[i].end, dupTolerance))
                        result.closedGaps++;
                    for (auto it = segments[i].interior.rbegin();
                         it != segments[i].interior.rend(); ++it)
                        chain.push_back(*it);
                    chain.push_back(segments[i].start);
                    used[i] = true;
                    extended = true;
                    break;
                }
            }
        }

        // Check if closed
        Contour2D contour;
        contour.points = chain;
        if (chain.size() >= 3 && pointsClose(chain.front(), chain.back(), gapTolerance)) {
            contour.isClosed = true;
            contour.direction = ContourDirection::Unknown;
            result.closedContours.push_back(contour);
        } else {
            contour.isClosed = false;
            contour.direction = ContourDirection::Unknown;
            result.openContours.push_back(contour);
            result.openChains++;
        }
    }

    return result;
}

} // namespace ltc
```

- [ ] **Step 4: Update tests/CMakeLists.txt**

Add import tests:
```cmake
add_executable(import_tests
    test_contour_builder.cpp
)
target_link_libraries(import_tests PRIVATE
    import
    geometry_api
    core
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(import_tests)
```

- [ ] **Step 5: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R ContourBuilder
```

Expected: All ContourBuilder tests PASS.

- [ ] **Step 6: Commit**

```powershell
git add src/import/ContourBuilder.h src/import/ContourBuilder.cpp
git add tests/test_contour_builder.cpp tests/CMakeLists.txt
git commit -m "feat(import): implement ContourBuilder with gap closing and dedup"
```

---

> Continues in [plan-phase3-import-part3.md](plan-phase3-import-part3.md) — DxfImportStage + integration.
