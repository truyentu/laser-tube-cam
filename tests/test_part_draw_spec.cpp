#include <gtest/gtest.h>
#include <core/part_draw_spec.h>
#include <core/smart_draw.h>
#include <core/tolerances.h>
#include <limits>

using namespace ltc;

TEST(PartDrawSpec, Wave1ARejectsInvalidClosedSections) {
    PartDrawSpec s; s.profile.type=ProfileType::Stadium;
    s.profile.width=80; s.profile.height=40; s.profile.cornerRadius=20;
    s.profile.wallThickness=2; s.profile.length=200;
    EXPECT_TRUE(s.isValid());
    s.profile.height=80; EXPECT_FALSE(s.isValid());
    s.profile.height=100; EXPECT_FALSE(s.isValid());
    s.profile.height=40; s.profile.type=ProfileType::Ellipse; s.profile.cornerRadius=0;
    EXPECT_TRUE(s.isValid());
    s.profile.length=std::nan(""); EXPECT_FALSE(s.isValid());
}

// --- HoleSpec ---

TEST(HoleSpec, RoundValid) {
    HoleSpec h;
    h.kind = HoleSpec::Round;
    h.x = 100.0;
    h.diameter = 20.0;
    EXPECT_TRUE(h.isValid(1000.0));
}

TEST(HoleSpec, RoundInvalidNoDiameter) {
    HoleSpec h;
    h.kind = HoleSpec::Round;
    h.x = 100.0;
    h.diameter = 0.0;
    EXPECT_FALSE(h.isValid(1000.0));
}

TEST(HoleSpec, RectValid) {
    HoleSpec h;
    h.kind = HoleSpec::Rect;
    h.x = 100.0;
    h.width = 30.0;
    h.height = 20.0;
    EXPECT_TRUE(h.isValid(1000.0));
}

TEST(HoleSpec, PositionOutsideTube) {
    HoleSpec h;
    h.kind = HoleSpec::Round;
    h.x = 1500.0;   // ngoài [0, 1000]
    h.diameter = 20.0;
    EXPECT_FALSE(h.isValid(1000.0));
}

// --- PartDrawSpec: Round tube ---

static PartDrawSpec makeRoundSpec() {
    PartDrawSpec s;
    s.profile.type = ProfileType::Round;
    s.profile.outerRadius = 40.0;
    s.profile.wallThickness = 2.0;
    s.profile.length = 6000.0;
    return s;
}

TEST(PartDrawSpec, RoundTubeValid) {
    auto s = makeRoundSpec();
    EXPECT_TRUE(s.isValid());
}

TEST(PartDrawSpec, RoundTubeWithHoleValid) {
    auto s = makeRoundSpec();
    HoleSpec h; h.kind = HoleSpec::Round; h.x = 3000.0; h.a = 90.0; h.diameter = 20.0;
    s.holes.push_back(h);
    EXPECT_TRUE(s.isValid());
}

TEST(PartDrawSpec, WallThicknessTooBig) {
    auto s = makeRoundSpec();
    s.profile.wallThickness = 40.0;   // >= outerRadius
    EXPECT_FALSE(s.isValid());
}

TEST(PartDrawSpec, ZeroLengthInvalid) {
    auto s = makeRoundSpec();
    s.profile.length = 0.0;
    EXPECT_FALSE(s.isValid());
}

TEST(PartDrawSpec, HoleOutsideTubeInvalid) {
    auto s = makeRoundSpec();
    HoleSpec h; h.kind = HoleSpec::Round; h.x = 9999.0; h.diameter = 20.0;
    s.holes.push_back(h);
    EXPECT_FALSE(s.isValid());
}

// --- PartDrawSpec: Rect tube ---

TEST(PartDrawSpec, RectTubeValid) {
    PartDrawSpec s;
    s.profile.type = ProfileType::Rectangular;
    s.profile.width = 60.0;
    s.profile.height = 40.0;
    s.profile.cornerRadius = 3.0;
    s.profile.wallThickness = 2.0;
    s.profile.length = 6000.0;
    EXPECT_TRUE(s.isValid());
}

TEST(PartDrawSpec, RectWallTooBig) {
    PartDrawSpec s;
    s.profile.type = ProfileType::Rectangular;
    s.profile.width = 60.0;
    s.profile.height = 40.0;
    s.profile.wallThickness = 25.0;   // >= half of min side (20)
    s.profile.length = 6000.0;
    EXPECT_FALSE(s.isValid());
}

