#include <gtest/gtest.h>
#include <core/part_draw_spec.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/api/ITubeAnalyzer.h>
#include <geometry/occt/OcctPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <BRepCheck_Analyzer.hxx>
#include <BRepClass3d_SolidClassifier.hxx>
#include <BRepBndLib.hxx>
#include <Bnd_Box.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>

using namespace ltc;

TEST(PartBuilder, Wave1BApprovedDimensionAndMiterExamples) {
    struct Example {ProfileType kind;double w,h,d,web,r,length,left,right;};
    const Example examples[]={
        {ProfileType::Angle,80,60,4,0,0,200,0,0},
        {ProfileType::Angle,50,50,5,0,4,200,45,30},
        {ProfileType::Channel,80,40,5,0,4,200,30,15},
        {ProfileType::HBeam,100,100,8,6,5,250,0,0},
        {ProfileType::HBeam,100,100,8,6,5,250,30,30}};
    for(const auto &e:examples) {
        PartDrawSpec s;s.profile.type=e.kind;s.profile.width=e.w;s.profile.height=e.h;
        s.profile.wallThickness=e.d;s.profile.webThickness=e.web;s.profile.cornerRadius=e.r;s.profile.length=e.length;
        s.beginMiterDeg=e.left;s.endMiterDeg=e.right;
        OcctTubeAnalyzer a;auto builder=GeometryFactory::createPartBuilder();auto built=builder->buildInto(s,a);
        ASSERT_TRUE(built.isOk()) << (built.isErr()?built.error():"");
        EXPECT_TRUE(BRepCheck_Analyzer(a.getNormalizedShape()).IsValid());
        Bnd_Box b;b.SetGap(0);BRepBndLib::AddOptimal(a.getNormalizedShape(),b,false,false);
        double x0,y0,z0,x1,y1,z1;b.Get(x0,y0,z0,x1,y1,z1);
        EXPECT_NEAR(x0,0,1e-6);EXPECT_NEAR(x1,axialEnvelopeMaxMm(s.camProfile()),1e-6);
    }
}

TEST(PartBuilder, Wave1BOpenSolidsExactAreaMiterEnvelopeAndFaceHoles) {
    for(auto kind:{ProfileType::Angle,ProfileType::Channel,ProfileType::HBeam})
    for(double radius:{0.,4.}) {
        PartDrawSpec s;s.profile.type=kind;s.profile.width=kind==ProfileType::Angle?60:kind==ProfileType::Channel?80:100;
        s.profile.height=kind==ProfileType::Angle?80:kind==ProfileType::Channel?40:100;
        s.profile.wallThickness=kind==ProfileType::HBeam?8:kind==ProfileType::Angle?4:5;
        s.profile.webThickness=kind==ProfileType::HBeam?6:0;s.profile.cornerRadius=radius;s.profile.length=200;
        const double w=s.profile.width,h=s.profile.height,d=s.profile.wallThickness,r=radius;
        const double extra=r*r*(1-M_PI/4),moment=r*r*r*(5./6-M_PI/4);
        double area=0,my=0;
        if(kind==ProfileType::Angle) {
            area=d*(w+h-d)+extra;
            my=(w*d-d*d)*(-h/2+d/2)+extra*(-h/2+d)+moment;
        } else if(kind==ProfileType::Channel) {
            area=d*(w+2*h-2*d)+2*extra;
            my=w*d*(h/2-d/2)-d*d*(h-d)+2*(extra*(h/2-d)-moment);
        } else area=2*w*d+(h-2*d)*6+4*extra;
        for(bool miter:{false,true}) {
            s.beginMiterDeg=miter?45:0;s.endMiterDeg=miter?30:0;
            OcctTubeAnalyzer analyzer;auto builder=GeometryFactory::createPartBuilder();
            const auto built=builder->buildInto(s,analyzer);ASSERT_TRUE(built.isOk()) << (built.isErr()?built.error():"");
            const auto &shape=analyzer.getNormalizedShape();ASSERT_TRUE(BRepCheck_Analyzer(shape).IsValid());
            GProp_GProps volume;BRepGProp::VolumeProperties(shape,volume);
            EXPECT_NEAR(volume.Mass(),area*200+(miter?(1/std::sqrt(3.)-1)*my:0),1e-3);
            Bnd_Box box;box.SetGap(0);BRepBndLib::AddOptimal(shape,box,false,false);
            double x0,y0,z0,x1,y1,z1;box.Get(x0,y0,z0,x1,y1,z1);
            EXPECT_NEAR(x0,0,1e-6);EXPECT_NEAR(x1,axialEnvelopeMaxMm(s.camProfile()),1e-6);
            EXPECT_NEAR(y1-y0,h,1e-6);EXPECT_NEAR(z1-z0,w,1e-6);
        }
        s.beginMiterDeg=s.endMiterDeg=0;
        s.holes={{HoleSpec::Round,80,kind==ProfileType::Angle?180.:kind==ProfileType::HBeam?30.:0.,6,0,0,true},
                 {HoleSpec::Round,120,kind==ProfileType::Angle?-90.:90.,6,0,0,true}};
        OcctTubeAnalyzer punched;auto builder=GeometryFactory::createPartBuilder();
        auto built=builder->buildInto(s,punched);ASSERT_TRUE(built.isOk());
        EXPECT_TRUE(BRepCheck_Analyzer(punched.getNormalizedShape()).IsValid());
        GProp_GProps volume;BRepGProp::VolumeProperties(punched.getNormalizedShape(),volume);
        const double removed=M_PI*9*(d+(kind==ProfileType::HBeam?6:d));
        EXPECT_NEAR(volume.Mass(),area*200-removed,1e-3);
    }
}

TEST(PartBuilder, Wave1AEllipseHasUniformNormalWallOffset) {
    PartDrawSpec s; s.profile.type=ProfileType::Ellipse; s.profile.width=80;
    s.profile.height=40; s.profile.length=200; s.profile.wallThickness=2;
    OcctTubeAnalyzer analyzer; auto builder=GeometryFactory::createPartBuilder();
    auto result=builder->buildInto(s,analyzer); ASSERT_TRUE(result.isOk());
    // Offset extrusion faces need OCCT's adaptive Gauss-Kronrod integration.
    GProp_GProps props;
    const double integrationError=BRepGProp::VolumePropertiesGK(analyzer.getNormalizedShape(),props,1e-9,true,true);
    ASSERT_GE(integrationError,0);
    EXPECT_NEAR(props.Mass(),200*(2*s.profile.perimeter()-M_PI*4),1e-2);
}

