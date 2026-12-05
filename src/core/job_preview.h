#pragma once
#include "cam_project.h"
#include <stdexcept>

namespace ltc {
enum class JobPreviewScope { Current, Checked, All };
enum class JobPreviewIssue { NoCurrentResult, NoCheckedResults, EmptyResults, MissingSource, StaleResults, InvalidResult, RequiredCapabilityMissing };
struct JobPreviewError : std::runtime_error {
  JobPreviewIssue issue;
  JobPreviewError(JobPreviewIssue issue, const std::string &message):std::runtime_error(message),issue(issue) {}
};
struct JobSourceProvenance {
  PartId partId;
  std::uint64_t topologyEpoch=1, geometryRevision=0, craftRevision=0;
  CamProfile profile;
  CraftState craft;
  std::vector<CamContour> contours;
  std::optional<ContourVectorProfile> contourVectors;
  std::vector<SmartDrawFeature> smartFeatures{};
  double authoredLengthMm = 0.0;
  std::string originPartId{};
  std::optional<CamProfile> preCorrectionProfile{};
  std::vector<PartCorrectionStep> partCorrections{};
  bool hasAppliedProcessLabels = false;
};
// Detached review data, deliberately not an executable/serializable cam-job.
// No path producer is accepted yet. Offsets remain placement metadata, never
// baked into source geometry; a future accepted consumer applies them once.
struct JobPreview {
  JobPreviewScope scope=JobPreviewScope::Current;
  ProjectId projectId;
  std::uint64_t layerRevision=0;
  std::vector<CamLayer> layers;
  std::vector<JobSourceProvenance> sources;
  std::vector<CamResult> results;
};
JobPreview buildJobPreview(const CamProject &,JobPreviewScope,const ResultId &current,
                          const std::vector<ResultId> &checked,
                          bool allowMergedGroups = false);
// There is no caller-supplied flag that can bypass this producer acceptance gate.
void requireProductionJobCapabilities();
} // namespace ltc
