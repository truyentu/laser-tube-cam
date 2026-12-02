#include <gtest/gtest.h>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <core/part_draw_spec.h>
#include <core/cam_path_validation.h>
#include <limits>
#include "g4_path_fixtures.h"

using namespace ltc;
using namespace ltc::g4test;

namespace {
CamProfile openProfile(CamProfileKind kind) {
    CamProfile p; p.kind=kind; p.widthMm=50; p.heightMm=50;
    p.wallMm=5; p.cornerRadiusMm=3; p.lengthMm=300;
    if(kind==CamProfileKind::Channel){p.widthMm=80;p.heightMm=40;p.cornerRadiusMm=4;}
    if(kind==CamProfileKind::HBeam){p.widthMm=100;p.heightMm=100;p.wallMm=8;p.webThicknessMm=6;p.cornerRadiusMm=5;}
    return p;
}
}
TEST(CamSurface, Wave1BOpenSpansDomainsAndStockKeys) {
    for(auto kind:{CamProfileKind::Angle,CamProfileKind::Channel,CamProfileKind::HBeam}) {
        auto p=openProfile(kind);
        ASSERT_TRUE(camIsOpenProfile(p)); EXPECT_TRUE(camHasSharpCorners(p));
        auto span=camProfilePerimeter(p); ASSERT_TRUE(span.isOk());
        EXPECT_DOUBLE_EQ(span.value(),kind==CamProfileKind::Angle?100:kind==CamProfileKind::Channel?160:284);
        p.cornerRadiusMm=-1; EXPECT_TRUE(camProfilePerimeter(p).isErr());
        p=openProfile(kind); p.wallMm=kind==CamProfileKind::HBeam?50:kind==CamProfileKind::Channel?40:50;
        EXPECT_TRUE(camProfilePerimeter(p).isErr());
    }
    PartDrawSpec s; s.profile.type=ProfileType::Angle;s.profile.width=50;s.profile.height=50;
    s.profile.wallThickness=5;s.profile.cornerRadius=3;s.profile.length=300;
    EXPECT_EQ(stockSectionKey(s.profile),"angle/50/50/3/5"); EXPECT_TRUE(s.isValid());
    s.profile.type=ProfileType::Channel;s.profile.width=80;s.profile.height=40;s.profile.cornerRadius=4;
    EXPECT_EQ(stockSectionKey(s.profile),"channel/80/40/4/5"); EXPECT_TRUE(s.isValid());
    s.profile.type=ProfileType::HBeam;s.profile.width=100;s.profile.height=100;s.profile.wallThickness=8;
    s.profile.webThickness=6;s.profile.cornerRadius=5;
    EXPECT_EQ(stockSectionKey(s.profile),"hbeam/100/100/5/8/6"); EXPECT_TRUE(s.isValid());
    s.beginMiterDeg=80;s.endMiterDeg=-80; EXPECT_FALSE(s.isValid());
}
TEST(CamSurface, Wave1BNonPeriodicExplicitFacesAndVerticalNormals) {
    struct FaceSample {CamProfileKind kind;CamFace face;double s;Vec3 pos,normal;};
    const FaceSample samples[]={
        {CamProfileKind::Angle,CamFace::Left,10,{20,15,-25},{0,0,-1}},
        {CamProfileKind::Angle,CamFace::Bottom,60,{20,-25,-15},{0,-1,0}},
        {CamProfileKind::Channel,CamFace::Left,10,{20,-10,-40},{0,0,-1}},
        {CamProfileKind::Channel,CamFace::Top,60,{20,20,-20},{0,1,0}},
        {CamProfileKind::Channel,CamFace::Right,130,{20,10,40},{0,0,1}},
        {CamProfileKind::HBeam,CamFace::Top,10,{20,50,-40},{0,1,0}},
        {CamProfileKind::HBeam,CamFace::Bottom,110,{20,-50,40},{0,-1,0}},
        {CamProfileKind::HBeam,CamFace::Web,210,{20,-32,3},{0,0,1}}};
    for(const auto &sample:samples) {
        auto p=openProfile(sample.kind);auto v=evaluateCamSurface(p,{20,sample.s},sample.face);
        ASSERT_TRUE(v.isOk()); EXPECT_LT((v.value().position-sample.pos).length(),1e-9);
        EXPECT_LT((v.value().normal-sample.normal).length(),1e-12); EXPECT_DOUBLE_EQ(v.value().normal.x,0);
        EXPECT_TRUE(evaluateCamSurface(p,{20,sample.s},{}).isErr());
    }
    auto p=openProfile(CamProfileKind::Angle);
    EXPECT_TRUE(evaluateCamStockSurface(p,{20,-25},CamFace::Left).isOk());
    EXPECT_TRUE(evaluateCamStockSurface(p,{20,-25.01},CamFace::Left).isErr());
    EXPECT_TRUE(evaluateCamStockSurface(p,{20,125},CamFace::Bottom).isOk());
    EXPECT_TRUE(evaluateCamStockSurface(p,{20,150},CamFace::Bottom).isErr());
    EXPECT_TRUE(evaluateCamSurface(p,{20,150},CamFace::Left).isErr());
    SurfaceNode a{{20,0},{0,0,-1},CamFace::Left},b{{20,50},{0,0,-1},CamFace::Left};
    EXPECT_TRUE(validateChartCurve(p,ChartLine{a,b}).isOk());
    b.chart.sMm=100;EXPECT_TRUE(validateChartCurve(p,ChartLine{a,b}).isErr());
    p=openProfile(CamProfileKind::HBeam);
    EXPECT_TRUE(evaluateCamStockSurface(p,{20,199},CamFace::Web).isErr());
    EXPECT_TRUE(evaluateCamStockSurface(p,{20,285},CamFace::Web).isErr());
}
TEST(CamSurface, Wave1BAngleMiterUsesMaterialPolygonRatherThanEmptyQuadrant) {
    auto p=openProfile(CamProfileKind::Angle);p.widthMm=80;p.heightMm=60;p.wallMm=4;
    p.beginMiterDeg=-45;p.beginBevelDeg=-45;p.endMiterDeg=30;p.endBevelDeg=30;
    const Vec3 vertices[]={{0,30,-40},{0,30,-36},{0,-26,-36},{0,-26,40},{0,-30,40},{0,-30,-40}};
    double lo=1e9,hi=-1e9;
    for(auto v:vertices){auto bounds=camEndBounds(p,v.y,v.z);lo=std::min(lo,bounds.first);hi=std::max(hi,bounds.second);}
    EXPECT_NEAR(lo,0,1e-9);EXPECT_NEAR(hi,axialEnvelopeMaxMm(p),1e-9);
    EXPECT_NEAR(camSectionSupport(p,1,1),14,1e-9);
}

