# Phase 1: Core — Build System & Math Types (Part 1/3)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Set up CMake build system, Google Test, and implement all core math types with full test coverage.

**Architecture:** `core/` module has zero external dependencies (no OCCT, no Qt). Pure C++20 with standard library only. All types are value types (structs with operators). Tests use Google Test via FetchContent.

**Tech Stack:** C++20, CMake 3.25+, Google Test (fetched), Windows primary (MSVC 2022)

**Specs:** spec-00 §4 (module map), spec-01 §1-2 (types), spec-02 §2 (math types)

---

## File Structure

```
laser-tube-cam/
├── CMakeLists.txt                  ← top-level: project, options, subdirs
├── cmake/
│   └── FetchGoogleTest.cmake       ← GTest fetch module
├── src/
│   └── core/
│       ├── CMakeLists.txt          ← core library target
│       ├── types.h                 ← enums (ContourDirection, OffsetSide, SurfaceType)
│       ├── result.h                ← Result<T,E> template
│       ├── math_types.h            ← Vec2, Vec3, Matrix4x4, Plane, Cylinder, BBox
│       ├── math_types.cpp          ← Matrix4x4::inverse(), operator implementations
│       ├── contour.h               ← Contour2D, EdgeChain3D
│       └── contour.cpp             ← signedArea(), totalLength()
└── tests/
    ├── CMakeLists.txt              ← test executable target
    ├── test_math_types.cpp         ← Vec2, Vec3, Matrix4x4 tests
    ├── test_result.cpp             ← Result<T,E> tests
    └── test_contour.cpp            ← Contour2D, EdgeChain3D tests
```

---

## Task 1: CMake Build System

**Files:**
- Create: `CMakeLists.txt`
- Create: `cmake/FetchGoogleTest.cmake`
- Create: `src/core/CMakeLists.txt`
- Create: `tests/CMakeLists.txt`

- [ ] **Step 1: Create top-level CMakeLists.txt**

```cmake
cmake_minimum_required(VERSION 3.25)
project(laser-tube-cam
    VERSION 0.1.0
    LANGUAGES CXX
    DESCRIPTION "CAM software for laser tube cutting"
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(BUILD_TESTS "Build unit tests" ON)
option(BUILD_UI "Build Qt UI (requires Qt6)" OFF)
option(USE_OCCT "Build geometry engine (requires OpenCascade)" OFF)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Core library (always built)
add_subdirectory(src/core)

# Tests
if(BUILD_TESTS)
    enable_testing()
    include(cmake/FetchGoogleTest.cmake)
    add_subdirectory(tests)
endif()
```

- [ ] **Step 2: Create cmake/FetchGoogleTest.cmake**

```cmake
include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)

# Prevent overriding parent project's compiler/linker settings on Windows
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)
```

- [ ] **Step 3: Create src/core/CMakeLists.txt**

```cmake
add_library(core STATIC
    math_types.cpp
    contour.cpp
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..  # allows: #include <core/math_types.h>
)

target_compile_features(core PUBLIC cxx_std_20)

# MSVC specific: enable /W4, disable C4244 (double->float warnings from OCCT later)
if(MSVC)
    target_compile_options(core PRIVATE /W4)
endif()
```

- [ ] **Step 4: Create tests/CMakeLists.txt**

```cmake
add_executable(core_tests
    test_math_types.cpp
    test_result.cpp
    test_contour.cpp
)

target_link_libraries(core_tests PRIVATE
    core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(core_tests)
```

- [ ] **Step 5: Create placeholder source files to verify build**

Create `src/core/math_types.cpp`:
```cpp
// core/math_types.cpp — Vec3, Matrix4x4 implementations
// Will be filled in Task 2
```

Create `src/core/contour.cpp`:
```cpp
// core/contour.cpp — Contour2D, EdgeChain3D implementations
// Will be filled in Task 4
```

Create `tests/test_math_types.cpp`:
```cpp
#include <gtest/gtest.h>

TEST(Placeholder, BuildWorks) {
    EXPECT_TRUE(true);
}
```

