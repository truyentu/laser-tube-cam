#pragma once
#include <core/cam_source_paths.h>
#include <core/cam_path.h>
#include <core/source_curve.h>
#include <core/result.h>

namespace ltc {
// Detached raw geometry only. Craft composition and output remain separate stages.
Result<CamSourcePaths,CamPathError> produceCamPaths(
    const CamPart &, const std::vector<CamLayer> &,
    const std::vector<SourceCurveChain> &, std::uint64_t layerRevision);
} // namespace ltc
