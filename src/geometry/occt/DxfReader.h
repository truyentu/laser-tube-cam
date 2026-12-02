#pragma once

#include <geometry/api/IDxfReader.h>

namespace ltc {

class DxfReader : public IDxfReader {
public:
    explicit DxfReader(double arcSagittaMm = 0.0) : arcSagittaMm_(arcSagittaMm) {}
    void setArcSagittaMm(double sagittaMm) override { arcSagittaMm_ = sagittaMm; }

    DxfImportResult import(const std::filesystem::path& path) override;
    DxfLayerPurpose classifyLayer(const std::string& layerName) override;

private:
    double arcSagittaMm_ = 0.0;
    void parseLine(const std::vector<std::string>& lines, size_t& pos,
                   std::vector<DxfEntity>& entities);
    void parseArc(const std::vector<std::string>& lines, size_t& pos,
                  std::vector<DxfEntity>& entities);
    void parseCircle(const std::vector<std::string>& lines, size_t& pos,
                     std::vector<DxfEntity>& entities);
    void parseLWPolyline(const std::vector<std::string>& lines, size_t& pos,
                         std::vector<DxfEntity>& entities);

    std::string trim(const std::string& s) const;
};

} // namespace ltc
