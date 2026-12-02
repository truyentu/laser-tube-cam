#pragma once

#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <geometry/api/ISurfaceMapper.h>
#include <string>
#include <vector>

namespace ltc {

struct KinematicsOutput {
    bool                    success = false;
    std::string             errorMessage;
    MachineToolpathSet      machinePaths;
    std::vector<std::string> warnings;
};

class KinematicsStage {
public:
    KinematicsOutput execute(const ToolpathSet& orderedPaths,
                             const TubeProfile& profile,
                             const MachineConfig& machine,
                             ISurfaceMapper& mapper);

private:
    MachineToolpath convertPath(const Toolpath& path, const TubeProfile& profile,
                                 const MachineConfig& machine, ISurfaceMapper& mapper);
    void unwrapAngles(MachineToolpath& path, double* ioPrevUnwrappedDeg = nullptr);
    void scaleFeedrates(MachineToolpath& path, const TubeProfile& profile,
                        const MachineConfig& machine);
    void validateChuckZone(const MachineToolpathSet& paths,
                           const MachineConfig& machine,
                           std::vector<std::string>& warnings);
};

} // namespace ltc
