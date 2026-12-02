#pragma once
#include "ViewTools.h"
#include <core/cam_path_cache.h>
#include <core/cam_path_scene.h>

namespace ltc {
struct ViewPathContour {
    std::string key,placementId;
    ContourRef source;
    int ordinal=0;
    std::vector<CamPathSceneSegment> segments;
};
// Presentation connectors use real ordered exits/entries. They are not motion
// or clearance trajectories and never enter authoring/export data.
struct ViewTravelLink {std::string from,to;Vec3 start,end;};
struct ViewPathScene {
    LayerToken token;
    std::vector<CamLayer> layers;
    std::vector<ViewPathContour> paths;
    std::vector<ViewTravelLink> travel;
    std::vector<std::shared_ptr<const CamPathCache>> provenance;
    QString unavailable;
    bool available() const {return unavailable.isEmpty()&&!paths.empty();}
};
ViewPathScene inspectViewPaths(const DocumentController&,const ViewInventory&,
                              std::size_t maxNodes=1000000);
}