TEST(PartBuilder, Wave1AClosedSolidsMiterEnvelopeAndHoles) {
    for(auto kind:{ProfileType::Round,ProfileType::Square,ProfileType::Rectangular,ProfileType::Ellipse,ProfileType::Stadium}) {
        PartDrawSpec s; s.profile.type=kind; s.profile.outerRadius=50;
        s.profile.width=80; s.profile.height=kind==ProfileType::Square?80:40;
        s.profile.cornerRadius=kind==ProfileType::Round || kind==ProfileType::Ellipse?0:kind==ProfileType::Stadium?20:5;
        s.profile.wallThickness=2; s.profile.length=200;
        s.beginMiterDeg=45; s.endMiterDeg=30;
        OcctTubeAnalyzer analyzer; auto builder=GeometryFactory::createPartBuilder();
        const auto built=builder->buildInto(s,analyzer); ASSERT_TRUE(built.isOk()) << (built.isErr()?built.error():"");
        const auto &shape=analyzer.getNormalizedShape(); ASSERT_TRUE(BRepCheck_Analyzer(shape).IsValid());
        GProp_GProps volume; BRepGProp::VolumePropertiesGK(shape,volume,1e-8,true,true);
        EXPECT_GT(volume.Mass(),0) << static_cast<int>(kind);
        Bnd_Box box; box.SetGap(0); BRepBndLib::AddOptimal(shape,box,false,false);
        double xmin,ymin,zmin,xmax,ymax,zmax; box.Get(xmin,ymin,zmin,xmax,ymax,zmax);
        const double h=kind==ProfileType::Round?100:s.profile.height;
        EXPECT_NEAR(xmin,0,1e-6); EXPECT_NEAR(xmax,200+h/2*(1+1/std::sqrt(3.)),1e-6);
        EXPECT_NEAR(ymax-ymin,h,1e-6);
        EXPECT_NEAR(zmax-zmin,kind==ProfileType::Round?100:80,1e-6);
        s.holes={{HoleSpec::Round,100,0,10,0,0,true},{HoleSpec::Rect,140,90,0,10,8,true}};
        EXPECT_TRUE(builder->buildInto(s,analyzer).isOk());
    }
}

TEST(PartBuilder, Wave1AIntersectingEndPlanesRejected) {
    PartDrawSpec s; s.profile.outerRadius=50; s.profile.wallThickness=2; s.profile.length=20;
    s.beginMiterDeg=60; s.endMiterDeg=-60;
    OcctTubeAnalyzer analyzer; auto builder=GeometryFactory::createPartBuilder();
    auto result=builder->buildInto(s,analyzer); ASSERT_TRUE(result.isErr());
    EXPECT_NE(result.error().find("end cut planes intersect"),std::string::npos);
}

// Các test này cần OCCT (USE_OCCT=ON). buildInto dựng shape thật.

static PartDrawSpec roundSpec() {
    PartDrawSpec s;
    s.profile.type = ProfileType::Round;
    s.profile.outerRadius = 40.0;
    s.profile.wallThickness = 2.0;
    s.profile.length = 1000.0;
    return s;
}

static PartDrawSpec rectSpec() {
    PartDrawSpec s;
    s.profile.type = ProfileType::Rectangular;
    s.profile.width = 60.0;
    s.profile.height = 40.0;
    s.profile.wallThickness = 2.0;
    s.profile.length = 1000.0;
    return s;
}

TEST(PartBuilder, RoundHollowTubeBuilds) {
    auto builder = GeometryFactory::createPartBuilder();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    ASSERT_NE(builder, nullptr);

    auto r = builder->buildInto(roundSpec(), *analyzer);
    EXPECT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
}

TEST(PartBuilder, RectHollowTubeBuilds) {
    auto builder = GeometryFactory::createPartBuilder();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto r = builder->buildInto(rectSpec(), *analyzer);
    EXPECT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
}

TEST(PartBuilder, InvalidSpecRejected) {
    auto builder = GeometryFactory::createPartBuilder();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto s = roundSpec();
    s.profile.wallThickness = 50.0;   // >= outerRadius
    auto r = builder->buildInto(s, *analyzer);
    EXPECT_TRUE(r.isErr());
}

TEST(PartBuilder, RoundTubeWithRoundHole) {
    auto builder = GeometryFactory::createPartBuilder();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto s = roundSpec();
    HoleSpec h; h.kind = HoleSpec::Round; h.x = 500.0; h.a = 90.0; h.diameter = 20.0;
    s.holes.push_back(h);
    auto r = builder->buildInto(s, *analyzer);
    EXPECT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
}

TEST(PartBuilder, RoundTubeWithRectHole) {
    auto builder = GeometryFactory::createPartBuilder();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto s = roundSpec();
    HoleSpec h; h.kind = HoleSpec::Rect; h.x = 500.0; h.a = 0.0; h.width = 30.0; h.height = 20.0;
    s.holes.push_back(h);
    auto r = builder->buildInto(s, *analyzer);
    EXPECT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
}

TEST(PartBuilder, RectTubeWithHole) {
    auto builder = GeometryFactory::createPartBuilder();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto s = rectSpec();
    HoleSpec h; h.kind = HoleSpec::Round; h.x = 500.0; h.a = 0.0; h.diameter = 15.0;
    s.holes.push_back(h);
    auto r = builder->buildInto(s, *analyzer);
    EXPECT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
}

TEST(PartBuilder, TwoHoles) {
    auto builder = GeometryFactory::createPartBuilder();
    auto analyzer = GeometryFactory::createTubeAnalyzer();
    auto s = roundSpec();
    HoleSpec h1; h1.kind = HoleSpec::Round; h1.x = 300.0; h1.a = 0.0; h1.diameter = 15.0;
    HoleSpec h2; h2.kind = HoleSpec::Round; h2.x = 700.0; h2.a = 180.0; h2.diameter = 15.0;
    s.holes.push_back(h1);
    s.holes.push_back(h2);
    auto r = builder->buildInto(s, *analyzer);
    EXPECT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
}

