#include <gtest/gtest.h>
#include <core/tube_profile.h>
#include <cmath>

using namespace ltc;

TEST(TubeProfile, Wave1AClosedSectionKeysAndExactPerimeters) {
    TubeProfile p; p.wallThickness=2; p.length=200; p.width=40; p.height=20;
    p.type=ProfileType::Ellipse;
    EXPECT_EQ(stockSectionKey(p), "ellipse/40/20/2");
    EXPECT_NEAR(p.perimeter(),96.88448220547676,1e-9);
    p.type=ProfileType::Stadium; p.width=80; p.height=40; p.cornerRadius=20;
    EXPECT_EQ(stockSectionKey(p), "stadium/80/40/2");
    EXPECT_NEAR(p.perimeter(),80+40*M_PI,1e-9);
    p.width=40; EXPECT_TRUE(stockSectionKey(p).empty());
    p.type=ProfileType::Square; p.width=p.height=80; p.cornerRadius=5;
    EXPECT_EQ(stockSectionKey(p),"square/80/80/5/2");
    EXPECT_NEAR(p.perimeter(),280+10*M_PI,1e-9);
    p.type=ProfileType::Rectangular; p.width=90; p.height=50;
    EXPECT_EQ(stockSectionKey(p),"rect/90/50/5/2");
    EXPECT_NEAR(p.perimeter(),240+10*M_PI,1e-9);
}

TEST(TubeProfile, StockSectionExcludesLengthButSeparatesDimensionsAndRejectsUnknown) {
    TubeProfile a;a.outerRadius=50;a.wallThickness=2;a.length=100;
    auto b=a;b.length=200;
    ASSERT_FALSE(stockSectionKey(a).empty());EXPECT_EQ(stockSectionKey(a),stockSectionKey(b));
    b.wallThickness=3;EXPECT_NE(stockSectionKey(a),stockSectionKey(b));
    b=a;b.outerRadius=40;EXPECT_NE(stockSectionKey(a),stockSectionKey(b));
    b=a;b.outerRadius=std::nan("");EXPECT_TRUE(stockSectionKey(b).empty());
    b=a;b.wallThickness=50;EXPECT_TRUE(stockSectionKey(b).empty());
    b=a;b.type=static_cast<ProfileType>(99);EXPECT_TRUE(stockSectionKey(b).empty());
    a.type=ProfileType::Rectangular;a.width=80;a.height=40;a.cornerRadius=3;
    b=a;b.length=900;EXPECT_EQ(stockSectionKey(a),stockSectionKey(b));
    b.cornerRadius=4;EXPECT_NE(stockSectionKey(a),stockSectionKey(b));
    b=a;std::swap(b.width,b.height);EXPECT_NE(stockSectionKey(a),stockSectionKey(b));
}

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
