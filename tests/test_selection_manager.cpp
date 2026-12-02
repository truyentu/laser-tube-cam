#include <gtest/gtest.h>
#include <core/selection_manager.h>

using namespace ltc;

// Task 2.1: SelectionManager tests

TEST(SelectionManager, Select_SingleFeature) {
    SelectionManager sm;
    sm.select(5);

    EXPECT_TRUE(sm.isSelected(5));
    EXPECT_EQ(sm.count(), 1);
    EXPECT_FALSE(sm.empty());
}

TEST(SelectionManager, Select_ReplacesPrevious) {
    SelectionManager sm;
    sm.select(5);
    sm.select(10);

    EXPECT_FALSE(sm.isSelected(5));
    EXPECT_TRUE(sm.isSelected(10));
    EXPECT_EQ(sm.count(), 1);
}

TEST(SelectionManager, Select_NegativeId_Clears) {
    SelectionManager sm;
    sm.select(5);
    sm.select(-1);

    EXPECT_TRUE(sm.empty());
    EXPECT_EQ(sm.count(), 0);
}

TEST(SelectionManager, Toggle_AddsIfNotSelected) {
    SelectionManager sm;
    sm.toggle(3);

    EXPECT_TRUE(sm.isSelected(3));
    EXPECT_EQ(sm.count(), 1);
}

TEST(SelectionManager, Toggle_RemovesIfSelected) {
    SelectionManager sm;
    sm.select(3);
    sm.toggle(3);

    EXPECT_FALSE(sm.isSelected(3));
    EXPECT_TRUE(sm.empty());
}

TEST(SelectionManager, Toggle_MultipleFeatures) {
    SelectionManager sm;
    sm.toggle(1);
    sm.toggle(2);
    sm.toggle(3);

    EXPECT_EQ(sm.count(), 3);
    EXPECT_TRUE(sm.isSelected(1));
    EXPECT_TRUE(sm.isSelected(2));
    EXPECT_TRUE(sm.isSelected(3));
}

TEST(SelectionManager, Deselect_RemovesFeature) {
    SelectionManager sm;
    sm.select(1);
    sm.toggle(2);
    sm.toggle(3);

    sm.deselect(2);

    EXPECT_TRUE(sm.isSelected(1));
    EXPECT_FALSE(sm.isSelected(2));
    EXPECT_TRUE(sm.isSelected(3));
    EXPECT_EQ(sm.count(), 2);
}

TEST(SelectionManager, Deselect_NonExistent_NoError) {
    SelectionManager sm;
    sm.select(1);
    sm.deselect(99);  // not selected

    EXPECT_EQ(sm.count(), 1);
}

TEST(SelectionManager, Clear_RemovesAll) {
    SelectionManager sm;
    sm.toggle(1);
    sm.toggle(2);
    sm.toggle(3);

    sm.clear();

    EXPECT_TRUE(sm.empty());
    EXPECT_EQ(sm.count(), 0);
}

TEST(SelectionManager, SelectAll_AddsMultiple) {
    SelectionManager sm;
    std::vector<int> ids = {1, 2, 3, 4, 5};
    sm.selectAll(ids);

    EXPECT_EQ(sm.count(), 5);
    for (int id : ids) {
        EXPECT_TRUE(sm.isSelected(id));
    }
}

TEST(SelectionManager, SelectAll_PreservesExisting) {
    SelectionManager sm;
    sm.select(10);
    std::vector<int> ids = {1, 2, 3};
    sm.selectAll(ids);

    EXPECT_TRUE(sm.isSelected(10));
    EXPECT_EQ(sm.count(), 4);
}

TEST(SelectionManager, DeselectAll_RemovesMultiple) {
    SelectionManager sm;
    sm.selectAll({1, 2, 3, 4, 5});
    sm.deselectAll({2, 4});

    EXPECT_TRUE(sm.isSelected(1));
    EXPECT_FALSE(sm.isSelected(2));
    EXPECT_TRUE(sm.isSelected(3));
    EXPECT_FALSE(sm.isSelected(4));
    EXPECT_TRUE(sm.isSelected(5));
    EXPECT_EQ(sm.count(), 3);
}

TEST(SelectionManager, Reverse_SwapsSelection) {
    SelectionManager sm;
    std::vector<int> allIds = {1, 2, 3, 4, 5};

    // Select 1, 3, 5
    sm.selectAll({1, 3, 5});

    // Reverse within allIds scope
    sm.reverse(allIds);

    // Now 2, 4 should be selected (were not), 1, 3, 5 should be deselected
    EXPECT_FALSE(sm.isSelected(1));
    EXPECT_TRUE(sm.isSelected(2));
    EXPECT_FALSE(sm.isSelected(3));
    EXPECT_TRUE(sm.isSelected(4));
    EXPECT_FALSE(sm.isSelected(5));
    EXPECT_EQ(sm.count(), 2);
}

TEST(SelectionManager, Reverse_EmptySelection_SelectsAll) {
    SelectionManager sm;
    std::vector<int> allIds = {1, 2, 3};

    sm.reverse(allIds);

    EXPECT_EQ(sm.count(), 3);
    for (int id : allIds) {
        EXPECT_TRUE(sm.isSelected(id));
    }
}

TEST(SelectionManager, Reverse_FullSelection_DeselectsAll) {
    SelectionManager sm;
    std::vector<int> allIds = {1, 2, 3};

    sm.selectAll(allIds);
    sm.reverse(allIds);

    EXPECT_TRUE(sm.empty());
}

TEST(SelectionManager, SelectedIds_ReturnsCorrectSet) {
    SelectionManager sm;
    sm.toggle(5);
    sm.toggle(2);
    sm.toggle(8);

    const auto& ids = sm.selectedIds();
    EXPECT_EQ(ids.size(), 3u);
    EXPECT_EQ(ids.count(2), 1u);
    EXPECT_EQ(ids.count(5), 1u);
    EXPECT_EQ(ids.count(8), 1u);
}

TEST(SelectionManager, Empty_Initially) {
    SelectionManager sm;
    EXPECT_TRUE(sm.empty());
    EXPECT_EQ(sm.count(), 0);
}

TEST(SelectionManager, IsSelected_NonExistent_ReturnsFalse) {
    SelectionManager sm;
    EXPECT_FALSE(sm.isSelected(42));
}