namespace {

PartDrawSpec smartRectSpec(double lengthMm = 140.0) {
    PartDrawSpec s;
    s.profile.type = ProfileType::Rectangular;
    s.profile.width = 60.0;
    s.profile.height = 40.0;
    s.profile.cornerRadius = 3.0;
    s.profile.wallThickness = 2.0;
    s.profile.length = lengthMm;
    s.authoredInSmartDraw = true;
    return s;
}

double shapeVolume(const TopoDS_Shape& shape) {
    GProp_GProps props;
    BRepGProp::VolumePropertiesGK(shape, props, 1e-8, true, true);
    return props.Mass();
}

int solidCountOf(const TopoDS_Shape& shape) {
    int count = 0;
    for (TopExp_Explorer exp(shape, TopAbs_SOLID); exp.More(); exp.Next()) {
        ++count;
    }
    return count;
}

bool pointInsideSolid(const TopoDS_Shape& shape, double x, double y, double z) {
    BRepClass3d_SolidClassifier cls(shape, gp_Pnt(x, y, z), 1e-6);
    return cls.State() == TopAbs_IN;
}

} // namespace

TEST(PartBuilderSmartDraw, BranchExtrusionVariantsAndCutterPreview) {
    const auto baseSpec = smartRectSpec(140.0);
    OcctTubeAnalyzer baseAnalyzer;
    auto builder = GeometryFactory::createPartBuilder();
    ASSERT_TRUE(builder->buildInto(baseSpec, baseAnalyzer).isOk());
    const double baseVol = shapeVolume(baseAnalyzer.getNormalizedShape());

    // 1. Verify buildSmartFeatureCutter builds valid solids for all 4 feature kinds & branch shapes.
    {
        std::string err;
        SmartDrawFeature fCircle{"c1", "Circle", false, SmartBranchHole{}};
        auto sCircle = OcctPartBuilder::buildSmartFeatureCutter(fCircle, baseSpec.profile, err);
        ASSERT_FALSE(sCircle.IsNull()) << err;
        EXPECT_TRUE(BRepCheck_Analyzer(sCircle).IsValid());

        SmartBranchHole rectHole;
        rectHole.shape = BranchShapeKind::Rectangle;
        rectHole.widthMm = 18.0;
        rectHole.heightMm = 10.0;
        rectHole.cornerRadiusMm = 2.0;
        SmartDrawFeature fRect{"r1", "Rect", false, rectHole};
        auto sRect = OcctPartBuilder::buildSmartFeatureCutter(fRect, baseSpec.profile, err);
        ASSERT_FALSE(sRect.IsNull()) << err;
        EXPECT_TRUE(BRepCheck_Analyzer(sRect).IsValid());

        SmartBranchHole waistHole;
        waistHole.shape = BranchShapeKind::Waist;
        waistHole.widthMm = 10.0;
        waistHole.heightMm = 22.0; // vertical stadium
        SmartDrawFeature fWaist{"w1", "Waist", false, waistHole};
        auto sWaist = OcctPartBuilder::buildSmartFeatureCutter(fWaist, baseSpec.profile, err);
        ASSERT_FALSE(sWaist.IsNull()) << err;
        EXPECT_TRUE(BRepCheck_Analyzer(sWaist).IsValid());

        SmartBranchHole ellHole;
        ellHole.shape = BranchShapeKind::Ellipse;
        ellHole.widthMm = 12.0;
        ellHole.heightMm = 20.0; // height > width
        SmartDrawFeature fEll{"e1", "Ellipse", false, ellHole};
        auto sEll = OcctPartBuilder::buildSmartFeatureCutter(fEll, baseSpec.profile, err);
        ASSERT_FALSE(sEll.IsNull()) << err;
        EXPECT_TRUE(BRepCheck_Analyzer(sEll).IsValid());

        SmartDrawFeature fVg{"v1", "VG", false, SmartSharpVGroove{}};
        auto sVg = OcctPartBuilder::buildSmartFeatureCutter(fVg, baseSpec.profile, err);
        ASSERT_FALSE(sVg.IsNull()) << err;
        EXPECT_TRUE(BRepCheck_Analyzer(sVg).IsValid());

        SmartDrawFeature fPc{"p1", "PC", false, SmartPlaneCut{}};
        auto sPc = OcctPartBuilder::buildSmartFeatureCutter(fPc, baseSpec.profile, err);
        ASSERT_FALSE(sPc.IsNull()) << err;
        EXPECT_TRUE(BRepCheck_Analyzer(sPc).IsValid());

        SmartDrawFeature fArc{"a1", "Arc", false, SmartArcEnd{}};
        auto sArc = OcctPartBuilder::buildSmartFeatureCutter(fArc, baseSpec.profile, err);
        ASSERT_FALSE(sArc.IsNull()) << err;
        EXPECT_TRUE(BRepCheck_Analyzer(sArc).IsValid());
    }

    // (a) Single-wall Circle D14 hole: cuts +Y top wall only, leaves -Y bottom wall intact.
    {
        auto spec = baseSpec;
        SmartBranchHole single;
        single.shape = BranchShapeKind::Circle;
        single.diameterMm = 14.0;
        single.throughAll = false;
        single.extrusionLengthMm = 6.0;
        single.xMm = 35.0;
        spec.smartFeatures.push_back({"sf-1", "Single", false, single});

        OcctTubeAnalyzer a;
        auto r = builder->buildInto(spec, a);
        ASSERT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
        const auto& sh = a.getNormalizedShape();
        EXPECT_TRUE(BRepCheck_Analyzer(sh).IsValid());
        EXPECT_EQ(solidCountOf(sh), 1);
        EXPECT_FALSE(pointInsideSolid(sh, 35.0, 19.0, 0.0));  // +Y wall pierced
        EXPECT_TRUE(pointInsideSolid(sh, 35.0, -19.0, 0.0));  // -Y wall intact
        EXPECT_LT(shapeVolume(sh), baseVol - 250.0);
    }

    // (b) Through-all Waist 24x12 hole: pierces both +Y and -Y walls.
    {
        auto spec = baseSpec;
        SmartBranchHole waist;
        waist.shape = BranchShapeKind::Waist;
        waist.widthMm = 24.0;
        waist.heightMm = 12.0;
        waist.throughAll = true;
        waist.xMm = 75.0;
        spec.smartFeatures.push_back({"sf-2", "Waist", false, waist});

        OcctTubeAnalyzer a;
        auto r = builder->buildInto(spec, a);
        ASSERT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
        const auto& sh = a.getNormalizedShape();
        EXPECT_TRUE(BRepCheck_Analyzer(sh).IsValid());
        EXPECT_EQ(solidCountOf(sh), 1);
        EXPECT_FALSE(pointInsideSolid(sh, 75.0, 19.0, 0.0));
        EXPECT_FALSE(pointInsideSolid(sh, 75.0, -19.0, 0.0));
    }

    // (c) Oblique 30 deg Ellipse 20x12 hole + (d) 2x2 axial/rotary array of Rectangle 12x8 holes.
    {
        auto spec = baseSpec;
        SmartBranchHole ell;
        ell.shape = BranchShapeKind::Ellipse;
        ell.widthMm = 20.0;
        ell.heightMm = 12.0;
        ell.throughAll = true;
        ell.ryDeg = 30.0;
        ell.xMm = 110.0;
        spec.smartFeatures.push_back({"sf-3", "ObliqueEll", false, ell});

        SmartBranchHole arr;
        arr.shape = BranchShapeKind::Rectangle;
        arr.widthMm = 12.0;
        arr.heightMm = 8.0;
        arr.cornerRadiusMm = 1.5;
        arr.throughAll = false;
        arr.extrusionLengthMm = 6.0;
        arr.xMm = 35.0;
        arr.arrayEnabled = true;
        arr.axialCount = 2;
        arr.axialPitchMm = 35.0;
        arr.rotaryCount = 2;
        arr.rotaryStepDeg = 90.0;
        spec.smartFeatures.push_back({"sf-4", "RectArray", false, arr});

        OcctTubeAnalyzer a;
        auto r = builder->buildInto(spec, a);
        ASSERT_TRUE(r.isOk()) << (r.isErr() ? r.error() : "");
        const auto& sh = a.getNormalizedShape();
        EXPECT_TRUE(BRepCheck_Analyzer(sh).IsValid());
        EXPECT_EQ(solidCountOf(sh), 1);
        // +Y face pierced at x=35 and x=70; +Z face pierced at x=35 and x=70.
        EXPECT_FALSE(pointInsideSolid(sh, 35.0, 19.0, 0.0));
        EXPECT_FALSE(pointInsideSolid(sh, 70.0, 19.0, 0.0));
        EXPECT_FALSE(pointInsideSolid(sh, 35.0, 0.0, 29.0));
        EXPECT_FALSE(pointInsideSolid(sh, 70.0, 0.0, 29.0));
    }

    // Out-of-tube non-intersecting branch hole preserves valid base solid; severing cut fails cleanly.
    {
        auto spec = baseSpec;
        SmartBranchHole outside;
        outside.yMm = 500.0;
        spec.smartFeatures.push_back({"sf-out", "Out", false, outside});
        OcctTubeAnalyzer a;
        ASSERT_TRUE(builder->buildInto(spec, a).isOk());
        EXPECT_NEAR(shapeVolume(a.getNormalizedShape()), baseVol, 1e-3);

        auto destroyed = baseSpec;
        SmartPlaneCut wipe;
        wipe.xMm = 200.0;
        wipe.rzDeg = 0.0;
        wipe.cutLeftSide = true; // discards x <= 200, destroying all of [0, 140]
        destroyed.smartFeatures.push_back({"sf-wipe", "Wipe", false, wipe});
        OcctTubeAnalyzer bad;
        auto rBad = builder->buildInto(destroyed, bad);
        ASSERT_TRUE(rBad.isErr());
        EXPECT_NE(rBad.error().find("Invalid part geometry after feature cut"), std::string::npos);

        auto severed = baseSpec;
        SmartSharpVGroove splitVg;
        splitVg.xMm = 70.0;
        splitVg.vAngleDeg = 90.0;
        splitVg.bottomClearanceMm = 0.0; // cuts completely through bottom wall into 2 disconnected pieces
        severed.smartFeatures.push_back({"sf-split", "Split", false, splitVg});
        OcctTubeAnalyzer badSplit;
        auto rSplit = builder->buildInto(severed, badSplit);
        EXPECT_TRUE(rSplit.isErr());
    }
}

