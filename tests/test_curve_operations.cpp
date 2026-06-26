#include <gtest/gtest.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ICurveOperations.h>
#include <core/contour.h>
#include <core/math_types.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace ltc;

class CurveOpsTest : public ::testing::Test {
protected:
    std::unique_ptr<ICurveOperations> ops;

    void SetUp() override {
        ops = GeometryFactory::createCurveOperations();
    }
};

TEST_F(CurveOpsTest, DetectDirectionCCW) {
    Contour2D c;
    c.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    c.isClosed = true;

    auto dir = ops->detectDirection(c);
    EXPECT_EQ(dir, ContourDirection::CCW);
}

TEST_F(CurveOpsTest, DetectDirectionCW) {
    Contour2D c;
    c.points = {{0,0}, {0,10}, {10,10}, {10,0}};
    c.isClosed = true;

    auto dir = ops->detectDirection(c);
    EXPECT_EQ(dir, ContourDirection::CW);
}

TEST_F(CurveOpsTest, ReverseContour) {
    Contour2D c;
    c.points = {{0,0}, {10,0}, {10,10}};
    c.isClosed = true;
    c.direction = ContourDirection::CCW;

    auto rev = ops->reverse(c);
    EXPECT_EQ(rev.points[0].x, 10.0);
    EXPECT_EQ(rev.points[0].y, 10.0);
    EXPECT_EQ(rev.points[2].x, 0.0);
    EXPECT_EQ(rev.points[2].y, 0.0);
    EXPECT_EQ(rev.direction, ContourDirection::CW);
}

TEST_F(CurveOpsTest, IsInsideSquare) {
    Contour2D square;
    square.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    square.isClosed = true;

    EXPECT_TRUE(ops->isInside({5, 5}, square));
    EXPECT_FALSE(ops->isInside({15, 5}, square));
    EXPECT_FALSE(ops->isInside({-1, 5}, square));
}

TEST_F(CurveOpsTest, DetectNesting) {
    // Outer square
    Contour2D outer;
    outer.points = {{0,0}, {20,0}, {20,20}, {0,20}};
    outer.isClosed = true;

    // Inner square
    Contour2D inner;
    inner.points = {{5,5}, {15,5}, {15,15}, {5,15}};
    inner.isClosed = true;

    auto nesting = ops->detectNesting({outer, inner});
    ASSERT_EQ(nesting.size(), 1);
    EXPECT_EQ(nesting[0].first, 0);   // outer contains inner
    EXPECT_EQ(nesting[0].second, 1);
}

TEST_F(CurveOpsTest, OffsetSquare) {
    Contour2D square;
    square.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    square.isClosed = true;

    auto expanded = ops->offset(square, 1.0, OffsetSide::Left);
    EXPECT_EQ(expanded.points.size(), 4);
    // Offset should expand the square
}

TEST_F(CurveOpsTest, GenerateArcLeadIn) {
    Vec2 start{10, 0};
    Vec2 tangent{1, 0};
    auto points = ops->generateArcLeadIn(start, tangent, 3.0, 90.0);

    EXPECT_GT(points.size(), 2);
    // Last point should be at start (entry on contour) — arc goes pierce→entry
    EXPECT_NEAR(points.back().x, start.x, 0.01);
    EXPECT_NEAR(points.back().y, start.y, 0.01);
}

TEST_F(CurveOpsTest, GenerateLineLeadIn) {
    Vec2 start{10, 0};
    Vec2 tangent{1, 0};
    auto points = ops->generateLineLeadIn(start, tangent, 5.0, 30.0);

    ASSERT_EQ(points.size(), 2);
    // Last point should be at start
    EXPECT_NEAR(points[1].x, start.x, 0.001);
    EXPECT_NEAR(points[1].y, start.y, 0.001);
}