// --- Wave 3A (W3A-M1): Smart Draw Domain Schema & Validation ---

static PartDrawSpec makeRectSmartSpec() {
    PartDrawSpec s;
    s.profile.type = ProfileType::Rectangular;
    s.profile.width = 60.0;
    s.profile.height = 40.0;
    s.profile.cornerRadius = 3.0;
    s.profile.wallThickness = 2.0;
    s.profile.length = 200.0;
    s.authoredInSmartDraw = true;
    return s;
}

TEST(SmartDrawValidation, ValidBranchHoleShapesArraysObliqueAndMark) {
    auto spec = makeRectSmartSpec();
    std::string err = "stale";

    // Circle hole (single-direction depth)
    SmartDrawFeature fCircle;
    fCircle.id = "sf-1";
    SmartBranchHole circle;
    circle.shape = BranchShapeKind::Circle;
    circle.diameterMm = 16.0;
    circle.throughAll = false;
    circle.extrusionLengthMm = 25.0;
    fCircle.data = circle;
    fCircle.name = defaultSmartFeatureName(fCircle.data);
    EXPECT_FALSE(fCircle.name.empty());
    EXPECT_EQ(fCircle.kind(), SmartFeatureKind::BranchHole);
    EXPECT_FALSE(fCircle.isMarkFeature());
    EXPECT_TRUE(validateSmartDrawFeature(fCircle, spec.profile, &err)) << err;
    EXPECT_TRUE(err.empty());

    // Rectangle hole with r == 0 and r > 0
    SmartDrawFeature fRect0;
    fRect0.id = "sf-2";
    SmartBranchHole rect;
    rect.shape = BranchShapeKind::Rectangle;
    rect.widthMm = 20.0;
    rect.heightMm = 12.0;
    rect.cornerRadiusMm = 0.0;
    fRect0.data = rect;
    EXPECT_TRUE(validateSmartDrawFeature(fRect0, spec.profile, &err)) << err;

    rect.cornerRadiusMm = 3.0; // < 0.5 * 12 = 6
    fRect0.data = rect;
    EXPECT_TRUE(validateSmartDrawFeature(fRect0, spec.profile, &err)) << err;

    // Waist hole with throughAll and oblique ryDeg = 35
    SmartDrawFeature fWaist;
    fWaist.id = "sf-3";
    SmartBranchHole waist;
    waist.shape = BranchShapeKind::Waist;
    waist.widthMm = 24.0;
    waist.heightMm = 10.0;
    waist.throughAll = true;
    waist.ryDeg = 35.0;
    waist.rzDeg = -20.0;
    waist.rxDeg = 90.0;
    fWaist.data = waist;
    EXPECT_TRUE(validateSmartDrawFeature(fWaist, spec.profile, &err)) << err;

    // Ellipse hole with 3x2 array and isMark = true, plus out-of-tube yMm = 500
    SmartDrawFeature fEllipse;
    fEllipse.id = "sf-4";
    SmartBranchHole ellipse;
    ellipse.shape = BranchShapeKind::Ellipse;
    ellipse.widthMm = 22.0;
    ellipse.heightMm = 14.0;
    ellipse.isMark = true;
    ellipse.yMm = 500.0;
    ellipse.arrayEnabled = true;
    ellipse.axialCount = 3;
    ellipse.axialPitchMm = 30.0;
    ellipse.rotaryCount = 2;
    ellipse.rotaryStepDeg = 90.0;
    fEllipse.data = ellipse;
    EXPECT_TRUE(fEllipse.isMarkFeature());
    EXPECT_TRUE(validateSmartDrawFeature(fEllipse, spec.profile, &err)) << err;

    spec.smartFeatures = {fCircle, fRect0, fWaist, fEllipse};
    EXPECT_TRUE(spec.isValid());
}

