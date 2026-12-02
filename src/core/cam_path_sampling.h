#pragma once

#include "cam_source_paths.h"
#include "cam_surface.h"

namespace ltc {

struct CamSegmentSamples {
    std::vector<SurfaceValue> nodes;
};

// Returns the number of evaluated nodes, including both segment endpoints.
Result<std::size_t, CamPathError> countCamSegmentSamples(
    const CamProfile &, const CamPathSegment &, LayerIntent, std::size_t maxSamples);

// Checked, bounded chart-to-surface sampling for one independent segment.
Result<CamSegmentSamples, CamPathError> sampleCamSegment(
    const CamProfile &, const CamPathSegment &, LayerIntent, std::size_t maxSamples);

} // namespace ltc
