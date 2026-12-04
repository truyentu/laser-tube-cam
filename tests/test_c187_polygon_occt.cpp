// C187: RegularPolygon (hexagon, 3..12 sides) OCCT boolean cut + outer contour verification.
#include <gtest/gtest.h>
#include <core/part_draw_spec.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/IPartBuilder.h>
#include <geometry/occt/OcctPartBuilder.h>
#include <geometry/occt/OcctTubeAnalyzer.h>
#include <BRepCheck_Analyzer.hxx>
#include <BRepGProp.hxx>
#include <GProp_GProps.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>

using namespace ltc;

TEST(C187RegularPolygonOcct, HexagonOnRoundTubeBuildsValidClosedThroughCut) {
    PartDrawSpec baseSpec;
    baseSpec.authoredInSmartDraw = true;
    baseSpec.profile.type = ProfileType::Round;
    baseSpec.profile.outerRadius = 19.0; // OD 38 mm
    baseSpec.profile.width = 38.0;
    baseSpec.profile.height = 38.0;
    baseSpec.profile.wallThickness = 1.5;
    baseSpec.profile.length = 400.0;

    OcctTubeAnalyzer baseAnalyzer;
    auto builder = GeometryFactory::createPartBuilder();
    ASSERT_TRUE(builder->buildInto(baseSpec, baseAnalyzer).isOk());
    GProp_GProps baseProps;
    BRepGProp::VolumeProperties(baseAnalyzer.getNormalizedShape(), baseProps);

    PartDrawSpec hexSpec = baseSpec;
    SmartBranchHole hex;
    hex.shape = BranchShapeKind::RegularPolygon;
    hex.polygonSides = 6;
    hex.polygonRotationDeg = 15.0;
    hex.diameterMm = 18.0;
    hex.xMm = 150.0;
    hex.throughAll = true;
    hexSpec.smartFeatures.push_back({"hex-1", defaultSmartFeatureName(hex), false, hex});

    std::string cutterErr;
    TopoDS_Shape cutter = OcctPartBuilder::buildSmartFeatureCutter(hexSpec.smartFeatures[0], hexSpec.profile, cutterErr);
    ASSERT_FALSE(cutter.IsNull()) << cutterErr;
    EXPECT_TRUE(BRepCheck_Analyzer(cutter).IsValid());

    OcctTubeAnalyzer hexAnalyzer;
    auto built = builder->buildInto(hexSpec, hexAnalyzer);
    ASSERT_TRUE(built.isOk()) << (built.isErr() ? built.error() : "");
    const TopoDS_Shape &solid = hexAnalyzer.getNormalizedShape();
    ASSERT_FALSE(solid.IsNull());
    EXPECT_TRUE(BRepCheck_Analyzer(solid).IsValid());

    GProp_GProps hexProps;
    BRepGProp::VolumeProperties(solid, hexProps);
    EXPECT_LT(hexProps.Mass(), baseProps.Mass() - 100.0) << "Through-cut hexagon must remove tube wall material on both walls";

    // Expect 2 additional inner hole wires (top + bottom through walls) each with >= 6 edges on outer faces
    int totalFaces = 0;
    for (TopExp_Explorer ex(solid, TopAbs_FACE); ex.More(); ex.Next()) ++totalFaces;
    // Base round tube has 4 faces (outer cyl, inner cyl, 2 end annular planes);
    // cutting a 6-sided polygon through both walls adds 12 flat cut-wall faces (6 per wall).
    EXPECT_GE(totalFaces, 4 + 12) << "Through-all hexagon must produce 6 cut-wall faces per pierced wall";
}
