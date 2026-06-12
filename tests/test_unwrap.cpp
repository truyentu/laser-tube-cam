#include <gtest/gtest.h>
#include <unwrap/UnwrapStage.h>
#include <geometry/api/GeometryFactory.h>
#include <cmath>

using namespace ltc;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class UnwrapTest : public ::testing::Test {
protected:
    std::unique_ptr<ISurfaceMapper> mapper;

    void SetUp() override {
        mapper = GeometryFactory::createSurfaceMapper();
        TubeProfile tube;
        tube.type = ProfileType::Round;
        tube.outerRadius = 30.0;
        tube.length = 1000.0;
        mapper->setTubeProfile(tube);
        mapper->setSeamAngle(0.0);
    }
};

TEST_F(UnwrapTest, FillsBoundary2D) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    double R = 30.0;
    int N = 36;
    for (int i = 0; i < N; i++) {
        double a = 2.0 * M_PI * i / N;
        double holeR = 5.0;
        double angle = M_PI / 2.0 + holeR * std::sin(a) / R;
        double px = 100.0 + holeR * std::cos(a);
        double pz = R * std::sin(angle);
        double py = R * std::cos(angle);
        f.boundary3D.points.push_back({px, py, pz});
    }
    f.boundary3D.isClosed = true;
    features.features.push_back(f);

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;
    profile.length = 1000.0;

    UnwrapStage stage;
    auto result = stage.execute(features, *mapper, profile);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(features.features.size(), 1);
    EXPECT_FALSE(features.features[0].boundary2D.points.empty());
    EXPECT_TRUE(features.features[0].boundary2D.isClosed);
    EXPECT_NEAR(features.features[0].axialPosition, 100.0, 5.0);
}

TEST_F(UnwrapTest, ComputesBBox2D) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    double R = 30.0;
    f.boundary3D.points = {
        {50.0, R, 0.0},
        {60.0, R, 0.0},
        {60.0, R * std::cos(0.1), R * std::sin(0.1)},
        {50.0, R * std::cos(0.1), R * std::sin(0.1)}
    };
    f.boundary3D.isClosed = true;
    features.features.push_back(f);

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = R;
    profile.length = 1000.0;

    UnwrapStage stage;
    stage.execute(features, *mapper, profile);

    EXPECT_GT(features.features[0].bbox2D.width(), 0);
    EXPECT_GT(features.features[0].bbox2D.height(), 0);
}
