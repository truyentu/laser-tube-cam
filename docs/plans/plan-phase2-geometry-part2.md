# Phase 2: Geometry Engine (Part 2/6) — OcctSurfaceMapper

> Continues from [plan-phase2-geometry-part1.md](plan-phase2-geometry-part1.md)

---

## Task 5: OcctSurfaceMapper — Cylinder Implementation

**Files:**
- Create: `src/geometry/occt/OcctSurfaceMapper.h`
- Modify: `src/geometry/occt/OcctSurfaceMapper.cpp`
- Create: `tests/test_surface_mapper.cpp`
- Modify: `tests/CMakeLists.txt`

- [ ] **Step 1: Write tests for CylinderMapper**

Create `tests/test_surface_mapper.cpp`:
```cpp
#include <gtest/gtest.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <core/tube_profile.h>
#include <core/math_types.h>
#include <cmath>

using namespace ltc;

class SurfaceMapperTest : public ::testing::Test {
protected:
    std::unique_ptr<ISurfaceMapper> mapper;

    void SetUp() override {
        mapper = GeometryFactory::createSurfaceMapper();
    }
};

// --- Round Tube ---

TEST_F(SurfaceMapperTest, RoundTo2D_BottomSeam) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    // Point at bottom (angle=0, seam), axial=100mm
    // On cylinder: P = (100, R*cos(0), R*sin(0)) = (100, 30, 0)
    Vec3 p{100.0, 30.0, 0.0};
    Vec2 uv = mapper->to2D(p);

    EXPECT_NEAR(uv.x, 100.0, 0.01);  // axial position
    EXPECT_NEAR(uv.y, 0.0, 0.01);    // at seam = y=0
}

TEST_F(SurfaceMapperTest, RoundTo2D_90Degrees) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    // Point at 90° (quarter around): P = (50, 0, 30)
    Vec3 p{50.0, 0.0, 30.0};
    Vec2 uv = mapper->to2D(p);

    double expectedY = (M_PI / 2.0) * 30.0;  // 90° arc length
    EXPECT_NEAR(uv.x, 50.0, 0.01);
    EXPECT_NEAR(uv.y, expectedY, 0.01);
}

TEST_F(SurfaceMapperTest, RoundRoundTrip) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 25.0;
    tube.length = 500.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    // Random 2D point
    Vec2 original{150.0, 40.0};
    Vec3 p3d = mapper->to3D(original);
    Vec2 back = mapper->to2D(p3d);

    EXPECT_NEAR(back.x, original.x, 0.001);
    EXPECT_NEAR(back.y, original.y, 0.001);
}

TEST_F(SurfaceMapperTest, RoundPerimeter) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);

    EXPECT_NEAR(mapper->perimeter(), 2.0 * M_PI * 30.0, 0.001);
}

TEST_F(SurfaceMapperTest, RoundBatchConsistency) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 20.0;
    tube.length = 800.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    std::vector<Vec2> points2D = {{10, 5}, {50, 30}, {100, 60}};
    auto points3D = mapper->batchTo3D(points2D);
    auto back2D = mapper->batchTo2D(points3D);

    ASSERT_EQ(back2D.size(), 3);
    for (int i = 0; i < 3; i++) {
        EXPECT_NEAR(back2D[i].x, points2D[i].x, 0.001);
        EXPECT_NEAR(back2D[i].y, points2D[i].y, 0.001);
    }
}
```

- [ ] **Step 2: Implement OcctSurfaceMapper.h**

```cpp
#pragma once

#include <geometry/api/ISurfaceMapper.h>
#include <core/tube_profile.h>

namespace ltc {

class OcctSurfaceMapper : public ISurfaceMapper {
public:
    OcctSurfaceMapper() = default;

    void setTubeProfile(const TubeProfile& profile) override;
    void setSeamAngle(double angleDeg) override;

    Vec2 to2D(const Vec3& point3D) const override;
    Vec3 to3D(const Vec2& point2D) const override;
    Vec3 surfaceNormal(const Vec3& point3D) const override;

    std::vector<Vec2> batchTo2D(const std::vector<Vec3>& points) const override;
    std::vector<Vec3> batchTo3D(const std::vector<Vec2>& points) const override;

    double perimeter() const override;
    double tubeLength() const override;

private:
    TubeProfile profile_;
    double seamAngleRad_ = 0.0;

    // Round tube helpers
    Vec2 cylinderTo2D(const Vec3& p) const;
    Vec3 cylinderTo3D(const Vec2& p) const;

    // Rect tube helpers
    Vec2 rectTo2D(const Vec3& p) const;
    Vec3 rectTo3D(const Vec2& p) const;
    int classifyPoint(const Vec3& p) const;
    int findSegment(double arcY) const;

    // Precomputed for rect tube
    std::array<double, 9> cumulativeArc_ = {};  // 8 segments + end
    void precomputeRectArcs();
};

} // namespace ltc
```