TEST(PartBuilderSmartDraw, MarkLeavesSolidUnpiercedAndHiddenTogglesFeature) {
    const auto baseSpec = smartRectSpec(140.0);
    auto builder = GeometryFactory::createPartBuilder();
    OcctTubeAnalyzer baseAnalyzer;
    ASSERT_TRUE(builder->buildInto(baseSpec, baseAnalyzer).isOk());
    const double baseVol = shapeVolume(baseAnalyzer.getNormalizedShape());

    auto spec = baseSpec;
    SmartBranchHole markHole;
    markHole.diameterMm = 16.0;
    markHole.xMm = 60.0;
    markHole.isMark = true;
    spec.smartFeatures.push_back({"sf-mark", "MarkHole", false, markHole});

    SmartSharpVGroove markVg;
    markVg.xMm = 100.0;
    markVg.isMark = true;
    spec.smartFeatures.push_back({"sf-mark-vg", "MarkVG", false, markVg});

    SmartBranchHole hiddenCut;
    hiddenCut.diameterMm = 16.0;
    hiddenCut.throughAll = true;
    hiddenCut.xMm = 40.0;
    spec.smartFeatures.push_back({"sf-hid", "HiddenCut", true, hiddenCut});

    OcctTubeAnalyzer a;
    ASSERT_TRUE(builder->buildInto(spec, a).isOk());
    EXPECT_NEAR(shapeVolume(a.getNormalizedShape()), baseVol, 1e-4);

    // Unhide the cut feature -> now pierces the solid.
    spec.smartFeatures.back().hidden = false;
    OcctTubeAnalyzer aUnhidden;
    ASSERT_TRUE(builder->buildInto(spec, aUnhidden).isOk());
    EXPECT_LT(shapeVolume(aUnhidden.getNormalizedShape()), baseVol - 500.0);
}

TEST(PartBuilderSmartDraw, SharpVGroovePlaneCutAndArcPipeCopeShiftMinXToZero) {
    auto spec = smartRectSpec(160.0);
    SmartPlaneCut pc;
    pc.xMm = 20.0;
    pc.rzDeg = 30.0;
    pc.cutLeftSide = true;

    SmartSharpVGroove vg;
    vg.xMm = 80.0;
    vg.vAngleDeg = 90.0;
    vg.bottomClearanceMm = 1.0;

    SmartArcEnd arc;
    arc.rightEnd = true;
    arc.radiusMm = 25.0;
    arc.penetrationMm = 15.0;

    spec.smartFeatures = {
        {"sf-pc", "Plane cut", false, pc},
        {"sf-vg", "Sharp V-groove", false, vg},
        {"sf-arc", "Arc tube top", false, arc},
    };

    std::string err;
    TopoDS_Shape solid = OcctPartBuilder::buildSolidShape(spec, err);
    ASSERT_FALSE(solid.IsNull()) << err;
    EXPECT_TRUE(BRepCheck_Analyzer(solid).IsValid());
    EXPECT_EQ(solidCountOf(solid), 1);

    Bnd_Box box;
    box.SetGap(0.0);
    BRepBndLib::AddOptimal(solid, box, false, false);
    double xmin, ymin, zmin, xmax, ymax, zmax;
    box.Get(xmin, ymin, zmin, xmax, ymax, zmax);
    EXPECT_NEAR(xmin, 0.0, 1e-6);
    EXPECT_GT(xmax, 100.0);
    EXPECT_LT(xmax, 160.0);
}