TEST(CamSurface, Wave1ASmoothProfilesHaveContinuousTransverseNormals) {
    for (auto kind : {CamProfileKind::Square,CamProfileKind::Rectangle,
                       CamProfileKind::Ellipse,CamProfileKind::Stadium}) {
        auto p=rectangleProfile(); p.kind=kind; p.widthMm=80;
        p.heightMm=kind==CamProfileKind::Square?80:40;
        p.cornerRadiusMm=kind==CamProfileKind::Ellipse?0:kind==CamProfileKind::Stadium?20:5;
        const auto perimeter=camProfilePerimeter(p); ASSERT_TRUE(perimeter.isOk());
        for(int i=0;i<=256;++i) {
            const double s=perimeter.value()*i/256;
            const auto v=evaluateCamSurface(p,{100,s},std::nullopt); ASSERT_TRUE(v.isOk());
            EXPECT_DOUBLE_EQ(v.value().normal.x,0);
            EXPECT_NEAR(v.value().normal.length(),1,1e-12);
            const auto next=evaluateCamSurface(p,{100,s+1e-7},std::nullopt); ASSERT_TRUE(next.isOk());
            EXPECT_LT((v.value().normal-next.value().normal).length(),1e-6);
        }
    }
}

TEST(CamSurface, Wave1AMiterDatumEnvelopeAndBounds) {
    auto p=roundProfile(); p.diameterMm=100; p.beginMiterDeg=45; p.endMiterDeg=30;
    EXPECT_NEAR(axialEnvelopeMaxMm(p),250+50/std::sqrt(3.),1e-9);
    const auto end=camEndBounds(p,50,0);
    EXPECT_NEAR(end.first,100,1e-9); EXPECT_NEAR(end.second,250+50/std::sqrt(3.),1e-9);
    auto v=evaluateCamSurface(p,{100,0},std::nullopt); ASSERT_TRUE(v.isOk());
    EXPECT_DOUBLE_EQ(v.value().normal.x,0);
    EXPECT_FALSE(camPointInsideEndBounds(p,{0,50,0}));
    EXPECT_TRUE(camPointInsideEndBounds(p,{100,50,0}));
    EXPECT_TRUE(evaluateCamSurface(p,{-3,0},std::nullopt).isOk());
    EXPECT_TRUE(evaluateCamSurface(p,{300,0},std::nullopt).isOk());
    p.lengthMm=20; p.beginMiterDeg=60; p.endMiterDeg=-60;
    EXPECT_TRUE(evaluateCamSurface(p,{10,0},std::nullopt).isErr());
}

