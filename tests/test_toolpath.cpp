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
    f.parentId = 5;
    EXPECT_EQ(da.desiredDirection(f), ContourDirection::CW);
}

TEST(DirectionAssigner, DetectsCW) {
    DirectionAssigner da;
    Contour2D c;
    c.points = {{0,0}, {0,10}, {10,10}, {10,0}};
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

    Contour2D c;
    c.points = {{0,0}, {1,5}, {5,5}, {10,5}, {15,5}, {20,5}, {20,0}};
    c.isClosed = true;

    int idx = sel.selectStartPoint(c, tube);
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
    EXPECT_GT(result.toolpaths.paths[0].points.size(), static_cast<size_t>(N));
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
