#include <gtest/gtest.h>
#include "g4_producer_fixtures.h"
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <core/cam_path_validation.h>
#include <core/cam_job_consumer.h>
#include <io/LtcpAuthoring.h>
#include <ui/PortableProjectRestore.h>
#include <wrapping/DxfWrapStage.h>
#include <io/QtAtomicFileStore.h>
#include <QTemporaryDir>
#include <set>
#include <core/process_differentiation.h>
#ifdef LTC_HAS_OCCT
#include <geometry/occt/OcctPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <STEPControl_Writer.hxx>
#endif

using namespace ltc;
using namespace ltc::g4test;

TEST(CamProducerWave1B, OpenRawAndProcessDifferentiationHaveNonPeriodicVerticalPaths) {
    for(auto kind:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam})
    for(bool miter:{false,true}) {
        PartDrawSpec s;s.profile.type=kind;s.profile.width=kind==ProfileType::HBeam?100:80;
        s.profile.height=kind==ProfileType::Angle?60:kind==ProfileType::Channel?40:100;
        s.profile.wallThickness=kind==ProfileType::HBeam?8:5;s.profile.webThickness=kind==ProfileType::HBeam?6:0;
        s.profile.cornerRadius=kind==ProfileType::Angle?0:5;s.profile.length=250;
        s.beginMiterDeg=miter?30:0;s.endMiterDeg=miter?45:0;
        auto in=wave1aInput(s);auto paths=produce(in);ASSERT_TRUE(paths.isOk())<<paths.error().message;
        EXPECT_EQ(paths.value().paths.size(),kind==ProfileType::HBeam?6:2);
        for(const auto &p:paths.value().paths) {
            EXPECT_FALSE(p.closed);
            for(const auto &segment:p.segments) {
                EXPECT_DOUBLE_EQ(start(segment.curve).normalLocal.x,0);EXPECT_TRUE(start(segment.curve).face);
                EXPECT_TRUE(validateChartCurve(in.part.profile,segment.curve).isOk());
            }
        }
        auto source=buildParametricSource(s);source.id="steel";LayerPart binding;binding.id=source.id;
        for(const auto &f:source.features.features)binding.contours.push_back({std::to_string(f.id),ContourKind::Cutoff,layerId(1),false,false,
            f.axialPosition<source.profile.length/2?CutoffEnd::Start:CutoffEnd::End});
        qualifySourceCurves(source,binding,{});ProcessLabelsConfig config;
        ASSERT_TRUE(applyProcessDifferentiation(source,binding,config));
        EXPECT_EQ(binding.contours.size(),kind==ProfileType::Angle?6:kind==ProfileType::Channel?10:14);
        EXPECT_EQ(std::count_if(binding.contours.begin(),binding.contours.end(),[](const auto &c){return c.layerId==layerId(2);}),
            kind==ProfileType::Angle?2:4);
        auto revision=source.geometryRevision;EXPECT_FALSE(applyProcessDifferentiation(source,binding,config));
        EXPECT_EQ(source.geometryRevision,revision);
        config.hBeamCustom=true;config.hBeamCoeffN=3;config.hBeamExtraXMm=2;config.angleBoundaryMm=7;
        EXPECT_TRUE(applyProcessDifferentiation(source,binding,config));
        EXPECT_EQ(binding.contours.size(),kind==ProfileType::Angle?6:kind==ProfileType::Channel?10:14);
        const auto curves=sourceCurveSnapshot(source,binding);ASSERT_TRUE(curves.isOk());
        CamPart part;part.id=source.id;part.profile=s.camProfile();part.topologyEpoch=binding.epoch;
        part.geometryRevision=source.geometryRevision;part.craft.epoch=binding.epoch;
        for(const auto &c:binding.contours)part.contours.push_back({{part.id,binding.epoch,c.localId},c.kind,c.layerId,true,c.closed,c.planar,c.cutoffEnd});
        const auto split=produceCamPaths(part,defaultCamLayers(),curves.value(),0);ASSERT_TRUE(split.isOk())<<split.error().message;
        for(auto &p:split.value().paths)EXPECT_FALSE(p.closed);
    }
}
TEST(CamProducerWave1B, ProcessLabelZonesMatchIndependentNumericOracles) {
    struct Case {ProfileType kind;double radius;ProcessLabelsConfig config;std::vector<std::pair<double,double>> thick;};
    ProcessLabelsConfig cold;cold.uBoundaryMm=12;cold.uWingMm=7;
    ProcessLabelsConfig custom;custom.hBeamCustom=true;custom.hBeamCoeffN=3;custom.hBeamExtraXMm=2;
    for(const auto &test:std::vector<Case>{{ProfileType::Angle,0,{},{{55,65}}},
        {ProfileType::Channel,4,{},{{35,50},{110,125}}},{ProfileType::Channel,0,cold,{{33,52},{108,127}}},
        {ProfileType::HBeam,5,{},{{44,56},{144,156}}},{ProfileType::HBeam,2,{},{{46,54},{146,154}}},
        {ProfileType::HBeam,5,custom,{{37.5,62.5},{137.5,162.5}}}}) {
        PartDrawSpec s;s.profile.type=test.kind;s.profile.width=test.kind==ProfileType::HBeam?100:80;
        s.profile.height=test.kind==ProfileType::Angle?60:test.kind==ProfileType::Channel?40:100;
        s.profile.wallThickness=test.kind==ProfileType::HBeam?8:5;s.profile.webThickness=6;s.profile.cornerRadius=test.radius;s.profile.length=200;
        auto source=buildParametricSource(s);source.id="labels";LayerPart binding;binding.id=source.id;
        for(auto &f:source.features.features)binding.contours.push_back({std::to_string(f.id),ContourKind::Cutoff,layerId(3),false,false,f.axialPosition<100?CutoffEnd::Start:CutoffEnd::End});
        ASSERT_TRUE(applyProcessDifferentiation(source,binding,test.config));
        std::vector<std::pair<double,double>> actual;
        for(std::size_t i=0;i<binding.contours.size();++i) {
            const auto &b=binding.contours[i];if(b.layerId==layerId(2)&&b.cutoffEnd==CutoffEnd::Start) {
                const auto &points=source.features.features[i].boundary2D.points;actual.push_back({points.front().y,points.back().y});
            }else if(b.layerId!=layerId(2))EXPECT_EQ(b.layerId,layerId(3));
        }
        ASSERT_EQ(actual.size(),test.thick.size());
        for(std::size_t i=0;i<actual.size();++i){EXPECT_NEAR(actual[i].first,test.thick[i].first,tol::roundTrip);EXPECT_NEAR(actual[i].second,test.thick[i].second,tol::roundTrip);}
    }
}

