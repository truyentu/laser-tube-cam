#pragma once
#include "cam_project.h"
#include "cam_path.h"

namespace ltc {
enum class CamPathRole { Cut, Engrave, LeadIn, LeadOut, MicrojointGap };
struct CamPathSegment {
    ChartCurve curve;
    CamPathRole role = CamPathRole::Cut;
    std::string sourceKey;
    std::optional<double> approximationBoundMm;
};
struct CamContourPath {
    ContourRef contour;
    LayerId layerId;
    LayerIntent intent = LayerIntent::Cut;
    bool closed = false;
    std::vector<CamPathSegment> segments;
    // Inner bore projected radially onto the outer stock chart (GP-04).
    std::vector<Vec2> innerWallProjection;
};
struct CamSourcePaths {
    PartId partId;
    CamInputStamp stamp;
    std::uint64_t layerRevision = 0;
    std::string producerSignature;
    CamProfile profile;
    std::vector<CamContourPath> paths;
    std::optional<std::string> sourceDigest;
};
} // namespace ltc
