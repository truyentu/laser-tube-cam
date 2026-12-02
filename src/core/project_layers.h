#pragma once
#include "math_types.h"
#include "system_config.h"
#include <array>
#include <cstdint>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace ltc {
enum class LayerIntent { Cut, Engrave };
enum class ContourKind { Cutoff, Hole, Mark };
// Axial position is provenance for a source cutoff.  It is deliberately
// separate from ContourKind so a Result-owned pseudo reference never mutates
// the source catalogue.
enum class CutoffEnd { Unknown, Start, End };
enum class IslandToolpathMode { ChainingCut, TripleCut, SinglePartCut };
enum class TailPartPreference { ShortPart, LongPart };
enum class TailStrategyPrefer { Condition, MaterialSave };
struct TailPlacementPolicy {
  bool enabled = false;
  TailPartPreference preference = TailPartPreference::ShortPart;
  double minLengthMm = 0.0;
  double maxLengthMm = 0.0;
  TailStrategyPrefer strategyPrefer = TailStrategyPrefer::Condition;
  double tailIntervalMm = 0.0;
  bool operator==(const TailPlacementPolicy &) const = default;
};
struct ContourRef {
  std::string partId;
  std::uint64_t epoch = 1;
  std::string localId;
  auto operator<=>(const ContourRef &) const = default;
};
struct LayerSuggestions {
  std::optional<double> feedMmMin, powerW, pierceMs;
  bool operator==(const LayerSuggestions &) const = default;
};
struct ProjectLayer {
  std::string id, name, color;
  LayerIntent intent = LayerIntent::Cut;
  LayerSuggestions suggested;
  bool operator==(const ProjectLayer &) const = default;
};
struct LayerBinding {
  std::string localId;
  ContourKind kind = ContourKind::Hole;
  std::string layerId;
  bool closed = true;
  bool planar = true;
  CutoffEnd cutoffEnd = CutoffEnd::Unknown;
  bool openCut = false;
  std::string groupTag;
  std::vector<Vec3> endBoundary3D{};
  bool operator==(const LayerBinding &) const = default;
};
// Binding/revision registry only. Geometry stays in the existing document
// workset.
struct LayerPart {
  std::string id;
  std::uint64_t epoch = 1, craftRevision = 0;
  std::vector<LayerBinding> contours;
  // Validated stock compatibility key; empty legacy/unknown sources stay isolated.
  std::string sectionKey;
  bool operator==(const LayerPart &) const = default;
};
// Result-owned stock accounting, supplied by a result producer. Missing values
// stay absent; the UI must never fill them from a different display fixture.
struct ResultStock {
  std::string name;
  int repeats = 1;
  double lengthMm = 0, gapMm = 0, reservedTailMm = 0, usedSpanMm = 0;
  bool allowIdenticalCoEdge = false;
  bool allowIslandCoEdge = false;
  bool islandSamePartsOnly = false;
  IslandToolpathMode islandToolpath = IslandToolpathMode::ChainingCut;
  TailPlacementPolicy tailPolicy{};
  AlgorithmAccuracyConfig coEdgeAccuracy{};
  bool operator==(const ResultStock &) const = default;
};
// Producer-owned placement identity used by the bounded manual editor. This
// is metadata/ordering only; it is not a geometric solver result.
struct ResultPlacement {
  std::string id, partId;
  std::vector<std::string> contourIds;
  double lengthMm = 0, offsetMm = 0, rotationDeg = 0;
  bool flipZ = false;
  bool coEdgeWithPrev = false;
  bool islandCoEdgeWithPrev = false;
  IslandToolpathMode islandToolpath = IslandToolpathMode::ChainingCut;
  bool placedInTail = false;
  bool operator==(const ResultPlacement &) const = default;
};
struct ResultMergeSourceStamp {
  std::string partId;
  std::uint64_t topologyEpoch = 1, craftRevision = 0;
  bool operator==(const ResultMergeSourceStamp &) const = default;
};
struct ResultMergeBoundaryRef {
  std::string placementId;
  ContourRef contour;
  bool operator==(const ResultMergeBoundaryRef &) const = default;
};
struct ResultMergeGroup {
  std::string id;
  std::vector<std::string> placementIds;
  std::vector<ResultMergeBoundaryRef> internalCutoffs;
  std::vector<ResultMergeSourceStamp> sourceStamps;
  std::uint64_t layerRevision = 0;
  bool changeCutoffLayer = false;
  std::string cutoffLayerId;
  bool autoMicrojoint = false;
  bool microjointByInterval = false;
  int microjointCount = 4;
  double microjointIntervalMm = 50.0;
  double microjointSizeMm = 1.0;
  bool operator==(const ResultMergeGroup &) const = default;
};
struct LayerResult {
  std::string id;
  std::vector<std::string> partIds;
  bool locked = false;
  std::vector<std::string> order;
  int placements = 0;
  std::set<std::string> stale;
  std::optional<ResultStock> stock;
  std::vector<ResultPlacement> placementItems;
  std::vector<ResultMergeGroup> mergeGroups;
  // Source anchor for stock section compatibility, retained after the last removal.
  std::string sectionPartId;
  bool operator==(const LayerResult &) const = default;
};
std::string layerId(int slot);
std::array<ProjectLayer, 8> defaultLayers();
struct LayerProject {
  std::array<ProjectLayer, 8> layers = defaultLayers();
  std::vector<LayerPart> parts;
  std::vector<LayerResult> results;
  std::uint64_t generation = 1, contentRevision = 0;
  bool operator==(const LayerProject &) const = default;
};
struct LayerWorkspace {
  std::string partId, resultId, activeLayerId = layerId(1);
  bool resultContext = false, busy = false;
  std::vector<ContourRef> selected;
};
struct LayerToken {
  std::uint64_t generation = 0, revision = 0, epoch = 0;
  std::string partId, resultId;
  bool resultContext = false;
  std::set<ContourRef> selected;
  bool operator==(const LayerToken &) const = default;
};
struct LayerDraftRow {
  std::string id, name, color;
  LayerIntent intent = LayerIntent::Cut;
  std::string feed, power, pierce;
  bool operator==(const LayerDraftRow &) const = default;
};
struct LayersDraft {
  LayerToken token;
  std::array<LayerDraftRow, 8> layers;
};
struct AssignDraft {
  LayerToken token;
  std::vector<ContourRef> refs;
  bool all = false;
  std::optional<ContourKind> filter;
  std::string target = layerId(1);
};
struct LayerImpact {
  size_t changed = 0, parts = 0, results = 0, locked = 0, matched = 0;
  std::string before = "None";
  std::set<std::string> affectedParts;
};
struct LayerError : std::runtime_error {
  int row;
  std::string field;
  LayerError(const std::string &message, int row = -1, std::string field = "");
};
LayerToken layerToken(const LayerProject &, const LayerWorkspace &);
LayersDraft editLayers(const LayerProject &, const LayerWorkspace &);
void setLayerIntent(LayersDraft &, size_t row, LayerIntent);
LayerImpact previewLayers(const LayerProject &, const LayerWorkspace &,
                          const LayersDraft &);
LayerImpact applyLayers(LayerProject &, const LayerWorkspace &,
                        const LayersDraft &);
AssignDraft assignLayers(const LayerProject &, const LayerWorkspace &);
LayerImpact previewAssign(const LayerProject &, const LayerWorkspace &,
                          const AssignDraft &);
LayerImpact applyAssign(LayerProject &, const LayerWorkspace &,
                        const AssignDraft &);
bool previewReady(
    const ProjectLayer &); // false until a verified engine adapter exists
std::string layerReadiness(const ProjectLayer &);
} // namespace ltc
