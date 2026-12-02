#pragma once

#include <core/types.h>
#include <string>
#include <vector>
#include <filesystem>

namespace ltc {

class ITubeAnalyzer;

struct StepImportResult {
    bool                    success = false;
    std::string             errorMessage;
    int                     numSolids = 0;
    std::vector<int>        tubeIndices;
    std::vector<int>        otherIndices;
};

class IStepReader {
public:
    virtual ~IStepReader() = default;

    virtual StepImportResult import(const std::filesystem::path& path) = 0;
    virtual void transferToAnalyzer(ITubeAnalyzer& analyzer, int solidIndex) = 0;
    virtual void transferToAnalyzerWithIslands(ITubeAnalyzer& analyzer, int solidIndex) {
        transferToAnalyzer(analyzer, solidIndex);
    }
};

} // namespace ltc