TEST(CamSurface, Wave1AEllipseQuarterAndUnwrappedNormalAngle) {
    auto p=rectangleProfile(); p.kind=CamProfileKind::Ellipse; p.widthMm=40; p.heightMm=20;
    auto v=evaluateCamSurface(p,{10,96.88448220547676/4},std::nullopt); ASSERT_TRUE(v.isOk());
    EXPECT_NEAR(v.value().position.y,0,1e-9); EXPECT_NEAR(v.value().position.z,20,1e-9);
    EXPECT_NEAR(v.value().normal.z,1,1e-12); EXPECT_NEAR(v.value().aDeg,90,1e-9);
}

TEST(CamSurface, Wave1AEllipseAllQuadrantLandmarks) {
    auto p=rectangleProfile(); p.kind=CamProfileKind::Ellipse;p.widthMm=80;p.heightMm=40;
    const double perimeter=193.76896441095352;
    const Vec3 points[]={{100,20,0},{100,0,40},{100,-20,0},{100,0,-40},{100,20,0}};
    for(int i=0;i<=4;++i) {
        auto v=evaluateCamSurface(p,{100,i*perimeter/4},{});ASSERT_TRUE(v.isOk());
        EXPECT_LT((v.value().position-points[i]).length(),1e-9) << "quadrant " << i;
    }
}

namespace {
void expectVector(const Vec3 &actual, const Vec3 &expected) {
    EXPECT_NEAR(actual.x, expected.x, tol::roundTrip);
    EXPECT_NEAR(actual.y, expected.y, tol::roundTrip);
    EXPECT_NEAR(actual.z, expected.z, tol::roundTrip);
}
void expectSurfaceError(const CamProfile &p, ChartPoint point,
                        std::optional<CamFace> face, CamPathIssue code) {
    const auto out = evaluateCamSurface(p, point, face);
    ASSERT_TRUE(out.isErr());
    EXPECT_EQ(out.error().code, code);
    EXPECT_FALSE(out.error().path.empty());
    EXPECT_FALSE(out.error().message.empty());
}
} // namespace

TEST(CamSurface, RoundQuarterNormal) {
    const auto out = evaluateCamSurface(roundProfile(), {10, roundPerimeter / 4}, std::nullopt);
    ASSERT_TRUE(out.isOk());
    expectVector(out.value().position, {10, 0, 25});
    expectVector(out.value().normal, {0, 0, 1});
    EXPECT_NEAR(out.value().normal.length(), 1, tol::parallel);
    EXPECT_NEAR(out.value().aDeg, 90, tol::parallel);
}