TEST(CamProducerWave1A, FiveClosedProfilesAndMiterCutoffsProduceBoundedTransversePaths) {
    for(auto kind:{ProfileType::Round,ProfileType::Square,ProfileType::Rectangular,ProfileType::Ellipse,ProfileType::Stadium}) {
        SCOPED_TRACE(static_cast<int>(kind));PartDrawSpec s;s.profile.type=kind;
        s.profile.outerRadius=50;s.profile.width=80;s.profile.height=kind==ProfileType::Square?80:40;
        s.profile.cornerRadius=kind==ProfileType::Round||kind==ProfileType::Ellipse?0:kind==ProfileType::Stadium?20:5;
        s.profile.length=200;s.profile.wallThickness=2;s.beginMiterDeg=45;s.endMiterDeg=30;
        if(kind==ProfileType::Rectangular)s.holes={{HoleSpec::Round,100,0,12,0,0,true}};
        const auto in=wave1aInput(s);const auto out=produce(in);ASSERT_TRUE(out.isOk())<<out.error().message;
        ASSERT_GE(out.value().paths.size(),2u);
        for(const auto &path:out.value().paths)for(const auto &segment:path.segments) {
            ASSERT_TRUE(validateChartCurve(in.part.profile,segment.curve).isOk());
            for(auto node:{start(segment.curve),end(segment.curve)}) {
                EXPECT_FALSE(node.face);EXPECT_DOUBLE_EQ(node.normalLocal.x,0);
                EXPECT_NEAR(node.normalLocal.length(),1,tol::unitNormal);
                if(path.contour.localId=="1"||path.contour.localId=="2") {
                    const auto point=evaluateCamSurface(in.part.profile,node.chart,std::nullopt).value().position;
                    const auto ends=camEndBounds(in.part.profile,point.y,point.z);
                    EXPECT_NEAR(point.x,path.contour.localId=="1"?ends.first:ends.second,tol::roundTrip);
                }
            }
        }
        const auto source=buildParametricSource(s);
        EXPECT_NEAR(source.profile.length,axialEnvelopeMaxMm(s.camProfile()),tol::roundTrip);
        EXPECT_EQ(std::count_if(source.features.features.begin(),source.features.features.end(),[](const auto &f){return f.isEndCut();}),2);
    }
}

