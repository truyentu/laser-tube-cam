#include <gtest/gtest.h>
#include <import/ContourBuilder.h>
#include <core/contour.h>
#include <geometry/api/IDxfReader.h>

using namespace ltc;

TEST(ContourBuilder, SingleClosedLoop) {
    std::vector<DxfEntity> entities;
    DxfEntity e1; e1.type = DxfEntityType::Line; e1.points = {{0,0}, {10,0}};
    DxfEntity e2; e2.type = DxfEntityType::Line; e2.points = {{10,0}, {5,8}};
    DxfEntity e3; e3.type = DxfEntityType::Line; e3.points = {{5,8}, {0,0}};
    entities = {e1, e2, e3};

    ContourBuilder builder;
    auto result = builder.buildContours(entities);

    ASSERT_EQ(result.closedContours.size(), 1);
    EXPECT_TRUE(result.closedContours[0].isClosed);
    EXPECT_GE(result.closedContours[0].points.size(), 3);
    EXPECT_EQ(result.openChains, 0);
}

TEST(ContourBuilder, GapClosing) {
    std::vector<DxfEntity> entities;
    DxfEntity e1; e1.type = DxfEntityType::Line; e1.points = {{0,0}, {10,0}};
    DxfEntity e2; e2.type = DxfEntityType::Line; e2.points = {{10.005,0}, {10,10}};
    DxfEntity e3; e3.type = DxfEntityType::Line; e3.points = {{10,10}, {0,0}};
    entities = {e1, e2, e3};

    ContourBuilder builder;
    builder.gapTolerance = 0.01;
    auto result = builder.buildContours(entities);

    ASSERT_EQ(result.closedContours.size(), 1);
    EXPECT_EQ(result.closedGaps, 1);
}

TEST(ContourBuilder, DuplicateRemoval) {
    std::vector<DxfEntity> entities;
    DxfEntity e1; e1.type = DxfEntityType::Line; e1.points = {{0,0}, {10,0}};
    DxfEntity e2; e2.type = DxfEntityType::Line; e2.points = {{0,0}, {10,0}};
    DxfEntity e3; e3.type = DxfEntityType::Line; e3.points = {{10,0}, {0,10}};
    DxfEntity e4; e4.type = DxfEntityType::Line; e4.points = {{0,10}, {0,0}};
    entities = {e1, e2, e3, e4};

    ContourBuilder builder;
    auto result = builder.buildContours(entities);

    EXPECT_EQ(result.removedDuplicates, 1);
    ASSERT_EQ(result.closedContours.size(), 1);
}

TEST(ContourBuilder, OpenChain) {
    std::vector<DxfEntity> entities;
    DxfEntity e1; e1.type = DxfEntityType::Line; e1.points = {{0,0}, {10,0}};
    entities = {e1};

    ContourBuilder builder;
    auto result = builder.buildContours(entities);

    EXPECT_EQ(result.closedContours.size(), 0);
    EXPECT_EQ(result.openContours.size(), 1);
    EXPECT_EQ(result.openChains, 1);
}

TEST(ContourBuilder, TwoSeparateContours) {
    std::vector<DxfEntity> entities;
    DxfEntity a1; a1.type = DxfEntityType::Line; a1.points = {{0,0}, {5,0}};
    DxfEntity a2; a2.type = DxfEntityType::Line; a2.points = {{5,0}, {2.5,4}};
    DxfEntity a3; a3.type = DxfEntityType::Line; a3.points = {{2.5,4}, {0,0}};
    DxfEntity b1; b1.type = DxfEntityType::Line; b1.points = {{20,20}, {25,20}};
    DxfEntity b2; b2.type = DxfEntityType::Line; b2.points = {{25,20}, {22.5,24}};
    DxfEntity b3; b3.type = DxfEntityType::Line; b3.points = {{22.5,24}, {20,20}};
    entities = {a1, a2, a3, b1, b2, b3};

    ContourBuilder builder;
    auto result = builder.buildContours(entities);

    EXPECT_EQ(result.closedContours.size(), 2);
}