TEST(CamSurface, RoundSeamChangesSurfaceButNotChartAngle) {
    auto p = roundProfile();
    p.seamAngleDeg = 90;
    const auto out = evaluateCamSurface(p, {10, 0}, std::nullopt);
    ASSERT_TRUE(out.isOk());
    expectVector(out.value().position, {10, 0, 25});
    expectVector(out.value().normal, {0, 0, 1});
    EXPECT_NEAR(out.value().aDeg, 0, tol::parallel);
}

TEST(CamSurface, RoundPreservesNegativeAndMultipleWinding) {
    for (const double turns : {-2.75, -.75, .25, 3.25}) {
        SCOPED_TRACE(turns);
        const auto out = evaluateCamSurface(roundProfile(), {-3, turns * roundPerimeter}, std::nullopt);
        ASSERT_TRUE(out.isOk());
        expectVector(out.value().position, {-3, 0, 25});
        expectVector(out.value().normal, {0, 0, 1});
        EXPECT_NEAR(out.value().aDeg, turns * 360, tol::parallel);
    }
}

TEST(CamSurface, RectangleFourFacesNonSquare) {
    struct Sample { double s; Vec3 point, normal; };
    const Sample cases[] = {
        {15, {10, -20, -15}, {0, -1, 0}},
        {70, {10, -10, 30}, {0, 0, 1}},
        {115, {10, 20, 15}, {0, 1, 0}},
        {170, {10, 10, -30}, {0, 0, -1}}};
    for (const auto &sample : cases) {
        SCOPED_TRACE(sample.s);
        const auto out = evaluateCamSurface(rectangleProfile(), {10, sample.s}, std::nullopt);
        ASSERT_TRUE(out.isOk());
        expectVector(out.value().position, sample.point);
        expectVector(out.value().normal, sample.normal);
        EXPECT_NEAR(out.value().aDeg, sample.s * 1.8, tol::parallel);
    }
}

TEST(CamSurface, SquareUsesWidthAlongZAndHeightAlongY) {
    auto p = rectangleProfile();
    p.kind = CamProfileKind::Square;
    p.heightMm = 60;
    const auto out = evaluateCamSurface(p, {10, 75}, CamFace::Right);
    ASSERT_TRUE(out.isOk());
    expectVector(out.value().position, {10, -15, 30});
    expectVector(out.value().normal, {0, 0, 1});
}

TEST(CamSurface, SharpCornerNeedsFace) {
    for (const double s : {0., 60., 100., 160., 200., -200.})
        expectSurfaceError(rectangleProfile(), {10, s}, std::nullopt, CamPathIssue::InvalidGeometry);
}

TEST(CamSurface, CornerHasCoincidentPositionAndOneSidedNormals) {
    const auto bottom = evaluateCamSurface(rectangleProfile(), {10, 60}, CamFace::Bottom);
    const auto right = evaluateCamSurface(rectangleProfile(), {10, 60}, CamFace::Right);
    ASSERT_TRUE(bottom.isOk());
    ASSERT_TRUE(right.isOk());
    expectVector(bottom.value().position, {10, -20, 30});
    expectVector(right.value().position, bottom.value().position);
    expectVector(bottom.value().normal, {0, -1, 0});
    expectVector(right.value().normal, {0, 0, 1});
}

TEST(CamSurface, RectangularSeamHasBottomAndLeftNormalsAcrossTurns) {
    for (const double s : {-200., 0., 200., 600.}) {
        const auto bottom = evaluateCamSurface(rectangleProfile(), {10, s}, CamFace::Bottom);
        const auto left = evaluateCamSurface(rectangleProfile(), {10, s}, CamFace::Left);
        ASSERT_TRUE(bottom.isOk());
        ASSERT_TRUE(left.isOk());
        expectVector(left.value().position, {10, -20, -30});
        expectVector(bottom.value().position, left.value().position);
        expectVector(left.value().normal, {0, 0, -1});
        EXPECT_NEAR(left.value().aDeg, s * 1.8, tol::parallel);
    }
}

