# Phase 2: Geometry Engine (Part 4/6) — OcctCurveOperations

> Continues from [plan-phase2-geometry-part3.md](plan-phase2-geometry-part3.md)

---

## Task 7: OcctCurveOperations

**Files:**
- Create: `src/geometry/occt/OcctCurveOperations.h`
- Modify: `src/geometry/occt/OcctCurveOperations.cpp`
- Create: `tests/test_curve_operations.cpp`

- [ ] **Step 1: Write tests for CurveOperations**

Create `tests/test_curve_operations.cpp`:
```cpp
#include <gtest/gtest.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ICurveOperations.h>
#include <core/contour.h>
#include <cmath>

using namespace ltc;

class CurveOpsTest : public ::testing::Test {
protected:
    std::unique_ptr<ICurveOperations> ops;
    void SetUp() override {
        ops = GeometryFactory::createCurveOperations();
    }
};

TEST_F(CurveOpsTest, DetectDirectionCW) {
    // CW square in Y-up (positive signed area per spec convention)
    Contour2D c;
    c.points = {{0,0}, {0,10}, {10,10}, {10,0}};
    c.isClosed = true;

    auto dir = ops->detectDirection(c);
    EXPECT_EQ(dir, ContourDirection::CW);
}

TEST_F(CurveOpsTest, DetectDirectionCCW) {
    // CCW square
    Contour2D c;
    c.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    c.isClosed = true;

    auto dir = ops->detectDirection(c);
    EXPECT_EQ(dir, ContourDirection::CCW);
}

TEST_F(CurveOpsTest, ReverseContour) {
    Contour2D c;
    c.points = {{1,2}, {3,4}, {5,6}};
    c.isClosed = false;
    c.direction = ContourDirection::CW;

    auto reversed = ops->reverse(c);
    ASSERT_EQ(reversed.points.size(), 3);
    EXPECT_DOUBLE_EQ(reversed.points[0].x, 5.0);
    EXPECT_DOUBLE_EQ(reversed.points[2].x, 1.0);
    EXPECT_EQ(reversed.direction, ContourDirection::CCW);
}

TEST_F(CurveOpsTest, IsInsideTrue) {
    // Square contour
    Contour2D square;
    square.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    square.isClosed = true;

    EXPECT_TRUE(ops->isInside({5, 5}, square));
}

TEST_F(CurveOpsTest, IsInsideFalse) {
    Contour2D square;
    square.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    square.isClosed = true;

    EXPECT_FALSE(ops->isInside({15, 5}, square));
}

TEST_F(CurveOpsTest, OffsetExpandsCCW) {
    // CCW square 10x10 — offset right should expand
    Contour2D c;
    c.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    c.isClosed = true;
    c.direction = ContourDirection::CCW;

    auto result = ops->offset(c, 1.0, OffsetSide::Right);
    // Expanded contour should have larger area
    double origArea = std::abs(c.signedArea());
    double newArea = std::abs(result.signedArea());
    EXPECT_GT(newArea, origArea);
}

TEST_F(CurveOpsTest, DetectNesting) {
    // Outer square and inner square
    Contour2D outer;
    outer.points = {{0,0}, {20,0}, {20,20}, {0,20}};
    outer.isClosed = true;

    Contour2D inner;
    inner.points = {{5,5}, {15,5}, {15,15}, {5,15}};
    inner.isClosed = true;

    auto nesting = ops->detectNesting({outer, inner});
    // inner (idx=1) is inside outer (idx=0)
    ASSERT_EQ(nesting.size(), 1);
    EXPECT_EQ(nesting[0].first, 0);   // outer index
    EXPECT_EQ(nesting[0].second, 1);  // inner index
}
```

- [ ] **Step 2: Implement OcctCurveOperations.h**

```cpp
#pragma once

#include <geometry/api/ICurveOperations.h>

namespace ltc {

class OcctCurveOperations : public ICurveOperations {
public:
    Contour2D offset(const Contour2D& contour, double distance,
                     OffsetSide side) override;

    std::vector<Vec2> generateArcLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double radius, double sweepAngleDeg) override;

    std::vector<Vec2> generateLineLeadIn(
        const Vec2& startPoint, const Vec2& tangentDir,
        double length, double angleDeg) override;

    ContourDirection detectDirection(const Contour2D& contour) override;
    Contour2D reverse(const Contour2D& contour) override;
    bool isInside(const Vec2& point, const Contour2D& closedContour) override;
    std::vector<std::pair<int, int>> detectNesting(
        const std::vector<Contour2D>& contours) override;
};

} // namespace ltc
```

- [ ] **Step 3: Implement OcctCurveOperations.cpp**

