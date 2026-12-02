#pragma once
#include <core/cam_job.h>
#include <core/result.h>

namespace ltc {
Result<CamJob, CamPathError> assembleCamJob(const CamProject &, JobPreviewScope,
    const ResultId &, const std::vector<ResultId> &checked,
    const std::vector<CamSourcePaths> &,
    bool allowMergedGroups = false);
// Also used at the consumer/codec boundary; a public DTO is not trusted.
Result<bool, CamPathError> validateCamJob(const CamJob &);
} // namespace ltc
