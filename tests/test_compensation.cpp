#include <gtest/gtest.h>
#include "g4_craft_fixtures.h"
#include <core/cam_surface.h>

TEST(CompensationWave2A, ShiftAndRoundAreAppliedBeforeOtherCraft) {
    using namespace ltc::g4crafttest;
    auto f=square();intent(f).move=ltc::MoveIntent{3,6};
    intent(f).compensation=ltc::CompensationIntent{2,ltc::CompensationSide::Outward};
    intent(f).compensation->corner=ltc::CompensationCorner::Round;
    const auto r=ltc::applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());
    EXPECT_NEAR(start(r.value()).xMm,23,1e-9);
    int arcs=0;for(const auto &s:r.value().paths[0].segments)if(std::holds_alternative<ltc::ChartArc>(s.curve))++arcs;
    EXPECT_EQ(arcs,4);
}

TEST(CompensationWave2A, ObliqueWallEnvelopeUsesInnerProjectionAtZeroKerf) {
    using namespace ltc;using namespace ltc::g4crafttest;
    auto p=roundProfile();p.kind=CamProfileKind::Rectangle;p.widthMm=p.heightMm=80;p.wallMm=6;
    for(int samples:{128,255,512}) {
    std::vector<Vec2> polygon;
    for(int i=0;i<samples;++i) {
        const double a=i*2*std::numbers::pi/samples;
        polygon.push_back({100+10*std::sqrt(2.)*std::cos(a),40+10*std::sin(a)});
    }
    std::vector<SourceCurveGeometry> curves;
    for(std::size_t i=0;i<polygon.size();++i)curves.push_back(SourceLine2D{polygon[i],polygon[(i+1)%polygon.size()]});
    auto f=fixture(curves,ContourKind::Hole,p);
    for(auto v:polygon)f.raw.paths[0].innerWallProjection.push_back({v.x-6,v.y});
    CompensationIntent c;c.allowExtended=true;
    for(auto mode:{ExtendedCompensationMode::MaxCutting,ExtendedCompensationMode::MinCutting}) for(double kerf:{0.,.5}) {
        SCOPED_TRACE("samples="+std::to_string(samples)+" kerf="+std::to_string(kerf)+" mode="+std::to_string(static_cast<int>(mode)));
        c.distance=kerf;
        c.extendedMode=mode;intent(f).compensation=c;
        const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk())<<r.error().message;
        double lo=1e9,hi=-1e9;
        for(const auto &s:r.value().paths[0].segments)for(auto n:{first(s.curve),last(s.curve)}) {
            lo=std::min(lo,n.chart.xMm);hi=std::max(hi,n.chart.xMm);
            EXPECT_LT(std::abs(n.normalLocal.x),1e-9);EXPECT_NEAR(n.normalLocal.length(),1,1e-6);
        }
        if(kerf==0)EXPECT_NEAR(hi-lo,20*std::sqrt(2.)+(mode==ExtendedCompensationMode::MaxCutting?6:-6),.05);
    }
    }
}
#include <compensation/CompensationStage.h>
#include <geometry/api/GeometryFactory.h>
#include <core/cut_side.h>
#include <core/tolerances.h>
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

    // Bán kính trung bình của path trong không gian UV quanh tâm (cx, cv).
    // Chỉ tính điểm Cut để lead-in/lead-out không làm lệch số đo.
    double meanRadiusUV(const Toolpath& path, double cx, double cv) const {
        double sum = 0.0;
        int n = 0;
        for (const auto& cl : path.points) {
            if (cl.pointType != CLPoint::Cut) continue;
            const double v = cl.a / 360.0 * profile.perimeter();
            sum += std::hypot(cl.x - cx, v - cv);
            n++;
        }
        return n > 0 ? sum / n : 0.0;
    }

    // Lỗ tròn bán kính 10 tại (100,50) trong UV. parentId >= 0 → isInner() == true.
    CutFeature makeHoleFeature(int id, int parentId, FeatureType type) {
        CutFeature f;
        f.id = id;
        f.type = type;
        f.isThrough = true;
        f.isClosed = true;
        f.parentId = parentId;
        int N = 36;
        for (int i = 0; i < N; i++) {
            double a = 2.0 * M_PI * i / N;
            f.boundary2D.points.push_back({100 + 10 * std::cos(a), 50 + 10 * std::sin(a)});
        }
        f.boundary2D.isClosed = true;
        return f;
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

TEST_F(CompensationTest, HoleOffsetsInwardByHalfKerf) {
    // Lỗ: phế là slug bên trong contour → toolpath phải NHỎ HƠN biên thiết kế
    // đúng kerf/2. Đây chính là test mà code cũ fail — nó offset RA NGOÀI.
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, 7, FeatureType::CircularHole));

    params.cutSide = CutSide::Auto;
    params.leadInOut.leadInType = LeadInOutParams::None;   // tách khỏi lead-in
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));
    const double before = meanRadiusUV(toolpaths.paths[0], 100, 50);

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    const double after = meanRadiusUV(result.compensatedPaths.paths[0], 100, 50);

    EXPECT_NEAR(before, 10.0, tol::gapClose);
    EXPECT_NEAR(after, 10.0 - params.kerf.width / 2.0, tol::gapClose);
    EXPECT_LT(after, before);
}

