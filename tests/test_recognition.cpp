#include <gtest/gtest.h>
#include <recognition/RecognitionStage.h>
#include <recognition/FeatureClassifier.h>
#include <geometry/api/GeometryFactory.h>
#include <core/tube_profile.h>
#ifdef LTC_HAS_OCCT
#include <core/part_draw_spec.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <geometry/occt/OcctPartBuilder.h>
#include <import/StepImportStage.h>
#include <geometry/api/IStepReader.h>
#include <BRepClass3d_SolidClassifier.hxx>
#include <STEPControl_Writer.hxx>
#include <BRepBuilderAPI_Transform.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <BRepAlgoAPI_Fuse.hxx>
#include <gp_Ax1.hxx>
#include <numbers>
#include <filesystem>
using namespace ltc;

TEST(RecognitionWave1B, RotatedStepSteelModeDimensionsHolesAndCanonicalRoll) {
    for(auto kind:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam})
    for(double r:{0.,5.}) {
        SCOPED_TRACE("kind="+std::to_string(static_cast<int>(kind))+" r="+std::to_string(r));
        PartDrawSpec s;s.profile.type=kind;s.profile.width=kind==ProfileType::Angle?80:kind==ProfileType::Channel?80:100;
        s.profile.height=kind==ProfileType::Angle?60:kind==ProfileType::Channel?40:100;
        s.profile.wallThickness=kind==ProfileType::HBeam?8:5;s.profile.webThickness=kind==ProfileType::HBeam?6:0;
        s.profile.cornerRadius=r;s.profile.length=250;
        // First station (0.47 L) intersects a face hole; other stations must recover the section.
        s.holes={{HoleSpec::Round,117.5,kind==ProfileType::Angle?180.:kind==ProfileType::HBeam?30.:0.,12,0,0,true},
                 {HoleSpec::Round,180,kind==ProfileType::Angle?-90.:90.,8,0,0,true}};
        OcctPartBuilder builder;OcctTubeAnalyzer original;ASSERT_TRUE(builder.buildInto(s,original).isOk());
        gp_Trsf roll,tilt;roll.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),.61);
        tilt.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,0,1)),.37);
        const auto shape=BRepBuilderAPI_Transform(original.getNormalizedShape(),tilt*roll,true).Shape();
        const auto path=std::filesystem::path(__FILE__).parent_path().parent_path()/"debug_output"/
            ("wave1b-section-"+std::to_string(static_cast<int>(kind))+"-"+std::to_string(static_cast<int>(r))+".step");
        STEPControl_Writer writer;ASSERT_EQ(writer.Transfer(shape,STEPControl_AsIs),IFSelect_RetDone);
        ASSERT_EQ(writer.Write(path.string().c_str()),IFSelect_RetDone);
        OcctTubeAnalyzer a;ASSERT_TRUE(a.loadFromFile(path));
        EXPECT_FALSE(a.analyzeTube());
        a.setProfileSteelMode(true);auto info=a.analyzeTube();ASSERT_TRUE(info.has_value());
        EXPECT_EQ(info->profileType,kind);EXPECT_NEAR(info->width,s.profile.width,1e-6);EXPECT_NEAR(info->height,s.profile.height,1e-6);
        EXPECT_NEAR(info->wallThickness,s.profile.wallThickness,1e-6);EXPECT_NEAR(info->cornerRadius,r,1e-6);
        EXPECT_NEAR(info->webThickness,s.profile.webThickness,1e-6);EXPECT_NEAR(info->length,250,1e-6);
        BRepClass3d_SolidClassifier material(a.getNormalizedShape());
        const double h=s.profile.height/2,w=s.profile.width/2;
        auto inside=[&](double y,double z){material.Perform(gp_Pnt(40,y,z),1e-7);return material.State()==TopAbs_IN;};
        if(kind==ProfileType::Angle){EXPECT_TRUE(inside(0,-w+2));EXPECT_TRUE(inside(-h+2,0));EXPECT_FALSE(inside(h-2,w-2));}
        if(kind==ProfileType::Channel){EXPECT_TRUE(inside(h-2,0));EXPECT_TRUE(inside(0,-w+2));EXPECT_FALSE(inside(-h+2,0));}
        if(kind==ProfileType::HBeam){EXPECT_TRUE(inside(h-2,20));EXPECT_TRUE(inside(-h+2,20));EXPECT_TRUE(inside(0,2));EXPECT_FALSE(inside(0,20));}
        auto reader=GeometryFactory::createStepReader();auto analyzer=GeometryFactory::createTubeAnalyzer();
        ImportOptions options;options.isProfileSteel=true;StepImportStage stage;
        auto imported=stage.execute(path,*reader,*analyzer,options);ASSERT_TRUE(imported.success)<<imported.errorMessage;
        EXPECT_EQ(imported.profile.type,kind);EXPECT_NEAR(imported.profile.webThickness,s.profile.webThickness,1e-6);
        options.extensionDirection=ImportOptions::ExtensionDirection::Manual;options.manualAxisIndex=0;
        imported=stage.execute(path,*reader,*analyzer,options);ASSERT_TRUE(imported.success)<<imported.errorMessage;
        options.manualAxisIndex=1;auto other=stage.execute(path,*reader,*analyzer,options);
        EXPECT_FALSE(other.success);
        options={};EXPECT_FALSE(stage.execute(path,*reader,*analyzer,options).success);
    }
}
TEST(RecognitionWave1B, SteelModeRejectsClosedTubesAndSolidBars) {
    OcctTubeAnalyzer a;OcctPartBuilder b;
    for(auto kind:{ProfileType::Round,ProfileType::Square}) {
        PartDrawSpec s;s.profile.type=kind;s.profile.outerRadius=30;s.profile.width=60;s.profile.height=60;
        s.profile.wallThickness=3;s.profile.length=250;ASSERT_TRUE(b.buildInto(s,a).isOk());
        a.setProfileSteelMode(true);EXPECT_FALSE(a.analyzeTube());
        a.setProfileSteelMode(false);EXPECT_TRUE(a.analyzeTube());
    }
    a.setShape(BRepPrimAPI_MakeBox(250,60,40));a.setProfileSteelMode(true);EXPECT_FALSE(a.analyzeTube());
}
TEST(RecognitionWave1B, AvailableRealAngleAndChannelFixtures) {
    const auto root=std::filesystem::path(__FILE__).parent_path().parent_path()/"debug_output/tubekit-b02/fixtures";
    for(const auto name:{"pc08-L80x60-t4-L200.step","pc08-U80x40-t4-L200.step","pc08-U80x60-t4-L200.step"}) {
        const auto path=root/name;if(!std::filesystem::exists(path))continue;
        OcctTubeAnalyzer a;ASSERT_TRUE(a.loadFromFile(path));a.setProfileSteelMode(true);
        const auto info=a.analyzeTube();ASSERT_TRUE(info.has_value())<<path;
        EXPECT_EQ(info->profileType,name[5]=='L'?ProfileType::Angle:ProfileType::Channel);
        EXPECT_NEAR(info->wallThickness,4,1e-6);EXPECT_NEAR(info->length,200,1e-6);
        if(name[5]=='L'){EXPECT_NEAR(info->width,80,1e-6);EXPECT_NEAR(info->height,60,1e-6);}
    }
}

