# Phase 5: Unwrap & DXF Wrapping (Part 2/2) — DxfWrapStage

> Continues from [plan-phase5-unwrap-part1.md](plan-phase5-unwrap-part1.md)

---

## Task 2: DxfWrapStage

**Files:**
- Create: `src/wrapping/CMakeLists.txt`
- Create: `src/wrapping/DxfWrapStage.h`
- Create: `src/wrapping/DxfWrapStage.cpp`
- Create: `tests/test_dxf_wrap.cpp`

- [ ] **Step 1: Create src/wrapping/CMakeLists.txt**

```cmake
add_library(wrapping STATIC
    DxfWrapStage.cpp
)
target_include_directories(wrapping PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)
target_link_libraries(wrapping PUBLIC core geometry_api)
```

- [ ] **Step 2: Write tests for DxfWrapStage**

Create `tests/test_dxf_wrap.cpp`:
```cpp
#include <gtest/gtest.h>
#include <wrapping/DxfWrapStage.h>
#include <geometry/api/GeometryFactory.h>
#include <cmath>

using namespace ltc;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class DxfWrapTest : public ::testing::Test {
protected:
    std::unique_ptr<ISurfaceMapper> mapper;
    TubeProfile profile;

    void SetUp() override {
        mapper = GeometryFactory::createSurfaceMapper();
        profile.type = ProfileType::Round;
        profile.outerRadius = 30.0;
        profile.length = 1000.0;
        mapper->setTubeProfile(profile);
        mapper->setSeamAngle(0.0);
    }
};

TEST_F(DxfWrapTest, WrapSingleContour) {
    // Square contour 10x10 at position (100, 50)
    Contour2D square;
    square.points = {{100,50}, {110,50}, {110,60}, {100,60}};
    square.isClosed = true;

    ImportedGeometry geom;
    geom.source = ImportSource::DXF;
    geom.dxfCutContours = {square};

    DxfWrapStage stage;
    auto result = stage.execute(geom, profile, *mapper);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.features.features.size(), 1);
    EXPECT_EQ(result.features.features[0].origin, FeatureOrigin::FromDXF);
    EXPECT_EQ(result.features.features[0].type, FeatureType::FreeformCutout);
    EXPECT_TRUE(result.features.features[0].isThrough);
    // boundary3D should have points on the cylinder surface
    ASSERT_GE(result.features.features[0].boundary3D.points.size(), 4);
    // All points should be at radius R from axis
    double R = profile.outerRadius;
    for (const auto& p : result.features.features[0].boundary3D.points) {
        double r = std::sqrt(p.y * p.y + p.z * p.z);
        EXPECT_NEAR(r, R, 0.1);
    }
}

TEST_F(DxfWrapTest, WrapWithAlignment) {
    Contour2D square;
    square.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    square.isClosed = true;

    ImportedGeometry geom;
    geom.source = ImportSource::DXF;
    geom.dxfCutContours = {square};
    geom.wrapAlignment.xOffset = 200.0;
    geom.wrapAlignment.yOffset = 50.0;

    DxfWrapStage stage;
    auto result = stage.execute(geom, profile, *mapper);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.features.features.size(), 1);
    // Axial position should be offset
    double avgX = 0;
    for (const auto& p : result.features.features[0].boundary3D.points) {
        avgX += p.x;
    }
    avgX /= result.features.features[0].boundary3D.points.size();
    EXPECT_NEAR(avgX, 205.0, 2.0);  // center of 10mm square at offset 200
}

TEST_F(DxfWrapTest, EngraveFeature) {
    Contour2D line;
    line.points = {{50,30}, {100,30}};
    line.isClosed = false;

    ImportedGeometry geom;
    geom.source = ImportSource::DXF;
    geom.dxfEngraveContours = {line};

    DxfWrapStage stage;
    auto result = stage.execute(geom, profile, *mapper);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.features.features.size(), 1);
    EXPECT_EQ(result.features.features[0].type, FeatureType::Engrave);
    EXPECT_FALSE(result.features.features[0].isThrough);
}

TEST_F(DxfWrapTest, BoundsValidation) {
    // Contour beyond tube length
    Contour2D bad;
    bad.points = {{990,10}, {1100,10}, {1100,20}, {990,20}};
    bad.isClosed = true;

    ImportedGeometry geom;
    geom.source = ImportSource::DXF;
    geom.dxfCutContours = {bad};

    DxfWrapStage stage;
    auto result = stage.execute(geom, profile, *mapper);

    EXPECT_TRUE(result.success);  // still succeeds
    EXPECT_GE(result.warnings.size(), 1);  // but warns
}
```

- [ ] **Step 3: Implement DxfWrapStage.h**

```cpp
#pragma once

#include <core/cut_feature.h>
#include <core/tube_profile.h>
#include <core/imported_geometry.h>
#include <geometry/api/ISurfaceMapper.h>
#include <string>
#include <vector>

namespace ltc {

struct DxfWrapOutput {
    bool                success = false;
    std::string         errorMessage;
    FeatureList         features;
    std::vector<std::string> warnings;
};

class DxfWrapStage {
public:
    DxfWrapOutput execute(const ImportedGeometry& geom,
                          const TubeProfile& profile,
                          ISurfaceMapper& mapper);

private:
    CutFeature wrapContour(const Contour2D& contour, ISurfaceMapper& mapper,
                           const WrapAlignment& align, int id,
                           FeatureType type, bool isThrough);
    void validateBounds(const CutFeature& feature, const TubeProfile& profile,
                        std::vector<std::string>& warnings);
    int nextId_ = 1;
};

} // namespace ltc
```

