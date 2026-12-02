#pragma once
#include <core/cam_source_paths.h>
#include <core/job_preview.h>

namespace ltc {
struct CamJobSource {
    JobSourceProvenance captured;
    CamSourceKind kind = CamSourceKind::Parametric;
    std::optional<std::string> sourceDigest;
};
// Detached machine-neutral exchange snapshot. Paths remain part-local.
struct CamJob {
    JobPreviewScope scope = JobPreviewScope::Current;
    ProjectId projectId;
    std::uint64_t layerRevision = 0;
    std::string producerSignature;
    std::vector<CamLayer> layers;
    std::vector<CamJobSource> sources;
    std::vector<CamSourcePaths> paths;
    std::vector<CamResult> results;
};
struct CamEvaluatedPoint {
    ResultId resultId;
    int repeatIndex = 0;
    std::string placementId;
    ContourRef contour;
    CamPathRole role = CamPathRole::Cut;
    Vec3 position, normal;
    double aDeg = 0;
};
} // namespace ltc
