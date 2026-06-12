#include <gtest/gtest.h>
#include <core/tube_profile.h>
#include <cmath>

using namespace ltc;

TEST(TubeProfile, RoundPerimeter) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    tube.outerRadius = 30.0;
    tube.wallThickness = 2.0;
    tube.length = 1000.0;

    double expected = 2.0 * M_PI * 30.0;
    EXPECT_NEAR(tube.perimeter(), expected, 1e-10);
}

TEST(TubeProfile, RectPerimeterNoCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 0.0;
    tube.wallThickness = 2.0;
    tube.length = 1000.0;

    EXPECT_NEAR(tube.perimeter(), 200.0, 1e-10);
}

TEST(TubeProfile, RectPerimeterWithCorner) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    tube.width = 40.0;
    tube.height = 60.0;
    tube.cornerRadius = 5.0;
    tube.wallThickness = 2.0;
    tube.length = 1000.0;

    double expected = 2.0 * (40.0 + 60.0) - 8.0 * 5.0 + 2.0 * M_PI * 5.0;
    EXPECT_NEAR(tube.perimeter(), expected, 1e-10);
}

TEST(TubeProfile, SquarePerimeter) {
    TubeProfile tube;
    tube.type = ProfileType::Square;
    tube.width = 50.0;
    tube.height = 50.0;
    tube.cornerRadius = 3.0;
    tube.wallThickness = 2.0;
    tube.length = 500.0;

    double expected = 2.0 * (50.0 + 50.0) - 8.0 * 3.0 + 2.0 * M_PI * 3.0;
    EXPECT_NEAR(tube.perimeter(), expected, 1e-10);
}

TEST(TubeProfile, IsRound) {
    TubeProfile tube;
    tube.type = ProfileType::Round;
    EXPECT_TRUE(tube.isRound());
    EXPECT_FALSE(tube.isRectangular());
}

TEST(TubeProfile, IsRectangular) {
    TubeProfile tube;
    tube.type = ProfileType::Rectangular;
    EXPECT_FALSE(tube.isRound());
    EXPECT_TRUE(tube.isRectangular());
}

TEST(TubeProfile, SquareIsRectangular) {
    TubeProfile tube;
    tube.type = ProfileType::Square;
    EXPECT_FALSE(tube.isRound());
    EXPECT_TRUE(tube.isRectangular());
}
