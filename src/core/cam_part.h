#pragma once
#include "cam_ids.h"
#include "cam_profile.h"
#include "craft_intent.h"
#include "import_options.h"
#include "part_correction.h"
#include "process_labels.h"
#include "smart_draw.h"
#include "system_config.h"
#include <cstdint>
#include <string>
#include <vector>

namespace ltc {
enum class CamSourceKind { Parametric, Step, Dxf };
struct CamHoleRecipe {
  bool rectangular = false, through = true;
  double xMm = 0, angleDeg = 0, diameterMm = 0, widthMm = 0, heightMm = 0;
  bool operator==(const CamHoleRecipe &) const = default;
};
struct CamSourceRecipe {
  CamSourceKind kind = CamSourceKind::Parametric;
  AssetId assetId;
  ImportOptions importOptions;
  std::vector<CamHoleRecipe> holes;
  double wrapXOffsetMm = 0, wrapYOffsetMm = 0, wrapRotationDeg = 0, wrapScale = 1;
  bool tilingEnabled = false;
  double repeatSpacingMm = 0;
  int repeatCount = 0;
  std::optional<ProcessLabelsConfig> appliedProcessLabels;
  std::vector<std::string> processBaseLayers;
  bool authoredInSmartDraw = false;
  std::vector<SmartDrawFeature> smartFeatures;
  double authoredLengthMm = 0.0;
  bool hasEndCutoffs = false;
  std::vector<CamTwoDContour> twoDEdits;
  std::optional<CamProfile> preCorrectionProfile;
  std::optional<double> nominalCornerRadiusMm;
  double lastRotateStepDeg = 0.0;
  std::vector<PartCorrectionStep> partCorrections;
  std::optional<ContourVectorProfile> contourVectors;
  bool nestIsolatedClone = false;
  std::string originPartId;
  AlgorithmAccuracyConfig authoringAccuracy{};
  bool operator==(const CamSourceRecipe &) const = default;
};

struct CamContour {
  ContourRef ref;
  ContourKind kind = ContourKind::Hole;
  LayerId layerId = ltc::layerId(1);
  bool enabled = true;
  bool closed = true;
  bool planar = true;
  CutoffEnd cutoffEnd = CutoffEnd::Unknown;
  bool openCut = false;
  std::string groupTag;
  std::vector<Vec3> endBoundary3D{};

  bool operator==(const CamContour &) const = default;
};

struct CamPart {
  PartId id;
  std::string name;
  CamProfile profile;
  int demand = 1;
  std::uint64_t topologyEpoch = 1;
  std::uint64_t geometryRevision = 0;
  std::uint64_t craftRevision = 0;
  std::vector<CamContour> contours;
  CamSourceRecipe source;
  CraftState craft;
  std::string sectionKey;

  bool operator==(const CamPart &) const = default;
};

} // namespace ltc