TEST(SmartDrawValidation, ValidSharpVGroovePlaneCutAndArcEnd) {
    auto spec = makeRectSmartSpec();
    std::string err;

    SmartDrawFeature fVGroove;
    fVGroove.id = "sf-v";
    SmartSharpVGroove vg;
    vg.xMm = 80.0;
    vg.vAngleDeg = 90.0;
    vg.bottomClearanceMm = 0.0;
    vg.faceRotationDeg = 90.0;
    vg.isMark = true;
    vg.arrayEnabled = true;
    vg.axialCount = 4;
    vg.axialPitchMm = 35.0;
    fVGroove.data = vg;
    fVGroove.name = defaultSmartFeatureName(fVGroove.data);
    EXPECT_FALSE(fVGroove.name.empty());
    EXPECT_EQ(fVGroove.kind(), SmartFeatureKind::SharpVGroove);
    EXPECT_TRUE(fVGroove.isMarkFeature());
    EXPECT_TRUE(validateSmartDrawFeature(fVGroove, spec.profile, &err)) << err;

    SmartDrawFeature fPlane;
    fPlane.id = "sf-p";
    SmartPlaneCut pc;
    pc.xMm = 10.0;
    pc.rxDeg = 30.0;
    pc.ryDeg = -25.0;
    pc.rzDeg = 45.0;
    pc.cutLeftSide = true;
    fPlane.data = pc;
    fPlane.name = defaultSmartFeatureName(fPlane.data);
    EXPECT_FALSE(fPlane.name.empty());
    EXPECT_EQ(fPlane.kind(), SmartFeatureKind::PlaneCut);
    EXPECT_FALSE(fPlane.isMarkFeature());
    EXPECT_TRUE(validateSmartDrawFeature(fPlane, spec.profile, &err)) << err;

    SmartDrawFeature fArc;
    fArc.id = "sf-a";
    SmartArcEnd arc;
    arc.rightEnd = true;
    arc.radiusMm = 25.0;
    arc.centerOffsetMm = 4.0;
    arc.penetrationMm = 15.0;
    arc.rotateXDeg = 90.0;
    arc.reverseAxis = true;
    fArc.data = arc;
    fArc.name = defaultSmartFeatureName(fArc.data);
    EXPECT_FALSE(fArc.name.empty());
    EXPECT_EQ(fArc.kind(), SmartFeatureKind::ArcEnd);
    EXPECT_FALSE(fArc.isMarkFeature());
    EXPECT_TRUE(validateSmartDrawFeature(fArc, spec.profile, &err)) << err;

    spec.smartFeatures = {fVGroove, fPlane, fArc};
    EXPECT_TRUE(spec.isValid());
}

TEST(SmartDrawValidation, RejectsInvalidBranchHoleParameters) {
    const auto base = makeRectSmartSpec().profile;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    std::string err;

    auto checkInvalid = [&](const SmartBranchHole& b, const char* label) {
        SmartDrawFeature f;
        f.data = b;
        err.clear();
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err)) << label;
        EXPECT_FALSE(err.empty()) << label;
    };

    // Non-finite checks
    { SmartBranchHole b; b.diameterMm = nan; checkInvalid(b, "NaN diameter"); }
    { SmartBranchHole b; b.xMm = inf; checkInvalid(b, "Inf xMm"); }
    { SmartBranchHole b; b.ryDeg = -inf; checkInvalid(b, "-Inf ryDeg"); }
    { SmartBranchHole b; b.axialPitchMm = nan; checkInvalid(b, "NaN axialPitchMm"); }
    { SmartBranchHole b; b.rotaryStepDeg = nan; checkInvalid(b, "NaN rotaryStepDeg"); }

    // Diameter <= 0
    { SmartBranchHole b; b.diameterMm = 0.0; checkInvalid(b, "zero diameter"); }
    { SmartBranchHole b; b.diameterMm = -4.0; checkInvalid(b, "negative diameter"); }

    // Non-circle width/height <= 0 and Rectangle cornerRadiusMm >= 0.5 * min(width, height)
    { SmartBranchHole b; b.shape = BranchShapeKind::Rectangle; b.widthMm = 0.0; checkInvalid(b, "zero rect width"); }
    { SmartBranchHole b; b.shape = BranchShapeKind::Waist; b.heightMm = -2.0; checkInvalid(b, "negative waist height"); }
    { SmartBranchHole b; b.shape = BranchShapeKind::Rectangle; b.widthMm = 20.0; b.heightMm = 12.0; b.cornerRadiusMm = -0.1; checkInvalid(b, "negative cornerRadius"); }
    { SmartBranchHole b; b.shape = BranchShapeKind::Rectangle; b.widthMm = 20.0; b.heightMm = 12.0; b.cornerRadiusMm = 6.0; checkInvalid(b, "cornerRadius == 0.5*min"); }
    { SmartBranchHole b; b.shape = BranchShapeKind::Rectangle; b.widthMm = 20.0; b.heightMm = 12.0; b.cornerRadiusMm = 8.0; checkInvalid(b, "cornerRadius > 0.5*min"); }

    // Non-through extrusion depth <= 0
    { SmartBranchHole b; b.throughAll = false; b.extrusionLengthMm = 0.0; checkInvalid(b, "zero extrusionLength"); }

    // Oblique tilt |ryDeg| > 75 or |rzDeg| > 75, or |rxDeg| > 360
    { SmartBranchHole b; b.ryDeg = 75.1; checkInvalid(b, "ryDeg > 75"); }
    { SmartBranchHole b; b.ryDeg = -85.0; checkInvalid(b, "ryDeg < -75"); }
    { SmartBranchHole b; b.rzDeg = 80.0; checkInvalid(b, "rzDeg > 75"); }
    { SmartBranchHole b; b.rzDeg = -75.5; checkInvalid(b, "rzDeg < -75"); }
    { SmartBranchHole b; b.rxDeg = 361.0; checkInvalid(b, "rxDeg > 360"); }

    // Array bounds and degeneracies
    { SmartBranchHole b; b.arrayEnabled = true; b.axialCount = 0; checkInvalid(b, "axialCount 0"); }
    { SmartBranchHole b; b.arrayEnabled = true; b.axialCount = 65; checkInvalid(b, "axialCount > 64"); }
    { SmartBranchHole b; b.arrayEnabled = true; b.axialCount = 2; b.axialPitchMm = 0.0; checkInvalid(b, "zero axialPitchMm"); }
    { SmartBranchHole b; b.arrayEnabled = true; b.axialCount = 2; b.axialPitchMm = tol::coincident; checkInvalid(b, "axialPitchMm == tol::coincident"); }
    { SmartBranchHole b; b.arrayEnabled = true; b.rotaryCount = 0; checkInvalid(b, "rotaryCount 0"); }
    { SmartBranchHole b; b.arrayEnabled = true; b.rotaryCount = 37; checkInvalid(b, "rotaryCount > 36"); }
    { SmartBranchHole b; b.arrayEnabled = true; b.rotaryCount = 2; b.rotaryStepDeg = 0.0; checkInvalid(b, "zero rotaryStepDeg"); }
    { SmartBranchHole b; b.arrayEnabled = true; b.rotaryCount = 2; b.rotaryStepDeg = tol::angleDeg; checkInvalid(b, "rotaryStepDeg == tol::angleDeg"); }
}

