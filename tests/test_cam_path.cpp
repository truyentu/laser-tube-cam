#include <gtest/gtest.h>
#include <core/cam_path_validation.h>
#include <core/tolerances.h>
#include <limits>
#include "g4_path_fixtures.h"

using namespace ltc;
using namespace ltc::g4test;

namespace {
void expectValid(const CamProfile &p, const ChartCurve &curve) {
    const auto out = validateChartCurve(p, curve);
    ASSERT_TRUE(out.isOk()) << (out.isErr() ? out.error().message : "");
    EXPECT_TRUE(out.value());
}
void expectInvalid(const CamProfile &p, const ChartCurve &curve, CamPathIssue code) {
    const auto out = validateChartCurve(p, curve);
    ASSERT_TRUE(out.isErr());
    EXPECT_EQ(out.error().code, code);
    EXPECT_FALSE(out.error().path.empty());
    EXPECT_FALSE(out.error().message.empty());
}
} // namespace

TEST(CamPath, AcceptsRoundLineWithVaryingSurfaceNormal) {
    expectValid(roundProfile(), ChartLine{roundNode(10, 0), roundNode(10, roundPerimeter / 4)});
}

TEST(CamPath, AcceptsFullCircumferenceWithoutCollapsingCoincidentXyz) {
    expectValid(roundProfile(), ChartLine{roundNode(10, 0), roundNode(10, roundPerimeter)});
}

TEST(CamPath, RejectsDegenerateAndNonFiniteLine) {
    expectInvalid(roundProfile(), ChartLine{roundNode(10, 0), roundNode(10, 0)}, CamPathIssue::InvalidGeometry);
    auto end = roundNode(20, 0); end.chart.xMm = std::nan("");
    expectInvalid(roundProfile(), ChartLine{roundNode(10, 0), end}, CamPathIssue::InvalidGeometry);
}

TEST(CamPath, RejectsInvalidNormal) {
    for (const Vec3 bad : {Vec3{}, Vec3{0, 2, 0}, Vec3{0, -1, 0},
                           Vec3{1, 0, 0}, Vec3{0, std::nan(""), 0}}) {
        auto start = roundNode(10, 0); start.normalLocal = bad;
        expectInvalid(roundProfile(), ChartLine{start, roundNode(20, 0)}, CamPathIssue::InvalidNormal);
    }
}

TEST(CamPath, NormalValidationKeepsEndpointAndFieldPath) {
    auto curve = quarterArc(); curve.end.normalLocal = {};
    const auto out = validateChartCurve(roundProfile(), curve);
    ASSERT_TRUE(out.isErr());
    EXPECT_EQ(out.error().code, CamPathIssue::InvalidNormal);
    EXPECT_EQ(out.error().path, "/curve/end/normalLocal");
}

TEST(CamPath, QuarterArcIsValidAndDoesNotMutatePayload) {
    const auto arc = quarterArc();
    expectValid(roundProfile(), arc);
    EXPECT_DOUBLE_EQ(arc.center.xMm, 10);
    EXPECT_DOUBLE_EQ(arc.radiusMm, 5);
    EXPECT_DOUBLE_EQ(arc.sweepDeg, 90);
}

TEST(CamPath, ArcMajorAndSeam) {
    auto arc = quarterArc();
    arc.end = roundNode(10, 15); arc.sweepDeg = 270;
    expectValid(roundProfile(), arc);
    arc.sweepDeg = -90;
    expectValid(roundProfile(), arc);
    arc.sweepDeg = 90;
    expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
    arc = {roundNode(15, roundPerimeter - 1), roundNode(10, roundPerimeter + 4),
           {10, roundPerimeter - 1}, 5, 90};
    expectValid(roundProfile(), arc);
    arc.end.chart.sMm -= roundPerimeter;
    expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
}

TEST(CamPath, PositiveFullCircleIsCanonicalAndClockwiseCanSplit) {
    auto arc = quarterArc(); arc.end = arc.start; arc.sweepDeg = 360;
    expectValid(roundProfile(), arc);
    arc.sweepDeg = -360;
    expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
    arc.sweepDeg = -180; arc.end = roundNode(5, 20);
    expectValid(roundProfile(), arc);
    arc.start = arc.end; arc.end = roundNode(15, 20);
    expectValid(roundProfile(), arc);
}