Create `tests/test_result.cpp`:
```cpp
#include <gtest/gtest.h>

TEST(Placeholder, BuildWorks) {
    EXPECT_TRUE(true);
}
```

Create `tests/test_contour.cpp`:
```cpp
#include <gtest/gtest.h>

TEST(Placeholder, BuildWorks) {
    EXPECT_TRUE(true);
}
```

- [ ] **Step 6: Configure and build**

```powershell
cd e:\DEV_CONTEXT_PROJECTs\general_asking\laser_asking
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
```

Expected: Build succeeds, downloads Google Test.

- [ ] **Step 7: Run tests**

```powershell
cd build
ctest --config Debug --output-on-failure
```

Expected: 3 tests pass (placeholders).

- [ ] **Step 8: Commit**

```powershell
git init
git add CMakeLists.txt cmake/ src/core/CMakeLists.txt src/core/math_types.cpp src/core/contour.cpp tests/
git commit -m "chore: init CMake build system with Google Test"
```

---

## Task 2: Core Enums & Result Type

**Files:**
- Create: `src/core/types.h`
- Create: `src/core/result.h`
- Modify: `tests/test_result.cpp`

- [ ] **Step 1: Write tests for Result<T,E>**

Replace `tests/test_result.cpp`:
```cpp
#include <gtest/gtest.h>
#include <core/result.h>
#include <string>

TEST(Result, OkHoldsValue) {
    auto r = Result<int, std::string>::ok(42);
    EXPECT_TRUE(r.isOk());
    EXPECT_FALSE(r.isErr());
    EXPECT_EQ(r.value(), 42);
}

TEST(Result, ErrHoldsError) {
    auto r = Result<int, std::string>::err("failed");
    EXPECT_FALSE(r.isOk());
    EXPECT_TRUE(r.isErr());
    EXPECT_EQ(r.error(), "failed");
}

TEST(Result, TakeValueMoves) {
    auto r = Result<std::string, int>::ok("hello");
    std::string val = r.takeValue();
    EXPECT_EQ(val, "hello");
}

TEST(Result, OkWithComplexType) {
    struct Data { int x; double y; };
    auto r = Result<Data, std::string>::ok(Data{10, 3.14});
    EXPECT_TRUE(r.isOk());
    EXPECT_EQ(r.value().x, 10);
    EXPECT_DOUBLE_EQ(r.value().y, 3.14);
}
```

- [ ] **Step 2: Run tests — verify they fail**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R Result
```

Expected: FAIL — `core/result.h` not found.

- [ ] **Step 3: Implement src/core/types.h**

```cpp
#pragma once

namespace ltc {

enum class ContourDirection {
    CW,         // clockwise (signed area > 0 in Y-up 2D unwrapped space)
    CCW,        // counter-clockwise (signed area < 0)
    Unknown
};

enum class OffsetSide {
    Left,       // offset left of travel direction
    Right,      // offset right of travel direction
    None
};

enum class SurfaceType {
    Cylindrical,
    Planar,
    Conical,
    BSpline,
    Other
};

enum class ProfileType {
    Round,
    Rectangular,
    Square
};

enum class FeatureType {
    CircularHole,
    OvalHole,
    RectSlot,
    Keyhole,
    FreeformCutout,
    CopeCut,
    MiterCut,
    StraightEndCut,
    AngledEndCut,
    CompoundEndCut,
    Engrave,
    Mark
};

enum class FeatureOrigin {
    FromSTEP,
    FromDXF
};

enum class ImportSource {
    STEP,
    DXF,
    None
};

enum class MachineType {
    XA,     // 2-axis: feed + rotation (round tube only)
    XYA,    // 3-axis: + head height (rect tube)
    XYZA    // 4-axis: + standoff
};

enum class PipelineStage {
    Import      = 0,
    Recognition = 1,
    Unwrap      = 2,
    Toolpath    = 3,
    Compensate  = 4,
    Ordering    = 5,
    Kinematics  = 6,
    PostProcess = 7
};

} // namespace ltc
```

- [ ] **Step 4: Implement src/core/result.h**

```cpp
#pragma once

#include <variant>
#include <utility>

