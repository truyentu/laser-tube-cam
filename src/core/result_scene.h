#pragma once

#include "tube_document.h"
#include <optional>

namespace ltc {
// Read-only presentation values. Bodies retain parametric recipes or embedded
// STEP assets; contour points are normalized and transformed into stock coordinates.
struct ResultSceneIslandSub {
  EdgeChain3D boundary;
  std::string subLabel; // e.g. "9_1", "9_2", "9_3"
};
struct ResultSceneContour {
  std::string id, color, layerId;
  EdgeChain3D boundary;
  int ordinal = 0;
  ContourKind kind = ContourKind::Hole;
  LayerIntent intent = LayerIntent::Cut;
  bool suppressedByCoEdge = false;
  std::vector<ResultSceneIslandSub> islandSubs;
};
struct ResultScenePlacement {
  std::string id, partId;
  TubeProfile profile;
  double offsetMm = 0, rotationDeg = 0;
  std::vector<ResultSceneContour> contours;
  std::optional<PartDrawSpec> drawSpec;
  std::optional<SourceAsset> stepAsset;
  bool flipZ = false;
  std::vector<PartCorrectionStep> partCorrections{};
  bool hasAppliedProcessLabels = false;
};
struct ResultScene {
  std::string resultId;
  ResultStock stock;
  TubeProfile profile;
  double displayLengthMm = 0;
  std::vector<ResultScenePlacement> placements;
  ProcessLabelsConfig processLabels{};
  std::optional<std::string> layer2CutColor{};
};
std::optional<ResultScene> buildResultScene(const TubeDocument &,
    const std::string &resultId, std::string *error = nullptr);
}
