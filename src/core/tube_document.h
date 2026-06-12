#pragma once

#include "types.h"
#include "tube_profile.h"
#include "imported_geometry.h"
#include "cut_feature.h"
#include "toolpath.h"
#include "process_params.h"
#include "pipeline_state.h"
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
};

} // namespace ltc