namespace ltc {

template<typename T, typename E>
class Result {
    std::variant<T, E> data_;

    explicit Result(std::variant<T, E> d) : data_(std::move(d)) {}

public:
    static Result ok(T value) {
        return Result{std::variant<T, E>{std::in_place_index<0>, std::move(value)}};
    }

    static Result err(E error) {
        return Result{std::variant<T, E>{std::in_place_index<1>, std::move(error)}};
    }

    bool isOk() const { return data_.index() == 0; }
    bool isErr() const { return data_.index() == 1; }

    const T& value() const { return std::get<0>(data_); }
    const E& error() const { return std::get<1>(data_); }

    T&& takeValue() { return std::get<0>(std::move(data_)); }
    E&& takeError() { return std::get<1>(std::move(data_)); }
};

} // namespace ltc
```

- [ ] **Step 5: Run tests — verify pass**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R Result
```

Expected: 4 tests PASS.

- [ ] **Step 6: Commit**

```powershell
git add src/core/types.h src/core/result.h tests/test_result.cpp
git commit -m "feat(core): add enums and Result<T,E> type"
```

---

## Task 3: Vec2, Vec3, Matrix4x4

**Files:**
- Create: `src/core/math_types.h`
- Modify: `src/core/math_types.cpp`
- Modify: `tests/test_math_types.cpp`

- [ ] **Step 1: Write tests for Vec2 and Vec3**

Replace `tests/test_math_types.cpp`:
```cpp
#include <gtest/gtest.h>
#include <core/math_types.h>
#include <cmath>

using namespace ltc;

// --- Vec2 ---

TEST(Vec2, DefaultZero) {
    Vec2 v{};
    EXPECT_DOUBLE_EQ(v.x, 0.0);
    EXPECT_DOUBLE_EQ(v.y, 0.0);
}

TEST(Vec2, Addition) {
    Vec2 a{1.0, 2.0};
    Vec2 b{3.0, 4.0};
    Vec2 c = a + b;
    EXPECT_DOUBLE_EQ(c.x, 4.0);
    EXPECT_DOUBLE_EQ(c.y, 6.0);
}

TEST(Vec2, Subtraction) {
    Vec2 a{5.0, 3.0};
    Vec2 b{2.0, 1.0};
    Vec2 c = a - b;
    EXPECT_DOUBLE_EQ(c.x, 3.0);
    EXPECT_DOUBLE_EQ(c.y, 2.0);
}

TEST(Vec2, ScalarMultiply) {
    Vec2 a{2.0, 3.0};
    Vec2 b = a * 2.0;
    EXPECT_DOUBLE_EQ(b.x, 4.0);
    EXPECT_DOUBLE_EQ(b.y, 6.0);
}

TEST(Vec2, Length) {
    Vec2 a{3.0, 4.0};
    EXPECT_DOUBLE_EQ(a.length(), 5.0);
}

TEST(Vec2, Normalized) {
    Vec2 a{3.0, 4.0};
    Vec2 n = a.normalized();
    EXPECT_NEAR(n.length(), 1.0, 1e-12);
    EXPECT_DOUBLE_EQ(n.x, 0.6);
    EXPECT_DOUBLE_EQ(n.y, 0.8);
}

TEST(Vec2, Dot) {
    Vec2 a{1.0, 0.0};
    Vec2 b{0.0, 1.0};
    EXPECT_DOUBLE_EQ(a.dot(b), 0.0);
}

// --- Vec3 ---

TEST(Vec3, DefaultZero) {
    Vec3 v{};
    EXPECT_DOUBLE_EQ(v.x, 0.0);
    EXPECT_DOUBLE_EQ(v.y, 0.0);
    EXPECT_DOUBLE_EQ(v.z, 0.0);
}

TEST(Vec3, Addition) {
    Vec3 a{1.0, 2.0, 3.0};
    Vec3 b{4.0, 5.0, 6.0};
    Vec3 c = a + b;
    EXPECT_DOUBLE_EQ(c.x, 5.0);
    EXPECT_DOUBLE_EQ(c.y, 7.0);
    EXPECT_DOUBLE_EQ(c.z, 9.0);
}

TEST(Vec3, CrossProduct) {
    Vec3 x{1.0, 0.0, 0.0};
    Vec3 y{0.0, 1.0, 0.0};
    Vec3 z = x.cross(y);
    EXPECT_DOUBLE_EQ(z.x, 0.0);
    EXPECT_DOUBLE_EQ(z.y, 0.0);
    EXPECT_DOUBLE_EQ(z.z, 1.0);
}

TEST(Vec3, Length) {
    Vec3 a{1.0, 2.0, 2.0};
    EXPECT_DOUBLE_EQ(a.length(), 3.0);
}

TEST(Vec3, Normalized) {
    Vec3 a{0.0, 0.0, 5.0};
    Vec3 n = a.normalized();
    EXPECT_NEAR(n.length(), 1.0, 1e-12);
    EXPECT_DOUBLE_EQ(n.z, 1.0);
}

TEST(Vec3, Dot) {
    Vec3 a{1.0, 0.0, 0.0};
    Vec3 b{0.0, 1.0, 0.0};
    EXPECT_DOUBLE_EQ(a.dot(b), 0.0);

    Vec3 c{1.0, 2.0, 3.0};
    Vec3 d{4.0, 5.0, 6.0};
    EXPECT_DOUBLE_EQ(c.dot(d), 32.0);
}

TEST(Vec3, ScalarMultiply) {
    Vec3 a{1.0, 2.0, 3.0};
    Vec3 b = a * 3.0;
    EXPECT_DOUBLE_EQ(b.x, 3.0);
    EXPECT_DOUBLE_EQ(b.y, 6.0);
    EXPECT_DOUBLE_EQ(b.z, 9.0);
}
```

