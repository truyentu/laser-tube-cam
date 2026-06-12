#pragma once

#include <core/tube_document.h>

namespace ltc {

class PipelineRunner {
public:
    void rebuildFrom(TubeDocument& doc, PipelineStage stage);
};

} // namespace ltc
