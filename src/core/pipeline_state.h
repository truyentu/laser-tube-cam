#pragma once

#include "types.h"
#include <array>

namespace ltc {

struct PipelineState {
    std::array<bool, 8> stageValid = {};  // all false initially

    void invalidateFrom(PipelineStage stage) {
        for (int i = static_cast<int>(stage); i < 8; i++)
            stageValid[i] = false;
    }

    bool isValid(PipelineStage stage) const {
        return stageValid[static_cast<int>(stage)];
    }

    PipelineStage firstDirtyStage() const {
        for (int i = 0; i < 8; i++) {
            if (!stageValid[i]) return static_cast<PipelineStage>(i);
        }
        return PipelineStage::PostProcess;
    }
};

} // namespace ltc
