#include <gtest/gtest.h>
#include <core/contour.h>
#include <cmath>

using namespace ltc;

// --- Contour2D ---

TEST(Contour2D, SignedAreaCW) {
    Contour2D c;
    c.points = {{0,0}, {10,0}, {10,10}, {0,10}};
    c.isClosed = true;
    c.direction = ContourDirection::Unknown;

    double area = c.signedArea();
    // (0,0)->(10,0)->(10,10)->(0,10) is CCW -> negative
    EXPECT_LT(area, 0.0);
    EXPECT_NEAR(std::abs(area), 100.0, 1e-10);
}

TEST(Contour2D, SignedAreaCCW) {
    Contour2D c;
    c.points = {{0,0}, {0,10}, {10,10}, {10,0}};
    c.isClosed = true;
    c.direction = ContourDirection::Unknown;

    double area = c.signedArea();
    EXPECT_GT(area, 0.0);
    EXPECT_NEAR(std::abs(area), 100.0, 1e-10);
}

TEST(Contour2D, StartEndPoints) {
    Contour2D c;
    c.points = {{1.0, 2.0}, {3.0, 4.0}, {5.0, 6.0}};
    c.isClosed = false;
    c.direction = ContourDirection::Unknown;

    EXPECT_DOUBLE_EQ(c.startPoint().x, 1.0);
    EXPECT_DOUBLE_EQ(c.startPoint().y, 2.0);
    EXPECT_DOUBLE_EQ(c.endPoint().x, 5.0);
    EXPECT_DOUBLE_EQ(c.endPoint().y, 6.0);
}

TEST(Contour2D, EmptyContour) {
    Contour2D c;
    c.isClosed = false;
    c.direction = ContourDirection::Unknown;

    EXPECT_DOUBLE_EQ(c.signedArea(), 0.0);
}

TEST(Contour2D, Triangle) {
    Contour2D c;
    c.points = {{0,0}, {4,0}, {0,3}};
    c.isClosed = true;
    c.direction = ContourDirection::Unknown;

    double area = c.signedArea();
    EXPECT_NEAR(std::abs(area), 6.0, 1e-10);
}

// --- EdgeChain3D ---

TEST(EdgeChain3D, TotalLengthStraight) {
    EdgeChain3D chain;
    chain.points = {{0,0,0}, {10,0,0}};
    chain.isClosed = false;

    EXPECT_DOUBLE_EQ(chain.totalLength(), 10.0);
}

TEST(EdgeChain3D, TotalLengthMultiSegment) {
    EdgeChain3D chain;
    chain.points = {{0,0,0}, {3,0,0}, {3,4,0}};
    chain.isClosed = false;

    EXPECT_DOUBLE_EQ(chain.totalLength(), 7.0);
}

TEST(EdgeChain3D, TotalLengthClosed) {
    EdgeChain3D chain;
    chain.points = {{0,0,0}, {3,0,0}, {3,4,0}, {0,0,0}};
    chain.isClosed = true;

    EXPECT_DOUBLE_EQ(chain.totalLength(), 12.0);
}

TEST(EdgeChain3D, StartEndPoints) {
    EdgeChain3D chain;
    chain.points = {{1,2,3}, {4,5,6}, {7,8,9}};
    chain.isClosed = false;

    EXPECT_DOUBLE_EQ(chain.startPoint().x, 1.0);
    EXPECT_DOUBLE_EQ(chain.endPoint().x, 7.0);
}

TEST(EdgeChain3D, EmptyChain) {
    EdgeChain3D chain;
    chain.isClosed = false;

    EXPECT_DOUBLE_EQ(chain.totalLength(), 0.0);
}
