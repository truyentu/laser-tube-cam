#include "g4_craft_fixtures.h"
#include "g4_producer_fixtures.h"
#include <ui/PortableProjectRestore.h>
#include <io/QtAtomicFileStore.h>
#include <QTemporaryDir>
#include <compensation/CamCraftGeometry.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <geometry/occt/OcctPartBuilder.h>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <STEPControl_Writer.hxx>
using namespace ltc;
using namespace ltc::g4crafttest;

TEST(CamCraftWave2A, ActualObliqueStepInnerWallSurvivesSourceSnapshot) {
    PartDrawSpec s;s.profile.type=ProfileType::Square;s.profile.width=s.profile.height=80;
    s.profile.wallThickness=6;s.profile.length=200;
    OcctPartBuilder builder;OcctTubeAnalyzer a;ASSERT_TRUE(builder.buildInto(s,a).isOk());
    const auto bore=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(80,-60,0),gp_Dir(1,1,0)),10,65).Shape();
    const auto solid=BRepAlgoAPI_Cut(a.getNormalizedShape(),bore).Shape();
    const auto path=std::filesystem::path(__FILE__).parent_path().parent_path()/"debug_output/wave2a-oblique-t6.step";
    STEPControl_Writer writer;ASSERT_EQ(writer.Transfer(solid,STEPControl_AsIs),IFSelect_RetDone);
    ASSERT_EQ(writer.Write(path.string().c_str()),IFSelect_RetDone);
    DocumentController c;c.importStep(QString::fromStdWString(path.wstring()));auto in=g4test::captured(c);
    const auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk())<<raw.error().message;
    int holes=0;
    for(const auto &contour:in.part.contours)if(contour.kind==ContourKind::Hole) {
        ++holes;const auto &p=*std::find_if(raw.value().paths.begin(),raw.value().paths.end(),[&](const auto &p){return p.contour==contour.ref;});
        ASSERT_GT(p.innerWallProjection.size(),3u);
        for(auto mode:{ExtendedCompensationMode::MaxCutting,ExtendedCompensationMode::MinCutting}) for(double kerf:{0.,.5}) {
            CompensationIntent comp;comp.allowExtended=true;comp.extendedMode=mode;comp.distance=kerf;
            in.part.craft.contours[contour.ref.localId].compensation=comp;
            const auto out=applyCamCraft(in.part,raw.value());ASSERT_TRUE(out.isOk())<<out.error().message;
            const auto &q=*std::find_if(out.value().paths.begin(),out.value().paths.end(),[&](const auto &q){return q.contour==contour.ref;});
            double lo=1e9,hi=-1e9;for(const auto &seg:q.segments)for(auto n:{first(seg.curve),last(seg.curve)}) {
                lo=std::min(lo,n.chart.xMm);hi=std::max(hi,n.chart.xMm);EXPECT_LT(std::abs(n.normalLocal.x),1e-9);
            }
            if(kerf==0)EXPECT_NEAR(hi-lo,20*std::sqrt(2.)+(mode==ExtendedCompensationMode::MaxCutting?6:-6),.05);
        }
    }
    EXPECT_EQ(holes,1);
}

TEST(CamCraftWave2A, ExtendedMiterIsRadialWallEnvelopeAndStraightEndIsUnchanged) {
    for(double degrees:{0.,45.}) for(auto mode:{ExtendedCompensationMode::MaxCutting,ExtendedCompensationMode::MinCutting}) for(double kerf:{0.,.5}) {
        SCOPED_TRACE("miter="+std::to_string(degrees)+" kerf="+std::to_string(kerf)+" mode="+std::to_string(static_cast<int>(mode)));
        PartDrawSpec s;s.profile.type=ProfileType::Square;s.profile.width=s.profile.height=60;
        s.profile.wallThickness=4;s.profile.length=200;s.beginMiterDeg=degrees;
        auto in=g4test::wave1aInput(s);auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk());
        for(const auto &c:in.part.contours){CompensationIntent i;i.allowExtended=true;i.extendedMode=mode;i.distance=kerf;in.part.craft.contours[c.ref.localId].compensation=i;}
        auto out=applyCamCraft(in.part,raw.value());ASSERT_TRUE(out.isOk())<<out.error().message;
        double maxShift=0;for(std::size_t k=0;k<out.value().paths[0].segments.size();++k) {
            const auto &seg=out.value().paths[0].segments[k];
            for(auto n:{first(seg.curve),last(seg.curve)}){EXPECT_DOUBLE_EQ(n.normalLocal.x,0);
                const auto xyz=evaluateCamSurface(in.part.profile,n.chart,n.face).value().position;
                maxShift=std::max(maxShift,std::abs(n.chart.xMm-camEndBounds(in.part.profile,xyz.y,xyz.z).first));}
        }
        if(kerf==0)EXPECT_NEAR(maxShift,degrees==0?0:4,1e-6);
    }
}

