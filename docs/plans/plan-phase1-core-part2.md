# Phase 1: Core — Build System & Math Types (Part 2/3)

> Continues from [plan-phase1-core-part1.md](plan-phase1-core-part1.md)

---

## Task 3 (continued): Matrix4x4 Tests

**Files:**
- Modify: `tests/test_math_types.cpp`

- [ ] **Step 1: Add Matrix4x4 tests to test_math_types.cpp**

Append to `tests/test_math_types.cpp`:
```cpp
// --- Matrix4x4 ---

TEST(Matrix4x4, Identity) {
    Matrix4x4 id = Matrix4x4::identity();
    EXPECT_DOUBLE_EQ(id.m[0][0], 1.0);
    EXPECT_DOUBLE_EQ(id.m[1][1], 1.0);
    EXPECT_DOUBLE_EQ(id.m[2][2], 1.0);
    EXPECT_DOUBLE_EQ(id.m[3][3], 1.0);
    EXPECT_DOUBLE_EQ(id.m[0][1], 0.0);
}

TEST(Matrix4x4, TransformPoint) {
    Matrix4x4 t = Matrix4x4::identity();
    t.m[0][3] = 10.0;  // translate X by 10
    t.m[1][3] = 20.0;  // translate Y by 20
    t.m[2][3] = 30.0;  // translate Z by 30

    Vec3 p{1.0, 2.0, 3.0};
    Vec3 result = t.transform(p);
    EXPECT_DOUBLE_EQ(result.x, 11.0);
    EXPECT_DOUBLE_EQ(result.y, 22.0);
    EXPECT_DOUBLE_EQ(result.z, 33.0);
}

TEST(Matrix4x4, TransformDir) {
    Matrix4x4 t = Matrix4x4::identity();
    t.m[0][3] = 10.0;  // translation should NOT affect direction

    Vec3 d{1.0, 0.0, 0.0};
    Vec3 result = t.transformDir(d);
    EXPECT_DOUBLE_EQ(result.x, 1.0);
    EXPECT_DOUBLE_EQ(result.y, 0.0);
    EXPECT_DOUBLE_EQ(result.z, 0.0);
}

TEST(Matrix4x4, Multiply) {
    Matrix4x4 a = Matrix4x4::identity();
    a.m[0][3] = 5.0;  // translate X by 5

    Matrix4x4 b = Matrix4x4::identity();
    b.m[1][3] = 7.0;  // translate Y by 7

    Matrix4x4 c = a * b;  // combined translation (5, 7, 0)
    Vec3 p{0.0, 0.0, 0.0};
    Vec3 result = c.transform(p);
    EXPECT_DOUBLE_EQ(result.x, 5.0);
    EXPECT_DOUBLE_EQ(result.y, 7.0);
    EXPECT_DOUBLE_EQ(result.z, 0.0);
}

TEST(Matrix4x4, Inverse) {
    Matrix4x4 t = Matrix4x4::identity();
    t.m[0][3] = 10.0;
    t.m[1][3] = 20.0;
    t.m[2][3] = 30.0;

    Matrix4x4 inv = t.inverse();
    Vec3 p{5.0, 5.0, 5.0};
    Vec3 transformed = t.transform(p);
    Vec3 back = inv.transform(transformed);

    EXPECT_NEAR(back.x, p.x, 1e-10);
    EXPECT_NEAR(back.y, p.y, 1e-10);
    EXPECT_NEAR(back.z, p.z, 1e-10);
}

TEST(Matrix4x4, InverseRotation) {
    // 90-degree rotation around Z axis
    Matrix4x4 rot = Matrix4x4::identity();
    rot.m[0][0] = 0.0;  rot.m[0][1] = -1.0;
    rot.m[1][0] = 1.0;  rot.m[1][1] = 0.0;

    Matrix4x4 inv = rot.inverse();
    Matrix4x4 product = rot * inv;

    // Should be identity
    EXPECT_NEAR(product.m[0][0], 1.0, 1e-10);
    EXPECT_NEAR(product.m[1][1], 1.0, 1e-10);
    EXPECT_NEAR(product.m[0][1], 0.0, 1e-10);
    EXPECT_NEAR(product.m[1][0], 0.0, 1e-10);
}

// --- BBox2D ---

TEST(BBox2D, Contains) {
    BBox2D box{{0.0, 0.0}, {10.0, 10.0}};
    EXPECT_TRUE(box.contains({5.0, 5.0}));
    EXPECT_TRUE(box.contains({0.0, 0.0}));
    EXPECT_FALSE(box.contains({-1.0, 5.0}));
    EXPECT_FALSE(box.contains({5.0, 11.0}));
}

TEST(BBox2D, Dimensions) {
    BBox2D box{{1.0, 2.0}, {4.0, 7.0}};
    EXPECT_DOUBLE_EQ(box.width(), 3.0);
    EXPECT_DOUBLE_EQ(box.height(), 5.0);
}

// --- BBox3D ---

TEST(BBox3D, Contains) {
    BBox3D box{{0.0, 0.0, 0.0}, {10.0, 10.0, 10.0}};
    EXPECT_TRUE(box.contains({5.0, 5.0, 5.0}));
    EXPECT_FALSE(box.contains({11.0, 5.0, 5.0}));
}

TEST(BBox3D, Size) {
    BBox3D box{{1.0, 2.0, 3.0}, {4.0, 6.0, 9.0}};
    EXPECT_DOUBLE_EQ(box.sizeX(), 3.0);
    EXPECT_DOUBLE_EQ(box.sizeY(), 4.0);
    EXPECT_DOUBLE_EQ(box.sizeZ(), 6.0);
}
```

