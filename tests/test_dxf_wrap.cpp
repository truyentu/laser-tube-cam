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
    ASSERT_GE(result.features.features[0].boundary3D.points.size(), 4);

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

    double avgX = 0;
    for (const auto& p : result.features.features[0].boundary3D.points) {
        avgX += p.x;
    }
    avgX /= result.features.features[0].boundary3D.points.size();
    EXPECT_NEAR(avgX, 205.0, 2.0);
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
    Contour2D bad;
    bad.points = {{990,10}, {1100,10}, {1100,20}, {990,20}};
    bad.isClosed = true;

    ImportedGeometry geom;
    geom.source = ImportSource::DXF;
    geom.dxfCutContours = {bad};

    DxfWrapStage stage;
    auto result = stage.execute(geom, profile, *mapper);

    EXPECT_TRUE(result.success);
    EXPECT_GE(result.warnings.size(), 1);
}
