#pragma once

#include <postprocessor/api/IPostProcessor.h>

namespace ltc {

class CustomPostProcessor : public IPostProcessor {
public:
    PostProcessorConfig config() const override;

    Result<std::string, std::string> generate(
        const MachineToolpathSet& paths,
        const MachineConfig& machine,
        const TubeProfile& tube) override;

    std::string header(const TubeProfile& tube) override;
    std::string rapidMove(const MachinePoint& target) override;
    std::string linearMove(const MachinePoint& target) override;
    std::string pierceSequence(const MachinePoint& pos, double pierceTime) override;
    std::string laserOn(double power) override;
    std::string laserOff() override;
    std::string footer() override;

private:
    std::string formatCoord(const char* axis, double value) const;
    int decimals_ = 3;
};

} // namespace ltc
