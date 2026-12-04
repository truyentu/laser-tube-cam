#pragma once

#include "cam_project.h"
#include "cam_source_paths.h"
#include "cam_surface.h"
#include <set>

namespace ltc {

struct CamPathSceneSegment {
    ContourRef contour;
    LayerId layerId;
    CamPathRole role = CamPathRole::Cut;
    bool rawReference = false;
    bool cyanProcess = false;
    bool cyanLink = false;
    std::optional<Vec3> displayNormalOverride;
    std::vector<SurfaceValue> nodes;
    std::optional<LayerId> segmentLayerOverride;
    std::vector<Vec3> perNodeDisplayNormals;
};

struct CamPathScene {
    PartId partId;
    CamInputStamp stamp;
    std::vector<CamLayer> layers;
    std::vector<CamPathSceneSegment> segments;
    // Raw references are visible only for a committed nonzero compensation;
    // rotated starts, leads and joints alone do not add a coincident raw wire.
    std::set<ContourRef> compensationReferences;
    std::map<ContourRef, std::string> groupTags;
};

// Builds a detached, read-only current-part scene from validated raw and
// crafted paths. All checks and sample-budget accounting happen before output
// allocation; inputs and layer catalogue are never mutated.
Result<CamPathScene, CamPathError> buildCamPathScene(
    const CamPart &, const std::vector<CamLayer> &, const CamSourcePaths &raw,
    const CamSourcePaths &crafted, std::size_t maxSamples,
    const ProcessLabelsConfig *processLabels = nullptr);

} // namespace ltc
