#pragma once

#include <geometry/api/IStepReader.h>

#ifdef LTC_HAS_OCCT
#include <TopoDS_Shape.hxx>
#include <vector>
#endif

namespace ltc {

class OcctStepReader : public IStepReader {
public:
    StepImportResult import(const std::filesystem::path& path) override;
    void transferToAnalyzer(ITubeAnalyzer& analyzer, int solidIndex) override;
    void transferToAnalyzerWithIslands(ITubeAnalyzer& analyzer, int solidIndex) override;

#ifdef LTC_HAS_OCCT
private:
    std::vector<TopoDS_Shape> solids_;
#endif
};

} // namespace ltc