TEST(CamSurface, RejectsWrongOrUnknownFace) {
    expectSurfaceError(rectangleProfile(), {10, 15}, CamFace::Top, CamPathIssue::InvalidGeometry);
    expectSurfaceError(rectangleProfile(), {10, 15}, static_cast<CamFace>(99), CamPathIssue::InvalidGeometry);
    expectSurfaceError(roundProfile(), {10, 15}, CamFace::Bottom, CamPathIssue::InvalidGeometry);
}

TEST(CamSurface, RejectsNonFiniteChartCoordinates) {
    for (const double bad : {std::numeric_limits<double>::infinity(), std::nan("")}) {
        expectSurfaceError(roundProfile(), {bad, 0}, std::nullopt, CamPathIssue::InvalidGeometry);
        expectSurfaceError(rectangleProfile(), {10, bad}, CamFace::Bottom, CamPathIssue::InvalidGeometry);
    }
}

TEST(CamSurface, RejectsInvalidDimensionsWallAndProfileValues) {
    auto p = roundProfile();
    p.diameterMm = 0;
    expectSurfaceError(p, {10, 0}, std::nullopt, CamPathIssue::InvalidGeometry);
    p = roundProfile(); p.wallMm = 25;
    expectSurfaceError(p, {10, 0}, std::nullopt, CamPathIssue::InvalidGeometry);
    p = roundProfile(); p.lengthMm = -1;
    expectSurfaceError(p, {10, 0}, std::nullopt, CamPathIssue::InvalidGeometry);
    p = rectangleProfile(); p.widthMm = -60;
    expectSurfaceError(p, {10, 15}, std::nullopt, CamPathIssue::InvalidGeometry);
    p = rectangleProfile(); p.kind = CamProfileKind::Square;
    expectSurfaceError(p, {10, 15}, std::nullopt, CamPathIssue::InvalidGeometry);
    p = roundProfile(); p.seamAngleDeg = std::nan("");
    expectSurfaceError(p, {10, 0}, std::nullopt, CamPathIssue::InvalidGeometry);
}

TEST(CamSurface, RejectsUnsupportedProfilesWithoutCoercion) {
    for (const auto kind : {static_cast<CamProfileKind>(99)}) {
        auto p = rectangleProfile(); p.kind = kind;
        expectSurfaceError(p, {10, 15}, std::nullopt, CamPathIssue::UnsupportedProducer);
    }
    auto p = rectangleProfile(); p.seamAngleDeg = 30;
    expectSurfaceError(p, {10, 15}, std::nullopt, CamPathIssue::UnsupportedProducer);
}

TEST(CamSurface, SubToleranceCornerRadiusIsSmooth) {
    auto p = rectangleProfile();
    p.cornerRadiusMm = tol::coincident / 2;
    EXPECT_TRUE(evaluateCamSurface(p, {10, 15}, std::nullopt).isOk());
}

TEST(CamSurface, RejectsOverflowInsteadOfReturningNonFiniteValue) {
    auto p = rectangleProfile(); p.widthMm = std::numeric_limits<double>::max();
    expectSurfaceError(p, {10, 15}, std::nullopt, CamPathIssue::InvalidGeometry);
    expectSurfaceError(roundProfile(), {10, std::numeric_limits<double>::max()},
                       std::nullopt, CamPathIssue::InvalidGeometry);
}

TEST(CamSurface, EvaluatesProfileExtensionForLeadsWithoutClampingX) {
    for (const double x : {-3., 203.}) {
        const auto out = evaluateCamSurface(roundProfile(), {x, 0}, std::nullopt);
        ASSERT_TRUE(out.isOk());
        expectVector(out.value().position, {x, 25, 0});
    }
}