#ifdef LTC_HAS_OCCT
TEST(CamProducerWave1B, ShortMiteredHBeamUsesAdjacentCapNormalForEndIdentity) {
    PartDrawSpec s;s.profile.type=ProfileType::HBeam;s.profile.width=100;s.profile.height=100;s.profile.length=120;
    s.profile.wallThickness=8;s.profile.webThickness=6;s.profile.cornerRadius=5;s.beginMiterDeg=45;
    OcctPartBuilder builder;OcctTubeAnalyzer analyzer;ASSERT_TRUE(builder.buildInto(s,analyzer).isOk());
    auto p=s.profile;p.length=axialEnvelopeMaxMm(s.camProfile());
    auto actual=analyzer.openProfileGeometry(p);ASSERT_TRUE(actual.isOk())<<actual.error();
    EXPECT_NEAR(actual.value().profile.lengthMm,120,tol::roundTrip);EXPECT_NEAR(actual.value().profile.beginMiterDeg,45,tol::angleDeg);
    EXPECT_EQ(actual.value().features.features.size(),6u);
}
TEST(CamProducerWave1B, ActualStepOpenEdgesAndClosedWebHoleKeepProvenance) {
    for(auto kind:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
        PartDrawSpec s;s.profile.type=kind;s.profile.width=100;s.profile.height=80;
        s.profile.wallThickness=8;s.profile.webThickness=6;s.profile.cornerRadius=4;s.profile.length=250;
        s.beginMiterDeg=30;s.endMiterDeg=45;
        if(kind==ProfileType::HBeam)s.holes={{HoleSpec::Round,120,90,10,0,0,true}};
        OcctPartBuilder b;OcctTubeAnalyzer a;ASSERT_TRUE(b.buildInto(s,a).isOk());
        const auto geometry=a.openProfileGeometry(TubeProfile{s.profile});ASSERT_TRUE(geometry.isOk())<<geometry.error();
        EXPECT_NEAR(geometry.value().profile.lengthMm,250,tol::roundTrip);
        QTemporaryDir dir;auto path=dir.filePath("open.step");STEPControl_Writer w;
        ASSERT_EQ(w.Transfer(a.getNormalizedShape(),STEPControl_AsIs),IFSelect_RetDone);ASSERT_EQ(w.Write(path.toStdString().c_str()),IFSelect_RetDone);
        DocumentController controller;ImportOptions options;options.isProfileSteel=true;controller.importStep(path,options);
        ASSERT_EQ(controller.doc().library.size(),1u);
        const auto input=captured(controller);const auto paths=produce(input);ASSERT_TRUE(paths.isOk())<<paths.error().message;
        EXPECT_EQ(paths.value().paths.size(),kind==ProfileType::HBeam?7:2);
        for(const auto &p:paths.value().paths){EXPECT_EQ(p.closed,p.contour.localId=="7");for(const auto &segment:p.segments){EXPECT_TRUE(segment.sourceKey.starts_with("occt:edge:"));EXPECT_DOUBLE_EQ(start(segment.curve).normalLocal.x,0);}}
        EXPECT_TRUE(controller.doc().library.front().geometry.camProfile);
    }
}
TEST(CamProducerWave1A, RoundedRectStepWithHoleHasActualProjectedCurves) {
    PartDrawSpec s;s.profile.type=ProfileType::Rectangular;s.profile.width=90;s.profile.height=50;
    s.profile.cornerRadius=5;s.profile.wallThickness=2;s.profile.length=200;
    s.holes={{HoleSpec::Round,94,0,18,0,0,true}};
    OcctPartBuilder b;OcctTubeAnalyzer a;ASSERT_TRUE(b.buildInto(s,a).isOk());
    QTemporaryDir dir;const auto path=dir.filePath("rounded-hole.step");
    STEPControl_Writer w;ASSERT_EQ(w.Transfer(a.getNormalizedShape(),STEPControl_AsIs),IFSelect_RetDone);
    ASSERT_EQ(w.Write(path.toStdString().c_str()),IFSelect_RetDone);
    DocumentController c;c.importStep(path);ASSERT_EQ(c.doc().library.size(),1u);
    const auto in=captured(c);ASSERT_EQ(in.part.source.kind,CamSourceKind::Step);
    const auto out=produce(in);ASSERT_TRUE(out.isOk())<<out.error().message;ASSERT_FALSE(out.value().paths.empty());
    for(const auto &p:out.value().paths)for(const auto &s:p.segments) {
        ASSERT_TRUE(s.approximationBoundMm);EXPECT_LE(*s.approximationBoundMm,tol::chordCut);
        EXPECT_DOUBLE_EQ(start(s.curve).normalLocal.x,0);EXPECT_FALSE(start(s.curve).face);
    }
}
#endif

TEST(CamProducer, ActualSharpParametricSourcesKeepAllFourFacesAfterOpen) {
    for(const auto kind:{CamProfileKind::Square,CamProfileKind::Rectangle}) {
        DocumentController seed;ASSERT_TRUE(seed.createCircle(50,200,2));
        auto file=seed.captureProject();auto &part=file.project.parts[0];
        part.profile=rectangleProfile();part.profile.kind=kind;
        if(kind==CamProfileKind::Square)part.profile.heightMm=60;
        TubeProfile profile;profile.type=kind==CamProfileKind::Square?ProfileType::Square:ProfileType::Rectangular;
        profile.width=part.profile.widthMm;profile.height=part.profile.heightMm;
        profile.length=200;profile.wallThickness=2;part.sectionKey=stockSectionKey(profile);
        const auto restored=reconstructPortableProject(file);
        const auto curves=sourceCurveSnapshot(restored.library[0],restored.layerProject.parts[0]);
        ASSERT_TRUE(curves.isOk());
        const auto out=produceCamPaths(part,file.project.layers,curves.value(),0);
        ASSERT_TRUE(out.isOk())<<out.error().message;ASSERT_EQ(out.value().paths.size(),2u);
        for(const auto &path:out.value().paths) {
            EXPECT_TRUE(path.closed);ASSERT_EQ(path.segments.size(),4u);
            EXPECT_NEAR(pathLength(path),2*(profile.width+profile.height),tol::roundTrip);
            std::set<CamFace> faces;
            for(const auto &segment:path.segments) {
                const auto node=start(segment.curve);ASSERT_TRUE(node.face);faces.insert(*node.face);
                EXPECT_TRUE(segment.sourceKey.starts_with("parametric:end:"));
                const auto surface=evaluateCamSurface(part.profile,node.chart,node.face);ASSERT_TRUE(surface.isOk());
                EXPECT_NEAR(node.normalLocal.length(),1,tol::unitNormal);
                EXPECT_NEAR(std::max(std::abs(surface.value().position.y)/(profile.height/2),
                                     std::abs(surface.value().position.z)/(profile.width/2)),1,tol::parallel);
            }
            EXPECT_EQ(faces.size(),4u);
        }
    }
}

