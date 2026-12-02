#pragma once
#include <core/tube_document.h>
#include <core/cam_path.h>
#include <core/result.h>

namespace ltc {
// Reproducible source geometry only. Never generates toolpaths or machine output.
// Throws LayerError on unsupported recipes or bounded-geometry failures.
LibraryPart buildParametricSource(const PartDrawSpec &, double seamAngleDeg = 0,
                                  const AlgorithmAccuracyConfig *accuracy = nullptr);
void appendTwoDEditsToFeatures(LibraryPart &source,
                               const std::vector<CamTwoDContour> &edits,
                               std::vector<std::string> *outAppendedLayers = nullptr);
Result<std::vector<SourceCurveChain>, CamPathError> sourceCurveSnapshot(
    const LibraryPart &, const LayerPart &);
void qualifySourceCurves(LibraryPart &, const LayerPart &, const std::optional<std::string> &digest);
}