TEST(CamPath, RejectsInvalidRadiusSweepCenterAndEndpoints) {
    for (const double radius : {0., -5., std::numeric_limits<double>::infinity()}) {
        auto arc = quarterArc(); arc.radiusMm = radius;
        expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
    }
    for (const double sweep : {0., 361., -361., std::nan("")}) {
        auto arc = quarterArc(); arc.sweepDeg = sweep;
        expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
    }
    auto arc = quarterArc(); arc.radiusMm = 6;
    expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
    arc = quarterArc(); arc.center.sMm = std::nan("");
    expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
    arc = quarterArc(); arc.end = roundNode(10, 26);
    expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
    arc = quarterArc(); arc.end = arc.start;
    expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
}

TEST(CamPath, RejectsFiniteArithmeticOverflow) {
    auto arc = quarterArc(); arc.center.xMm = -std::numeric_limits<double>::max();
    arc.start.chart.xMm = std::numeric_limits<double>::max();
    expectInvalid(roundProfile(), arc, CamPathIssue::InvalidArc);
}

TEST(CamPath, TinyArcStillRequiresDefinedEndpointRadiusDirections) {
    const double radius = tol::roundTrip / 2;
    const ChartArc small{roundNode(10 + radius, 20), roundNode(10 + radius, 20),
                         {10, 20}, radius, 360};
    expectValid(roundProfile(), small);
    auto bad = small;
    bad.start = bad.end = roundNode(10, 20);
    expectInvalid(roundProfile(), bad, CamPathIssue::InvalidArc);
    bad = small;
    bad.end = roundNode(10, 20);
    expectInvalid(roundProfile(), bad, CamPathIssue::InvalidArc);
}

TEST(CamPath, RectangleRequiresExplicitFaceAndSplitsAtCorner) {
    const auto p = rectangleProfile();
    expectValid(p, ChartLine{bottomNode(10, 15), bottomNode(10, 60)});
    SurfaceNode rightStart{{10, 60}, {0, 0, 1}, CamFace::Right};
    SurfaceNode rightEnd{{10, 70}, {0, 0, 1}, CamFace::Right};
    expectValid(p, ChartLine{rightStart, rightEnd});
    expectInvalid(p, ChartLine{bottomNode(10, 15), rightEnd}, CamPathIssue::InvalidGeometry);
    auto noFace = bottomNode(10, 15); noFace.face.reset();
    expectInvalid(p, ChartLine{noFace, bottomNode(20, 15)}, CamPathIssue::InvalidGeometry);
}

TEST(CamPath, RectangleRejectsWholeTurnEvenWhenEndpointsShareFace) {
    expectInvalid(rectangleProfile(), ChartLine{bottomNode(10, 15), bottomNode(10, 215)},
                  CamPathIssue::InvalidGeometry);
    expectValid(rectangleProfile(), ChartLine{bottomNode(10, -185), bottomNode(20, -180)});
}

TEST(CamPath, RectangleArcWithinFaceRetainsAnalyticPrimitive) {
    const ChartArc arc{bottomNode(15, 30), bottomNode(10, 35), {10, 30}, 5, 90};
    expectValid(rectangleProfile(), arc);
}

TEST(CamPath, RectangleArcBulgeCannotLeaveFaceWithValidEndpoints) {
    const ChartArc arc{bottomNode(51, 30), bottomNode(51, 30), {20, 30}, 31, 360};
    expectInvalid(rectangleProfile(), arc, CamPathIssue::InvalidGeometry);
}

TEST(CamPath, RectangleMajorArcChecksInteriorExtremaNotChord) {
    const ChartArc small{bottomNode(25, 55), bottomNode(20, 50), {20, 55}, 5, 270};
    expectValid(rectangleProfile(), small);
    const ChartArc bulge{bottomNode(26, 55), bottomNode(20, 49), {20, 55}, 6, 270};
    expectInvalid(rectangleProfile(), bulge, CamPathIssue::InvalidGeometry);
}

TEST(CamPath, UnsupportedProfileIsNotAcceptedByValidEndpoints) {
    auto p = roundProfile(); p.kind = static_cast<CamProfileKind>(99);
    expectInvalid(p, quarterArc(), CamPathIssue::UnsupportedProducer);
}
