#include <gtest/gtest.h>
#include "g4_producer_fixtures.h"
#include <core/cam_path_validation.h>
#include <QTemporaryDir>
#include <io/QtAtomicFileStore.h>
#include <limits>

using namespace ltc;
using namespace ltc::g4test;

TEST(CamProducer, RoundCutoffs) {
    DocumentController c; ASSERT_TRUE(c.createCircle(50,200,2));
    const auto in=captured(c); const auto out=produce(in); ASSERT_TRUE(out.isOk());
    ASSERT_EQ(out.value().paths.size(),2u);
    for(std::size_t i=0;i<2;++i) {
        const auto &p=out.value().paths[i]; EXPECT_TRUE(p.closed); ASSERT_EQ(p.segments.size(),1u);
        EXPECT_EQ(p.contour,in.part.contours[i].ref); EXPECT_EQ(p.layerId,layerId(1));
        EXPECT_NEAR(pathLength(p),50*std::acos(-1.),tol::roundTrip);
        const auto a=start(p.segments[0].curve); EXPECT_DOUBLE_EQ(a.chart.xMm,i?200:0);
        EXPECT_NEAR(a.normalLocal.y,1,tol::unitNormal); EXPECT_NEAR(a.normalLocal.z,0,tol::unitNormal);
        EXPECT_EQ(p.segments[0].role,CamPathRole::Cut); EXPECT_FALSE(p.segments[0].approximationBoundMm);
    }
    EXPECT_EQ(out.value().stamp.partId,in.part.id); EXPECT_EQ(out.value().layerRevision,7u);
    EXPECT_EQ(out.value().stamp.contourIds,(std::vector<std::string>{"1","2"}));
    EXPECT_FALSE(out.value().producerSignature.empty());
}

TEST(CamProducer, SharpRectangleFaceSplit) {
    auto in=single(rectangleProfile()); in.layers[0].intent=LayerIntent::Engrave;
    in.curves[0].curves[0].geometry=SourceLine2D{{25,-10},{25,210}};
    const auto out=produce(in); ASSERT_TRUE(out.isOk()); const auto &p=out.value().paths[0];
    EXPECT_FALSE(p.closed); ASSERT_EQ(p.segments.size(),6u);
    const std::vector<CamFace> faces{CamFace::Left,CamFace::Bottom,CamFace::Right,CamFace::Top,CamFace::Left,CamFace::Bottom};
    for(std::size_t i=0;i<faces.size();++i) {
        const auto &s=p.segments[i]; EXPECT_EQ(start(s.curve).face,faces[i]); EXPECT_EQ(end(s.curve).face,faces[i]);
        EXPECT_TRUE(validateChartCurve(in.part.profile,s.curve).isOk());
        EXPECT_EQ(s.sourceKey,"source:1");
        if(i) EXPECT_NEAR(start(s.curve).chart.sMm,end(p.segments[i-1].curve).chart.sMm,tol::roundTrip);
    }
    EXPECT_NEAR(pathLength(p),220,tol::roundTrip);
    EXPECT_NEAR(end(p.segments[0].curve).normalLocal.z,-1,tol::unitNormal);
    EXPECT_NEAR(start(p.segments[1].curve).normalLocal.y,-1,tol::unitNormal);
}

TEST(CamProducer, RectangleAndSquareCutoffsUseActualPerimeter) {
    for(auto kind:{CamProfileKind::Rectangle,CamProfileKind::Square}) {
        auto profile=rectangleProfile(); profile.kind=kind;if(kind==CamProfileKind::Square)profile.heightMm=60;
        auto in=single(profile); in.part.contours[0].kind=ContourKind::Cutoff;
        in.curves[0].curves[0].geometry=SourceLine2D{{0,0},{0,2*(profile.widthMm+profile.heightMm)}};
        const auto out=produce(in); ASSERT_TRUE(out.isOk());const auto &p=out.value().paths[0];
        EXPECT_TRUE(p.closed);EXPECT_EQ(p.segments.size(),4u);
        EXPECT_NEAR(pathLength(p),2*(profile.widthMm+profile.heightMm),tol::roundTrip);
    }
}

TEST(CamProducer, DxfArcNotFlattened) {
    DocumentController c;c.docMutable().profile.outerRadius=25;c.docMutable().profile.length=200;c.docMutable().profile.wallThickness=2;
    ASSERT_TRUE(c.commitImport(c.prepareDxf("tests/fixtures/ltcp/g4-line-arc-circle.dxf"),{}));
    const auto in=captured(c);const auto out=produce(in);ASSERT_TRUE(out.isOk());
    ASSERT_EQ(out.value().paths.size(),2u);const auto &arc=std::get<ChartArc>(out.value().paths[0].segments[0].curve);
    EXPECT_DOUBLE_EQ(arc.center.xMm,20);EXPECT_DOUBLE_EQ(arc.center.sMm,30);
    EXPECT_DOUBLE_EQ(arc.radiusMm,5);EXPECT_DOUBLE_EQ(arc.sweepDeg,90);
    const auto &circle=out.value().paths[1];ASSERT_EQ(circle.segments.size(),1u);
    EXPECT_DOUBLE_EQ(std::get<ChartArc>(circle.segments[0].curve).sweepDeg,360);
    EXPECT_EQ(out.value().sourceDigest,in.curves[0].sourceDigest);
}