TEST(PartBuilderSmartDraw, Wave3BAllNewOpenProfilesNestedHoleReverseCutAndSixVGrooves) {
    auto builder = GeometryFactory::createPartBuilder();

    // 1. Build valid OCCT solids for HotRolledAngle, HotRolledChannel, FlatSteel, CSteel, TSteel
    for (ProfileType pt : {ProfileType::HotRolledAngle, ProfileType::HotRolledChannel,
                           ProfileType::FlatSteel, ProfileType::CSteel, ProfileType::TSteel}) {
        PartDrawSpec s;
        s.authoredInSmartDraw = true;
        s.profile.type = pt;
        s.profile.length = 100.0;
        s.profile.width = 80.0;
        s.profile.height = (pt == ProfileType::FlatSteel) ? 6.0 : 40.0;
        s.profile.wallThickness = (pt == ProfileType::FlatSteel) ? 6.0 : (pt == ProfileType::CSteel ? 2.0 : 5.0);
        s.profile.webThickness = 5.0;
        s.profile.cornerRadius = (pt == ProfileType::FlatSteel) ? 0.0 : 3.0;
        s.profile.tipRadius = 1.5;
        s.profile.flangeSlope = 0.08;
        s.profile.flangeLength = 12.0;

        OcctTubeAnalyzer analyzer;
        auto res = builder->buildInto(s, analyzer);
        ASSERT_TRUE(res.isOk()) << "ProfileType=" << static_cast<int>(pt)
                                << " err=" << (res.isErr() ? res.error() : "");
        EXPECT_TRUE(BRepCheck_Analyzer(analyzer.getNormalizedShape()).IsValid());
        EXPECT_EQ(solidCountOf(analyzer.getNormalizedShape()), 1);
    }

    // 2. NestedHole + planar X/Y array + Reverse cut + all 6 VGrooveKinds
    const auto baseSpec = smartRectSpec(160.0);
    {
        auto spec = baseSpec;
        SmartBranchHole nh;
        nh.shape = BranchShapeKind::NestedHole;
        nh.throughAll = false;
        nh.extrusionLengthMm = 8.0;
        nh.xMm = 45.0;
        nh.arrayEnabled = true;
        nh.arrangeByXY = true;
        nh.arrayCountX = 1;
        nh.arrayCountY = 2;
        nh.arrayOffsetYMm = 35.0;
        nh.nestedHoles = {
            {NestedHoleShapeKind::Circular, 0.0, 0.0, 14.0, 14.0, 14.0, 0.0, 0.0, false},
            {NestedHoleShapeKind::Square, 0.0, 0.0, 6.0, 6.0, 6.0, 0.0, 0.0, true},
        };
        spec.smartFeatures.push_back({"nh", "Extrusion cut--Nested hole", false, nh});

        OcctTubeAnalyzer a;
        auto res = builder->buildInto(spec, a);
        ASSERT_TRUE(res.isOk()) << (res.isErr() ? res.error() : "");
        EXPECT_FALSE(pointInsideSolid(a.getNormalizedShape(), 45.0, 19.0, 0.0));
        EXPECT_FALSE(pointInsideSolid(a.getNormalizedShape(), 80.0, 19.0, 0.0));
    }

    // Reverse cut keeps ONLY the region inside the cutter footprint
    {
        auto spec = baseSpec;
        spec.profile.length = 80.0;
        SmartBranchHole rev;
        rev.shape = BranchShapeKind::Rectangle;
        rev.widthMm = 50.0;  // axial X span [15, 65]
        rev.heightMm = 70.0; // spans full Z width (60 mm) so tube stays 1 connected solid
        rev.throughAll = true;
        rev.reverseCut = true;
        rev.xMm = 40.0;
        spec.smartFeatures.push_back({"rev", "Reverse", false, rev});

        std::string err;
        TopoDS_Shape sh = OcctPartBuilder::buildSolidShape(spec, err);
        ASSERT_FALSE(sh.IsNull()) << err;
        EXPECT_EQ(solidCountOf(sh), 1);
    }

    for (VGrooveKind vk : {VGrooveKind::Sharp, VGrooveKind::Round, VGrooveKind::Left90,
                           VGrooveKind::Right90, VGrooveKind::CutBottom, VGrooveKind::BottomReleaseHole}) {
        auto spec = baseSpec;
        SmartSharpVGroove vg;
        vg.grooveKind = vk;
        vg.xMm = 80.0;
        vg.bottomClearanceMm = 2.0;
        spec.smartFeatures.push_back({"vg", defaultSmartFeatureName(vg), false, vg});
        std::string err;
        TopoDS_Shape sh = OcctPartBuilder::buildSolidShape(spec, err);
        ASSERT_FALSE(sh.IsNull()) << "VGrooveKind=" << static_cast<int>(vk) << " err=" << err;
        EXPECT_EQ(solidCountOf(sh), 1);
    }
}