- [ ] **Step 2: Run tests — verify pass**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R Matrix\|BBox
```

Expected: All Matrix4x4 and BBox tests PASS.

- [ ] **Step 3: Commit**

```powershell
git add tests/test_math_types.cpp
git commit -m "test(core): add Matrix4x4 and BBox tests"
```

---

## Task 4: Contour2D & EdgeChain3D

**Files:**
- Create: `src/core/contour.h`
- Modify: `src/core/contour.cpp`
- Modify: `tests/test_contour.cpp`

- [ ] **Step 1: Write tests for Contour2D**

Replace `tests/test_contour.cpp`:
```cpp
#include <gtest/gtest.h>
#include <core/contour.h>
#include <cmath>

using namespace ltc;

// --- Contour2D ---

TEST(Contour2D, SignedAreaCW) {
    // Square 10x10, CW order (in Y-up: clockwise = positive area)
    Contour2D c;
    c.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    c.isClosed = true;
    c.direction = ContourDirection::Unknown;

    double area = c.signedArea();
    // Shoelace: CW in Y-up gives positive
    // Points are actually CCW in standard math (positive = CCW)
    // Per spec: positive = CW in unwrapped Y-up space
    // (0,0)->(10,0)->(10,10)->(0,10) is CCW -> negative
    EXPECT_LT(area, 0.0);
    EXPECT_NEAR(std::abs(area), 100.0, 1e-10);
}

TEST(Contour2D, SignedAreaCCW) {
    // Same square, reversed order (CW in standard math)
    Contour2D c;
    c.points = {{0,0}, {0,10}, {10,10}, {10,0}};
    c.isClosed = true;
    c.direction = ContourDirection::Unknown;

    double area = c.signedArea();
    EXPECT_GT(area, 0.0);
    EXPECT_NEAR(std::abs(area), 100.0, 1e-10);
}

TEST(Contour2D, StartEndPoints) {
    Contour2D c;
    c.points = {{1.0, 2.0}, {3.0, 4.0}, {5.0, 6.0}};
    c.isClosed = false;
    c.direction = ContourDirection::Unknown;

    EXPECT_DOUBLE_EQ(c.startPoint().x, 1.0);
    EXPECT_DOUBLE_EQ(c.startPoint().y, 2.0);
    EXPECT_DOUBLE_EQ(c.endPoint().x, 5.0);
    EXPECT_DOUBLE_EQ(c.endPoint().y, 6.0);
}

TEST(Contour2D, EmptyContour) {
    Contour2D c;
    c.isClosed = false;
    c.direction = ContourDirection::Unknown;

    EXPECT_DOUBLE_EQ(c.signedArea(), 0.0);
}

TEST(Contour2D, Triangle) {
    // Triangle with area = 0.5 * base * height = 0.5 * 4 * 3 = 6
    Contour2D c;
    c.points = {{0,0}, {4,0}, {0,3}};
    c.isClosed = true;
    c.direction = ContourDirection::Unknown;

    double area = c.signedArea();
    EXPECT_NEAR(std::abs(area), 6.0, 1e-10);
}

