#include "job_preview.h"
#include <algorithm>
#include <set>
namespace ltc {
JobPreview buildJobPreview(const CamProject &project,JobPreviewScope scope,const ResultId &current,const std::vector<ResultId> &checked,bool allowMergedGroups) {
  std::set<ResultId> requested;
  switch(scope) {
  case JobPreviewScope::Current:
    if(current.empty())throw JobPreviewError(JobPreviewIssue::NoCurrentResult,"No current result");
    requested.insert(current);break;
  case JobPreviewScope::Checked:
    if(checked.empty())throw JobPreviewError(JobPreviewIssue::NoCheckedResults,"No results selected (checked)");
    requested.insert(checked.begin(),checked.end());break;
  case JobPreviewScope::All:
    for(const auto &result:project.results)requested.insert(result.id);break;
  default:throw JobPreviewError(JobPreviewIssue::InvalidResult,"Invalid export scope");
  }
  if(requested.empty())throw JobPreviewError(JobPreviewIssue::EmptyResults,"No results available");
  JobPreview preview;preview.scope=scope;preview.projectId=project.id;
  preview.layerRevision=project.layerRevision;preview.layers=project.layers;
  std::set<PartId> sourceIds;
  for(const auto &result:project.results)if(requested.contains(result.id)) {
    if(!result.staleReasons.empty())throw JobPreviewError(JobPreviewIssue::StaleResults,"Selected result is stale");
    if(!allowMergedGroups && !result.mergeGroups.empty())
      throw JobPreviewError(JobPreviewIssue::RequiredCapabilityMissing,"Grouped Result export is unsupported until a machine-neutral Merge capability is approved");
    if(result.placementItems.empty()||result.order.empty())throw JobPreviewError(JobPreviewIssue::EmptyResults,"Selected result is empty");
    sourceIds.insert(result.partIds.begin(),result.partIds.end());
    preview.results.push_back(result);
  }
  if(preview.results.size()!=requested.size())throw JobPreviewError(JobPreviewIssue::InvalidResult,"Selected result identity is missing or duplicated");
  for(const auto &id:sourceIds) {
    const auto part=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==id;});
    if(part==project.parts.end())throw JobPreviewError(JobPreviewIssue::MissingSource,"Selected result source is missing");
    preview.sources.push_back({part->id,part->topologyEpoch,part->geometryRevision,part->craftRevision,part->profile,part->craft,part->contours,part->source.contourVectors,part->source.smartFeatures,part->source.authoredLengthMm,part->source.originPartId,part->source.preCorrectionProfile,part->source.partCorrections,part->source.appliedProcessLabels.has_value()});
  }
  auto candidate=project;candidate.results=preview.results;
  try {validateCamProject(candidate);}
  catch(const CamProjectError &e){throw JobPreviewError(JobPreviewIssue::InvalidResult,e.what());}
  return preview;
}
void requireProductionJobCapabilities() {
  throw JobPreviewError(JobPreviewIssue::RequiredCapabilityMissing,"G4 producer capabilities are OPEN");
}
}
