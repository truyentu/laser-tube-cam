// C187: Cutoff extended compensation uses innerWallProjection envelope when present (OD30x1.5 90 deg saddle -> 6.538 mm).
#include <gtest/gtest.h>
#include "g4_craft_fixtures.h"
#include <core/cam_surface.h>
#include <cmath>
#include <numbers>

using namespace ltc;
using namespace ltc::g4crafttest;

TEST(C187CutoffExtended, Od30Wall1_5Saddle90ShiftsPeakTo6_54MmInnerWall) {
    CamProfile p;
    p.kind = CamProfileKind::Circle;
    p.diameterMm = 30.0;
    p.wallMm = 1.5;
    p.lengthMm = 300.0;
    const double Ro = 15.0;
    const double Ri = 13.5;
    const double Rm = 15.0; // equal-diameter 90 deg saddle
    const double perim = 2.0 * std::numbers::pi * Ro;

    constexpr int N = 120;
    std::vector<Vec2> outerPts;
    std::vector<Vec2> innerPts;
    outerPts.reserve(N + 1);
    innerPts.reserve(N + 1);
    for (int i = 0; i <= N; ++i) {
        const double beta = 2.0 * std::numbers::pi * i / static_cast<double>(N);
        const double s = beta * Ro;
        // Saddle at End A (x near 0, scrap side is -x -> cutoffScrapSign < 0):
        // Outer generator hits mother cylinder at x_O = Rm - sqrt(max(0, Rm^2 - (Ro*sin(beta))^2)) -> wait:
        // depth into body measured from tip (x=0 at beta=0 -> x = sqrt(Rm^2 - (r*sin(beta))^2) shifted so tip at 0):
        // At beta = 0: z_O = Rm = 15, z_I = Rm = 15.
        // At beta = 90 deg: z_O = 0, z_I = sqrt(15^2 - 13.5^2) = 6.53835 mm!
        // Measuring axial coordinate X from the deepest tip at x = 0 (valley deeper into body = larger X):
        // Actually for End A (x near 0, body in +x, scrap in -x): scrap = -1, -scrap = +1.
        // MaxCutting chooses max(+x_O, +x_I) = deeper into body (+x).
        const double zO = std::sqrt(std::max(0.0, Rm * Rm - std::pow(Ro * std::sin(beta), 2)));
        const double zI = std::sqrt(std::max(0.0, Rm * Rm - std::pow(Ri * std::sin(beta), 2)));
        outerPts.push_back({zO, s});
        innerPts.push_back({zI, s});
    }

    std::vector<SourceCurveGeometry> curves;
    curves.reserve(N);
    for (int i = 0; i < N; ++i) {
        curves.push_back(SourceLine2D{outerPts[i], outerPts[i + 1]});
    }

    auto f = fixture(curves, ContourKind::Cutoff, p);
    f.raw.paths[0].innerWallProjection = innerPts;

    CompensationIntent comp;
    comp.distance = 0.0;
    comp.allowExtended = true;
    comp.extendedMode = ExtendedCompensationMode::MaxCutting;
    intent(f).compensation = comp;

    const auto r = applyCamCraft(f.part, f.raw);
    ASSERT_TRUE(r.isOk()) << r.error().message;

    // Inspect compensated axial coordinate near beta = 90 deg (s = perim / 4)
    double xAtBeta90 = -1e9;
    const double s90 = 0.25 * perim;
    for (const auto &seg : r.value().paths[0].segments) {
        for (const auto &n : {first(seg.curve), last(seg.curve)}) {
            double ds = std::abs(std::fmod(n.chart.sMm + perim, perim) - s90);
            if (ds < 0.8) xAtBeta90 = std::max(xAtBeta90, n.chart.xMm);
            EXPECT_LT(std::abs(n.normalLocal.x), 1e-9);
        }
    }
    const double expectedInner = std::sqrt(15.0 * 15.0 - 13.5 * 13.5); // 6.538348 mm
    EXPECT_NEAR(xAtBeta90, expectedInner, 0.05)
        << "Cutoff extended MaxCutting must shift beta=90 deg from outer 0.0 mm to inner wall 6.538 mm";
}