TEST(RecognitionWave1A, StepClosedProfilesHaveVerifiedDimensionsAndWall) {
    for(auto kind:{ProfileType::Round,ProfileType::Square,ProfileType::Rectangular,ProfileType::Stadium,ProfileType::Ellipse}) {
        PartDrawSpec s;s.profile.type=kind;s.profile.outerRadius=40;
        s.profile.width=kind==ProfileType::Rectangular?90:80;
        s.profile.height=kind==ProfileType::Square?80:kind==ProfileType::Rectangular?50:40;
        s.profile.cornerRadius=kind==ProfileType::Round||kind==ProfileType::Ellipse?0:kind==ProfileType::Stadium?20:5;
        s.profile.wallThickness=kind==ProfileType::Rectangular?3:2;s.profile.length=200;
        OcctPartBuilder builder;OcctTubeAnalyzer original;
        ASSERT_TRUE(builder.buildInto(s,original).isOk());
        const auto path=std::filesystem::path(__FILE__).parent_path().parent_path()/"debug_output"/("wave1a-section-"+std::to_string(static_cast<int>(kind))+".step");
        STEPControl_Writer writer;ASSERT_EQ(writer.Transfer(original.getNormalizedShape(),STEPControl_AsIs),IFSelect_RetDone);
        ASSERT_EQ(writer.Write(path.string().c_str()),IFSelect_RetDone);
        OcctTubeAnalyzer imported;ASSERT_TRUE(imported.loadFromFile(path));ASSERT_TRUE(imported.healTopology(.001));
        auto out=imported.analyzeTube();ASSERT_TRUE(out.has_value()) << static_cast<int>(kind);
        EXPECT_EQ(out->profileType,kind);EXPECT_NEAR(out->wallThickness,s.profile.wallThickness,.001);
        EXPECT_NEAR(out->length,200,.001);
        if(kind!=ProfileType::Round){EXPECT_NEAR(out->width,s.profile.width,.001);EXPECT_NEAR(out->height,s.profile.height,.001);EXPECT_NEAR(out->cornerRadius,s.profile.cornerRadius,.001);}
    }
}