// --- EdgeChain3D ---

TEST(EdgeChain3D, TotalLengthStraight) {
    EdgeChain3D chain;
    chain.points = {{0,0,0}, {10,0,0}};
    chain.isClosed = false;

    EXPECT_DOUBLE_EQ(chain.totalLength(), 10.0);
}

TEST(EdgeChain3D, TotalLengthMultiSegment) {
    EdgeChain3D chain;
    chain.points = {{0,0,0}, {3,0,0}, {3,4,0}};
    chain.isClosed = false;

    EXPECT_DOUBLE_EQ(chain.totalLength(), 7.0);  // 3 + 4
}

TEST(EdgeChain3D, TotalLengthClosed) {
    // Triangle 3-4-5
    EdgeChain3D chain;
    chain.points = {{0,0,0}, {3,0,0}, {3,4,0}, {0,0,0}};
    chain.isClosed = true;

    // 3 + 4 + 5 = 12
    EXPECT_DOUBLE_EQ(chain.totalLength(), 12.0);
}

TEST(EdgeChain3D, StartEndPoints) {
    EdgeChain3D chain;
    chain.points = {{1,2,3}, {4,5,6}, {7,8,9}};
    chain.isClosed = false;

    EXPECT_DOUBLE_EQ(chain.startPoint().x, 1.0);
    EXPECT_DOUBLE_EQ(chain.endPoint().x, 7.0);
}

TEST(EdgeChain3D, EmptyChain) {
    EdgeChain3D chain;
    chain.isClosed = false;

    EXPECT_DOUBLE_EQ(chain.totalLength(), 0.0);
}
```

- [ ] **Step 2: Run tests — verify they fail**

```powershell
cmake --build build --config Debug
```

Expected: FAIL — `core/contour.h` not found.

- [ ] **Step 3: Implement src/core/contour.h**

```cpp
#pragma once

#include "math_types.h"
#include "types.h"
#include <vector>

namespace ltc {

struct Contour2D {
    std::vector<Vec2> points;
    bool              isClosed = false;
    ContourDirection  direction = ContourDirection::Unknown;

    Vec2 startPoint() const { return points.empty() ? Vec2{} : points.front(); }
    Vec2 endPoint() const { return points.empty() ? Vec2{} : points.back(); }
    double signedArea() const;
};

struct EdgeChain3D {
    std::vector<Vec3> points;
    bool              isClosed = false;

    Vec3 startPoint() const { return points.empty() ? Vec3{} : points.front(); }
    Vec3 endPoint() const { return points.empty() ? Vec3{} : points.back(); }
    double totalLength() const;
};

} // namespace ltc
```

- [ ] **Step 4: Implement src/core/contour.cpp**

```cpp
#include "contour.h"
#include <cmath>

namespace ltc {

double Contour2D::signedArea() const {
    if (points.size() < 3) return 0.0;

    double area = 0.0;
    const size_t n = points.size();
    for (size_t i = 0; i < n; i++) {
        size_t j = (i + 1) % n;
        area += (points[j].x - points[i].x) * (points[j].y + points[i].y);
    }
    return area / 2.0;
}

double EdgeChain3D::totalLength() const {
    if (points.size() < 2) return 0.0;

    double len = 0.0;
    for (size_t i = 1; i < points.size(); i++) {
        Vec3 diff = points[i] - points[i - 1];
        len += diff.length();
    }
    return len;
}

} // namespace ltc
```

- [ ] **Step 5: Run tests — verify pass**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R Contour\|EdgeChain
```

Expected: All Contour2D and EdgeChain3D tests PASS.

- [ ] **Step 6: Commit**

```powershell
git add src/core/contour.h src/core/contour.cpp tests/test_contour.cpp
git commit -m "feat(core): add Contour2D and EdgeChain3D types"
```

---

## Task 5: TubeProfile

**Files:**
- Create: `src/core/tube_profile.h`
- Create: `src/core/tube_profile.cpp`
- Create: `tests/test_tube_profile.cpp`
- Modify: `src/core/CMakeLists.txt`
- Modify: `tests/CMakeLists.txt`

- [ ] **Step 1: Write tests for TubeProfile**

