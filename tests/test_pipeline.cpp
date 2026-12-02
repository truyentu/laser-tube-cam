#include <gtest/gtest.h>
#include <pipeline/PipelineRunner.h>
#include <core/tube_document.h>
#include <postprocessor/PostProcessorRegistry.h>
#include <postprocessor/custom/CustomPostProcessor.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace ltc;

class PipelineTest : public ::testing::Test {
protected:
    void SetUp() override {
        PostProcessorRegistry::instance().registerPost("custom",
            []{ return std::make_unique<CustomPostProcessor>(); });
    }
};

TEST_F(PipelineTest, DxfEndToEnd) {
    TubeDocument doc;
    doc.profile.type = ProfileType::Round;
    doc.profile.outerRadius = 30.0;
    doc.profile.length = 1000.0;
    doc.profile.wallThickness = 2.0;

    // Simulate DXF import: one circular contour
    doc.importedGeom.source = ImportSource::DXF;
    Contour2D circle;
    int N = 36;
    for (int i = 0; i < N; i++) {
        double a = 2.0 * M_PI * i / N;
        circle.points.push_back({100.0 + 10.0 * std::cos(a),
                                  50.0 + 10.0 * std::sin(a)});
    }
    circle.isClosed = true;
    doc.importedGeom.dxfCutContours = {circle};

    doc.params.kerf.width = 0.2;
    doc.params.cutting.feedrate = 3000.0;
    doc.params.cutting.power = 1000.0;
    doc.machine.type = MachineType::XA;
    doc.machine.xAxis.maxVelocity = 20000.0;
    doc.machine.aAxis.maxVelocity = 36000.0;
    doc.selectedPostName = "custom";

    // Run full pipeline
    PipelineRunner runner;
    runner.rebuildFrom(doc, PipelineStage::Import);

    // Verify all stages ran
    for (int i = 0; i < 8; i++) {
        EXPECT_TRUE(doc.pipelineState.isValid(static_cast<PipelineStage>(i)))
            << "Stage " << i << " not valid";
    }

    // Verify outputs
    EXPECT_FALSE(doc.features.features.empty());
    EXPECT_FALSE(doc.toolpaths.paths.empty());
    EXPECT_FALSE(doc.machinePaths.paths.empty());
    EXPECT_FALSE(doc.gcode.isEmpty());
    EXPECT_NE(doc.gcode.content.find("G1"), std::string::npos);
    EXPECT_NE(doc.gcode.content.find("M2"), std::string::npos);  // LinuxCNC program end
}

#ifdef LTC_HAS_OCCT
// Part vẽ parametric (ống tròn + lỗ) → pipeline → G-code. Cần OCCT (OcctPartBuilder).
TEST_F(PipelineTest, DrawnPartEndToEnd) {
    TubeDocument doc;
    doc.profile.type = ProfileType::Round;
    doc.profile.outerRadius = 40.0;
    doc.profile.length = 1000.0;
    doc.profile.wallThickness = 2.0;

    // Vẽ part: ống tròn + 1 lỗ tròn
    doc.importedGeom.source = ImportSource::Drawn;
    PartDrawSpec spec;
    spec.profile = doc.profile;
    HoleSpec h; h.kind = HoleSpec::Round; h.x = 500.0; h.a = 0.0; h.diameter = 20.0;
    spec.holes.push_back(h);
    doc.importedGeom.drawSpec = spec;

    doc.params.kerf.width = 0.2;
    doc.params.cutting.feedrate = 3000.0;
    doc.params.cutting.power = 1000.0;
    doc.machine.type = MachineType::XA;
    doc.machine.xAxis.maxVelocity = 20000.0;
    doc.machine.aAxis.maxVelocity = 36000.0;
    doc.selectedPostName = "custom";

    PipelineRunner runner;
    runner.rebuildFrom(doc, PipelineStage::Import);

    // Part vẽ đi hết pipeline → có feature (lỗ) + toolpath + G-code
    EXPECT_FALSE(doc.features.features.empty()) << "no features recognized from drawn part";
    EXPECT_FALSE(doc.toolpaths.paths.empty());
    EXPECT_FALSE(doc.gcode.isEmpty());
}
#endif

TEST_F(PipelineTest, IncrementalRebuild) {
    TubeDocument doc;
    doc.profile.type = ProfileType::Round;
    doc.profile.outerRadius = 25.0;
    doc.profile.length = 500.0;
    doc.profile.wallThickness = 1.5;

    doc.importedGeom.source = ImportSource::DXF;
    Contour2D square;
    square.points = {{50,20}, {70,20}, {70,40}, {50,40}};
    square.isClosed = true;
    doc.importedGeom.dxfCutContours = {square};
    doc.selectedPostName = "custom";
    doc.machine.type = MachineType::XA;
    doc.machine.xAxis.maxVelocity = 20000.0;
    doc.machine.aAxis.maxVelocity = 36000.0;
    doc.params.kerf.width = 0.2;
    doc.params.cutting.feedrate = 3000.0;
    doc.params.cutting.power = 1000.0;

    PipelineRunner runner;

    // Full build
    runner.rebuildFrom(doc, PipelineStage::Import);
    std::string gcode1 = doc.gcode.content;
    EXPECT_FALSE(gcode1.empty());

    // Change kerf → only rebuild from Compensate
    doc.params.kerf.width = 0.3;
    doc.pipelineState.invalidateFrom(PipelineStage::Compensate);
    runner.rebuildFrom(doc, PipelineStage::Compensate);

    // G-code should be different (different offset)
    EXPECT_NE(doc.gcode.content, gcode1);
    // But stages 0-2 should still be valid (not re-run)
    EXPECT_TRUE(doc.pipelineState.isValid(PipelineStage::Import));
    EXPECT_TRUE(doc.pipelineState.isValid(PipelineStage::Recognition));
    EXPECT_TRUE(doc.pipelineState.isValid(PipelineStage::Unwrap));
}
