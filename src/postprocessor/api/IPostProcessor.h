#pragma once

#include <core/toolpath.h>
#include <core/tube_profile.h>
#include <core/process_params.h>
#include <core/result.h>
#include <string>

namespace ltc {

struct PostProcessorConfig {
    std::string     name;
    std::string     fileExtension;
    int             decimals = 3;
    bool            absoluteMode = true;
    bool            metricMode = true;
    std::string     lineEnding = "\n";
};

class IPostProcessor {
public:
    virtual ~IPostProcessor() = default;

    virtual PostProcessorConfig config() const = 0;

    virtual Result<std::string, std::string> generate(
        const MachineToolpathSet& paths,
        const MachineConfig& machine,
        const TubeProfile& tube) = 0;

    virtual std::string header(const TubeProfile& tube) = 0;
    virtual std::string rapidMove(const MachinePoint& target) = 0;
    virtual std::string linearMove(const MachinePoint& target) = 0;
    virtual std::string pierceSequence(const MachinePoint& pos, double pierceTime) = 0;
    virtual std::string laserOn(double power) = 0;
    virtual std::string laserOff() = 0;
    virtual std::string footer() = 0;
};

} // namespace ltc
