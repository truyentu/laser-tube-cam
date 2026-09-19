#include <gtest/gtest.h>
#include <core/contour.h>
#include <core/cut_feature.h>
#include <core/cut_side.h>
#include <core/tolerances.h>
#include <cmath>

using namespace ltc;

// Hình vuông đi (0,0)→(0,1)→(1,1)→(1,0)→về (0,0).
// signedArea() (core/contour.cpp:7-17) trả +1 → CW theo types.h:6.
// Trên cạnh (0,1)→(1,1): tangent = (1,0). {-t.y, t.x} = (0,+1),
// trỏ RA KHỎI lòng hình vuông (lòng nằm phía y nhỏ hơn).
// Vậy với CW, {-t.y, t.x} là normal HƯỚNG RA NGOÀI.

TEST(WasteNormalTest, CwSquareIsPositiveSignedArea) {
    Contour2D square;
    square.points = {{0, 0}, {0, 1}, {1, 1}, {1, 0}};
    square.isClosed = true;
    EXPECT_GT(square.signedArea(), 0.0);  // xác nhận đây đúng là CW theo quy ước codebase
}

TEST(WasteNormalTest, CwInnerWastePointsIntoContour) {
    // Lỗ: phế nằm TRONG contour → normal phải trỏ vào trong = (0,-1)
    Vec2 n = wasteNormal(Vec2{1, 0}, ContourDirection::CW, CutSide::Inner);
    EXPECT_NEAR(n.x, 0.0, tol::coincident);
    EXPECT_NEAR(n.y, -1.0, tol::coincident);
}

TEST(WasteNormalTest, CwOuterWastePointsOutOfContour) {
    // Cắt biên ngoài: phế nằm NGOÀI contour → normal trỏ ra ngoài = (0,+1)
    Vec2 n = wasteNormal(Vec2{1, 0}, ContourDirection::CW, CutSide::Outer);
    EXPECT_NEAR(n.x, 0.0, tol::coincident);
    EXPECT_NEAR(n.y, 1.0, tol::coincident);
}

TEST(WasteNormalTest, CcwFlipsBothCases) {
    // Đảo chiều quay thì đảo cả hai — đây là lý do hàm nhận dir làm tham số
    Vec2 inner = wasteNormal(Vec2{1, 0}, ContourDirection::CCW, CutSide::Inner);
    EXPECT_NEAR(inner.y, 1.0, tol::coincident);

    Vec2 outer = wasteNormal(Vec2{1, 0}, ContourDirection::CCW, CutSide::Outer);
    EXPECT_NEAR(outer.y, -1.0, tol::coincident);
}

TEST(WasteNormalTest, UnknownDirectionTreatedAsCw) {
    // ToolpathStage force CW, nên Unknown coi như CW là mặc định an toàn
    Vec2 a = wasteNormal(Vec2{1, 0}, ContourDirection::Unknown, CutSide::Inner);
    Vec2 b = wasteNormal(Vec2{1, 0}, ContourDirection::CW, CutSide::Inner);
    EXPECT_NEAR(a.y, b.y, tol::coincident);
}

TEST(WasteNormalTest, ResultIsUnitLength) {
    Vec2 n = wasteNormal(Vec2{0.6, 0.8}, ContourDirection::CW, CutSide::Inner);
    EXPECT_NEAR(std::sqrt(n.x * n.x + n.y * n.y), 1.0, tol::coincident);
}

namespace {
CutFeature makeFeature(FeatureType type, int parentId) {
    CutFeature f;
    f.id = 1;
    f.type = type;
    f.parentId = parentId;
    f.isClosed = true;
    f.isThrough = true;
    return f;
}
}  // namespace

TEST(ResolveCutSideTest, UserOverrideWinsOverTopology) {
    // Lỗ, nhưng user chọn Outer → phải tôn trọng user
    auto hole = makeFeature(FeatureType::CircularHole, 7);
    EXPECT_EQ(resolveCutSide(hole, CutSide::Outer), CutSide::Outer);
    EXPECT_EQ(resolveCutSide(hole, CutSide::Inner), CutSide::Inner);
}

TEST(ResolveCutSideTest, HoleDefaultsToInner) {
    // parentId >= 0 → lỗ nằm trong mặt cha → phế là slug bên trong
    auto hole = makeFeature(FeatureType::CircularHole, 7);
    EXPECT_EQ(resolveCutSide(hole, CutSide::Auto), CutSide::Inner);
}

TEST(ResolveCutSideTest, EndCutDefaultsToOuter) {
    // Quyết định đã chốt: remnant là phế
    auto straight = makeFeature(FeatureType::StraightEndCut, -1);
    EXPECT_EQ(resolveCutSide(straight, CutSide::Auto), CutSide::Outer);

    auto angled = makeFeature(FeatureType::AngledEndCut, -1);
    EXPECT_EQ(resolveCutSide(angled, CutSide::Auto), CutSide::Outer);

    auto compound = makeFeature(FeatureType::CompoundEndCut, -1);
    EXPECT_EQ(resolveCutSide(compound, CutSide::Auto), CutSide::Outer);
}

TEST(ResolveCutSideTest, CopeAndMiterDefaultToOuter) {
    auto cope = makeFeature(FeatureType::CopeCut, -1);
    EXPECT_EQ(resolveCutSide(cope, CutSide::Auto), CutSide::Outer);

    auto miter = makeFeature(FeatureType::MiterCut, -1);
    EXPECT_EQ(resolveCutSide(miter, CutSide::Auto), CutSide::Outer);
}

TEST(ResolveCutSideTest, StandaloneCutoutDefaultsToInner) {
    // Cutout không có parent và không phải end cut → vẫn là lỗ trên thành ống
    auto cutout = makeFeature(FeatureType::FreeformCutout, -1);
    EXPECT_EQ(resolveCutSide(cutout, CutSide::Auto), CutSide::Inner);
}

TEST(ResolveCutSideTest, NeverReturnsAuto) {
    const FeatureType types[] = {
        FeatureType::CircularHole, FeatureType::OvalHole, FeatureType::RectSlot,
        FeatureType::Keyhole, FeatureType::FreeformCutout, FeatureType::CopeCut,
        FeatureType::MiterCut, FeatureType::StraightEndCut, FeatureType::AngledEndCut,
        FeatureType::CompoundEndCut, FeatureType::Engrave, FeatureType::Mark};
    for (auto t : types) {
        EXPECT_NE(resolveCutSide(makeFeature(t, -1), CutSide::Auto), CutSide::Auto);
        EXPECT_NE(resolveCutSide(makeFeature(t, 3), CutSide::Auto), CutSide::Auto);
    }
}