- [ ] **Step 2: Run tests — verify they fail**

```powershell
cmake --build build --config Debug
```

Expected: FAIL — `core/math_types.h` not found or types missing.

- [ ] **Step 3: Implement src/core/math_types.h**

```cpp
#pragma once

#include <cmath>
#include <array>

namespace ltc {

struct Vec2 {
    double x = 0.0;
    double y = 0.0;

    Vec2 operator+(const Vec2& o) const { return {x + o.x, y + o.y}; }
    Vec2 operator-(const Vec2& o) const { return {x - o.x, y - o.y}; }
    Vec2 operator*(double s) const { return {x * s, y * s}; }
    Vec2 operator/(double s) const { return {x / s, y / s}; }
    Vec2 operator-() const { return {-x, -y}; }

    double dot(const Vec2& o) const { return x * o.x + y * o.y; }
    double length() const { return std::sqrt(x * x + y * y); }
    double lengthSq() const { return x * x + y * y; }
    Vec2 normalized() const {
        double len = length();
        return (len > 1e-15) ? Vec2{x / len, y / len} : Vec2{};
    }

    bool operator==(const Vec2& o) const = default;
};

inline Vec2 operator*(double s, const Vec2& v) { return v * s; }

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(const Vec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
    Vec3 operator/(double s) const { return {x / s, y / s, z / s}; }
    Vec3 operator-() const { return {-x, -y, -z}; }

    double dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
    Vec3 cross(const Vec3& o) const {
        return {y * o.z - z * o.y,
                z * o.x - x * o.z,
                x * o.y - y * o.x};
    }
    double length() const { return std::sqrt(x * x + y * y + z * z); }
    double lengthSq() const { return x * x + y * y + z * z; }
    Vec3 normalized() const {
        double len = length();
        return (len > 1e-15) ? Vec3{x / len, y / len, z / len} : Vec3{};
    }

    bool operator==(const Vec3& o) const = default;
};

inline Vec3 operator*(double s, const Vec3& v) { return v * s; }

struct Matrix4x4 {
    double m[4][4] = {};

    static Matrix4x4 identity();
    Vec3 transform(const Vec3& p) const;
    Vec3 transformDir(const Vec3& d) const;  // direction (no translation)
    Matrix4x4 inverse() const;
    Matrix4x4 operator*(const Matrix4x4& o) const;
};

struct Plane {
    Vec3 origin;
    Vec3 normal;
    Vec3 xDir;  // local X direction on plane
};

struct Cylinder {
    Vec3   origin;  // point on axis
    Vec3   axis;    // unit vector along axis
    double radius = 0.0;
};

struct BBox2D {
    Vec2 min;
    Vec2 max;

    double width() const { return max.x - min.x; }
    double height() const { return max.y - min.y; }
    bool contains(const Vec2& p) const {
        return p.x >= min.x && p.x <= max.x && p.y >= min.y && p.y <= max.y;
    }
};

struct BBox3D {
    Vec3 min;
    Vec3 max;

    double sizeX() const { return max.x - min.x; }
    double sizeY() const { return max.y - min.y; }
    double sizeZ() const { return max.z - min.z; }
    bool contains(const Vec3& p) const {
        return p.x >= min.x && p.x <= max.x &&
               p.y >= min.y && p.y <= max.y &&
               p.z >= min.z && p.z <= max.z;
    }
};

} // namespace ltc
```

