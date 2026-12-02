#include <gtest/gtest.h>
#include "g4_producer_fixtures.h"
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <recognition/RecognitionStage.h>
#include <core/cam_path_validation.h>
#include <BRepExtrema_DistShapeShape.hxx>
#include <BRepBuilderAPI_MakeVertex.hxx>
#include <TopExp.hxx>
#include <TopoDS_Vertex.hxx>
#include <QTemporaryDir>
#include <io/QtAtomicFileStore.h>

using namespace ltc;
using namespace ltc::g4test;
namespace {
ProducerInput holeInput() {
    PartDrawSpec spec;spec.profile.outerRadius=25;spec.profile.length=200;spec.profile.wallThickness=2;
    HoleSpec hole;hole.x=100;hole.a=90;hole.diameter=10;spec.holes.push_back(hole);
    auto source=buildParametricSource(spec);source.id="part-A";
    LayerPart binding{source.id,1,0,{}};ProducerInput in;in.part.id=source.id;in.part.profile=roundProfile();
    in.part.source.holes.push_back({false,true,100,90,10,0,0});
    for(const auto &f:source.features.features) {
        const auto kind=f.isEndCut()?ContourKind::Cutoff:ContourKind::Hole;
        binding.contours.push_back({std::to_string(f.id),kind,layerId(1)});
        in.part.contours.push_back({{source.id,1,std::to_string(f.id)},kind,layerId(1),true});
    }
    qualifySourceCurves(source,binding,std::nullopt);
    for(const auto &f:source.features.features)in.curves.push_back(f.sourceCurves);
    return in;
}
ProducerInput sampled() {
    auto in=single();in.part.source.kind=CamSourceKind::Step;in.curves[0].sourceDigest=std::string(64,'a');
    in.layers[0].intent=LayerIntent::Engrave;
    in.curves[0].curves[0].geometry=SourceEdge3D{{{10,25,0},{10.5,25*std::cos(.01),25*std::sin(.01)}},
                                               {0,1},tol::chordCut/4,"circle-3d"};
    return in;
}
}

TEST(CamProducer, ThroughHole) {
    const auto in=holeInput();const auto out=produce(in);ASSERT_TRUE(out.isOk())<<out.error().message;
    ASSERT_EQ(out.value().paths.size(),in.part.contours.size());ASSERT_GT(out.value().paths.size(),2u);
    for(std::size_t i=2;i<out.value().paths.size();++i) {
        const auto &path=out.value().paths[i];EXPECT_TRUE(path.closed);EXPECT_EQ(path.contour,in.part.contours[i].ref);
        ASSERT_FALSE(path.segments.empty());
        for(const auto &s:path.segments) {
            EXPECT_TRUE(s.sourceKey.starts_with("occt:edge:"));ASSERT_TRUE(s.approximationBoundMm);
            EXPECT_LE(*s.approximationBoundMm,tol::chordCut);EXPECT_TRUE(validateChartCurve(in.part.profile,s.curve).isOk());
        }
    }
}

TEST(CamProducer, EmbeddedStepBoundedError) {
    DocumentController c;c.importStep("tests/fixtures/ltcp/g4-D50-t2-L200-hole.step");ASSERT_EQ(c.doc().library.size(),1u);
    const auto in=captured(c);const auto out=produce(in);ASSERT_TRUE(out.isOk())<<out.error().message;
    OcctTubeAnalyzer oracle;ASSERT_TRUE(oracle.loadFromFile("tests/fixtures/ltcp/g4-D50-t2-L200-hole.step"));
    ASSERT_TRUE(oracle.analyzeTube());ASSERT_TRUE(oracle.healTopology(tol::healing));
    TopTools_IndexedMapOfShape edges;TopExp::MapShapes(oracle.getNormalizedShape(),TopAbs_EDGE,edges);
    for(const auto &path:out.value().paths)for(const auto &s:path.segments) {
        ASSERT_TRUE(s.approximationBoundMm);EXPECT_LE(*s.approximationBoundMm,tol::chordCut);
        const int edgeId=std::stoi(s.sourceKey.substr(10));ASSERT_GE(edgeId,1);ASSERT_LE(edgeId,edges.Extent());
        for(const double t:{0.,.25,.5,.75,1.}) {
            const auto point=evaluateCamSurface(in.part.profile,at(s.curve,t),start(s.curve).face);ASSERT_TRUE(point.isOk());
            const auto p=point.value().position;
            BRepExtrema_DistShapeShape distance(BRepBuilderAPI_MakeVertex(gp_Pnt(p.x,p.y,p.z)).Vertex(),edges(edgeId));
            ASSERT_TRUE(distance.IsDone());EXPECT_LE(distance.Value(),*s.approximationBoundMm+tol::roundTrip);
            EXPECT_NEAR(std::hypot(p.y,p.z),25,tol::roundTrip);
        }
        const auto a=start(s.curve),b=end(s.curve);
        EXPECT_LE(std::hypot(a.chart.xMm-b.chart.xMm,a.chart.sMm-b.chart.sMm),tol::maxSegment+tol::roundTrip);
        EXPECT_NEAR(a.normalLocal.length(),1,tol::unitNormal);
    }
}

