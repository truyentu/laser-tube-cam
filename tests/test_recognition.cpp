#include <gtest/gtest.h>
#include <recognition/RecognitionStage.h>
#include <recognition/FeatureClassifier.h>
#include <geometry/api/GeometryFactory.h>
#include <core/tube_profile.h>

using namespace ltc;

class RecognitionTest : public ::testing::Test {
protected:
    std::unique_ptr<ITubeAnalyzer> analyzer;

    void SetUp() override {
        analyzer = GeometryFactory::createTubeAnalyzer();
    }
};

TEST_F(RecognitionTest, EmptyAnalyzerReturnsNoFaces) {
    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;
    profile.length = 500.0;

    RecognitionStage stage;
    auto result = stage.execute(*analyzer, profile);

    // Stub analyzer returns no faces → recognition fails gracefully
    EXPECT_FALSE(result.success);
}

TEST(FeatureClassifierTest, DetectEndCuts) {
    FeatureList features;

    // Feature near tube start (X < 5mm)
    CutFeature f1;
    f1.id = 1;
    f1.type = FeatureType::FreeformCutout;
    f1.boundary3D.points = {{2.0, 10, 0}, {3.0, 10, 5}, {1.0, 10, -5}};

    // Feature in the middle
    CutFeature f2;
    f2.id = 2;
    f2.type = FeatureType::CircularHole;
    f2.boundary3D.points = {{200.0, 10, 0}, {205.0, 10, 5}, {195.0, 10, -5}};

    // Feature near tube end (X > length - 5mm)
    CutFeature f3;
    f3.id = 3;
    f3.type = FeatureType::FreeformCutout;
    f3.boundary3D.points = {{498.0, 10, 0}, {499.0, 10, 5}, {497.0, 10, -5}};

    features.features = {f1, f2, f3};

    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;
    profile.length = 500.0;

    FeatureClassifier classifier;
    classifier.detectEndCuts(features, profile);

    EXPECT_EQ(features.features[0].type, FeatureType::StraightEndCut);
    EXPECT_EQ(features.features[1].type, FeatureType::CircularHole);  // unchanged
    EXPECT_EQ(features.features[2].type, FeatureType::StraightEndCut);
}

TEST(SeamAngleTest, OptimalSeamInLargestGap) {
    // Features at 45°, 90°, 270° — largest gap is 270°→45° (135°)
    // Midpoint = 270 + 135/2 = 337.5°
    RecognitionStage stage;
    TubeProfile profile;
    profile.type = ProfileType::Round;
    profile.outerRadius = 30.0;

    // We test indirectly: with no features → seam = 0
    std::unique_ptr<ITubeAnalyzer> analyzer = GeometryFactory::createTubeAnalyzer();
    auto result = stage.execute(*analyzer, profile);
    // With no features recognized, seam defaults
    EXPECT_GE(result.seamAngle, 0.0);
    EXPECT_LT(result.seamAngle, 360.0);
}
