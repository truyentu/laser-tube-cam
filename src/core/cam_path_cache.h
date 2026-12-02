#pragma once
#include "cam_source_paths.h"
#include "source_curve.h"
#include <memory>

namespace ltc {
// Runtime only. Shared results are const; no failed stage is published.
struct CamPathCache {
    CamPart part;
    std::vector<CamLayer> layers;
    std::vector<SourceCurveChain> curves;
    std::uint64_t layerRevision = 0;
    std::shared_ptr<const CamSourcePaths> raw, crafted;
};
} // namespace ltc
