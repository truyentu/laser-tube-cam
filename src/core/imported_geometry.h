#pragma once

#include "types.h"
#include "math_types.h"
#include "contour.h"
#include "part_draw_spec.h"
#include "cam_part.h"
#include <vector>
#include <filesystem>
#include <utility>
#include <optional>

namespace ltc {

struct WrapAlignment {
    double xOffset = 0.0;
    double yOffset = 0.0;
    double rotation = 0.0;
    double scale = 1.0;
};

struct TilingParams {
    bool    enabled = false;
    double  repeatSpacing = 0.0;
    int     repeatCount = 0;
};

struct ImportedGeometry {
    ImportSource        source = ImportSource::None;
    std::filesystem::path originalFile;

    // STEP data
    int                 shapeHandle = -1;

    // DXF data
    std::vector<Contour2D>  dxfCutContours;
    std::vector<Contour2D>  dxfEngraveContours;
    std::vector<Contour2D>  dxfMarkContours;
    std::vector<std::pair<int,int>> dxfNesting;

    // Wrap alignment (DXF only)
    WrapAlignment       wrapAlignment;
    TilingParams        tiling;
    bool                hasEndCutoffs = false;
    bool                compensateExteriorChirality = false;
    bool                nestedHoleRecognition = false;
    std::optional<TubeProfile> wrapTubeProfile;

    // Drawn part (parametric) — thay vì import file
    std::optional<PartDrawSpec> drawSpec;
    std::optional<CamProfile> camProfile;
    std::vector<CamTwoDContour> twoDEdits;
    std::optional<CamProfile> preCorrectionProfile;
    std::optional<double> nominalCornerRadiusMm;
    double lastRotateStepDeg = 0.0;
    std::vector<PartCorrectionStep> partCorrections;
    std::optional<ContourVectorProfile> contourVectors;
    bool nestIsolatedClone = false;
    std::string originPartId;

    // State queries
    bool hasGeometry() const { return source != ImportSource::None; }
    bool isSTEP() const { return source == ImportSource::STEP; }
    bool isDXF() const { return source == ImportSource::DXF; }
    bool isDrawn() const { return source == ImportSource::Drawn; }
};

} // namespace ltc
