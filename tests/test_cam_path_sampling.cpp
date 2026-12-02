#include <core/cam_path_sampling.h>
#include "g4_path_fixtures.h"
#include <gtest/gtest.h>
#include <cmath>
#include <limits>

using namespace ltc;

TEST(CamPathSampling, Wave1ASmallFilletsBoundTransverseChordDeflection) {
    auto p=g4test::rectangleProfile(); p.cornerRadiusMm=.1;
    auto node=[&](double s){ auto v=evaluateCamSurface(p,{100,s},{}); return SurfaceNode{{100,s},v.value().normal,{}}; };
    CamPathSegment segment{ChartLine{node(59.8),node(59.8+.1*std::numbers::pi/2)},CamPathRole::Cut,"fillet",{}};
    auto samples=sampleCamSegment(p,segment,LayerIntent::Cut,10000); ASSERT_TRUE(samples.isOk());
    EXPECT_GE(samples.value().nodes.size(),3u);
}

TEST(CamPathSampling, SamplesArcEndpointAndFiniteUnitNormals) {
    const auto out = sampleCamSegment(ltc::g4test::roundProfile(),
                                      {ltc::g4test::quarterArc(), CamPathRole::Cut, "arc", {}},
                                      LayerIntent::Cut, 10000);
    ASSERT_TRUE(out.isOk());
    ASSERT_GE(out.value().nodes.size(), 2u);
    const auto &last = out.value().nodes.back();
    EXPECT_NEAR(last.position.x, 10.0, 1e-3);
    EXPECT_NEAR(last.position.y, 25.0 * std::cos(1.0), 1e-3);
    EXPECT_NEAR(last.position.z, 25.0 * std::sin(1.0), 1e-3);
    for (const auto &node : out.value().nodes) {
        EXPECT_TRUE(std::isfinite(node.position.x));
        EXPECT_TRUE(std::isfinite(node.position.y));
        EXPECT_TRUE(std::isfinite(node.position.z));
        EXPECT_NEAR(node.normal.length(), 1.0, 1e-9);
    }
}

TEST(CamPathSampling, CountMatchesSampleAndRejectsZeroBudget) {
    const CamPathSegment segment{ChartLine{g4test::roundNode(10, 0),
                                           g4test::roundNode(10, 100)},
                                 CamPathRole::Engrave, "line", {}};
    const auto count = countCamSegmentSamples(g4test::roundProfile(), segment,
                                              LayerIntent::Engrave, 10000);
    ASSERT_TRUE(count.isOk());
    const auto sampled = sampleCamSegment(g4test::roundProfile(), segment,
                                          LayerIntent::Engrave, 10000);
    ASSERT_TRUE(sampled.isOk());
    EXPECT_EQ(sampled.value().nodes.size(), count.value());
    EXPECT_TRUE(countCamSegmentSamples(g4test::roundProfile(), segment,
                                       LayerIntent::Engrave, 0).isErr());
}

TEST(CamPathSampling, RejectsNonFiniteCurveAndBudgetOverflow) {
    auto segment = CamPathSegment{ChartLine{g4test::roundNode(0, 0),
                                            g4test::roundNode(0, 1)},
                                  CamPathRole::Cut, "bad", {}};
    std::get<ChartLine>(segment.curve).end.chart.xMm = std::numeric_limits<double>::quiet_NaN();
    EXPECT_TRUE(sampleCamSegment(g4test::roundProfile(), segment,
                                 LayerIntent::Cut, 10000).isErr());
    segment = {ChartLine{g4test::roundNode(0, 0), g4test::roundNode(0, 100)},
               CamPathRole::Cut, "budget", {}};
    EXPECT_TRUE(sampleCamSegment(g4test::roundProfile(), segment,
                                 LayerIntent::Cut, 1).isErr());
}
