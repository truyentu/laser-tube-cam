#include <gtest/gtest.h>
#include <postprocessor/custom/CustomPostProcessor.h>
#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>

using namespace ltc;

class PostProcessorTest : public ::testing::Test {
protected:
    TubeProfile tube;
    MachineConfig machine;

    void SetUp() override {
        tube.type = ProfileType::Round;
        tube.outerRadius = 30.0;
        tube.wallThickness = 2.0;
        tube.length = 1000.0;

        machine.type = MachineType::XA;
        machine.defaultStandoff = 1.0;
    }
};

TEST_F(PostProcessorTest, GeneratesValidGCode) {
    CustomPostProcessor post;

    MachineToolpathSet paths;
    MachineToolpath mp;
    mp.featureId = 1;
    MachinePoint p1; p1.X = 100.0; p1.A = 45.0; p1.F = 0; p1.P = 0; p1.type = CLPoint::Rapid;
    MachinePoint p2; p2.X = 100.0; p2.A = 45.0; p2.F = 3000.0; p2.P = 1000.0; p2.type = CLPoint::Pierce;
    MachinePoint p3; p3.X = 101.0; p3.A = 46.0; p3.F = 3000.0; p3.P = 1000.0; p3.type = CLPoint::Cut;
    MachinePoint p4; p4.X = 102.0; p4.A = 47.0; p4.F = 3000.0; p4.P = 1000.0; p4.type = CLPoint::Cut;
    mp.points = {p1, p2, p3, p4};
    paths.paths.push_back(mp);

    auto result = post.generate(paths, machine, tube);
    EXPECT_TRUE(result.isOk());

    std::string gcode = result.value();
    EXPECT_NE(gcode.find("G21"), std::string::npos);
    EXPECT_NE(gcode.find("G90"), std::string::npos);
    EXPECT_NE(gcode.find("G0"), std::string::npos);
    EXPECT_NE(gcode.find("G1"), std::string::npos);
    // LinuxCNC fiber laser: M62/M63 (motion-synced laser gate), M2 (program end)
    EXPECT_NE(gcode.find("M62"), std::string::npos);
    EXPECT_NE(gcode.find("M63"), std::string::npos);
    EXPECT_NE(gcode.find("M2"), std::string::npos);
}

TEST_F(PostProcessorTest, HeaderContainsTubeInfo) {
    CustomPostProcessor post;
    std::string h = post.header(tube);
    EXPECT_NE(h.find("ROUND"), std::string::npos);
    EXPECT_NE(h.find("30.000"), std::string::npos);
}

TEST_F(PostProcessorTest, RapidMoveFormat) {
    CustomPostProcessor post;
    MachinePoint p; p.X = 100.5; p.A = 45.2; p.type = CLPoint::Rapid;
    std::string line = post.rapidMove(p);
    EXPECT_NE(line.find("G0"), std::string::npos);
    EXPECT_NE(line.find("X100.500"), std::string::npos);
    EXPECT_NE(line.find("A45.200"), std::string::npos);
}

TEST_F(PostProcessorTest, LinearMoveFormat) {
    CustomPostProcessor post;
    MachinePoint p; p.X = 101.0; p.A = 46.0; p.F = 3000.0; p.P = 1000.0; p.type = CLPoint::Cut;
    std::string line = post.linearMove(p);
    EXPECT_NE(line.find("G1"), std::string::npos);
    EXPECT_NE(line.find("F3000"), std::string::npos);
}

TEST_F(PostProcessorTest, EmptyPathsError) {
    CustomPostProcessor post;
    MachineToolpathSet empty;
    auto result = post.generate(empty, machine, tube);
    EXPECT_TRUE(result.isErr());
}