TEST(CamProducer, PortableOpenRebuildsSameRawPaths) {
    DocumentController c;c.importStep("tests/fixtures/ltcp/g4-D50-t2-L200-hole.step");ASSERT_EQ(c.doc().library.size(),1u);
    c.docMutable().library[0].geometry.originalFile="Z:/missing-original.step";
    const auto before=produce(captured(c));ASSERT_TRUE(before.isOk());
    QTemporaryDir dir;io::QtAtomicFileStore store;QString error;
    ASSERT_TRUE(c.saveProject(dir.filePath("path.ltcp"),store,&error));
    DocumentController reopened;ASSERT_TRUE(reopened.openProject(dir.filePath("path.ltcp"),store,&error));
    const auto after=produce(captured(reopened));ASSERT_TRUE(after.isOk());
    EXPECT_EQ(after.value().sourceDigest,before.value().sourceDigest);EXPECT_EQ(after.value().stamp,before.value().stamp);
    ASSERT_EQ(after.value().paths.size(),before.value().paths.size());
    for(std::size_t i=0;i<after.value().paths.size();++i) {
        EXPECT_EQ(after.value().paths[i].contour,before.value().paths[i].contour);
        EXPECT_NEAR(pathLength(after.value().paths[i]),pathLength(before.value().paths[i]),tol::roundTrip);
        EXPECT_EQ(after.value().paths[i].segments.size(),before.value().paths[i].segments.size());
    }
}

TEST(CamProducer, SampledEdgesRejectMissingBoundsParametersAndOffSurfacePoints) {
    const auto in=sampled();ASSERT_TRUE(produce(in).isOk());
    auto bad=in;std::get<SourceEdge3D>(bad.curves[0].curves[0].geometry).approximationBoundMm=0;EXPECT_TRUE(produce(bad).isErr());
    bad=in;std::get<SourceEdge3D>(bad.curves[0].curves[0].geometry).parameters={0,0};EXPECT_TRUE(produce(bad).isErr());
    bad=in;std::get<SourceEdge3D>(bad.curves[0].curves[0].geometry).samples[1].y=20;EXPECT_TRUE(produce(bad).isErr());
    bad=in;std::get<SourceEdge3D>(bad.curves[0].curves[0].geometry).parameters.clear();EXPECT_TRUE(produce(bad).isErr());
}

TEST(CamProducer, SampledSeamUnwrapUsesContinuousChartAndSeamNormals) {
    auto in=sampled();in.part.profile.seamAngleDeg=90;
    auto &edge=std::get<SourceEdge3D>(in.curves[0].curves[0].geometry);
    edge.samples={{10,25*std::sin(.01),25*std::cos(.01)},{11,-25*std::sin(.01),25*std::cos(.01)}};
    const auto out=produce(in);ASSERT_TRUE(out.isOk());const auto &s=out.value().paths[0].segments[0];
    EXPECT_NEAR(end(s.curve).chart.sMm-start(s.curve).chart.sMm,.5,tol::roundTrip);
    EXPECT_GT(start(s.curve).normalLocal.z,.99);EXPECT_GT(end(s.curve).normalLocal.z,.99);
}

TEST(CamProducer, ApproximationBudgetCannotBeInventedAfterProjection) {
    auto in=sampled();auto &e=std::get<SourceEdge3D>(in.curves[0].curves[0].geometry);
    e.approximationBoundMm=tol::chordEngrave;e.samples[1]={10.5,25*std::cos(.04),25*std::sin(.04)};
    EXPECT_TRUE(produce(in).isErr());
}

TEST(CamProducer, TinyRoundCannotProjectAxisPointsIntoInventedSurfaceNormals) {
    auto in=sampled();in.part.profile.diameterMm=.001;in.part.profile.wallMm=.0001;
    auto &edge=std::get<SourceEdge3D>(in.curves[0].curves[0].geometry);
    edge.samples={{10,0,0},{11,0,0}};edge.approximationBoundMm=.00001;
    EXPECT_TRUE(produce(in).isErr());
}

TEST(CamProducer, ThroughHoleOnCadSeamRetainsActualClosedEdgeChain) {
    PartDrawSpec spec;spec.profile.outerRadius=40;spec.profile.length=1000;spec.profile.wallThickness=2;
    HoleSpec hole;hole.x=500;hole.a=0;hole.diameter=20;spec.holes.push_back(hole);
    auto builder=GeometryFactory::createPartBuilder();auto analyzer=GeometryFactory::createTubeAnalyzer();
    ASSERT_TRUE(builder->buildInto(spec,*analyzer).isOk());ASSERT_TRUE(analyzer->healTopology(tol::healing));
    const auto loops=analyzer->getCutLoops();EXPECT_FALSE(loops.empty());
    const auto recognized=RecognitionStage{}.execute(*analyzer,spec.profile);
    ASSERT_TRUE(recognized.success)<<recognized.errorMessage;
    EXPECT_EQ(recognized.features.features.size(),2u);
    LibraryPart source;ASSERT_NO_THROW(source=buildParametricSource(spec));source.id="part-A";
    ProducerInput input;input.part.id=source.id;input.part.profile=roundProfile();
    input.part.profile.diameterMm=80;input.part.profile.lengthMm=1000;
    LayerPart binding{source.id,1,0,{}};
    for(const auto &feature:source.features.features) {
        const auto kind=feature.isEndCut()?ContourKind::Cutoff:ContourKind::Hole;
        binding.contours.push_back({std::to_string(feature.id),kind,layerId(1)});
        input.part.contours.push_back({{source.id,1,std::to_string(feature.id)},kind,layerId(1),true});
    }
    qualifySourceCurves(source,binding,std::nullopt);
    for(const auto &feature:source.features.features)input.curves.push_back(feature.sourceCurves);
    const auto out=produce(input);ASSERT_TRUE(out.isOk())<<out.error().message;
    ASSERT_EQ(out.value().paths.size(),4u);
    for(const auto &path:out.value().paths)EXPECT_TRUE(path.closed);
}