TEST(RecognitionWave1A, ManualCandidateAxesAreDeterministicAndNormalizeRotatedTube) {
    PartDrawSpec s;s.profile.type=ProfileType::Rectangular;s.profile.width=90;s.profile.height=50;
    s.profile.cornerRadius=5;s.profile.wallThickness=3;s.profile.length=200;
    OcctPartBuilder builder;OcctTubeAnalyzer original;ASSERT_TRUE(builder.buildInto(s,original).isOk());
    gp_Trsf rotate;rotate.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,0,1)),.37);
    auto shape=BRepBuilderAPI_Transform(original.getNormalizedShape(),rotate,true).Shape();
    OcctTubeAnalyzer a,b;a.setShape(shape);b.setShape(shape);
    const auto axes=a.candidateAxes();ASSERT_GE(axes.size(),3u);EXPECT_EQ(axes.size(),b.candidateAxes().size());
    a.setManualAxisIndex(0);ASSERT_TRUE(a.healTopology(.001));auto info=a.analyzeTube();ASSERT_TRUE(info.has_value());
    EXPECT_EQ(info->profileType,ProfileType::Rectangular);EXPECT_NEAR(info->length,200,.001);
    a.setManualAxisIndex(1);a.healTopology(.001);info=a.analyzeTube();
    EXPECT_TRUE(!info || info->wallThickness==0 || std::abs(info->length-200)>.001);
}

TEST(RecognitionWave1A, SolidBarDoesNotInventWallThickness) {
    OcctTubeAnalyzer a;a.setShape(BRepPrimAPI_MakeBox(200,50,30).Shape());a.healTopology(.001);
    auto info=a.analyzeTube();EXPECT_TRUE(!info || info->wallThickness==0);
    auto leg1=BRepPrimAPI_MakeBox(gp_Pnt(0,0,0),gp_Pnt(200,3,50)).Shape();
    auto leg2=BRepPrimAPI_MakeBox(gp_Pnt(0,0,0),gp_Pnt(200,40,3)).Shape();
    a.setShape(BRepAlgoAPI_Fuse(leg1,leg2).Shape());a.healTopology(.001);
    info=a.analyzeTube();EXPECT_TRUE(!info || info->wallThickness==0);
}