TEST_F(CompensationTest, EndCutOffsetsOutwardByHalfKerf) {
    // End cut: phế là remnant → offset RA NGOÀI, ngược dấu với lỗ.
    // Fixture vẫn là contour tròn (end cut thật là vòng quanh ống) — ở đây chỉ
    // kiểm tra DẤU của offset, không mô phỏng hình học end cut thật.
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, -1, FeatureType::StraightEndCut));

    params.cutSide = CutSide::Auto;
    params.leadInOut.leadInType = LeadInOutParams::None;
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));
    const double before = meanRadiusUV(toolpaths.paths[0], 100, 50);

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    const double after = meanRadiusUV(result.compensatedPaths.paths[0], 100, 50);

    EXPECT_NEAR(after, 10.0 + params.kerf.width / 2.0, tol::gapClose);
    EXPECT_GT(after, before);
}

TEST_F(CompensationTest, UserOverrideFlipsOffsetDirection) {
    // Cùng một lỗ, user chọn Outer → phải offset ra ngoài thay vì vào trong.
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, 7, FeatureType::CircularHole));

    params.cutSide = CutSide::Outer;
    params.leadInOut.leadInType = LeadInOutParams::None;
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    const double after = meanRadiusUV(result.compensatedPaths.paths[0], 100, 50);
    EXPECT_NEAR(after, 10.0 + params.kerf.width / 2.0, tol::gapClose);
}

TEST_F(CompensationTest, EngraveGeometryUnchanged) {
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, 7, FeatureType::Engrave));

    params.cutSide = CutSide::Auto;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));
    const double before = meanRadiusUV(toolpaths.paths[0], 100, 50);

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    EXPECT_FALSE(result.compensatedPaths.paths[0].isCompensated);
    EXPECT_NEAR(meanRadiusUV(result.compensatedPaths.paths[0], 100, 50), before,
                tol::coincident);
}

TEST_F(CompensationTest, HolePiercePointLiesInsideHole) {
    // Điểm mồi phải nằm TRONG lỗ (vùng phế). Mồi vào phần giữ lại sẽ làm hỏng
    // cạnh thành phẩm: lỗ mồi rộng hơn kerf, xỉ bám, vùng ảnh hưởng nhiệt rộng.
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, 7, FeatureType::CircularHole));

    params.cutSide = CutSide::Auto;
    params.leadInOut.leadInType = LeadInOutParams::Line;
    params.leadInOut.leadInLength = 3.0;
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    ASSERT_EQ(result.compensatedPaths.paths.size(), 1u);
    const auto& pts = result.compensatedPaths.paths[0].points;
    ASSERT_FALSE(pts.empty());
    ASSERT_EQ(pts[0].pointType, CLPoint::Pierce);

    // Bán kính lỗ sau bù = 10 - kerf/2 = 9.9. Điểm mồi phải nằm trong lỗ, tức
    // bán kính nhỏ hơn bán kính contour. Đây là assertion cốt lõi của test.
    const double pierceV = pts[0].a / 360.0 * profile.perimeter();
    const double pierceR = std::hypot(pts[0].x - 100.0, pierceV - 50.0);
    const double contourR = 10.0 - params.kerf.width / 2.0;

    EXPECT_LT(pierceR, contourR);

    // Độ dài lead-in đúng bằng leadInLength. Đo khoảng cách pierce→entry chứ
    // KHÔNG so bán kính: contour là đa giác 36 cạnh nên pháp tuyến dây cung lệch
    // 5° so với hướng xuyên tâm, làm pierceR != contourR - leadInLength
    // (lệch ~0.016mm — đúng về hình học, không phải lỗi).
    ASSERT_GE(pts.size(), 2u);
    ASSERT_EQ(pts[1].pointType, CLPoint::LeadIn);
    const double entryV = pts[1].a / 360.0 * profile.perimeter();
    EXPECT_NEAR(std::hypot(pts[0].x - pts[1].x, pierceV - entryV),
                params.leadInOut.leadInLength, tol::coincident);
}

TEST_F(CompensationTest, EndCutPiercePointLiesOutside) {
    FeatureList features;
    features.features.push_back(makeHoleFeature(1, -1, FeatureType::StraightEndCut));

    params.cutSide = CutSide::Auto;
    params.leadInOut.leadInType = LeadInOutParams::Line;
    params.leadInOut.leadInLength = 3.0;
    params.leadInOut.leadOutType = LeadInOutParams::None;

    ToolpathSet toolpaths;
    toolpaths.paths.push_back(makeCirclePath(100, 50, 10, 1));

    CompensationStage stage;
    auto result = stage.execute(toolpaths, features, params, profile, *curveOps);

    const auto& pts = result.compensatedPaths.paths[0].points;
    ASSERT_FALSE(pts.empty());
    ASSERT_EQ(pts[0].pointType, CLPoint::Pierce);

    const double pierceV = pts[0].a / 360.0 * profile.perimeter();
    const double pierceR = std::hypot(pts[0].x - 100.0, pierceV - 50.0);
    const double contourR = 10.0 + params.kerf.width / 2.0;

    EXPECT_GT(pierceR, contourR);
}
