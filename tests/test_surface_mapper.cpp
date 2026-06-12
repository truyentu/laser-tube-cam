#include <gtest/gtest.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <core/tube_profile.h>
#include <core/math_types.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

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

    Vec3 p{100.0, 30.0, 0.0};
    Vec2 uv = mapper->to2D(p);

    EXPECT_NEAR(uv.x, 100.0, 0.01);
    EXPECT_NEAR(uv.y, 0.0, 0.01);
}

TEST_F(SurfaceMapperTest, RoundTo2D_90Degrees) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    Vec3 p{50.0, 0.0, 30.0};
    Vec2 uv = mapper->to2D(p);

    double expectedY = (M_PI / 2.0) * 30.0;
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

// --- Rect Tube ---

TEST_F(SurfaceMapperTest, RectRoundTrip_NoCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    Vec2 original{300.0, 50.0};
    Vec3 p3d = mapper->to3D(original);
    Vec2 back = mapper->to2D(p3d);

    EXPECT_NEAR(back.x, original.x, 0.01);
    EXPECT_NEAR(back.y, original.y, 0.01);
}

TEST_F(SurfaceMapperTest, RectRoundTrip_WithCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 5.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);
    mapper->setSeamAngle(0.0);

    // Test on flat face region
    Vec2 original{200.0, 10.0};
    Vec3 p3d = mapper->to3D(original);
    Vec2 back = mapper->to2D(p3d);

    EXPECT_NEAR(back.x, original.x, 0.01);
    EXPECT_NEAR(back.y, original.y, 0.01);
}

TEST_F(SurfaceMapperTest, RectPerimeter) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.length = 1000.0;
    mapper->setTubeProfile(tube);

    EXPECT_NEAR(mapper->perimeter(), 200.0, 0.001);
}
