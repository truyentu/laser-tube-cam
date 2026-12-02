#pragma once

#include "types.h"
#include "tube_profile.h"
#include "imported_geometry.h"
#include "cut_feature.h"
#include "toolpath.h"
#include "process_params.h"
#include "pipeline_state.h"
#include "project_layers.h"
#include "craft_intent.h"
#include "source_asset.h"
#include "cam_result.h"
#include "cam_path_cache.h"
#include "process_labels.h"
#include "system_config.h"
#include <map>
#include <string>
#include <filesystem>

namespace ltc {

struct ProjectInfo {
    std::string name;
    std::string notes;
    std::string createdDate;
    std::string modifiedDate;
};

// Source worksets share IDs with LayerProject::parts; catalogue/bindings live
// only in LayerProject. Derived machine/preview outputs are never source data.
struct LibraryPart {
    std::string id, name;
    int demand = 1;
    TubeProfile profile;
    ImportedGeometry geometry;
    FeatureList features;
    double seamAngle = 0.0;
    CraftState craft;
    std::optional<SourceAsset> acceptedAsset;
    std::uint64_t geometryRevision = 0;
    std::optional<ProcessLabelsConfig> appliedProcessLabels;
    FeatureList unsplitFeatures;
    std::vector<LayerBinding> unsplitBindings;
};

class TubeDocument {
public:
    // --- Geometry ---
    TubeProfile         profile;

    // --- Input data ---
    ImportedGeometry    importedGeom;

    // --- Recognition results ---
    FeatureList         features;
    double              seamAngle = 0.0;

    // --- Toolpath ---
    ToolpathSet         toolpaths;

    // --- Machine output ---
    MachineToolpathSet  machinePaths;

    // --- Process parameters ---
    ProcessParams       params;

    // --- Per-feature overrides ---
    std::map<int, FeatureOverride> featureOverrides;

    // --- Machine ---
    MachineConfig       machine;

    // --- Post-processor ---
    std::string         selectedPostName = "custom";

    // --- Output ---
    GCodeProgram        gcode;

    // --- Project metadata ---
    ProjectInfo         info;

    // --- State tracking ---
    PipelineState       pipelineState;
    LayerProject        layerProject;
    std::vector<LibraryPart> library;
    std::string projectId = "project-1";
    std::uint64_t nextStableId = 1, layerProcessRevision = 0;
    // Captured by result producers, never reconstructed from current inputs at Save.
    std::map<std::string, CamResult> resultInputs;
    std::map<std::string, std::shared_ptr<const CamPathCache>> camCache;
    std::map<std::string, std::string> extensionFields;
    std::vector<SourceAsset> unattachedAssets;
    ProcessLabelsConfig processLabels;
    SystemConfig systemConfig;
    ReportQuotationConfig reportQuotation;
    std::vector<ReportUserTemplate> reportUserTemplates;
};

} // namespace ltc
