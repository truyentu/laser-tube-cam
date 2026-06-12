#pragma once

#include "types.h"
#include "math_types.h"
#include "contour.h"
#include <vector>
#include <filesystem>
#include <utility>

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

    // State queries
    bool hasGeometry() const { return source != ImportSource::None; }
    bool isSTEP() const { return source == ImportSource::STEP; }
    bool isDXF() const { return source == ImportSource::DXF; }
};

} // namespace ltc
