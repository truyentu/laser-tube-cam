#pragma once

#include <core/part_correction.h>
#include <core/tube_document.h>
#include <string>
#include <vector>

namespace ltc {

struct PartCorrectionApplyResult {
  bool success = false;
  bool changed = false;
  std::string diagnostic;
};

ContourVectorProfile buildDefaultContourVectorProfile(
    const TubeProfile &profile,
    const std::string &headName = "BC.BM03E.1002",
    double followHeightMm = 1.0,
    double allowanceMm = 1.0,
    double deviationDistanceMm = 20.0);

bool evaluateContourVectorInterference(
    const TubeProfile &profile,
    ContourVectorProfile &vectorProfile,
    std::string *outAxialFailClosedError = nullptr,
    const CuttingHeadPreset *headPreset = nullptr);

bool solveAutoAntiCollision4Axis(
    const TubeProfile &profile,
    ContourVectorProfile &vectorProfile,
    std::string *outFailureReason = nullptr,
    const CuttingHeadPreset *headPreset = nullptr);

PartCorrectionApplyResult applyPartCorrectionStep(
    LibraryPart &source,
    LayerPart &binding,
    PartCorrectionStep &step,
    const SystemConfig *systemConfig = nullptr);

PartCorrectionApplyResult applyPartCorrectionStep(
    LibraryPart &source,
    LayerPart &binding,
    const PartCorrectionStep &step,
    const SystemConfig *systemConfig = nullptr);

void replayPartCorrectionSteps(
    LibraryPart &source,
    LayerPart &binding,
    const std::vector<PartCorrectionStep> &steps,
    const SystemConfig *systemConfig = nullptr);

} // namespace ltc
