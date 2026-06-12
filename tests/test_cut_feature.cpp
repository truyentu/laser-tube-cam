#include <gtest/gtest.h>
#include <core/cut_feature.h>

using namespace ltc;

TEST(CutFeature, IsEndCut) {
    CutFeature f{};
    f.type = FeatureType::StraightEndCut;
    EXPECT_TRUE(f.isEndCut());

    f.type = FeatureType::AngledEndCut;
    EXPECT_TRUE(f.isEndCut());

    f.type = FeatureType::CompoundEndCut;
    EXPECT_TRUE(f.isEndCut());

    f.type = FeatureType::CircularHole;
    EXPECT_FALSE(f.isEndCut());
}

TEST(CutFeature, IsInner) {
    CutFeature f{};
    f.parentId = -1;
    EXPECT_FALSE(f.isInner());

    f.parentId = 5;
    EXPECT_TRUE(f.isInner());
}

TEST(CutFeature, StartEndPoint2D) {
    CutFeature f{};
    f.boundary2D.points = {{1.0, 2.0}, {3.0, 4.0}, {5.0, 6.0}};

    EXPECT_DOUBLE_EQ(f.startPoint2D().x, 1.0);
    EXPECT_DOUBLE_EQ(f.startPoint2D().y, 2.0);
    EXPECT_DOUBLE_EQ(f.endPoint2D().x, 5.0);
    EXPECT_DOUBLE_EQ(f.endPoint2D().y, 6.0);
}

TEST(FeatureList, FindById) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 10;
    f1.type = FeatureType::CircularHole;

    CutFeature f2{};
    f2.id = 20;
    f2.type = FeatureType::RectSlot;

    CutFeature f3{};
    f3.id = 30;
    f3.type = FeatureType::Engrave;

    list.features = {f1, f2, f3};

    auto* found = list.findById(20);
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->type, FeatureType::RectSlot);

    auto* notFound = list.findById(99);
    EXPECT_EQ(notFound, nullptr);
}

TEST(FeatureList, ThroughFeatures) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 1;
    f1.isThrough = true;

    CutFeature f2{};
    f2.id = 2;
    f2.isThrough = false;

    CutFeature f3{};
    f3.id = 3;
    f3.isThrough = true;

    list.features = {f1, f2, f3};

    auto throughs = list.throughFeatures();
    EXPECT_EQ(throughs.size(), 2);
    EXPECT_EQ(throughs[0]->id, 1);
    EXPECT_EQ(throughs[1]->id, 3);
}

TEST(FeatureList, EngraveFeatures) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 1;
    f1.type = FeatureType::CircularHole;

    CutFeature f2{};
    f2.id = 2;
    f2.type = FeatureType::Engrave;

    CutFeature f3{};
    f3.id = 3;
    f3.type = FeatureType::Mark;

    list.features = {f1, f2, f3};

    auto engraves = list.engraveFeatures();
    EXPECT_EQ(engraves.size(), 1);
    EXPECT_EQ(engraves[0]->id, 2);
}

TEST(FeatureList, EndCuts) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 1;
    f1.type = FeatureType::StraightEndCut;

    CutFeature f2{};
    f2.id = 2;
    f2.type = FeatureType::CircularHole;

    CutFeature f3{};
    f3.id = 3;
    f3.type = FeatureType::AngledEndCut;

    list.features = {f1, f2, f3};

    auto endCuts = list.endCuts();
    EXPECT_EQ(endCuts.size(), 2);
    EXPECT_EQ(endCuts[0]->id, 1);
    EXPECT_EQ(endCuts[1]->id, 3);
}

TEST(FeatureList, InnerFeatures) {
    FeatureList list;

    CutFeature f1{};
    f1.id = 1;
    f1.parentId = -1;

    CutFeature f2{};
    f2.id = 2;
    f2.parentId = 1;

    CutFeature f3{};
    f3.id = 3;
    f3.parentId = -1;

    list.features = {f1, f2, f3};

    auto inners = list.innerFeatures();
    EXPECT_EQ(inners.size(), 1);
    EXPECT_EQ(inners[0]->id, 2);
}