TEST(CamProducer, TransformedTiledDxfArcsAreNotTransformedTwiceAcrossProfilesAndOpen) {
    for(const auto type:{ProfileType::Round,ProfileType::Square,ProfileType::Rectangular}) {
        DocumentController c;auto &profile=c.docMutable().profile;
        profile.type=type;profile.outerRadius=25;profile.width=60;
        profile.height=type==ProfileType::Square?60:40;profile.length=200;profile.wallThickness=2;
        auto prepared=c.prepareDxf("tests/fixtures/ltcp/g4-line-arc-circle.dxf");ASSERT_TRUE(prepared.success);
        prepared.source.geometry.wrapAlignment={100,10,90,2};
        prepared.source.geometry.tiling={true,70,2};
        auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(profile);
        const auto wrapped=DxfWrapStage{}.execute(prepared.source.geometry,profile,*mapper);
        ASSERT_TRUE(wrapped.success);prepared.source.features=wrapped.features;
        const auto evidence=prepared.evidence;prepared.evidence.insert(prepared.evidence.end(),evidence.begin(),evidence.end());
        ASSERT_TRUE(c.commitImport(prepared,{}));
        QTemporaryDir dir;io::QtAtomicFileStore store;QString error;
        ASSERT_TRUE(c.saveProject(dir.filePath("transformed.ltcp"),store,&error))<<error.toStdString();
        DocumentController reopened;ASSERT_TRUE(reopened.openProject(dir.filePath("transformed.ltcp"),store,&error));
        const auto input=captured(reopened);const auto out=produce(input);ASSERT_TRUE(out.isOk())<<out.error().message;
        ASSERT_EQ(out.value().paths.size(),4u);std::set<ContourRef> refs;
        for(std::size_t i=0;i<4;++i) {
            const auto &path=out.value().paths[i];EXPECT_TRUE(path.closed);EXPECT_TRUE(refs.insert(path.contour).second);
            double sweep=0;
            for(const auto &segment:path.segments) {
                if(const auto arc=std::get_if<ChartArc>(&segment.curve)) {
                    EXPECT_NEAR(arc->center.xMm,40+70.*(i/2),tol::roundTrip);
                    EXPECT_NEAR(arc->center.sMm,i%2?130:50,tol::roundTrip);
                    EXPECT_NEAR(arc->radiusMm,i%2?8:10,tol::roundTrip);sweep+=arc->sweepDeg;
                }
                EXPECT_TRUE(validateChartCurve(input.part.profile,segment.curve).isOk());
            }
            EXPECT_NEAR(sweep,i%2?360:90,tol::angleDeg);
        }
    }
}

TEST(CamProducer, ClosedEngravePreservesAssignedLayerAndRawGeometry) {
    DocumentController c;ASSERT_TRUE(c.createCircle(50,200,2));auto input=captured(c);
    input.part.contours[0].layerId=layerId(8);
    input.part.contours[1].enabled=false;
    const auto out=produce(input);ASSERT_TRUE(out.isOk());ASSERT_EQ(out.value().paths.size(),1u);
    const auto &path=out.value().paths[0];EXPECT_TRUE(path.closed);EXPECT_EQ(path.layerId,layerId(8));
    EXPECT_EQ(path.intent,LayerIntent::Engrave);EXPECT_EQ(path.segments[0].role,CamPathRole::Engrave);
    EXPECT_NEAR(pathLength(path),roundPerimeter,tol::roundTrip);
}

#ifdef LTC_HAS_OCCT
namespace {

ProducerInput smartProducerInput(const PartDrawSpec &spec) {
    auto source = buildParametricSource(spec);
    ProducerInput in;
    in.part.id = "smart-part";
    in.part.profile = camProfileFor(source.profile, source.seamAngle);
    LayerPart binding;
    binding.id = in.part.id;
    binding.epoch = in.part.topologyEpoch;
    binding.sectionKey = stockSectionKey(source.profile);
    in.part.sectionKey = binding.sectionKey;
    for (const auto &f : source.features.features) {
        const auto id = std::to_string(f.id);
        const auto kind = f.isEndCut() ? ContourKind::Cutoff
                        : (f.type == FeatureType::Mark || f.type == FeatureType::Engrave)
                              ? ContourKind::Mark
                              : ContourKind::Hole;
        const auto layer = kind == ContourKind::Mark ? layerId(8) : layerId(1);
        const auto end = f.isEndCut()
            ? (f.axialPosition <= source.profile.length * 0.5 ? CutoffEnd::Start : CutoffEnd::End)
            : CutoffEnd::Unknown;
        const bool planar = f.isEndCut() ? (f.type == FeatureType::StraightEndCut) : f.isClosed;
        in.part.contours.push_back({{in.part.id, in.part.topologyEpoch, id}, kind, layer, true, f.isClosed, planar, end});
        binding.contours.push_back({id, kind, layer, f.isClosed, planar, end});
    }
    source.id = in.part.id;
    qualifySourceCurves(source, binding, std::nullopt);
    const auto snapshot = sourceCurveSnapshot(source, binding);
    if (snapshot.isErr()) throw LayerError(snapshot.error().message);
    in.curves = snapshot.value();
    return in;
}

void expectStrictlyFourAxisPaths(const CamProfile &profile, const CamSourcePaths &paths) {
    for (const auto &path : paths.paths) {
        for (const auto &segment : path.segments) {
            ASSERT_TRUE(validateChartCurve(profile, segment.curve).isOk());
            for (const auto &node : {start(segment.curve), end(segment.curve)}) {
                EXPECT_LT(std::abs(node.normalLocal.x), 1e-9);
                EXPECT_NEAR(node.normalLocal.length(), 1.0, tol::unitNormal);
            }
        }
    }
}

} // namespace

