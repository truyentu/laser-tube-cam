#pragma once
#include "cam_ids.h"
#include "project_layers.h"
#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace ltc {
struct CamOrderEntry {
  std::string placementId;
  ContourRef contour;
  auto operator<=>(const CamOrderEntry &) const = default;
};
struct CamInputStamp {
  PartId partId;
  std::uint64_t topologyEpoch = 1, geometryRevision = 0, craftRevision = 0;
  int demand = 1;
  std::vector<std::string> contourIds;
  bool operator==(const CamInputStamp &) const = default;
};
struct CamResult {
  ResultId id;
  std::vector<PartId> partIds;
  std::vector<CamOrderEntry> order;
  bool locked = false;
  std::vector<std::string> staleReasons;
  std::optional<ResultStock> stock;
  std::vector<ResultPlacement> placementItems;
  std::vector<ResultMergeGroup> mergeGroups;
  std::vector<CamInputStamp> inputStamps;
  PartId sectionPartId;
  std::string sectionKey, engineSignature;
  std::uint64_t layerRevision = 0;

  bool operator==(const CamResult &) const = default;
};

} // namespace ltc