TEST(PartBuilderSmartDraw, R58TubeKitParityVGroovesNestedIslandsArcCrownAndCenterExtrude) {
    auto builder = GeometryFactory::createPartBuilder();
    const auto baseSpec = smartRectSpec(150.0); // 60x40x150, wall=2 (y in [-20, 20], z in [-30, 30])

    // 1. extrudeFromCenter: [0, +extrusionLength] pierces ONLY top (+Y) wall;
    //    reverseDirection pierces ONLY bottom (-Y) wall; throughAll pierces BOTH walls.
    {
        auto topOnly = baseSpec;
        SmartBranchHole bh;
        bh.shape = BranchShapeKind::Circle;
        bh.diameterMm = 14.0;
        bh.extrudeFromCenter = true;
        bh.throughAll = false;
        bh.reverseDirection = false;
        bh.extrusionLengthMm = 50.0;
        bh.xMm = 60.0;
        topOnly.smartFeatures.push_back({"top", "Extrusion cut--Circle", false, bh});

        OcctTubeAnalyzer aTop;
        auto extTop = builder->buildAndExtractSmartDraw(topOnly, 0.0, aTop);
        ASSERT_TRUE(extTop.isOk()) << (extTop.isErr() ? extTop.error() : "");
        // 2 end cutoffs + 1 top hole = 3 features (NOT 4!)
        EXPECT_EQ(extTop.value().features.features.size(), 3u);
        EXPECT_FALSE(pointInsideSolid(aTop.getNormalizedShape(), 60.0, 19.0, 0.0));
        EXPECT_TRUE(pointInsideSolid(aTop.getNormalizedShape(), 60.0, -19.0, 0.0));

        auto botOnly = topOnly;
        std::get<SmartBranchHole>(botOnly.smartFeatures.front().data).reverseDirection = true;
        OcctTubeAnalyzer aBot;
        auto extBot = builder->buildAndExtractSmartDraw(botOnly, 0.0, aBot);
        ASSERT_TRUE(extBot.isOk()) << (extBot.isErr() ? extBot.error() : "");
        EXPECT_EQ(extBot.value().features.features.size(), 3u);
        EXPECT_TRUE(pointInsideSolid(aBot.getNormalizedShape(), 60.0, 19.0, 0.0));
        EXPECT_FALSE(pointInsideSolid(aBot.getNormalizedShape(), 60.0, -19.0, 0.0));
    }

    // 2. globalXYArray (Arrange X/Y OFF) vs branch-local arrangeByXY (Arrange X/Y ON) on rotated branch
    {
        auto specGlobal = baseSpec;
        SmartBranchHole arr;
        arr.shape = BranchShapeKind::Circle;
        arr.diameterMm = 8.0;
        arr.extrudeFromCenter = true;
        arr.globalXYArray = true;
        arr.arrangeByXY = false;
        arr.throughAll = false;
        arr.extrusionLengthMm = 50.0;
        arr.xMm = 40.0;
        arr.ryDeg = 45.0; // Z_tk rotation by 45 deg
        arr.arrayEnabled = true;
        arr.arrayCountX = 1;
        arr.arrayCountY = 2;
        arr.arrayOffsetYMm = 40.0;
        specGlobal.smartFeatures.push_back({"arr-g", "Extrusion cut--Circle", false, arr});

        std::string err;
        TopoDS_Shape shGlobal = OcctPartBuilder::buildSolidShape(specGlobal, err);
        ASSERT_FALSE(shGlobal.IsNull()) << err;
        // Global Y_tk step moves purely along X_cam: second hole at (80, 19, 0)
        EXPECT_FALSE(pointInsideSolid(shGlobal, 80.0, 19.0, 0.0));

        auto specLocal = specGlobal;
        std::get<SmartBranchHole>(specLocal.smartFeatures.front().data).arrangeByXY = true;
        TopoDS_Shape shLocal = OcctPartBuilder::buildSolidShape(specLocal, err);
        ASSERT_FALSE(shLocal.IsNull()) << err;
        // Local rotated step moves along (cos 45, 0, -sin 45)*40 = (+28.28, 0, -28.28), NOT (80, 19, 0)!
        EXPECT_TRUE(pointInsideSolid(shLocal, 80.0, 19.0, 0.0));
    }

    // 3. 3-level recursive NestedHole island (Outer D=34 cut -> Child Square 20x20 island -> Grandchild D=8 cut)
    {
        auto specIsland = baseSpec;
        SmartBranchHole nh;
        nh.shape = BranchShapeKind::NestedHole;
        nh.extrudeFromCenter = true;
        nh.throughAll = false;
        nh.extrusionLengthMm = 50.0;
        nh.xMm = 75.0;
        SmartNestedHoleItem outer{NestedHoleShapeKind::Circular, 0.0, 0.0, 34.0, 34.0, 34.0, 0.0, 0.0, false, -1};
        SmartNestedHoleItem island{NestedHoleShapeKind::Square, 0.0, 0.0, 20.0, 20.0, 20.0, 0.0, 0.0, false, 0};
        SmartNestedHoleItem inner{NestedHoleShapeKind::Circular, 0.0, 0.0, 8.0, 8.0, 8.0, 0.0, 0.0, false, 1};
        nh.nestedHoles = {outer, island, inner};
        specIsland.smartFeatures.push_back({"nh-island", "Extrusion cut--Nested hole", false, nh});

        OcctTubeAnalyzer aIsl;
        auto extIsl = builder->buildAndExtractSmartDraw(specIsland, 0.0, aIsl);
        ASSERT_TRUE(extIsl.isOk()) << (extIsl.isErr() ? extIsl.error() : "");
        const TopoDS_Shape sh = aIsl.getNormalizedShape();
        // Annular ring at radius 13 mm is cut out; island ring at radius 7 mm is retained; center r=0 is cut out!
        EXPECT_FALSE(pointInsideSolid(sh, 88.0, 19.0, 0.0));
        EXPECT_TRUE(pointInsideSolid(sh, 82.0, 19.0, 0.0));
        EXPECT_FALSE(pointInsideSolid(sh, 75.0, 19.0, 0.0));
        // 2 end cutoffs + 3 nested top-wall loops = 5 features
        EXPECT_EQ(extIsl.value().features.features.size(), 5u);
    }

    // 4. Round V-groove bend-allowance anvil, Left90 vs Right90 asymmetry, CutBottom 3 reliefs, ArcReleaseHole
    {
        auto specRound = baseSpec;
        SmartSharpVGroove vgR;
        vgR.grooveKind = VGrooveKind::Round;
        vgR.bendRadiusMm = 10.0;
        vgR.bottomClearanceMm = 1.0;
        vgR.bendKFactor = 0.62;
        vgR.vAngleDeg = 90.0;
        vgR.xMm = 75.0;
        specRound.smartFeatures.push_back({"vg-r", "Extrusion cut--Round V-groove", false, vgR});
        std::string err;
        TopoDS_Shape shRound = OcctPartBuilder::buildSolidShape(specRound, err);
        ASSERT_FALSE(shRound.IsNull()) << err;
        // Flat bend-allowance bottom spans [-halfBA, +halfBA] with halfBA = (pi/4)*(10 + 0.62) = 8.341 mm;
        // at y = -18.5, tangent R=10 arc reaches x = 8.341 - sqrt(100 - 9.5^2) = 5.218 mm:
        // dx = +4.0 (x=79.0) is inside the anvil cavity (cut), while dx = +6.0 (x=81.0) is in the overhanging cusp!
        EXPECT_FALSE(pointInsideSolid(shRound, 79.0, -18.5, 29.0));
        EXPECT_TRUE(pointInsideSolid(shRound, 81.0, -18.5, 29.0));

        // Left 90 vs Right 90 quarter-circle asymmetry around xMm=75
        auto specL90 = baseSpec;
        SmartSharpVGroove vgL;
        vgL.grooveKind = VGrooveKind::Left90;
        vgL.bottomClearanceMm = 1.0;
        vgL.xMm = 75.0;
        specL90.smartFeatures.push_back({"vg-l90", "Extrusion cut--Left 90 °V-groove", false, vgL});
        TopoDS_Shape shL90 = OcctPartBuilder::buildSolidShape(specL90, err);
        ASSERT_FALSE(shL90.IsNull()) << err;
        EXPECT_TRUE(pointInsideSolid(shL90, 73.0, 19.0, 0.0));  // x < 75 untouched
        EXPECT_FALSE(pointInsideSolid(shL90, 80.0, 19.0, 0.0)); // x > 75 cut

        auto specR90 = baseSpec;
        SmartSharpVGroove vgRt;
        vgRt.grooveKind = VGrooveKind::Right90;
        vgRt.bottomClearanceMm = 1.0;
        vgRt.xMm = 75.0;
        specR90.smartFeatures.push_back({"vg-r90", "Extrusion cut--Right 90 °V-groove", false, vgRt});
        TopoDS_Shape shR90 = OcctPartBuilder::buildSolidShape(specR90, err);
        ASSERT_FALSE(shR90.IsNull()) << err;
        EXPECT_FALSE(pointInsideSolid(shR90, 70.0, 19.0, 0.0)); // x < 75 cut
        EXPECT_TRUE(pointInsideSolid(shR90, 77.0, 19.0, 0.0));  // x > 75 untouched

        // CutBottom 3 bottom relief cutouts (center slot + 2 side edge notches)
        auto specCB = baseSpec;
        SmartSharpVGroove vgCB;
        vgCB.grooveKind = VGrooveKind::CutBottom;
        vgCB.bottomCut = true;
        vgCB.bottomClearanceMm = 2.0;
        vgCB.bottomInnerWidthXMm = 6.0;
        vgCB.bottomInnerLengthYMm = 16.0;
        vgCB.bottomSideWidthWMm = 6.0;
        vgCB.bottomSideDepthDMm = 8.0;
        vgCB.xMm = 75.0;
        specCB.smartFeatures.push_back({"vg-cb", "Extrusion cut--Cut bottom V-groove", false, vgCB});
        TopoDS_Shape shCB = OcctPartBuilder::buildSolidShape(specCB, err);
        ASSERT_FALSE(shCB.IsNull()) << err;
        EXPECT_FALSE(pointInsideSolid(shCB, 75.0, -19.0, 0.0));   // center relief slot pierced
        EXPECT_FALSE(pointInsideSolid(shCB, 75.0, -19.0, 26.0));  // +Z side relief pierced
        EXPECT_TRUE(pointInsideSolid(shCB, 75.0, -19.0, 14.0));   // bridge web intact

        // BottomReleaseHole with arcReleaseHole=true
        auto specArcRel = baseSpec;
        SmartSharpVGroove vgAR;
        vgAR.grooveKind = VGrooveKind::BottomReleaseHole;
        vgAR.arcReleaseHole = true;
        vgAR.releaseHeightHMm = 6.0;
        vgAR.bottomClearanceMm = 2.0;
        vgAR.xMm = 75.0;
        specArcRel.smartFeatures.push_back({"vg-ar", "Extrusion cut--Bottom release hole V-groove", false, vgAR});
        TopoDS_Shape shAR = OcctPartBuilder::buildSolidShape(specArcRel, err);
        ASSERT_FALSE(shAR.IsNull()) << err;
        EXPECT_EQ(solidCountOf(shAR), 1);
    }

    // 5. ArcEnd crownCutMode=true (EndBox \ Cylinder convex crown at start end and Reverse rear end)
    {
        auto specCrown = baseSpec;
        SmartArcEnd crown;
        crown.crownCutMode = true;
        crown.centerOffsetMm = 5.0;
        crown.penetrationMm = 30.0;
        crown.radiusMm = 20.0;
        crown.reverseAxis = false;
        specCrown.smartFeatures.push_back({"crown-0", "Extrusion cut--Arc tube top", false, crown});
        std::string err;
        TopoDS_Shape shCrown = OcctPartBuilder::buildSolidShape(specCrown, err);
        ASSERT_FALSE(shCrown.IsNull()) << err;
        EXPECT_EQ(solidCountOf(shCrown), 1);
        // Front end: before minX shift, shoulder is at x=30, crown tip reaches xmin = 30 - 20 = 10;
        // after buildSolidShape shifts by -xmin (-10 mm), shoulder is at x=20 and crown spans x in [0, 20]:
        // At x=15 (x_orig=25): z=+20 is inside crown (retained), while z=-20 is outside crown (cut)!
        EXPECT_TRUE(pointInsideSolid(shCrown, 15.0, 19.0, 20.0));
        EXPECT_FALSE(pointInsideSolid(shCrown, 15.0, 19.0, -20.0));

        specCrown.smartFeatures.front().data = SmartArcEnd{
            false, 20.0, 5.0, 30.0, 0.0, true, true}; // Reverse=true -> rear end, same +X_tk (+Z_cam) offset!
        TopoDS_Shape shCrownRear = OcctPartBuilder::buildSolidShape(specCrown, err);
        ASSERT_FALSE(shCrownRear.IsNull()) << err;
        EXPECT_EQ(solidCountOf(shCrownRear), 1);
        // Rear end (x in [120, 150], cylinder at x=120, z=+5, r=20 -> z in [-15, +25]):
        // At x=125: z=+20 MUST stay inside crown (retained), while z=-20 MUST be cut!
        EXPECT_TRUE(pointInsideSolid(shCrownRear, 125.0, 19.0, 20.0));
        EXPECT_FALSE(pointInsideSolid(shCrownRear, 125.0, 19.0, -20.0));
    }

    // 6. Branch extrudeFromCenter Z rotate = 90 deg, NestedHole side-by-side & reverse-order & island Mark,
    //    and severed-tube rejection even when NestedHole islands exist
    {
        // 6a. Branch Waist 30x12 with ryDeg = 90 deg (in-plane Z_tk spin)
        auto specSpin = baseSpec;
        SmartBranchHole spinHole;
        spinHole.shape = BranchShapeKind::Waist;
        spinHole.widthMm = 30.0;
        spinHole.heightMm = 12.0;
        spinHole.extrudeFromCenter = true;
        spinHole.throughAll = false;
        spinHole.extrusionLengthMm = 50.0;
        spinHole.xMm = 75.0;
        spinHole.ryDeg = 90.0;
        specSpin.smartFeatures.push_back({"spin-90", "Extrusion cut--Waist shape", false, spinHole});
        OcctTubeAnalyzer aSpin;
        auto extSpin = builder->buildAndExtractSmartDraw(specSpin, 0.0, aSpin);
        ASSERT_TRUE(extSpin.isOk()) << (extSpin.isErr() ? extSpin.error() : "");
        // 30 mm span rotated 90 deg lies along X_cam [60, 90] instead of Z_cam [-15, +15]:
        EXPECT_FALSE(pointInsideSolid(aSpin.getNormalizedShape(), 86.0, 19.0, 0.0));
        EXPECT_TRUE(pointInsideSolid(aSpin.getNormalizedShape(), 75.0, 19.0, 12.0));

        // 6b. Side-by-side disjoint NestedHoles (both cut even if parentIndex was 0)
        auto specSideBySide = baseSpec;
        SmartBranchHole nhSide;
        nhSide.shape = BranchShapeKind::NestedHole;
        nhSide.extrudeFromCenter = true;
        nhSide.throughAll = false;
        nhSide.extrusionLengthMm = 50.0;
        nhSide.xMm = 75.0;
        nhSide.nestedHoles = {
            {NestedHoleShapeKind::Circular, -14.0, 0.0, 12.0, 12.0, 12.0, 0.0, 0.0, false, -1},
            {NestedHoleShapeKind::Square, +14.0, 0.0, 12.0, 12.0, 12.0, 0.0, 0.0, false, 0},
        };
        specSideBySide.smartFeatures.push_back({"nh-sbs", "Extrusion cut--Nested hole", false, nhSide});
        OcctTubeAnalyzer aSbs;
        auto extSbs = builder->buildAndExtractSmartDraw(specSideBySide, 0.0, aSbs);
        ASSERT_TRUE(extSbs.isOk()) << (extSbs.isErr() ? extSbs.error() : "");
        EXPECT_FALSE(pointInsideSolid(aSbs.getNormalizedShape(), 75.0, 19.0, -14.0));
        EXPECT_FALSE(pointInsideSolid(aSbs.getNormalizedShape(), 75.0, 19.0, +14.0));
        EXPECT_EQ(extSbs.value().features.features.size(), 4u); // 2 end cutoffs + 2 top holes

        // 6c. Reverse creation order (inner D=10 added first, outer Square 26x26 added second) + Stadium Mark on island
        auto specRevOrder = baseSpec;
        SmartBranchHole nhRev = nhSide;
        nhRev.nestedHoles = {
            {NestedHoleShapeKind::Circular, 0.0, 0.0, 14.0, 14.0, 14.0, 0.0, 0.0, false, -1},
            {NestedHoleShapeKind::Square, 0.0, 0.0, 28.0, 28.0, 28.0, 0.0, 0.0, false, 0},
            {NestedHoleShapeKind::Stadium, 0.0, 0.0, 8.0, 8.0, 5.0, 2.5, 0.0, true, 0},
        };
        specRevOrder.smartFeatures.push_back({"nh-rev", "Extrusion cut--Nested hole", false, nhRev});
        OcctTubeAnalyzer aRev;
        auto extRev = builder->buildAndExtractSmartDraw(specRevOrder, 0.0, aRev);
        ASSERT_TRUE(extRev.isOk()) << (extRev.isErr() ? extRev.error() : "");
        EXPECT_TRUE(pointInsideSolid(aRev.getNormalizedShape(), 75.0, 19.0, 0.0));   // D=14 island preserved!
        EXPECT_FALSE(pointInsideSolid(aRev.getNormalizedShape(), 75.0, 19.0, 11.0)); // Square ring cut!
        int markFeatureCount = 0;
        for (const auto& f : extRev.value().features.features) {
            if (f.type == FeatureType::Mark) ++markFeatureCount;
        }
        EXPECT_EQ(markFeatureCount, 1);

        // 6d. Severed main tube MUST still fail closed even when a NestedHole island is present!
        auto specSevered = specRevOrder;
        SmartBranchHole severSlot;
        severSlot.shape = BranchShapeKind::Rectangle;
        severSlot.widthMm = 80.0;
        severSlot.heightMm = 20.0;
        severSlot.extrudeFromCenter = true;
        severSlot.throughAll = true;
        severSlot.xMm = 120.0;
        specSevered.smartFeatures.push_back({"sever", "Extrusion cut--Rectangle", false, severSlot});
        std::string severErr;
        EXPECT_TRUE(OcctPartBuilder::buildSolidShape(specSevered, severErr).IsNull());

        // 6e. HotRolledChannel: webThickness (d1) = top horizontal bridge, wallThickness (d2) = side tapered legs
        PartDrawSpec hrUSpec;
        hrUSpec.authoredInSmartDraw = true;
        hrUSpec.profile.type = ProfileType::HotRolledChannel;
        hrUSpec.profile.width = 80.0;
        hrUSpec.profile.height = 40.0;
        hrUSpec.profile.webThickness = 5.0;   // d1: top bridge y in [15, 20]
        hrUSpec.profile.wallThickness = 12.0; // d2: side legs ~12 mm thick around z in [28, 40]
        hrUSpec.profile.cornerRadius = 6.0;
        hrUSpec.profile.tipRadius = 2.0;
        hrUSpec.profile.flangeSlope = 0.05;
        hrUSpec.profile.length = 100.0;
        std::string hrUErr;
        TopoDS_Shape shHrU = OcctPartBuilder::buildSolidShape(hrUSpec, hrUErr);
        ASSERT_FALSE(shHrU.IsNull()) << hrUErr;
        EXPECT_TRUE(pointInsideSolid(shHrU, 50.0, 17.5, 0.0));  // inside 5 mm top bridge (y in [15, 20])
        EXPECT_FALSE(pointInsideSolid(shHrU, 50.0, 11.0, 0.0)); // below 5 mm top bridge (open channel cavity)
        EXPECT_TRUE(pointInsideSolid(shHrU, 50.0, 0.0, 34.0));  // inside 12 mm right side leg (z ~ [28, 40])
    }
}
