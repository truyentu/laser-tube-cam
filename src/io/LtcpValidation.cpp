#include "LtcpValidation.h"
#include "Base64.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace ltc::io {

namespace {
[[noreturn]] void fail(LtcpErrorCode code, const std::string &path, const std::string &message) {
  throw LtcpError(code, path, message);
}

void finite(double value, const std::string &path) {
  if (!std::isfinite(value)) fail(LtcpErrorCode::InvalidValue, path, "Numeric value must be finite");
}
}

bool validResumeContext(const LtcpProject &document, const LtcpResumeContext &resume) {
  if (resume.partId.empty() && resume.resultId.empty() && resume.layerId.empty()) return false;
  return (resume.partId.empty() || std::any_of(document.project.parts.begin(),document.project.parts.end(),[&](const auto &p){return p.id==resume.partId;})) &&
         (resume.resultId.empty() || std::any_of(document.project.results.begin(),document.project.results.end(),[&](const auto &r){return r.id==resume.resultId;})) &&
         (resume.layerId.empty() || std::any_of(document.project.layers.begin(),document.project.layers.end(),[&](const auto &l){return l.id==resume.layerId;}));
}

void validateProject(const LtcpProject &document, const LtcpLimits &limits) {
  if (document.project.parts.size() > limits.maxParts)
    fail(LtcpErrorCode::LimitExceeded, "/parts", "Part limit exceeded");
  try {
    validateCamProject(document.project);
  } catch (const CamProjectError &error) {
    const auto code=error.issue==CamProjectIssue::DuplicateId?LtcpErrorCode::DuplicateId:
                    error.issue==CamProjectIssue::DanglingReference?LtcpErrorCode::DanglingReference:LtcpErrorCode::InvalidValue;
    fail(code, error.path, error.what());
  }
  std::size_t placementCount = 0;
  for (std::size_t i = 0; i < document.project.results.size(); ++i) {
    const auto count = document.project.results[i].placementItems.size();
    if (count > limits.maxPlacements - std::min(placementCount,limits.maxPlacements))
      fail(LtcpErrorCode::LimitExceeded,"/results/"+std::to_string(i)+"/placements","Placement limit exceeded");
    placementCount += count;
  }

  std::set<AssetId> assetIds;
  std::size_t decodedBytes = 0;
  for (std::size_t i = 0; i < document.assets.size(); ++i) {
    const auto &asset = document.assets[i];
    const auto path = "/assets/" + std::to_string(i);
    if (!isValidStableId(asset.id) || !assetIds.insert(asset.id).second)
      fail(LtcpErrorCode::DuplicateId, path + "/id", "Duplicate or invalid asset ID");
    if (asset.bytes.size() > limits.maxDecodedAssetBytes - std::min(decodedBytes, limits.maxDecodedAssetBytes))
      fail(LtcpErrorCode::LimitExceeded, path + "/bytes", "Decoded asset limit exceeded");
    decodedBytes += asset.bytes.size();
    const auto actual = sha256Hex(asset.bytes);
    if (!asset.sha256.empty() && asset.sha256 != actual)
      fail(LtcpErrorCode::AssetHashMismatch, path + "/sha256", "Asset digest does not match bytes");
  }
  for (std::size_t i=0;i<document.project.parts.size();++i) {
    const auto &source=document.project.parts[i].source;
    if (source.kind==CamSourceKind::Parametric) continue;
    const auto path="/parts/"+std::to_string(i)+"/source/assetId";
    const auto asset=std::find_if(document.assets.begin(),document.assets.end(),[&](const auto &a){return a.id==source.assetId;});
    if (asset==document.assets.end()) fail(LtcpErrorCode::DanglingReference,path,"Missing embedded source asset");
    const auto expected=source.kind==CamSourceKind::Step?"model/step":"application/dxf";
    if (asset->mediaType!=expected || asset->bytes.empty()) fail(LtcpErrorCode::InvalidValue,path,"Source asset type or content does not match recipe");
  }
}

void validateJob(const LtcpJob &document, const LtcpLimits &limits) {
  if (document.results.empty()) fail(LtcpErrorCode::EmptyResults, "/job/results", "Job has no results");
  if (!document.experimental)
    fail(LtcpErrorCode::RequiredCapabilityMissing, "/job/experimental", "G4 production capability is not accepted");
  std::set<ResultId> resultIds;
  std::size_t placementCount = 0, pointCount = 0;
  for (std::size_t i = 0; i < document.results.size(); ++i) {
    const auto &result = document.results[i];
    const auto path = "/job/results/" + std::to_string(i);
    if (!isValidStableId(result.id) || !resultIds.insert(result.id).second)
      fail(LtcpErrorCode::DuplicateId, path + "/id", "Duplicate or invalid result ID");
    if (!result.staleReasons.empty())
      fail(LtcpErrorCode::StaleResults, path + "/staleReasons", "Stale result cannot be exported");
    for (const auto &partId : result.partIds)
      if (!isValidStableId(partId)) fail(LtcpErrorCode::InvalidValue, path + "/partIds", "Invalid part ID");
    placementCount += result.placements.size();
    pointCount += result.points.size();
    if (placementCount > limits.maxPlacements)
      fail(LtcpErrorCode::LimitExceeded, "/job/results/placements", "Placement limit exceeded");
    if (pointCount > limits.maxPathPoints)
      fail(LtcpErrorCode::LimitExceeded, "/job/results/points", "Path point limit exceeded");
    for (std::size_t j = 0; j < result.placements.size(); ++j) {
      const auto &placement = result.placements[j];
      if (!isValidStableId(placement.id) || !isValidStableId(placement.partId))
        fail(LtcpErrorCode::InvalidValue, path + "/placements/" + std::to_string(j), "Invalid placement identity");
      finite(placement.offsetMm, path + "/placements/offsetMm");
      finite(placement.rotationDeg, path + "/placements/rotationDeg");
    }
    for (std::size_t j = 0; j < result.points.size(); ++j) {
      const auto &point = result.points[j];
      const auto pointPath = path + "/points/" + std::to_string(j);
      finite(point.x, pointPath + "/x"); finite(point.a, pointPath + "/a");
      finite(point.feedrate, pointPath + "/feedrate"); finite(point.power, pointPath + "/power");
      if (point.type < 0) fail(LtcpErrorCode::InvalidValue, pointPath + "/type", "Invalid point type");
    }
  }
}

} // namespace ltc::io