Create `tests/test_tube_profile.cpp`:
```cpp
#include <gtest/gtest.h>
#include <core/tube_profile.h>
#include <cmath>

using namespace ltc;

TEST(TubeProfile, RoundPerimeter) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;  // R=30mm
    tube.wallThickness = 2.0;
    tube.length = 1000.0;

    // Perimeter = 2 * pi * R
    double expected = 2.0 * M_PI * 30.0;
    EXPECT_NEAR(tube.perimeter(), expected, 1e-10);
}

TEST(TubeProfile, RectPerimeterNoCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.wallThickness = 2.0;
    tube.length = 1000.0;

    // Perimeter = 2*(W+H)
    EXPECT_NEAR(tube.perimeter(), 200.0, 1e-10);
}

TEST(TubeProfile, RectPerimeterWithCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 5.0;
    tube.wallThickness = 2.0;
    tube.length = 1000.0;

    // Perimeter = 2*(W + H) - 8*r + 2*pi*r
    double expected = 2.0 * (40.0 + 60.0) - 8.0 * 5.0 + 2.0 * M_PI * 5.0;
    EXPECT_NEAR(tube.perimeter(), expected, 1e-10);
}

TEST(TubeProfile, SquarePerimeter) {
    TubeProfile tube;
    tube.type = ProfileType::Square;
    tube.width = 50.0;
    tube.height = 50.0;
    tube.cornerRadius = 3.0;
    tube.wallThickness = 2.0;
    tube.length = 500.0;

    double expected = 2.0 * (50.0 + 50.0) - 8.0 * 3.0 + 2.0 * M_PI * 3.0;
    EXPECT_NEAR(tube.perimeter(), expected, 1e-10);
}

TEST(TubeProfile, IsRound) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    EXPECT_TRUE(tube.isRound());
    EXPECT_FALSE(tube.isRectangular());
}

TEST(TubeProfile, IsRectangular) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    EXPECT_FALSE(tube.isRound());
    EXPECT_TRUE(tube.isRectangular());
}

TEST(TubeProfile, SquareIsRectangular) {
    TubeProfile tube;
    tube.type = ProfileType::Square;
    EXPECT_FALSE(tube.isRound());
    EXPECT_TRUE(tube.isRectangular());
}
```

- [ ] **Step 2: Run tests — verify they fail**

```powershell
cmake --build build --config Debug
```

Expected: FAIL — `core/tube_profile.h` not found.

- [ ] **Step 3: Implement src/core/tube_profile.h**

```cpp
#pragma once

#include "types.h"
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

struct TubeProfile {
    ProfileType type = ProfileType::Round;
    double      outerRadius = 0.0;      // R for round, 0 for rect
    double      width = 0.0;            // W for rect/square
    double      height = 0.0;           // H for rect (= W for square)
    double      cornerRadius = 0.0;     // r for rect corners
    double      wallThickness = 0.0;    // wall thickness (mm)
    double      length = 0.0;           // tube length (mm), max 6000

    double perimeter() const;
    bool isRound() const { return type == ProfileType::Round; }
    bool isRectangular() const {
        return type == ProfileType::Rectangular || type == ProfileType::Square;
    }
};

} // namespace ltc
```

- [ ] **Step 4: Implement src/core/tube_profile.cpp**

Create `src/core/tube_profile.cpp`:
```cpp
#include "tube_profile.h"

namespace ltc {

double TubeProfile::perimeter() const {
    if (isRound()) {
        return 2.0 * M_PI * outerRadius;
    }

    // Rectangular/Square: 2*(W + H) - 8*r + 2*pi*r
    if (cornerRadius <= 0.0) {
        return 2.0 * (width + height);
    }
    return 2.0 * (width + height) - 8.0 * cornerRadius + 2.0 * M_PI * cornerRadius;
}

} // namespace ltc
```

- [ ] **Step 5: Update src/core/CMakeLists.txt**

```cmake
add_library(core STATIC
    math_types.cpp
    contour.cpp
    tube_profile.cpp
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
ctest --config Debug --output-on-failure -R TubeProfile
```

Expected: 7 tests PASS.

- [ ] **Step 8: Commit**

```powershell
git add src/core/tube_profile.h src/core/tube_profile.cpp tests/test_tube_profile.cpp
git add src/core/CMakeLists.txt tests/CMakeLists.txt
git commit -m "feat(core): add TubeProfile with perimeter calculation"
```