TEST(CamProducer, OpenEngraveAndAssignedIntent) {
    auto in=single();in.layers[0].intent=LayerIntent::Engrave;
    const auto out=produce(in);ASSERT_TRUE(out.isOk()); const auto &p=out.value().paths[0];
    EXPECT_FALSE(p.closed);ASSERT_EQ(p.segments.size(),1u);EXPECT_EQ(p.intent,LayerIntent::Engrave);
    EXPECT_EQ(p.segments[0].role,CamPathRole::Engrave);EXPECT_NEAR(pathLength(p),10,tol::roundTrip);
    in.layers[0].intent=LayerIntent::Cut;EXPECT_TRUE(produce(in).isErr());
}

TEST(CamProducer, NoAbsentCraftDefaults) {
    DocumentController c;ASSERT_TRUE(c.createCircle(50,200,2));const auto in=captured(c);
    const auto before=in.part;const auto out=produce(in);ASSERT_TRUE(out.isOk());
    EXPECT_EQ(in.part,before);
    for(const auto &p:out.value().paths) {
        EXPECT_EQ(p.segments.size(),1u);EXPECT_NEAR(pathLength(p),roundPerimeter,tol::roundTrip);
        for(const auto &s:p.segments)EXPECT_EQ(s.role,CamPathRole::Cut);
    }
}

TEST(CamProducer, RejectsInvalidClosedProfileAndUnsupportedSeam) {
    for(auto kind:{CamProfileKind::Ellipse,CamProfileKind::Stadium}) {
        auto in=single();in.part.profile.kind=kind;const auto out=produce(in);
        ASSERT_TRUE(out.isErr());EXPECT_EQ(out.error().code,CamPathIssue::InvalidGeometry);
    }
    auto in=single();in.part.profile.cornerRadiusMm=.0005;EXPECT_TRUE(produce(in).isErr());
    in=single(rectangleProfile());in.part.profile.seamAngleDeg=1;EXPECT_TRUE(produce(in).isErr());
}

TEST(CamProducer, RejectsMissingMixedStaleAndDuplicateSources) {
    auto in=single();in.layers[0].intent=LayerIntent::Engrave;
    auto bad=in;bad.curves.clear();EXPECT_TRUE(produce(bad).isErr());
    bad=in;bad.curves[0].contour.partId="other";EXPECT_TRUE(produce(bad).isErr());
    bad=in;++bad.curves[0].contour.epoch;EXPECT_TRUE(produce(bad).isErr());
    bad=in;bad.curves.push_back(bad.curves[0]);EXPECT_TRUE(produce(bad).isErr());
    bad=in;bad.part.contours.push_back(bad.part.contours[0]);EXPECT_TRUE(produce(bad).isErr());
    bad=in;bad.part.contours[0].layerId="missing";EXPECT_TRUE(produce(bad).isErr());
    bad=in;bad.curves[0].curves[0].sourceKey.clear();EXPECT_TRUE(produce(bad).isErr());
    bad=in;bad.layers.push_back(bad.layers[0]);EXPECT_TRUE(produce(bad).isErr());
}

TEST(CamProducer, DisabledContourEmitsNoPathOrInventedLink) {
    auto in=single();in.part.contours[0].enabled=false;in.curves.clear();
    const auto out=produce(in);ASSERT_TRUE(out.isOk());EXPECT_TRUE(out.value().paths.empty());
}

TEST(CamProducer, RejectsDiscontinuityAndMalformedArc) {
    auto in=single();in.layers[0].intent=LayerIntent::Engrave;
    in.curves[0].curves.push_back({"source:2","",SourceLine2D{{50,10},{60,10}}});
    EXPECT_TRUE(produce(in).isErr());
    in=single();in.layers[0].intent=LayerIntent::Engrave;
    in.curves[0].curves[0].geometry=SourceArc2D{{15,20},{10,25},{10,20},5,-90};
    EXPECT_TRUE(produce(in).isErr());
    in.curves[0].curves[0].geometry=SourceLine2D{{10,10},{std::nan(""),10}};EXPECT_TRUE(produce(in).isErr());
}