- [ ] **Step 4: Implement DxfWrapStage.cpp**

```cpp
#include "DxfWrapStage.h"
#include <cmath>

namespace ltc {

DxfWrapOutput DxfWrapStage::execute(const ImportedGeometry& geom,
                                     const TubeProfile& profile,
                                     ISurfaceMapper& mapper) {
    DxfWrapOutput output;
    nextId_ = 1;

    if (!geom.isDXF()) {
        output.success = false;
        output.errorMessage = "Not a DXF import";
        return output;
    }

    const auto& align = geom.wrapAlignment;

    // Wrap cut contours
    for (const auto& contour : geom.dxfCutContours) {
        auto feature = wrapContour(contour, mapper, align, nextId_++,
                                    FeatureType::FreeformCutout, true);
        validateBounds(feature, profile, output.warnings);
        output.features.features.push_back(feature);
    }

    // Wrap engrave contours
    for (const auto& contour : geom.dxfEngraveContours) {
        auto feature = wrapContour(contour, mapper, align, nextId_++,
                                    FeatureType::Engrave, false);
        validateBounds(feature, profile, output.warnings);
        output.features.features.push_back(feature);
    }

    // Wrap mark contours
    for (const auto& contour : geom.dxfMarkContours) {
        auto feature = wrapContour(contour, mapper, align, nextId_++,
                                    FeatureType::Mark, false);
        output.features.features.push_back(feature);
    }

    output.success = true;
    return output;
}

CutFeature DxfWrapStage::wrapContour(const Contour2D& contour,
                                      ISurfaceMapper& mapper,
                                      const WrapAlignment& align, int id,
                                      FeatureType type, bool isThrough) {
    CutFeature feature;
    feature.id = id;
    feature.type = type;
    feature.origin = FeatureOrigin::FromDXF;
    feature.isThrough = isThrough;
    feature.isClosed = contour.isClosed;
    feature.parentId = -1;

    // Apply alignment to 2D points
    std::vector<Vec2> alignedPoints;
    alignedPoints.reserve(contour.points.size());
    for (const auto& p : contour.points) {
        Vec2 ap;
        ap.x = p.x * align.scale + align.xOffset;
        ap.y = p.y * align.scale + align.yOffset;
        alignedPoints.push_back(ap);
    }

    // Wrap: 2D → 3D
    auto points3D = mapper.batchTo3D(alignedPoints);
    feature.boundary3D.points = points3D;
    feature.boundary3D.isClosed = contour.isClosed;

    // Also store boundary2D (already have it from DXF)
    feature.boundary2D.points = alignedPoints;
    feature.boundary2D.isClosed = contour.isClosed;

    return feature;
}

void DxfWrapStage::validateBounds(const CutFeature& feature,
                                   const TubeProfile& profile,
                                   std::vector<std::string>& warnings) {
    for (const auto& p : feature.boundary3D.points) {
        if (p.x < 0 || p.x > profile.length) {
            warnings.push_back("Feature " + std::to_string(feature.id) +
                " extends beyond tube length");
            return;
        }
    }
}

} // namespace ltc
```

- [ ] **Step 5: Update tests/CMakeLists.txt**

Add unwrap and wrap tests:
```cmake
add_executable(unwrap_tests
    test_unwrap.cpp
    test_dxf_wrap.cpp
)
target_link_libraries(unwrap_tests PRIVATE
    unwrap
    wrapping
    geometry_occt
    GTest::gtest_main
)
include(GoogleTest)
gtest_discover_tests(unwrap_tests)
```

- [ ] **Step 6: Build and run tests**

```powershell
cmake --build build --config Debug
ctest --config Debug --output-on-failure -R unwrap_tests
```

Expected: All unwrap and wrap tests PASS.

- [ ] **Step 7: Commit**

```powershell
git add src/wrapping/ tests/test_dxf_wrap.cpp tests/CMakeLists.txt
git commit -m "feat(wrapping): implement DxfWrapStage (2D->3D with alignment)"
```

---

## Phase 5 Completion Checklist

```
[ ] UnwrapStage — fills boundary2D for all features via ISurfaceMapper
[ ] Seam crossing detection and normalization
[ ] bbox2D, axialPosition, angularPosition computed
[ ] DxfWrapStage — wraps 2D DXF contours onto tube (2D→3D)
[ ] Alignment (xOffset, yOffset, scale) applied
[ ] Bounds validation with warnings
[ ] Cut/Engrave/Mark feature types assigned from DXF layer
[ ] Round-trip accuracy verified in tests
[ ] No OCCT headers in unwrap/ or wrapping/
```

**Next phase:** [plan-phase6-toolpath-part1.md](plan-phase6-toolpath-part1.md) — Toolpath generation.