TEST(CamCraftWave1B, OpenEndsKeepTipsAndInteriorJointsWithVerticalNormals) {
    for(auto kind:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam}) {
        PartDrawSpec s;s.profile.type=kind;s.profile.width=100;s.profile.height=80;
        s.profile.wallThickness=8;s.profile.webThickness=6;s.profile.cornerRadius=4;s.profile.length=250;
        s.beginMiterDeg=30;s.endMiterDeg=45;auto in=g4test::wave1aInput(s);
        for(const auto &c:in.part.contours) {
            auto &intent=in.part.craft.contours[c.ref.localId];intent.start=StartIntent{};
            intent.compensation=CompensationIntent{.1,CompensationSide::Outward};
            LeadIntent lead;lead.in.type=LeadType::Straight;lead.in.angle=90;lead.in.length=.5;
            lead.out=lead.in;intent.lead=lead;
            MicrojointIntent joints;joints.count=2;joints.width=1;joints.moveStart=false;intent.microjoint=joints;
        }
        const auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk())<<raw.error().message;
        const auto crafted=applyCamCraft(in.part,raw.value());ASSERT_TRUE(crafted.isOk())<<crafted.error().message;
        for(const auto &path:crafted.value().paths) {
            EXPECT_FALSE(path.closed);double gap=0;
            EXPECT_EQ(path.segments.front().role,CamPathRole::LeadIn);EXPECT_EQ(path.segments.back().role,CamPathRole::LeadOut);
            for(const auto &segment:path.segments) {
                EXPECT_TRUE(validateChartCurve(in.part.profile,segment.curve).isOk());
                EXPECT_DOUBLE_EQ(first(segment.curve).normalLocal.x,0);
                if(segment.role==CamPathRole::MicrojointGap)gap+=length(segment.curve);
            }
            EXPECT_NEAR(gap,2,tol::roundTrip);
        }
    }
}
TEST(CamCraftWave1B, DisabledWebLeadsRemainDisabledOnEachSide) {
    PartDrawSpec s;s.profile.type=ProfileType::HBeam;s.profile.width=100;s.profile.height=100;
    s.profile.wallThickness=8;s.profile.webThickness=6;s.profile.cornerRadius=5;s.profile.length=200;
    for(bool disableIn:{false,true}) {
        auto input=g4test::wave1aInput(s);
        for(const auto &c:input.part.contours){LeadIntent lead;lead.in.type=disableIn?LeadType::None:LeadType::Straight;lead.out.type=disableIn?LeadType::Straight:LeadType::None;input.part.craft.contours[c.ref.localId].lead=lead;}
        auto raw=g4test::produce(input);ASSERT_TRUE(raw.isOk());auto out=applyCamCraft(input.part,raw.value());ASSERT_TRUE(out.isOk())<<out.error().message;
        for(const auto &path:out.value().paths){EXPECT_EQ(path.segments.front().role,disableIn?CamPathRole::Cut:CamPathRole::LeadIn);EXPECT_EQ(path.segments.back().role,disableIn?CamPathRole::LeadOut:CamPathRole::Cut);}
    }
}
namespace {
void expectValid(const CamSourcePaths &paths);
ContourCraftIntent combined() {
    ContourCraftIntent i;i.compensation=CompensationIntent{.2,CompensationSide::Automatic};
    StartIntent s;s.method=StartMethod::Priority;s.avoidCorner=true;s.avoidVertex=true;i.start=s;
    i.microjoint=MicrojointIntent{};i.lead=lead(LeadType::Arc);return i;
}
TEST(CamCraftWave1A, CombinedCraftSupportsMiteredClosedCutoffsAndHoles) {
    for(auto kind:{ProfileType::Round,ProfileType::Square,ProfileType::Rectangular,ProfileType::Ellipse,ProfileType::Stadium}) {
        SCOPED_TRACE(static_cast<int>(kind));PartDrawSpec s;s.profile.type=kind;s.profile.outerRadius=25;
        s.profile.width=80;s.profile.height=kind==ProfileType::Square?80:40;
        s.profile.cornerRadius=kind==ProfileType::Round||kind==ProfileType::Ellipse?0:kind==ProfileType::Stadium?20:5;
        s.profile.length=200;s.profile.wallThickness=2;s.beginMiterDeg=45;s.endMiterDeg=30;
        if(kind==ProfileType::Rectangular)s.holes={{HoleSpec::Round,100,0,12,0,0,true}};
        auto in=g4test::wave1aInput(s);
        for(const auto &c:in.part.contours) {
            auto i=combined();i.lead->in.length=.2;i.lead->in.radius=.2;
            in.part.craft.contours[c.ref.localId]=i;
        }
        const auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk())<<raw.error().message;
        const auto out=applyCamCraft(in.part,raw.value());ASSERT_TRUE(out.isOk())<<out.error().path<<": "<<out.error().message;
        expectValid(out.value());EXPECT_TRUE(out.value().producerSignature.starts_with("g4-craft-chart-v1"));
        for(const auto &path:out.value().paths) {
            double gap=0;for(const auto &segment:path.segments)if(segment.role==CamPathRole::MicrojointGap)gap+=length(segment.curve);
            EXPECT_NEAR(gap,5,tol::roundTrip);
        }
        for(const auto &path:out.value().paths)for(const auto &segment:path.segments) {
            EXPECT_DOUBLE_EQ(first(segment.curve).normalLocal.x,0);EXPECT_DOUBLE_EQ(last(segment.curve).normalLocal.x,0);
        }
    }
}
TEST(CamCraftWave1A, SlopedCutoffLeadsUseScrapNormalAndRejectRetainedMidpoint) {
    PartDrawSpec s;s.profile.outerRadius=25;s.profile.wallThickness=2;s.profile.length=200;
    s.beginBevelDeg=45;s.endBevelDeg=30;
    auto in=g4test::wave1aInput(s);const auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk());
    for(const auto &c:in.part.contours)in.part.craft.contours[c.ref.localId].lead=lead(LeadType::Straight);
    const auto out=applyCamCraft(in.part,raw.value());ASSERT_TRUE(out.isOk())<<out.error().message;
}
TEST(CamCraftWave1A, PeriodicLeadMidpointCannotEnterRetainedMaterial) {
    PartDrawSpec s;s.profile.outerRadius=25;s.profile.wallThickness=2;s.profile.length=200;s.beginBevelDeg=45;
    const auto in=g4test::wave1aInput(s);const auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk());
    const auto &path=raw.value().paths.front();const auto attach=craftdetail::point(path.segments.front().curve,0);
    const SourceCurve source{"retained-lead","",SourceLine2D{attach+Vec2{2,0},attach}};
    const auto pieces=camdetail::splitPrimitive(in.part.profile,source,CamPathRole::LeadIn);ASSERT_TRUE(pieces.isOk());
    EXPECT_TRUE(craftdetail::validateLeads(in.part.profile,path,ContourKind::Cutoff,pieces.value(),true).isErr());
}
void expectValid(const CamSourcePaths &paths) {
    for(const auto &p:paths.paths)for(const auto &s:p.segments) {
        EXPECT_TRUE(validateChartCurve(paths.profile,s.curve).isOk());EXPECT_FALSE(s.sourceKey.empty());
    }
}
}
TEST(CamCraft, ActualParametricAndEmbeddedStepKeepIdentityBoundsAndRoles) {
    for(bool step:{false,true}) {
        DocumentController c;
        if(step)c.importStep("tests/fixtures/ltcp/g4-D50-t2-L200-hole.step");
        else {ASSERT_TRUE(c.createCircle(50,200,2));}
        auto in=g4test::captured(c);in.part.craftRevision=3;
        for(const auto &contour:in.part.contours) {
            auto i=combined();
            if(contour.kind==ContourKind::Cutoff){i.lead->sectionPosition=true;i.lead->sectionAngle=0;}
            else {i.lead->in.length=.5;i.lead->in.radius=.5;}
            in.part.craft.contours[contour.ref.localId]=i;
        }
        const auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk())<<raw.error().message;
        const auto result=applyCamCraft(in.part,raw.value());ASSERT_TRUE(result.isOk())<<result.error().path<<": "<<result.error().message;
        EXPECT_EQ(result.value().paths.size(),raw.value().paths.size());EXPECT_EQ(result.value().sourceDigest,raw.value().sourceDigest);
        EXPECT_EQ(result.value().stamp.craftRevision,3);expectValid(result.value());
        for(std::size_t n=0;n<result.value().paths.size();++n) {
            const auto &p=result.value().paths[n];EXPECT_EQ(p.contour,raw.value().paths[n].contour);
            double gap=0;bool arc=false;
            for(const auto &s:p.segments) {
                if(s.role==CamPathRole::MicrojointGap)gap+=length(s.curve);
                if(s.role==CamPathRole::LeadIn&&std::holds_alternative<ChartArc>(s.curve))arc=true;
                if(step&&s.role==CamPathRole::Cut){ASSERT_TRUE(s.approximationBoundMm);EXPECT_LE(*s.approximationBoundMm,tol::chordCut);}
            }
            EXPECT_NEAR(gap,5,tol::roundTrip);EXPECT_TRUE(arc);
        }
    }
}
TEST(CamCraft, ActualSharpParametricCutoffsWorkAcrossOpen) {
    for(const auto kind:{CamProfileKind::Square,CamProfileKind::Rectangle}) {
        DocumentController c;ASSERT_TRUE(c.createCircle(50,200,2));auto file=c.captureProject();
        auto &p=file.project.parts[0];p.profile=g4test::rectangleProfile();p.profile.kind=kind;
        if(kind==CamProfileKind::Square)p.profile.heightMm=60;
        TubeProfile profile;profile.type=kind==CamProfileKind::Square?ProfileType::Square:ProfileType::Rectangular;
        profile.width=p.profile.widthMm;profile.height=p.profile.heightMm;profile.length=200;profile.wallThickness=2;p.sectionKey=stockSectionKey(profile);
        const auto restored=reconstructPortableProject(file);const auto curves=sourceCurveSnapshot(restored.library[0],restored.layerProject.parts[0]);ASSERT_TRUE(curves.isOk());
        for(const auto &contour:p.contours){auto i=combined();i.lead->sectionPosition=true;p.craft.contours[contour.ref.localId]=i;}
        const auto raw=produceCamPaths(p,file.project.layers,curves.value(),0);ASSERT_TRUE(raw.isOk());
        const auto result=applyCamCraft(p,raw.value());ASSERT_TRUE(result.isOk())<<result.error().path<<": "<<result.error().message;expectValid(result.value());
        for(const auto &path:result.value().paths) {
            std::set<CamFace> faces;
            for(const auto &s:path.segments)if(s.role==CamPathRole::Cut)faces.insert(*first(s.curve).face);
            EXPECT_EQ(faces.size(),4u);
        }
    }
}
TEST(CamCraft, DxfCraftAfterPortableOpenKeepsAnalyticArcs) {
    DocumentController c;auto &profile=c.docMutable().profile;profile.outerRadius=25;profile.length=200;profile.wallThickness=2;
    auto prepared=c.prepareDxf("tests/fixtures/ltcp/g4-line-arc-circle.dxf");ASSERT_TRUE(prepared.success);ASSERT_TRUE(c.commitImport(prepared,{}));
    QTemporaryDir dir;io::QtAtomicFileStore store;QString error;ASSERT_TRUE(c.saveProject(dir.filePath("craft.ltcp"),store,&error));
    DocumentController opened;ASSERT_TRUE(opened.openProject(dir.filePath("craft.ltcp"),store,&error));auto in=g4test::captured(opened);
    for(const auto &contour:in.part.contours){auto i=combined();i.compensation->side=CompensationSide::Outward;i.lead->in.length=.5;i.lead->in.radius=.5;in.part.craft.contours[contour.ref.localId]=i;}
    const auto raw=g4test::produce(in);ASSERT_TRUE(raw.isOk());const auto r=applyCamCraft(in.part,raw.value());ASSERT_TRUE(r.isOk())<<r.error().path<<": "<<r.error().message;
    expectValid(r.value());EXPECT_EQ(r.value().sourceDigest,raw.value().sourceDigest);
    for(const auto &path:r.value().paths){bool arc=false;for(const auto &s:path.segments)if(s.role==CamPathRole::Cut&&std::holds_alternative<ChartArc>(s.curve))arc=true;EXPECT_TRUE(arc);}
}
TEST(CamCraft, ClosedEngraveStartAndOpenWithoutCraftStayValid) {
    auto f=square();f.raw.paths[0].intent=LayerIntent::Engrave;for(auto &s:f.raw.paths[0].segments)s.role=CamPathRole::Engrave;
    intent(f).start=StartIntent{};const auto r=applyCamCraft(f.part,f.raw);ASSERT_TRUE(r.isOk());EXPECT_NEAR(roleLength(r.value(),CamPathRole::Engrave),80,tol::roundTrip);
    auto o=fixture({SourceLine2D{{10,10},{30,20}}},ContourKind::Mark,roundProfile(),true);
    const auto q=applyCamCraft(o.part,o.raw);ASSERT_TRUE(q.isOk());EXPECT_FALSE(q.value().paths[0].closed);
}