TEST(CamProducer, PreservesMajorArcWindingSeamAndCanonicalCwCircle) {
    auto in=single();in.layers[0].intent=LayerIntent::Engrave;
    in.part.profile.seamAngleDeg=90;
    in.curves[0].curves[0].geometry=SourceArc2D{{15,roundPerimeter-2},{10,roundPerimeter-7},{10,roundPerimeter-2},5,270};
    auto out=produce(in);ASSERT_TRUE(out.isOk());const auto &arc=std::get<ChartArc>(out.value().paths[0].segments[0].curve);
    EXPECT_DOUBLE_EQ(arc.sweepDeg,270);EXPECT_DOUBLE_EQ(arc.center.sMm,roundPerimeter-2);
    in.curves[0].curves[0].geometry=SourceArc2D{{15,20},{15,20},{10,20},5,-360};
    out=produce(in);ASSERT_TRUE(out.isOk());ASSERT_EQ(out.value().paths[0].segments.size(),2u);
    for(const auto &s:out.value().paths[0].segments)EXPECT_DOUBLE_EQ(std::get<ChartArc>(s.curve).sweepDeg,-180);
}

TEST(CamProducer, RectangleArcsSplitAtInteriorFaceCrossings) {
    auto in=single(rectangleProfile());in.layers[0].intent=LayerIntent::Engrave;
    in.curves[0].curves[0].geometry=SourceArc2D{{25,58},{15,58},{20,58},5,180};
    const auto out=produce(in);ASSERT_TRUE(out.isOk());const auto &p=out.value().paths[0];
    EXPECT_NEAR(pathLength(p),5*std::acos(-1.),tol::roundTrip);
    EXPECT_EQ(p.segments.size(),3u);
    for(const auto &s:p.segments)EXPECT_TRUE(validateChartCurve(in.part.profile,s.curve).isOk());
}

TEST(CamProducer, ImportedDigestMustBeConsistentAndParametricHasNone) {
    auto in=single();in.layers[0].intent=LayerIntent::Engrave;in.part.source.kind=CamSourceKind::Dxf;
    EXPECT_TRUE(produce(in).isErr());in.curves[0].sourceDigest=std::string(64,'a');
    auto out=produce(in);ASSERT_TRUE(out.isOk());EXPECT_EQ(out.value().sourceDigest,in.curves[0].sourceDigest);
    in.part.source.kind=CamSourceKind::Parametric;EXPECT_TRUE(produce(in).isErr());
}

TEST(CamProducer, RawStagePreservesCommittedCraftForLaterComposition) {
    DocumentController c;ASSERT_TRUE(c.createCircle(50,200,2));auto in=captured(c);
    const auto raw=produce(in);ASSERT_TRUE(raw.isOk());in.part.craftRevision=4;
    in.part.craft.contours["1"].lead=LeadIntent{};const auto out=produce(in);ASSERT_TRUE(out.isOk());
    EXPECT_EQ(out.value().stamp.craftRevision,4u);
    EXPECT_NEAR(pathLength(out.value().paths[0]),pathLength(raw.value().paths[0]),tol::roundTrip);
    EXPECT_EQ(out.value().paths[0].segments.size(),1u);
}

TEST(CamProducer, MissingEnabledPathErrorIdentifiesQualifiedContour) {
    auto in=single();in.curves.clear();const auto out=produce(in);ASSERT_TRUE(out.isErr());
    EXPECT_EQ(out.error().code,CamPathIssue::MissingPath);
    EXPECT_NE(out.error().path.find("/part-A/contours/loop"),std::string::npos);
}

TEST(CamProducer, RectangleReverseCrossingsKeepOneSidedNormalsAndSourceIdentity) {
    auto in=single(rectangleProfile());in.layers[0].intent=LayerIntent::Engrave;
    in.curves[0].curves[0].geometry=SourceLine2D{{25,210},{25,-10}};
    const auto out=produce(in);ASSERT_TRUE(out.isOk());const auto &path=out.value().paths[0];
    ASSERT_EQ(path.segments.size(),6u);EXPECT_NEAR(pathLength(path),220,tol::roundTrip);
    EXPECT_EQ(start(path.segments.front().curve).face,CamFace::Bottom);
    EXPECT_EQ(end(path.segments.back().curve).face,CamFace::Left);
    for(const auto &s:path.segments)EXPECT_TRUE(validateChartCurve(in.part.profile,s.curve).isOk());
}

TEST(CamProducer, ExcessiveWindingAndAmbiguousSharpCornerReject) {
    auto in=single(rectangleProfile());in.layers[0].intent=LayerIntent::Engrave;
    in.curves[0].curves[0].geometry=SourceLine2D{{10,0},{10,1.e12}};
    auto out=produce(in);ASSERT_TRUE(out.isErr());EXPECT_EQ(out.error().code,CamPathIssue::LimitExceeded);
    in.curves[0].curves[0].geometry=SourceLine2D{{10,60},{20,60}};
    EXPECT_TRUE(produce(in).isErr());
}