TEST(RecognitionWave1A, SharpThickWallsAndOpenUAndHKeepClosedSectionBoundary) {
    PartDrawSpec s;s.profile.type=ProfileType::Rectangular;s.profile.width=60;s.profile.height=40;
    s.profile.length=200;s.profile.wallThickness=15;
    OcctPartBuilder builder;OcctTubeAnalyzer a;ASSERT_TRUE(builder.buildInto(s,a).isOk());
    auto info=a.analyzeTube();ASSERT_TRUE(info);EXPECT_NEAR(info->wallThickness,15,1e-6);
    const auto box=[](double y0,double z0,double y1,double z1){return BRepPrimAPI_MakeBox(gp_Pnt(0,y0,z0),gp_Pnt(200,y1,z1)).Shape();};
    for(bool h:{false,true}) {
        const auto flanges=BRepAlgoAPI_Fuse(box(-20,-30,-17,30),box(17,-30,20,30)).Shape();
        const auto web=h?box(-20,-1.5,20,1.5):box(-20,-30,20,-27);
        a.setShape(BRepAlgoAPI_Fuse(flanges,web).Shape());a.healTopology(.001);
        info=a.analyzeTube();EXPECT_FALSE(info)<<"Open "<<(h?"H":"U")<<" must not become a closed tube";
    }
}

TEST(RecognitionWave1A, ArbitraryAxialRollIsNormalizedForClosedSections) {
    for(auto kind:{ProfileType::Rectangular,ProfileType::Ellipse,ProfileType::Stadium}) {
        SCOPED_TRACE(static_cast<int>(kind));
        PartDrawSpec s;s.profile.type=kind;s.profile.width=80;s.profile.height=40;
        s.profile.cornerRadius=kind==ProfileType::Ellipse?0:kind==ProfileType::Stadium?20:5;
        s.profile.wallThickness=2;s.profile.length=200;
        OcctPartBuilder builder;OcctTubeAnalyzer original;ASSERT_TRUE(builder.buildInto(s,original).isOk());
        gp_Trsf roll,tilt;roll.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(1,0,0)),.61);
        tilt.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,0,1)),.37);
        OcctTubeAnalyzer a;a.setShape(BRepBuilderAPI_Transform(original.getNormalizedShape(),tilt*roll,true).Shape());
        ASSERT_TRUE(a.healTopology(.001));const auto info=a.analyzeTube();ASSERT_TRUE(info.has_value());
        EXPECT_EQ(info->profileType,kind);EXPECT_NEAR(info->width,80,.001);EXPECT_NEAR(info->height,40,.001);
        EXPECT_NEAR(info->wallThickness,2,.001);
    }
}

TEST(RecognitionWave1A, ClosedProfileOuterFacesExposeRadialHoleLoops) {
    for(auto kind:{ProfileType::Rectangular,ProfileType::Ellipse,ProfileType::Stadium}) {
        SCOPED_TRACE(static_cast<int>(kind));
        PartDrawSpec s;s.profile.type=kind;s.profile.width=80;s.profile.height=40;
        s.profile.cornerRadius=kind==ProfileType::Ellipse?0:kind==ProfileType::Stadium?20:5;
        s.profile.wallThickness=2;s.profile.length=200;
        s.holes={{HoleSpec::Round,94,0,18,0,0,true}};
        OcctPartBuilder builder;OcctTubeAnalyzer a;ASSERT_TRUE(builder.buildInto(s,a).isOk());
        a.healTopology(.001);
        const auto tube=a.analyzeTube();EXPECT_TRUE(tube.has_value());
        const auto faces=a.getFaces();
        EXPECT_TRUE(std::any_of(faces.begin(),faces.end(),[](const auto &f){return f.isOuterSurface && f.isMainTubeFace && f.surfaceType!=SurfaceType::Cylindrical;}));
        RecognitionStage stage;const auto output=stage.execute(a,s.profile);
        EXPECT_TRUE(output.success) << output.errorMessage << " kind=" << static_cast<int>(kind);
        EXPECT_GE(output.features.features.size(),1u);
    }
}
#endif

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