- [ ] **Step 4: Implement src/core/math_types.cpp**

```cpp
#include "math_types.h"
#include <cstring>

namespace ltc {

Matrix4x4 Matrix4x4::identity() {
    Matrix4x4 result{};
    result.m[0][0] = 1.0;
    result.m[1][1] = 1.0;
    result.m[2][2] = 1.0;
    result.m[3][3] = 1.0;
    return result;
}

Vec3 Matrix4x4::transform(const Vec3& p) const {
    return {
        m[0][0] * p.x + m[0][1] * p.y + m[0][2] * p.z + m[0][3],
        m[1][0] * p.x + m[1][1] * p.y + m[1][2] * p.z + m[1][3],
        m[2][0] * p.x + m[2][1] * p.y + m[2][2] * p.z + m[2][3]
    };
}

Vec3 Matrix4x4::transformDir(const Vec3& d) const {
    return {
        m[0][0] * d.x + m[0][1] * d.y + m[0][2] * d.z,
        m[1][0] * d.x + m[1][1] * d.y + m[1][2] * d.z,
        m[2][0] * d.x + m[2][1] * d.y + m[2][2] * d.z
    };
}

Matrix4x4 Matrix4x4::operator*(const Matrix4x4& o) const {
    Matrix4x4 result{};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            for (int k = 0; k < 4; k++) {
                result.m[i][j] += m[i][k] * o.m[k][j];
            }
        }
    }
    return result;
}

Matrix4x4 Matrix4x4::inverse() const {
    // Gauss-Jordan elimination for 4x4
    double aug[4][8] = {};
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            aug[i][j] = m[i][j];
            aug[i][j + 4] = (i == j) ? 1.0 : 0.0;
        }
    }

    for (int col = 0; col < 4; col++) {
        // Find pivot
        int pivot = col;
        for (int row = col + 1; row < 4; row++) {
            if (std::abs(aug[row][col]) > std::abs(aug[pivot][col]))
                pivot = row;
        }
        if (pivot != col) {
            for (int j = 0; j < 8; j++)
                std::swap(aug[col][j], aug[pivot][j]);
        }

        double diag = aug[col][col];
        if (std::abs(diag) < 1e-15) {
            return identity();  // singular — return identity as fallback
        }

        for (int j = 0; j < 8; j++)
            aug[col][j] /= diag;

        for (int row = 0; row < 4; row++) {
            if (row == col) continue;
            double factor = aug[row][col];
            for (int j = 0; j < 8; j++)
                aug[row][j] -= factor * aug[col][j];
        }
    }

    Matrix4x4 result{};
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            result.m[i][j] = aug[i][j + 4];

    return result;
}

} // namespace ltc
```

- [ ] **Step 5: Run tests — verify pass**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R Vec
```

Expected: All Vec2 and Vec3 tests PASS.

- [ ] **Step 6: Commit**

```powershell
git add src/core/math_types.h src/core/math_types.cpp tests/test_math_types.cpp
git commit -m "feat(core): add Vec2, Vec3, Matrix4x4, BBox types"
```