```cpp
#include "OcctCurveOperations.h"
#include <cmath>
#include <algorithm>
#include <numeric>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

ContourDirection OcctCurveOperations::detectDirection(const Contour2D& contour) {
    double area = contour.signedArea();
    if (area > 0) return ContourDirection::CW;
    if (area < 0) return ContourDirection::CCW;
    return ContourDirection::Unknown;
}

Contour2D OcctCurveOperations::reverse(const Contour2D& contour) {
    Contour2D result = contour;
    std::reverse(result.points.begin(), result.points.end());
    if (result.direction == ContourDirection::CW)
        result.direction = ContourDirection::CCW;
    else if (result.direction == ContourDirection::CCW)
        result.direction = ContourDirection::CW;
    return result;
}

bool OcctCurveOperations::isInside(const Vec2& point, const Contour2D& contour) {
    // Ray casting algorithm
    int n = static_cast<int>(contour.points.size());
    if (n < 3) return false;

    int crossings = 0;
    for (int i = 0; i < n; i++) {
        int j = (i + 1) % n;
        const Vec2& a = contour.points[i];
        const Vec2& b = contour.points[j];

        if ((a.y <= point.y && b.y > point.y) || (b.y <= point.y && a.y > point.y)) {
            double t = (point.y - a.y) / (b.y - a.y);
            double xCross = a.x + t * (b.x - a.x);
            if (point.x < xCross) crossings++;
        }
    }
    return (crossings % 2) == 1;
}

Contour2D OcctCurveOperations::offset(const Contour2D& contour, double distance,
                                       OffsetSide side) {
    // Simple polygon offset using vertex normals
    if (contour.points.size() < 3) return contour;

    double d = (side == OffsetSide::Left) ? distance : -distance;
    int n = static_cast<int>(contour.points.size());
    Contour2D result;
    result.isClosed = contour.isClosed;
    result.direction = contour.direction;
    result.points.resize(n);

    for (int i = 0; i < n; i++) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;

        Vec2 e1 = (contour.points[i] - contour.points[prev]).normalized();
        Vec2 e2 = (contour.points[next] - contour.points[i]).normalized();

        // Average normal
        Vec2 n1{-e1.y, e1.x};
        Vec2 n2{-e2.y, e2.x};
        Vec2 normal = (n1 + n2).normalized();

        // Miter factor
        double dot = n1.dot(normal);
        double miter = (std::abs(dot) > 0.1) ? (1.0 / dot) : 1.0;
        miter = std::min(miter, 3.0);  // cap miter to avoid spikes

        result.points[i] = contour.points[i] + normal * (d * miter);
    }
    return result;
}

std::vector<Vec2> OcctCurveOperations::generateArcLeadIn(
    const Vec2& startPoint, const Vec2& tangentDir,
    double radius, double sweepAngleDeg) {

    Vec2 normal{-tangentDir.y, tangentDir.x};
    Vec2 center = startPoint + normal * radius;

    int numPoints = std::max(5, static_cast<int>(sweepAngleDeg / 5.0));
    double sweepRad = sweepAngleDeg * M_PI / 180.0;
    double startAngle = std::atan2(startPoint.y - center.y, startPoint.x - center.x);

    std::vector<Vec2> points;
    points.reserve(numPoints + 1);

    for (int i = numPoints; i >= 0; i--) {
        double t = static_cast<double>(i) / numPoints;
        double angle = startAngle - t * sweepRad;
        points.push_back({
            center.x + radius * std::cos(angle),
            center.y + radius * std::sin(angle)
        });
    }
    return points;
}

std::vector<Vec2> OcctCurveOperations::generateLineLeadIn(
    const Vec2& startPoint, const Vec2& tangentDir,
    double length, double angleDeg) {

    double angleRad = angleDeg * M_PI / 180.0;
    Vec2 leadDir{
        tangentDir.x * std::cos(angleRad) - tangentDir.y * std::sin(angleRad),
        tangentDir.x * std::sin(angleRad) + tangentDir.y * std::cos(angleRad)
    };

    Vec2 piercePoint = startPoint - leadDir * length;
    return {piercePoint, startPoint};
}

std::vector<std::pair<int, int>> OcctCurveOperations::detectNesting(
    const std::vector<Contour2D>& contours) {

    std::vector<std::pair<int, int>> result;
    int n = static_cast<int>(contours.size());

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (i == j) continue;
            // Check if centroid of j is inside contour i
            if (contours[j].points.empty()) continue;
            Vec2 centroid{0, 0};
            for (const auto& p : contours[j].points) {
                centroid = centroid + p;
            }
            centroid = centroid / static_cast<double>(contours[j].points.size());

            if (isInside(centroid, contours[i])) {
                result.push_back({i, j});
            }
        }
    }
    return result;
}

} // namespace ltc
```

- [ ] **Step 4: Add test to tests/CMakeLists.txt geometry_tests**

Update the `geometry_tests` target:
```cmake
if(USE_OCCT)
    add_executable(geometry_tests
        test_surface_mapper.cpp
        test_curve_operations.cpp
    )
    target_link_libraries(geometry_tests PRIVATE
        geometry_occt
        GTest::gtest_main
    )
    include(GoogleTest)
    gtest_discover_tests(geometry_tests)
endif()
```

- [ ] **Step 5: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R CurveOps
```

Expected: All CurveOps tests PASS.

- [ ] **Step 6: Commit**

```powershell
git add src/geometry/occt/OcctCurveOperations.h src/geometry/occt/OcctCurveOperations.cpp
git add tests/test_curve_operations.cpp tests/CMakeLists.txt
git commit -m "feat(geometry): implement OcctCurveOperations (offset, nesting, lead-in)"
```

---

> Continues in [plan-phase2-geometry-part5.md](plan-phase2-geometry-part5.md) — DxfReader + OcctStepReader.
