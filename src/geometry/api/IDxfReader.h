#pragma once

#include <core/math_types.h>
#include <string>
#include <vector>
#include <map>
#include <filesystem>

namespace ltc {

enum class DxfEntityType {
    Line, Arc, Circle, LWPolyline, Spline, Ellipse, Point, Text, Unsupported
};

struct DxfEntity {
    DxfEntityType       type = DxfEntityType::Line;
    std::string         layer;
    std::vector<Vec2>   points;

    // Original parameters (for arc/circle)
    double              radius = 0.0;
    Vec2                center;
    double              startAngle = 0.0;
    double              endAngle = 0.0;
    std::string         sourceKey;
    bool                hasBulge = false;
    bool                isClosedPolyline = false;
    std::vector<Vec2>   rawVertices;
    std::vector<double> vertexBulges;
};

enum class DxfLayerPurpose {
    Cut,
    Engrave,
    Mark,
    Reference,
    Unknown
};

struct DxfImportResult {
    bool                                    success = false;
    std::string                             errorMessage;
    std::vector<DxfEntity>                  entities;
    std::map<std::string, DxfLayerPurpose>  layerMap;
    Vec2                                    extentsMin;
    Vec2                                    extentsMax;
    double                                  detectedUnit = 1.0;
};

class IDxfReader {
public:
    virtual ~IDxfReader() = default;

    virtual void setArcSagittaMm(double /*sagittaMm*/) {}
    virtual DxfImportResult import(const std::filesystem::path& path) = 0;
    virtual DxfLayerPurpose classifyLayer(const std::string& layerName) = 0;
};

} // namespace ltc