- [ ] **Step 3: Implement OcctSurfaceMapper.cpp (cylinder part)**

```cpp
#include "OcctSurfaceMapper.h"
#include <cmath>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

void OcctSurfaceMapper::setTubeProfile(const TubeProfile& profile) {
    profile_ = profile;
    if (profile_.isRectangular()) {
        precomputeRectArcs();
    }
}

void OcctSurfaceMapper::setSeamAngle(double angleDeg) {
    seamAngleRad_ = angleDeg * M_PI / 180.0;
}

Vec2 OcctSurfaceMapper::to2D(const Vec3& point3D) const {
    if (profile_.isRound()) return cylinderTo2D(point3D);
    return rectTo2D(point3D);
}

Vec3 OcctSurfaceMapper::to3D(const Vec2& point2D) const {
    if (profile_.isRound()) return cylinderTo3D(point2D);
    return rectTo3D(point2D);
}

Vec3 OcctSurfaceMapper::surfaceNormal(const Vec3& point3D) const {
    if (profile_.isRound()) {
        // Normal = radial direction (from axis to point)
        Vec3 radial{0.0, point3D.y, point3D.z};
        double len = radial.length();
        return (len > 1e-15) ? radial / len : Vec3{0, 1, 0};
    }
    // Rect: determine which face, return face normal
    // Simplified — full impl in rectTo2D
    return Vec3{0, 1, 0};
}

std::vector<Vec2> OcctSurfaceMapper::batchTo2D(const std::vector<Vec3>& points) const {
    std::vector<Vec2> result;
    result.reserve(points.size());
    for (const auto& p : points) result.push_back(to2D(p));
    return result;
}

std::vector<Vec3> OcctSurfaceMapper::batchTo3D(const std::vector<Vec2>& points) const {
    std::vector<Vec3> result;
    result.reserve(points.size());
    for (const auto& p : points) result.push_back(to3D(p));
    return result;
}

double OcctSurfaceMapper::perimeter() const { return profile_.perimeter(); }
double OcctSurfaceMapper::tubeLength() const { return profile_.length; }

// --- Cylinder mapping ---

Vec2 OcctSurfaceMapper::cylinderTo2D(const Vec3& p) const {
    double R = profile_.outerRadius;
    // Angle from Y-axis in YZ plane (tube axis = X)
    double angle = std::atan2(p.z, p.y);  // radians
    // Adjust for seam
    angle -= seamAngleRad_;
    // Normalize to [0, 2*pi)
    while (angle < 0) angle += 2.0 * M_PI;
    while (angle >= 2.0 * M_PI) angle -= 2.0 * M_PI;

    double x2d = p.x;          // axial position
    double y2d = angle * R;    // arc length
    return {x2d, y2d};
}

Vec3 OcctSurfaceMapper::cylinderTo3D(const Vec2& p) const {
    double R = profile_.outerRadius;
    double angle = p.y / R + seamAngleRad_;  // radians

    double x = p.x;
    double y = R * std::cos(angle);
    double z = R * std::sin(angle);
    return {x, y, z};
}

// --- Rect mapping (stub — full impl in part 3) ---

void OcctSurfaceMapper::precomputeRectArcs() {
    // Will be implemented in plan-phase2-geometry-part3.md
    cumulativeArc_ = {};
}

Vec2 OcctSurfaceMapper::rectTo2D(const Vec3& /*p*/) const {
    // Stub — implemented in part 3
    return {};
}

Vec3 OcctSurfaceMapper::rectTo3D(const Vec2& /*p*/) const {
    // Stub — implemented in part 3
    return {};
}

int OcctSurfaceMapper::classifyPoint(const Vec3& /*p*/) const { return 0; }
int OcctSurfaceMapper::findSegment(double /*arcY*/) const { return 0; }

} // namespace ltc
```

- [ ] **Step 4: Update tests/CMakeLists.txt — add geometry tests**

Add after `core_tests`:
```cmake
if(USE_OCCT)
    add_executable(geometry_tests
        test_surface_mapper.cpp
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
ctest --config Debug --output-on-failure -R SurfaceMapper
```

Expected: Round tube tests PASS. Rect tests skipped/stub.

- [ ] **Step 6: Commit**

```powershell
git add src/geometry/occt/OcctSurfaceMapper.h src/geometry/occt/OcctSurfaceMapper.cpp
git add tests/test_surface_mapper.cpp tests/CMakeLists.txt
git commit -m "feat(geometry): implement OcctSurfaceMapper for cylinder tubes"
```

---

> Continues in [plan-phase2-geometry-part3.md](plan-phase2-geometry-part3.md) — Rect tube mapper + OcctCurveOperations.