TEST(SmartDrawValidation, RejectsInvalidVGroovePlaneCutArcEndAndInstanceCap) {
    auto spec = makeRectSmartSpec();
    const auto& base = spec.profile;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::string err;

    // SmartSharpVGroove invalid cases
    {
        SmartDrawFeature f;
        SmartSharpVGroove vg; vg.vAngleDeg = 10.0; f.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        vg.vAngleDeg = 160.0; f.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        vg.vAngleDeg = 175.0; f.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        vg.vAngleDeg = 90.0; vg.bottomClearanceMm = -0.1; f.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        vg.bottomClearanceMm = 1.0; vg.arrayEnabled = true; vg.axialCount = 0; f.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        vg.axialCount = 33; f.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        vg.axialCount = 2; vg.axialPitchMm = tol::coincident * 0.5; f.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        vg.axialPitchMm = nan; f.data = vg;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
    }

    // SmartPlaneCut invalid cases (|nx| < 0.25 or non-finite)
    {
        SmartDrawFeature f;
        SmartPlaneCut pc; pc.rzDeg = 90.0; f.data = pc;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        pc.rzDeg = 0.0; pc.ryDeg = -80.0; f.data = pc; // cos(-80 deg) ~= 0.1736 < 0.25
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        pc.ryDeg = 60.0; pc.rzDeg = 65.0; f.data = pc; // 0.5 * 0.4226 ~= 0.2113 < 0.25
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        pc.ryDeg = 0.0; pc.rzDeg = 75.0; f.data = pc; // cos(75 deg) ~= 0.2588 >= 0.25
        EXPECT_TRUE(validateSmartDrawFeature(f, base, &err)) << err;
        pc.xMm = nan; f.data = pc;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
    }

    // SmartArcEnd invalid cases
    {
        SmartDrawFeature f;
        SmartArcEnd arc; arc.radiusMm = 1.0; f.data = arc;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        arc.radiusMm = 0.5; f.data = arc;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        arc.radiusMm = 25.0; arc.penetrationMm = -24.5; f.data = arc; // <= -radiusMm + 0.5
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
        arc.penetrationMm = -24.4; f.data = arc; // > -24.5
        EXPECT_TRUE(validateSmartDrawFeature(f, base, &err)) << err;
        arc.centerOffsetMm = nan; f.data = arc;
        EXPECT_FALSE(validateSmartDrawFeature(f, base, &err));
    }

    // Expanded feature instance cap (> 256)
    SmartDrawFeature f64;
    SmartBranchHole b64;
    b64.arrayEnabled = true;
    b64.axialCount = 16;
    b64.axialPitchMm = 5.0;
    b64.rotaryCount = 4;
    b64.rotaryStepDeg = 90.0;
    f64.data = b64;
    spec.smartFeatures = {f64, f64, f64, f64}; // 4 * 64 = 256
    EXPECT_TRUE(spec.isValid());

    SmartDrawFeature extraPlane;
    extraPlane.data = SmartPlaneCut{};
    spec.smartFeatures.push_back(extraPlane); // 257 > 256
    EXPECT_FALSE(spec.isValid());
}