TEST(CamProducerWave3A, SmartDrawBranchVariantsMarkAndHiddenContours) {
    PartDrawSpec base;
    base.profile.type = ProfileType::Rectangular;
    base.profile.width = 60.0;
    base.profile.height = 40.0;
    base.profile.cornerRadius = 3.0;
    base.profile.wallThickness = 2.0;
    base.profile.length = 140.0;
    base.authoredInSmartDraw = true;

    // (a) Single-wall Circle D14 hole -> 2 Cutoffs + 1 Hole = 3 contours
    {
        auto s = base;
        SmartBranchHole h;
        h.shape = BranchShapeKind::Circle;
        h.diameterMm = 14.0;
        h.throughAll = false;
        h.extrusionLengthMm = 6.0;
        h.xMm = 40.0;
        s.smartFeatures.push_back({"sf-1", "Single", false, h});
        const auto in = smartProducerInput(s);
        ASSERT_EQ(in.part.contours.size(), 3u);
        const auto out = produce(in);
        ASSERT_TRUE(out.isOk()) << out.error().message;
        ASSERT_EQ(out.value().paths.size(), 3u);
        expectStrictlyFourAxisPaths(in.part.profile, out.value());
    }

    // (b) Through-all Waist 24x12 -> 2 Cutoffs + 2 Holes = 4 contours
    {
        auto s = base;
        SmartBranchHole h;
        h.shape = BranchShapeKind::Waist;
        h.widthMm = 24.0;
        h.heightMm = 12.0;
        h.throughAll = true;
        h.xMm = 70.0;
        s.smartFeatures.push_back({"sf-2", "Waist", false, h});
        const auto in = smartProducerInput(s);
        ASSERT_EQ(in.part.contours.size(), 4u);
        const auto out = produce(in);
        ASSERT_TRUE(out.isOk()) << out.error().message;
        expectStrictlyFourAxisPaths(in.part.profile, out.value());
    }

    // (c) Oblique 30 deg Ellipse 20x12 through-all -> 2 Cutoffs + 2 Holes = 4 contours
    {
        auto s = base;
        SmartBranchHole h;
        h.shape = BranchShapeKind::Ellipse;
        h.widthMm = 20.0;
        h.heightMm = 12.0;
        h.throughAll = true;
        h.ryDeg = 30.0;
        h.xMm = 70.0;
        s.smartFeatures.push_back({"sf-3", "Ellipse", false, h});
        const auto in = smartProducerInput(s);
        ASSERT_EQ(in.part.contours.size(), 4u);
        const auto out = produce(in);
        ASSERT_TRUE(out.isOk()) << out.error().message;
        expectStrictlyFourAxisPaths(in.part.profile, out.value());
    }

    // (d) 2x2 axial/rotary array of Rectangle 12x8 R1.5 single-wall -> 2 Cutoffs + 4 Holes = 6 contours
    {
        auto s = base;
        SmartBranchHole h;
        h.shape = BranchShapeKind::Rectangle;
        h.widthMm = 12.0;
        h.heightMm = 8.0;
        h.cornerRadiusMm = 1.5;
        h.throughAll = false;
        h.extrusionLengthMm = 6.0;
        h.xMm = 40.0;
        h.arrayEnabled = true;
        h.axialCount = 2;
        h.axialPitchMm = 45.0;
        h.rotaryCount = 2;
        h.rotaryStepDeg = 90.0;
        s.smartFeatures.push_back({"sf-4", "RectArray", false, h});
        const auto in = smartProducerInput(s);
        ASSERT_EQ(in.part.contours.size(), 6u);
        const auto out = produce(in);
        ASSERT_TRUE(out.isOk()) << out.error().message;
        expectStrictlyFourAxisPaths(in.part.profile, out.value());
    }

    // Out-of-tube non-intersecting branch hole -> 2 Cutoffs only
    {
        auto s = base;
        SmartBranchHole outHole;
        outHole.yMm = 500.0;
        s.smartFeatures.push_back({"sf-out", "Out", false, outHole});
        const auto source = buildParametricSource(s);
        EXPECT_EQ(source.features.features.size(), 2u);
    }

    // Mark + Hidden toggle
    {
        auto s = base;
        SmartBranchHole markHole;
        markHole.diameterMm = 14.0;
        markHole.throughAll = false;
        markHole.extrusionLengthMm = 6.0;
        markHole.isMark = true;
        markHole.xMm = 65.0;
        s.smartFeatures.push_back({"sf-mark", "Mark", false, markHole});

        const auto srcVisible = buildParametricSource(s);
        ASSERT_EQ(srcVisible.features.features.size(), 3u);
        const auto markIt = std::find_if(srcVisible.features.features.begin(), srcVisible.features.features.end(),
                                         [](const CutFeature &f) { return f.type == FeatureType::Mark; });
        ASSERT_NE(markIt, srcVisible.features.features.end());
        EXPECT_FALSE(markIt->isThrough);
        EXPECT_EQ(markIt->origin, FeatureOrigin::Drawn);

        const auto in = smartProducerInput(s);
        const auto out = produce(in);
        ASSERT_TRUE(out.isOk()) << out.error().message;
        EXPECT_EQ(std::count_if(out.value().paths.begin(), out.value().paths.end(),
                                [](const CamContourPath &p) { return p.intent == LayerIntent::Engrave; }),
                  1);
        expectStrictlyFourAxisPaths(in.part.profile, out.value());

        // Hide -> suppressed; unhide -> restored
        s.smartFeatures[0].hidden = true;
        EXPECT_EQ(buildParametricSource(s).features.features.size(), 2u);
        s.smartFeatures[0].hidden = false;
        EXPECT_EQ(buildParametricSource(s).features.features.size(), 3u);
    }
}

