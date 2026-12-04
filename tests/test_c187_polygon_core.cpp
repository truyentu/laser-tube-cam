// C187: RegularPolygon branch hole, oblique ArcEnd penetration relaxation, and backward-compatible EEDF codec.
#include <gtest/gtest.h>
#include <core/part_draw_spec.h>
#include <core/smart_draw.h>
#include <io/LtcpAuthoring.h>
#include <string>

using namespace ltc;

namespace {
PartDrawSpec roundTube38() {
    PartDrawSpec s;
    s.profile.type = ProfileType::Round;
    s.profile.outerRadius = 19.0;
    s.profile.wallThickness = 1.5;
    s.profile.length = 400.0;
    return s;
}
SmartDrawFeature hexHole(int sides) {
    SmartBranchHole h;
    h.shape = BranchShapeKind::RegularPolygon;
    h.polygonSides = sides;
    h.diameterMm = 18.0;
    h.xMm = 150.0;
    h.throughAll = true;
    return SmartDrawFeature{"hex-1", defaultSmartFeatureName(h), false, h};
}
}

TEST(C187RegularPolygon, ValidatesSidesThreeToTwelveAndNamesFeature) {
    const TubeProfile base = roundTube38().profile;
    std::string err;
    for (int sides : {3, 6, 12}) EXPECT_TRUE(validateSmartDrawFeature(hexHole(sides), base, &err)) << sides << ": " << err;
    for (int sides : {2, 13}) EXPECT_FALSE(validateSmartDrawFeature(hexHole(sides), base, &err)) << sides;
    auto bad = hexHole(6);
    std::get<SmartBranchHole>(bad.data).diameterMm = 0.0;
    EXPECT_FALSE(validateSmartDrawFeature(bad, base, &err));
    EXPECT_EQ(defaultSmartFeatureName(SmartBranchHole{BranchShapeKind::RegularPolygon}), "Extrusion cut--Regular polygon");
    EXPECT_EQ(SmartBranchHole{}.polygonSides, 6) << "Default regular polygon must be a hexagon";
}

TEST(C187RegularPolygon, EedfRoundTripPreservesSidesRotationAndKeepsLegacyDefaults) {
    PartDrawSpec spec = roundTube38();
    auto f = hexHole(6);
    std::get<SmartBranchHole>(f.data).polygonRotationDeg = 15.0;
    spec.smartFeatures.push_back(f);
    const std::string bytes = io::writeSmartDrawEedf(spec);
    EXPECT_NE(bytes.find("regular-polygon"), std::string::npos);
    PartDrawSpec back;
    std::string err;
    ASSERT_TRUE(io::readSmartDrawEedf(bytes, &back, &err)) << err;
    ASSERT_EQ(back.smartFeatures.size(), 1u);
    const auto &h = std::get<SmartBranchHole>(back.smartFeatures[0].data);
    EXPECT_EQ(h.shape, BranchShapeKind::RegularPolygon);
    EXPECT_EQ(h.polygonSides, 6);
    EXPECT_DOUBLE_EQ(h.polygonRotationDeg, 15.0);

    // Legacy circle feature: optional polygon fields are omitted on write and default on read.
    PartDrawSpec legacy = roundTube38();
    SmartBranchHole circle;
    legacy.smartFeatures.push_back(SmartDrawFeature{"c-1", "Circle", false, circle});
    const std::string legacyBytes = io::writeSmartDrawEedf(legacy);
    EXPECT_EQ(legacyBytes.find("polygonSides"), std::string::npos);
    PartDrawSpec legacyBack;
    ASSERT_TRUE(io::readSmartDrawEedf(legacyBytes, &legacyBack, &err)) << err;
    EXPECT_EQ(std::get<SmartBranchHole>(legacyBack.smartFeatures[0].data).polygonSides, 6);
}

TEST(C187ArcEnd, Oblique45DegAllowsGeometricNegativePenetrationButRejectsWholeTubeConsumption) {
    const TubeProfile base = roundTube38().profile;
    std::string err;
    SmartArcEnd a;
    a.radiusMm = 20.0;
    a.tiltDeg = 45.0;
    a.penetrationMm = -a.radiusMm;  // reach = R / cos(45) = 28.28 mm -> -20 > -27.78
    EXPECT_TRUE(validateSmartDrawFeature(SmartDrawFeature{"a", "Arc", false, a}, base, &err)) << err;
    a.tiltDeg = 0.0;  // perpendicular keeps the legacy -R + 0.5 limit
    EXPECT_FALSE(validateSmartDrawFeature(SmartDrawFeature{"a", "Arc", false, a}, base, &err));
    a.tiltDeg = 45.0;
    a.penetrationMm = base.length + 40.0;  // cylinder trace beyond the whole tube
    EXPECT_FALSE(validateSmartDrawFeature(SmartDrawFeature{"a", "Arc", false, a}, base, &err));
    a.penetrationMm = 15.0;
    EXPECT_TRUE(validateSmartDrawFeature(SmartDrawFeature{"a", "Arc", false, a}, base, &err)) << err;
}
