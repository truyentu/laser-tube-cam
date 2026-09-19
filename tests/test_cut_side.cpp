#include <gtest/gtest.h>
#include <core/contour.h>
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
