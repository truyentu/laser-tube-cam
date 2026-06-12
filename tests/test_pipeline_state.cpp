#include <gtest/gtest.h>
#include <core/pipeline_state.h>

using namespace ltc;

TEST(PipelineState, InitiallyAllInvalid) {
    PipelineState state;
    for (int i = 0; i < 8; i++) {
        EXPECT_FALSE(state.isValid(static_cast<PipelineStage>(i)));
    }
}

TEST(PipelineState, InvalidateFromMiddle) {
    PipelineState state;
    for (int i = 0; i < 8; i++) state.stageValid[i] = true;

    state.invalidateFrom(PipelineStage::Toolpath);  // stage 3

    EXPECT_TRUE(state.isValid(PipelineStage::Import));
    EXPECT_TRUE(state.isValid(PipelineStage::Recognition));
    EXPECT_TRUE(state.isValid(PipelineStage::Unwrap));
    EXPECT_FALSE(state.isValid(PipelineStage::Toolpath));
    EXPECT_FALSE(state.isValid(PipelineStage::Compensate));
    EXPECT_FALSE(state.isValid(PipelineStage::Ordering));
    EXPECT_FALSE(state.isValid(PipelineStage::Kinematics));
    EXPECT_FALSE(state.isValid(PipelineStage::PostProcess));
}

TEST(PipelineState, InvalidateFromStart) {
    PipelineState state;
    for (int i = 0; i < 8; i++) state.stageValid[i] = true;

    state.invalidateFrom(PipelineStage::Import);

    for (int i = 0; i < 8; i++) {
        EXPECT_FALSE(state.isValid(static_cast<PipelineStage>(i)));
    }
}

TEST(PipelineState, FirstDirtyStage) {
    PipelineState state;
    state.stageValid[0] = true;
    state.stageValid[1] = true;
    state.stageValid[2] = true;

    EXPECT_EQ(state.firstDirtyStage(), PipelineStage::Toolpath);
}

TEST(PipelineState, FirstDirtyWhenAllValid) {
    PipelineState state;
    for (int i = 0; i < 8; i++) state.stageValid[i] = true;

    EXPECT_EQ(state.firstDirtyStage(), PipelineStage::PostProcess);
}
