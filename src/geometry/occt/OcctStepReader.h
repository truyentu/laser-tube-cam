#pragma once

#include <geometry/api/IStepReader.h>

namespace ltc {

class OcctStepReader : public IStepReader {
public:
    StepImportResult import(const std::filesystem::path& path) override;
    void transferToAnalyzer(ITubeAnalyzer& analyzer, int solidIndex) override;
};

} // namespace ltc
