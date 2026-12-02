#pragma once
#include <core/cam_job.h>
#include <core/result.h>

namespace ltc {
Result<std::vector<CamEvaluatedPoint>, CamPathError> evaluateCamJob(
    const CamJob &, std::size_t maxSamples);
// Same checked expansion as evaluation, without allocating output points.
Result<std::size_t, CamPathError> countCamJobSamples(const CamJob &, std::size_t maxSamples);
} // namespace ltc