TEST(SmartDrawValidation, Wave3BTwelveProfilesNestedHoleReverseCutXYArrayAndSixVGrooves) {
    // 1. Validate all 5 new structural steel profiles in PartDrawSpec
    for (ProfileType pt : {ProfileType::HotRolledAngle, ProfileType::HotRolledChannel,
                           ProfileType::FlatSteel, ProfileType::CSteel, ProfileType::TSteel}) {
        PartDrawSpec s;
        s.authoredInSmartDraw = true;
        s.profile.type = pt;
        s.profile.length = 100.0;
        s.profile.width = 100.0;
        s.profile.height = (pt == ProfileType::FlatSteel) ? 6.0 : 50.0;
        s.profile.wallThickness = (pt == ProfileType::FlatSteel) ? 6.0 : 5.0;
        s.profile.webThickness = 5.0;
        s.profile.cornerRadius = (pt == ProfileType::FlatSteel) ? 0.0 : 4.0;
        s.profile.tipRadius = 2.0;
        s.profile.flangeSlope = 0.1;
        s.profile.flangeLength = 15.0;
        EXPECT_TRUE(s.isValid()) << "ProfileType=" << static_cast<int>(pt);
    }

    auto spec = makeRectSmartSpec();
    std::string err;

    // 2. NestedHole feature + planar X/Y array + reverseCut
    SmartBranchHole nested;
    nested.shape = BranchShapeKind::NestedHole;
    nested.reverseCut = false;
    nested.arrayEnabled = true;
    nested.arrangeByXY = true;
    nested.arrayCountX = 2;
    nested.arrayOffsetXMm = 30.0;
    nested.arrayCountY = 2;
    nested.arrayOffsetYMm = 10.0;
    nested.nestedHoles = {
        {NestedHoleShapeKind::Circular, 0.0, 0.0, 14.0, 14.0, 14.0, 0.0, 0.0, false},
        {NestedHoleShapeKind::Square, 0.0, 0.0, 6.0, 6.0, 6.0, 0.0, 0.0, true},
    };
    SmartDrawFeature fNested{"nh-1", defaultSmartFeatureName(nested), false, nested};
    EXPECT_EQ(fNested.name, "Extrusion cut--Nested hole");
    EXPECT_TRUE(validateSmartDrawFeature(fNested, spec.profile, &err)) << err;

    // 3. All 6 VGrooveKinds + ADR-001 4-axis guard on Offset cut / F/M joint
    for (VGrooveKind vk : {VGrooveKind::Sharp, VGrooveKind::Round, VGrooveKind::Left90,
                           VGrooveKind::Right90, VGrooveKind::CutBottom, VGrooveKind::BottomReleaseHole}) {
        SmartSharpVGroove vg;
        vg.grooveKind = vk;
        vg.xMm = 60.0;
        vg.bottomClearanceMm = 1.5;
        SmartDrawFeature fv{"vg", defaultSmartFeatureName(vg), false, vg};
        EXPECT_TRUE(validateSmartDrawFeature(fv, spec.profile, &err)) << err;
    }
    {
        SmartSharpVGroove bevelVg;
        bevelVg.offsetCut = true;
        SmartDrawFeature fBad{"vg-bad", "VG", false, bevelVg};
        EXPECT_FALSE(validateSmartDrawFeature(fBad, spec.profile, &err));
        EXPECT_NE(err.find("4-axis"), std::string::npos);
    }
}
