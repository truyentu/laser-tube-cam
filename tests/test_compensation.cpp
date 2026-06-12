#include <gtest/gtest.h>
#include <compensation/CompensationStage.h>
#include <geometry/api/GeometryFactory.h>
#include <cmath>

using namespace ltc;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

class CompensationTest : public ::testing::Test {
protected:
    std::unique_ptr<ICurveOperations> curveOps;
    TubeProfile profile;
    ProcessParams params;

    void SetUp() override {
        curveOps = GeometryFactory::createCurveOperations();
        profile.type = ProfileType::Round;
        profile.outerRadius = 30.0;
        profile.length = 1000.0;
        params.kerf.width = 0.2;
        params.kerf.autoDirection = true;
        params.leadInOut.leadInType = LeadInOutParams::Arc;
        params.leadInOut.leadInRadius = 3.0;
        params.leadInOut.overcut = 1.0;
    }

    Toolpath makeCirclePath(double cx, double cy, double r, int featureId) {
        Toolpath path;
        path.featureId = featureId;
        int N = 36;
        for (int i = 0; i <= N; i++) {
            double a = 2.0 * M_PI * i / N;
            CLPoint pt;
            pt.x = cx + r * std::cos(a);
            pt.a = (cy + r * std::sin(a)) / profile.perimeter() * 360.0;
            pt.feedrate = 3000.0;
            pt.power = 1000.0;
            pt.pointType = CLPoint::Cut;
            path.points.push_back(pt);
        }
        return path;
    }
};

TEST_F(CompensationTest, AppliesKerfOffset) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    f.type = FeatureType::CircularHole;
    f.isThrough = true;
    f.isClosed = true;
    f.parentId = -1;
    int N = 36;
    for (int i = 0; i < N; i++) {
        double a = 2.0 * M_PI * i / N;
        f.boundary2D.points.push_back({100 + 10*std::cos(a), 50 + 10*std::sin(a)});
    }
    f.boundary2D.isClosed = true;
    features.features.push_back(f);

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.compensatedPaths.paths.size(), 1);
    EXPECT_TRUE(result.compensatedPaths.paths[0].isCompensated);
}

TEST_F(CompensationTest, AddsLeadIn) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    f.type = FeatureType::CircularHole;
    f.isThrough = true;
    f.isClosed = true;
    f.parentId = -1;
    for (int i = 0; i < 36; i++) {
        double a = 2.0 * M_PI * i / 36;
        f.boundary2D.points.push_back({100 + 10*std::cos(a), 50 + 10*std::sin(a)});
    }
    f.boundary2D.isClosed = true;
    features.features.push_back(f);

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.compensatedPaths.paths[0].hasLeadIn);
    bool hasLeadInPoint = false;
    for (const auto& pt : result.compensatedPaths.paths[0].points) {
        if (pt.pointType == CLPoint::LeadIn) { hasLeadInPoint = true; break; }
    }
    EXPECT_TRUE(hasLeadInPoint);
}

TEST_F(CompensationTest, SkipsKerfForEngrave) {
    FeatureList features;
    CutFeature f;
    f.id = 1;
    f.type = FeatureType::Engrave;
    f.isThrough = false;
    f.isClosed = false;
    f.boundary2D.points = {{10,20}, {50,20}};
    f.boundary2D.isClosed = false;
    features.features.push_back(f);

    ToolpathSet toolpaths;
    Toolpath path;
    path.featureId = 1;
    CLPoint p1; p1.x = 10; p1.a = 20.0/profile.perimeter()*360; p1.feedrate = 5000; p1.power = 300; p1.pointType = CLPoint::Engrave;
    CLPoint p2; p2.x = 50; p2.a = 20.0/profile.perimeter()*360; p2.feedrate = 5000; p2.power = 300; p2.pointType = CLPoint::Engrave;
    path.points = {p1, p2};
    toolpaths.paths.push_back(path);

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    EXPECT_TRUE(result.success);
    EXPECT_FALSE(result.compensatedPaths.paths[0].isCompensated);
}