TEST(C187CutoffExtended, EmptyInnerProjectionKeepsExistingFlatEndBoundsBehavior) {
    auto f = cutoff(0.0);
    ASSERT_TRUE(f.raw.paths[0].innerWallProjection.empty());
    CompensationIntent comp;
    comp.distance = 0.0;
    comp.allowExtended = true;
    comp.extendedMode = ExtendedCompensationMode::MaxCutting;
    intent(f).compensation = comp;
    const auto r = applyCamCraft(f.part, f.raw);
    ASSERT_TRUE(r.isOk()) << r.error().message;
    EXPECT_NEAR(start(r.value()).xMm, 0.0, 1e-4);
}

TEST(C187CutoffExtended, DuplicateSeamYValuesCollapseToExtremeDepth) {
    CamProfile p; p.kind = CamProfileKind::Circle; p.diameterMm = 30.0; p.wallMm = 1.5; p.lengthMm = 300.0;
    const double perim = 2.0 * std::numbers::pi * 15.0;
    std::vector<SourceCurveGeometry> curves;
    for (int i = 0; i < 36; ++i) curves.push_back(SourceLine2D{{0.0, perim * i / 36.0}, {0.0, perim * (i + 1) / 36.0}});
    auto f = fixture(curves, ContourKind::Cutoff, p);
    // Seam y=0 appears twice (x=1.0 and x=8.0) plus y=perim (x=2.0): MaxCutting must pick extreme x=8.0 at seam.
    f.raw.paths[0].innerWallProjection = {{1.0, 0.0}, {8.0, 0.0}, {4.0, 0.5 * perim}, {2.0, perim}};
    CompensationIntent comp; comp.distance = 0.0; comp.allowExtended = true; comp.extendedMode = ExtendedCompensationMode::MaxCutting;
    intent(f).compensation = comp;
    const auto r = applyCamCraft(f.part, f.raw);
    ASSERT_TRUE(r.isOk()) << r.error().message;
    double xAtSeam = -1e9;
    for (const auto &seg : r.value().paths[0].segments) {
        for (const auto &n : {first(seg.curve), last(seg.curve)}) {
            double s = std::fmod(n.chart.sMm + perim, perim);
            if (s < 0.2 || s > perim - 0.2) xAtSeam = std::max(xAtSeam, n.chart.xMm);
        }
    }
    EXPECT_NEAR(xAtSeam, 8.0, 0.05);
}

TEST(C187CutoffExtended, CircularSeamWraparoundNearZeroCollapsesToExtremeDepth) {
    CamProfile p; p.kind = CamProfileKind::Circle; p.diameterMm = 30.0; p.wallMm = 1.5; p.lengthMm = 300.0;
    const double perim = 2.0 * std::numbers::pi * 15.0;
    std::vector<SourceCurveGeometry> curves;
    // Non-degenerate 36-segment closed loop shifted so vertex 0 sits at y = -0.0005 (wraps to perim - 0.0005).
    for (int i = 0; i < 36; ++i) {
        curves.push_back(SourceLine2D{{0.0, -0.0005 + perim * i / 36.0}, {0.0, -0.0005 + perim * (i + 1) / 36.0}});
    }
    auto f = fixture(curves, ContourKind::Cutoff, p);
    // {8.0, 0.0} wraps to dedup.front() (y=0.0) while {2.0, -0.0005} wraps to dedup.back() (y=perim-0.0005);
    // circular distance 0.0005 <= tol::coincident (0.001) MUST merge both into extreme x=8.0 across the seam.
    f.raw.paths[0].innerWallProjection = {{8.0, 0.0}, {8.0, 0.25 * perim}, {4.0, 0.5 * perim}, {8.0, 0.75 * perim}, {2.0, -0.0005}};
    CompensationIntent comp; comp.distance = 0.0; comp.allowExtended = true; comp.extendedMode = ExtendedCompensationMode::MaxCutting;
    intent(f).compensation = comp;
    const auto r = applyCamCraft(f.part, f.raw);
    ASSERT_TRUE(r.isOk()) << r.error().message;
    double minXAtSeam = 1e9;
    int seamHits = 0;
    for (const auto &seg : r.value().paths[0].segments) {
        for (const auto &n : {first(seg.curve), last(seg.curve)}) {
            double s = std::fmod(std::fmod(n.chart.sMm, perim) + perim, perim);
            if (s < 0.05 || s > perim - 0.05) {
                minXAtSeam = std::min(minXAtSeam, n.chart.xMm);
                ++seamHits;
            }
        }
    }
    ASSERT_GT(seamHits, 0);
    EXPECT_NEAR(minXAtSeam, 8.0, 0.05) << "Wraparound seam point {2.0, -0.0005} must collapse with {8.0, 0.0} to 8.0";
}