TEST(CamProducerWave3A, SharpVGroovePlaneCutAndArcPipeCopeRoundTripAndEvaluateCamJob) {
    PartDrawSpec spec;
    spec.profile.type = ProfileType::Rectangular;
    spec.profile.width = 60.0;
    spec.profile.height = 40.0;
    spec.profile.cornerRadius = 3.0;
    spec.profile.wallThickness = 2.0;
    spec.profile.length = 160.0;
    spec.authoredInSmartDraw = true;

    SmartPlaneCut pc;
    pc.xMm = 18.0;
    pc.rzDeg = 25.0;
    pc.cutLeftSide = true;

    SmartSharpVGroove vg;
    vg.xMm = 80.0;
    vg.vAngleDeg = 90.0;
    vg.bottomClearanceMm = 1.0;

    SmartArcEnd arc;
    arc.rightEnd = true;
    arc.radiusMm = 25.0;
    arc.penetrationMm = 15.0;

    SmartBranchHole markHole;
    markHole.diameterMm = 10.0;
    markHole.throughAll = false;
    markHole.extrusionLengthMm = 6.0;
    markHole.isMark = true;
    markHole.xMm = 30.0; // On uncut +Y top wall between PlaneCut (x=8.7) and V-groove (x=41.0)

    spec.smartFeatures = {
        {"sf-pc", "Plane cut", false, pc},
        {"sf-vg", "Sharp V-groove", false, vg},
        {"sf-arc", "Arc tube top", false, arc},
        {"sf-mk", "Mark hole", false, markHole},
    };

    DocumentController controller;
    QString error;
    ASSERT_TRUE(controller.createStandardPart(spec, &error)) << error.toStdString();
    ASSERT_EQ(controller.doc().library.size(), 1u);
    const double effectiveLength = controller.doc().library.front().profile.length;
    EXPECT_GT(effectiveLength, 90.0);
    EXPECT_LT(effectiveLength, 160.0);
    ASSERT_TRUE(controller.doc().library.front().geometry.drawSpec.has_value());
    EXPECT_DOUBLE_EQ(controller.doc().library.front().geometry.drawSpec->profile.length, 160.0);

    // Verify Mark contour is automatically bound to Layer 8 (Engrave)
    {
        const auto &bindings = controller.layerProject().parts.front().contours;
        EXPECT_EQ(std::count_if(bindings.begin(), bindings.end(),
                                [](const LayerBinding &b) {
                                    return b.kind == ContourKind::Mark && b.layerId == layerId(8);
                                }),
                  1);
    }

    ASSERT_TRUE(controller.autoNest(NestScope::All, {}, 6000.0, 10.0, 20.0, &error)) << error.toStdString();

    // Full G3 round-trip: capturePortableProject -> writeAuthoring -> readAuthoring -> reconstructPortableProject
    const auto capturedFile = controller.captureProject();
    const auto authoringJson = io::writeAuthoring(capturedFile.project);
    io::LtcpProject roundTrippedFile = capturedFile;
    roundTrippedFile.project = io::readAuthoring(authoringJson);
    const auto reconstructed = reconstructPortableProject(roundTrippedFile);
    ASSERT_EQ(reconstructed.library.size(), 1u);
    EXPECT_NEAR(reconstructed.library[0].profile.length, effectiveLength, tol::coincident);
    ASSERT_TRUE(reconstructed.library[0].geometry.drawSpec.has_value());
    EXPECT_DOUBLE_EQ(reconstructed.library[0].geometry.drawSpec->profile.length, 160.0);
    EXPECT_TRUE(reconstructed.library[0].geometry.drawSpec->authoredInSmartDraw);
    EXPECT_EQ(reconstructed.library[0].geometry.drawSpec->smartFeatures, spec.smartFeatures);

    // G4 Job assembly & evaluateCamJob: strictly 4-axis |normal.x| < 1e-9 everywhere!
    const auto resultId = QString::fromStdString(controller.layerProject().results.front().id);
    const auto prepared = controller.prepareJobExport(ResultScope::All, resultId, {}, &error);
    ASSERT_NE(prepared, nullptr) << error.toStdString();
    const auto evaluated = evaluateCamJob(prepared->document.job, 500000);
    ASSERT_TRUE(evaluated.isOk()) << evaluated.error().path << ": " << evaluated.error().message;
    ASSERT_FALSE(evaluated.value().empty());
    bool sawCut = false;
    bool sawEngrave = false;
    for (const auto &pt : evaluated.value()) {
        EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        EXPECT_NEAR(pt.normal.length(), 1.0, tol::unitNormal);
        if (pt.role == CamPathRole::Cut) sawCut = true;
        if (pt.role == CamPathRole::Engrave) sawEngrave = true;
    }
    EXPECT_TRUE(sawCut);
    EXPECT_TRUE(sawEngrave);
}

