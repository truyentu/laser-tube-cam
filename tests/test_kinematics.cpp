#include <gtest/gtest.h>
#include <machine/KinematicsStage.h>
#include <geometry/api/GeometryFactory.h>
#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <cmath>

using namespace ltc;

class KinematicsTest : public ::testing::Test {
protected:
    TubeProfile roundTube;
    MachineConfig machine;
    std::unique_ptr<ISurfaceMapper> mapper;

    void SetUp() override {
        roundTube.type = ProfileType::Round;
        roundTube.outerRadius = 30.0;
        roundTube.length = 1000.0;

        machine.type = MachineType::XA;
        machine.xAxis.maxVelocity = 20000.0;
        machine.aAxis.maxVelocity = 36000.0;
        machine.defaultStandoff = 1.0;
        machine.chuckGripLength = 80.0;

        mapper = GeometryFactory::createSurfaceMapper();
        mapper->setTubeProfile(roundTube);
        mapper->setSeamAngle(0.0);
    }
};

TEST_F(KinematicsTest, XA_BasicConversion) {
    ToolpathSet paths;
    Toolpath p;
    p.featureId = 1;
    CLPoint c1; c1.x = 100.0; c1.a = 45.0; c1.feedrate = 3000.0; c1.power = 1000.0; c1.pointType = CLPoint::Cut;
    CLPoint c2; c2.x = 110.0; c2.a = 50.0; c2.feedrate = 3000.0; c2.power = 1000.0; c2.pointType = CLPoint::Cut;
    p.points = {c1, c2};
    paths.paths.push_back(p);

    KinematicsStage stage;
    auto result = stage.execute(paths, roundTube, machine, *mapper);

    EXPECT_TRUE(result.success);
    ASSERT_EQ(result.machinePaths.paths.size(), 1);
    ASSERT_EQ(result.machinePaths.paths[0].points.size(), 2);
    EXPECT_DOUBLE_EQ(result.machinePaths.paths[0].points[0].X, 100.0);
    EXPECT_DOUBLE_EQ(result.machinePaths.paths[0].points[0].A, 45.0);
}

TEST_F(KinematicsTest, AngleUnwrap) {
    ToolpathSet paths;
    Toolpath p;
    p.featureId = 1;
    CLPoint c1; c1.x = 100.0; c1.a = 350.0; c1.feedrate = 3000.0; c1.power = 1000.0; c1.pointType = CLPoint::Cut;
    CLPoint c2; c2.x = 101.0; c2.a = 355.0; c2.feedrate = 3000.0; c2.power = 1000.0; c2.pointType = CLPoint::Cut;
    CLPoint c3; c3.x = 102.0; c3.a = 5.0; c3.feedrate = 3000.0; c3.power = 1000.0; c3.pointType = CLPoint::Cut;
    p.points = {c1, c2, c3};
    paths.paths.push_back(p);

    KinematicsStage stage;
    auto result = stage.execute(paths, roundTube, machine, *mapper);

    EXPECT_TRUE(result.success);
    auto& pts = result.machinePaths.paths[0].points;
    EXPECT_NEAR(pts[2].A, 365.0, 0.1);
}

TEST_F(KinematicsTest, FeedrateScaling) {
    ToolpathSet paths;
    Toolpath p;
    p.featureId = 1;
    CLPoint c1; c1.x = 100.0; c1.a = 0.0; c1.feedrate = 50000.0; c1.power = 1000.0; c1.pointType = CLPoint::Cut;
    CLPoint c2; c2.x = 100.1; c2.a = 90.0; c2.feedrate = 50000.0; c2.power = 1000.0; c2.pointType = CLPoint::Cut;
    p.points = {c1, c2};
    paths.paths.push_back(p);

    KinematicsStage stage;
    auto result = stage.execute(paths, roundTube, machine, *mapper);

    EXPECT_TRUE(result.success);
    EXPECT_LT(result.machinePaths.paths[0].points[1].F, 50000.0);
}

TEST_F(KinematicsTest, ChuckZoneWarning) {
    ToolpathSet paths;
    Toolpath p;
    p.featureId = 1;
    CLPoint c1; c1.x = 50.0; c1.a = 45.0; c1.feedrate = 3000.0; c1.power = 1000.0; c1.pointType = CLPoint::Cut;
    p.points = {c1};
    paths.paths.push_back(p);

    KinematicsStage stage;
    auto result = stage.execute(paths, roundTube, machine, *mapper);

    EXPECT_TRUE(result.success);
    EXPECT_GE(result.warnings.size(), 1);
}
