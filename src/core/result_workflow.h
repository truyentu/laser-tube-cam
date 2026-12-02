#pragma once

#include "project_layers.h"
#include "cam_part.h"
#include "system_config.h"
#include <map>
#include <string>
#include <stdexcept>
#include <optional>
#include <vector>

namespace ltc {
enum class NestScope { All, Checked };
struct NestPartInput {
  std::string id, name;
  double lengthMm = 0;
  int demand = 0;
  bool checked = false;
  // Zero means use NestRequest::stockLengthMm. A positive value is the
  // producer-owned stock length for this section.
  double stockLengthMm = 0;
  int stockAvailable = 999;
};
struct NestStockRow { std::string sectionKey; double lengthMm=6000; int available=999; };
struct NestRequest {
  NestScope scope = NestScope::All;
  std::vector<NestPartInput> parts;
  double stockLengthMm = 0;
  double gapMm = 0;
  double reservedTailMm = 0;
  std::vector<NestStockRow> stockRows;
  bool prioritizeUtilization=false,freeCircleRotation=false,disableZRotation=false,disableYRotation=false,identicalCommonLine=false;
  bool islandCommonLine = false;
  bool islandSamePartsOnly = false;
  IslandToolpathMode islandToolpath = IslandToolpathMode::ChainingCut;
  TailPlacementPolicy tailPolicy{};
  AlgorithmAccuracyConfig accuracy{};
  std::map<std::string,CamProfile> profilesByPart;
  std::map<std::string,CamPart> sourcePartsByPart;
};
bool buildAutoNest(LayerProject &project, const NestRequest &request,
                   std::string *error = nullptr);
bool createManualStock(LayerProject &project, const std::string &partId,
                       const std::string &name, double stockLengthMm,
                       double gapMm, double reservedTailMm,
                       std::string *error = nullptr,int repeats=1,
                       bool allowIdenticalCoEdge = false,
                       bool allowIslandCoEdge = false,
                       bool islandSamePartsOnly = false,
                       IslandToolpathMode islandToolpath = IslandToolpathMode::ChainingCut,
                       AlgorithmAccuracyConfig coEdgeAccuracy = {});
bool placeManualResult(LayerProject &project, const std::string &resultId,
                       const std::string &partId, double partLengthMm,
                       const std::vector<std::string> &contourIds,
                       std::string *error = nullptr,const std::map<std::string,CamProfile> &profiles={},const std::map<std::string,CamPart> &sources={});
bool moveManualPlacement(LayerProject &, const std::string &resultId,
                         const std::string &placementId, int delta,
                         std::string *error = nullptr,const std::map<std::string,CamProfile> &profiles={},const std::map<std::string,CamPart> &sources={});
bool removeManualPlacement(LayerProject &, const std::string &resultId,
                           const std::string &placementId,
                           std::string *error = nullptr,const std::map<std::string,CamProfile> &profiles={},const std::map<std::string,CamPart> &sources={});
bool rotateManualPlacement(LayerProject &, const std::string &resultId,
                           const std::string &placementId, double deltaDeg,
                           std::string *error = nullptr,const std::map<std::string,CamProfile> &profiles={},const std::map<std::string,CamPart> &sources={});
double manualRotationStepDeg(CamProfileKind);
bool flipManualPlacement(LayerProject &,const std::string &,const std::string &,const std::map<std::string,CamProfile> &,std::string *error=nullptr,const std::map<std::string,CamPart> &sources={});

enum class ResultAction { Nest, Sort, Export, Playback, ManualEdit };

// A missing section key never groups two different source identities.
std::string partStockSection(const LayerPart &);
bool sameStockSection(const LayerProject &, const std::string &, const std::string &);

// Export is deliberately a read-only, human-readable summary in this slice.
// It does not write an LTCP file or invoke the legacy pipeline.
enum class ResultScope { Current, Selected, All };

struct ResultExportSummary {
  ResultScope scope = ResultScope::Current;
  std::vector<std::string> resultIds;
  int placements = 0;
  std::vector<std::string> order;
};

struct ResultPlaybackPlan {
  std::string resultId;
  std::vector<std::string> contourIds;
};

struct ResultActionState {
  bool allowed = false;
  std::string reason;
};

struct ResultWorkflowError : std::runtime_error {
  using std::runtime_error::runtime_error;
};
struct MergeToken {
  std::uint64_t generation = 0, revision = 0;
  std::string resultId;
  bool operator==(const MergeToken &) const = default;
};
struct MergeDraft {
  MergeToken token;
  ResultMergeGroup group;
};
enum class AutoMergeScope { CurrentResult, AllResults };
struct AutoMergeRequest {
  AutoMergeScope scope = AutoMergeScope::CurrentResult;
  bool mergeInTail = true;
  double tailThresholdMm = 500.0;
  bool mergeShortParts = true;
  double minPartLengthMm = 800.0;
  bool changeCutoffLayer = false;
  std::string cutoffLayerId = layerId(2);
  bool autoMicrojoint = false;
  bool microjointByInterval = false;
  int microjointCount = 4;
  double microjointIntervalMm = 50.0;
  double microjointSizeMm = 1.0;
};
bool applyAutoMerge(LayerProject &, const std::string &currentResultId,
                    const AutoMergeRequest &, std::string *error = nullptr,
                    const std::map<std::string,CamPart> &sources = {});
std::optional<MergeDraft> prepareManualMerge(
    const LayerProject &, const std::string &resultId,
    const std::vector<std::string> &placementIds,
    std::string *error = nullptr);
bool commitManualMerge(LayerProject &, const MergeDraft &, std::string *error = nullptr);
// Historical metadata may be persisted but is never selectable/committable.
bool validateMergeGroups(const LayerProject &, const LayerResult &, std::string *error = nullptr,
                         bool allowHistoricalStale = false);
bool validResultStock(const ResultStock &);

// Read-only guard for the result workflow. It does not mutate, unlock, rebuild,
// or export anything; callers must perform the explicit operation afterwards.
ResultActionState checkResultAction(const LayerProject &, const std::string &resultId,
                                    ResultAction);

// Builds a scoped export preview without changing the project or writing a
// file. Every chosen result must pass the existing fresh/non-empty guard.
std::optional<ResultExportSummary> buildResultExportSummary(
    const LayerProject &, ResultScope, const std::string &currentResultId,
    const std::vector<std::string> &selectedResultIds,
    std::string *error = nullptr);

// Prepares the stable contour order used by result-only simulation. Geometry,
// timing and machine motion are intentionally outside this bounded contract.
std::optional<ResultPlaybackPlan> buildResultPlaybackPlan(
    const LayerProject &, const std::string &resultId,
    std::string *error = nullptr);

// Applies a complete manual order atomically. The supplied order must be a
// permutation of the current order; stale and locked results are rejected.
bool applyManualSort(LayerProject &, const std::string &resultId,
                     const std::vector<std::string> &order,
                     std::string *error = nullptr);

} // namespace ltc