TEST(CamProducerWave3A, OpenProfileSmartDrawAngleAndChannelProduceFourAxisPaths) {
    // 1. Angle 60x40 t4 L150 with flange hole + 30 deg SmartPlaneCut
    {
        PartDrawSpec angleSpec;
        angleSpec.profile.type = ProfileType::Angle;
        angleSpec.profile.width = 60.0;
        angleSpec.profile.height = 40.0;
        angleSpec.profile.wallThickness = 4.0;
        angleSpec.profile.length = 150.0;
        angleSpec.authoredInSmartDraw = true;

        SmartBranchHole hole;
        hole.shape = BranchShapeKind::Circle;
        hole.diameterMm = 12.0;
        hole.throughAll = false;
        hole.extrusionLengthMm = 12.0;
        hole.rxDeg = 180.0; // Bottom leg (-Y outward normal)
        hole.xMm = 65.0;
        hole.zMm = 5.0;

        SmartPlaneCut pc;
        pc.xMm = 135.0;
        pc.rzDeg = 30.0;
        pc.cutLeftSide = false; // trim right end

        angleSpec.smartFeatures = {
            {"sf-a-hole", "Flange hole", false, hole},
            {"sf-a-pc", "Plane cut", false, pc},
        };

        DocumentController controller;
        QString error;
        ASSERT_TRUE(controller.createStandardPart(angleSpec, &error)) << error.toStdString();
        EXPECT_LT(controller.doc().library.front().profile.length, 150.0);
        EXPECT_EQ(controller.doc().library.front().features.features.size(), 3u);
        ASSERT_TRUE(controller.autoNest(NestScope::All, {}, 6000.0, 10.0, 20.0, &error)) << error.toStdString();

        const auto capturedFile = controller.captureProject();
        io::LtcpProject decoded = capturedFile;
        decoded.project = io::readAuthoring(io::writeAuthoring(capturedFile.project));
        const auto restored = reconstructPortableProject(decoded);
        ASSERT_EQ(restored.library.size(), 1u);
        EXPECT_DOUBLE_EQ(restored.library[0].geometry.drawSpec->profile.length, 150.0);
        EXPECT_EQ(restored.library[0].geometry.drawSpec->smartFeatures, angleSpec.smartFeatures);

        const auto resultId = QString::fromStdString(controller.layerProject().results.front().id);
        const auto prepared = controller.prepareJobExport(ResultScope::All, resultId, {}, &error);
        ASSERT_NE(prepared, nullptr) << error.toStdString();
        for (const auto &sp : prepared->document.job.paths) {
            expectStrictlyFourAxisPaths(sp.profile, sp);
            for (const auto &p : sp.paths) {
                for (const auto &seg : p.segments) {
                    EXPECT_TRUE(start(seg.curve).face.has_value());
                }
            }
        }
        const auto evaluated = evaluateCamJob(prepared->document.job, 500000);
        ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
        for (const auto &pt : evaluated.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        }
    }

    // 2. Channel 80x40 t5 L150 with web hole + Sharp V-groove + 30 deg SmartPlaneCut
    {
        PartDrawSpec chanSpec;
        chanSpec.profile.type = ProfileType::Channel;
        chanSpec.profile.width = 80.0;
        chanSpec.profile.height = 40.0;
        chanSpec.profile.wallThickness = 5.0;
        chanSpec.profile.length = 150.0;
        chanSpec.authoredInSmartDraw = true;

        SmartBranchHole webHole;
        webHole.shape = BranchShapeKind::Rectangle;
        webHole.widthMm = 18.0;
        webHole.heightMm = 10.0;
        webHole.cornerRadiusMm = 2.0;
        webHole.throughAll = false;
        webHole.extrusionLengthMm = 12.0;
        webHole.rxDeg = 0.0; // Top web (+Y outward normal)
        webHole.xMm = 45.0;

        SmartSharpVGroove vg;
        vg.xMm = 95.0;
        vg.vAngleDeg = 90.0;
        vg.bottomClearanceMm = 2.0;
        vg.faceRotationDeg = 0.0;

        SmartPlaneCut pc;
        pc.xMm = 12.0;
        pc.rzDeg = 30.0;
        pc.cutLeftSide = true; // trim left end

        chanSpec.smartFeatures = {
            {"sf-c-hole", "Web hole", false, webHole},
            {"sf-c-vg", "V-groove", false, vg},
            {"sf-c-pc", "Plane cut", false, pc},
        };

        DocumentController controller;
        QString error;
        ASSERT_TRUE(controller.createStandardPart(chanSpec, &error)) << error.toStdString();
        EXPECT_LT(controller.doc().library.front().profile.length, 150.0);
        EXPECT_EQ(controller.doc().library.front().features.features.size(), 4u);
        ASSERT_TRUE(controller.autoNest(NestScope::All, {}, 6000.0, 10.0, 20.0, &error)) << error.toStdString();

        const auto capturedFile = controller.captureProject();
        io::LtcpProject decoded = capturedFile;
        decoded.project = io::readAuthoring(io::writeAuthoring(capturedFile.project));
        const auto restored = reconstructPortableProject(decoded);
        ASSERT_EQ(restored.library.size(), 1u);
        EXPECT_DOUBLE_EQ(restored.library[0].geometry.drawSpec->profile.length, 150.0);
        EXPECT_EQ(restored.library[0].geometry.drawSpec->smartFeatures, chanSpec.smartFeatures);

        const auto resultId = QString::fromStdString(controller.layerProject().results.front().id);
        const auto prepared = controller.prepareJobExport(ResultScope::All, resultId, {}, &error);
        ASSERT_NE(prepared, nullptr) << error.toStdString();
        const auto evaluated = evaluateCamJob(prepared->document.job, 500000);
        ASSERT_TRUE(evaluated.isOk()) << evaluated.error().message;
        for (const auto &pt : evaluated.value()) {
            EXPECT_LT(std::abs(pt.normal.x), 1e-9);
        }
    }

    // 3. HBeam 100x100 t8 web6 r4 L160 with web hole + SmartPlaneCut + All remaining closed profiles (Round, Sharp Square, Ellipse, Stadium)
    {
        PartDrawSpec hSpec;
        hSpec.profile.type = ProfileType::HBeam;
        hSpec.profile.width = 100.0;
        hSpec.profile.height = 100.0;
        hSpec.profile.wallThickness = 8.0;
        hSpec.profile.webThickness = 6.0;
        hSpec.profile.cornerRadius = 4.0;
        hSpec.profile.length = 160.0;
        hSpec.authoredInSmartDraw = true;

        SmartBranchHole webHole;
        webHole.diameterMm = 16.0;
        webHole.throughAll = true; // Pierces central H-beam web cleanly across Z
        webHole.rxDeg = 90.0; // +Z Web face
        webHole.xMm = 70.0;

        SmartPlaneCut pc;
        pc.xMm = 145.0;
        pc.rzDeg = 25.0;
        pc.cutLeftSide = false;

        hSpec.smartFeatures = {
            {"sf-h-hole", "Web hole", false, webHole},
            {"sf-h-pc", "Plane cut", false, pc},
        };
        const auto hIn = smartProducerInput(hSpec);
        ASSERT_EQ(hIn.part.contours.size(), 7u); // 6 open cutoffs + 1 closed web hole
        const auto hOut = produce(hIn);
        ASSERT_TRUE(hOut.isOk()) << hOut.error().message;
        expectStrictlyFourAxisPaths(hIn.part.profile, hOut.value());

        for (auto kind : {ProfileType::Round, ProfileType::Square, ProfileType::Ellipse, ProfileType::Stadium}) {
            SCOPED_TRACE(static_cast<int>(kind));
            PartDrawSpec cs;
            cs.profile.type = kind;
            cs.profile.outerRadius = 25.0;
            cs.profile.width = kind == ProfileType::Square ? 50.0 : 70.0;
            cs.profile.height = kind == ProfileType::Square ? 50.0 : 40.0;
            cs.profile.cornerRadius = kind == ProfileType::Stadium ? 20.0 : 0.0; // Square has sharp R=0 corners!
            cs.profile.wallThickness = 2.0;
            cs.profile.length = 140.0;
            cs.authoredInSmartDraw = true;

            SmartBranchHole bh;
            bh.diameterMm = 12.0;
            bh.throughAll = false;
            bh.extrusionLengthMm = 6.0;
            bh.xMm = 75.0;

            SmartArcEnd leftCope;
            leftCope.rightEnd = false;
            leftCope.radiusMm = 28.0;
            leftCope.penetrationMm = 12.0;

            cs.smartFeatures = {
                {"sf-cope", "Left cope", false, leftCope},
                {"sf-bh", "Hole", false, bh},
            };
            const auto cIn = smartProducerInput(cs);
            ASSERT_EQ(cIn.part.contours.size(), 3u);
            const auto cOut = produce(cIn);
            ASSERT_TRUE(cOut.isOk()) << cOut.error().message;
            expectStrictlyFourAxisPaths(cIn.part.profile, cOut.value());
        }
    }
}
#endif
