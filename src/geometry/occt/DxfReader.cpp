#include "DxfReader.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

std::string DxfReader::trim(const std::string& s) const {
    auto start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    auto end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

DxfLayerPurpose DxfReader::classifyLayer(const std::string& layerName) {
    std::string upper = layerName;
    std::transform(upper.begin(), upper.end(), upper.begin(), ::toupper);

    if (upper.find("CUT") != std::string::npos) return DxfLayerPurpose::Cut;
    if (upper.find("ENGRAVE") != std::string::npos || upper.find("ETCH") != std::string::npos)
        return DxfLayerPurpose::Engrave;
    if (upper.find("MARK") != std::string::npos || upper.find("SCORE") != std::string::npos)
        return DxfLayerPurpose::Mark;
    if (upper.find("REF") != std::string::npos || upper.find("CONSTRUCTION") != std::string::npos)
        return DxfLayerPurpose::Reference;

    return DxfLayerPurpose::Unknown;
}

DxfImportResult DxfReader::import(const std::filesystem::path& path) {
    DxfImportResult result;

    std::ifstream file(path);
    if (!file.is_open()) {
        result.success = false;
        result.errorMessage = "Cannot open file: " + path.string();
        return result;
    }

    // Read all lines
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(trim(line));
    }

    // Parse entities section
    bool inEntities = false;
    size_t pos = 0;

    while (pos + 1 < lines.size()) {
        const std::string& code = lines[pos];
        const std::string& value = lines[pos + 1];

        if (code == "0" && value == "SECTION") {
            if (pos + 3 < lines.size() && lines[pos + 2] == "2" && lines[pos + 3] == "ENTITIES") {
                inEntities = true;
                pos += 4;
                continue;
            }
        }

        if (code == "0" && value == "ENDSEC") {
            inEntities = false;
            pos += 2;
            continue;
        }

        if (code == "0" && value == "EOF") break;

        if (inEntities && code == "0") {
            const auto entityStart = pos;
            const auto previousCount = result.entities.size();
            if (value == "LINE") {
                pos += 2;
                parseLine(lines, pos, result.entities);
            } else if (value == "ARC") {
                pos += 2;
                parseArc(lines, pos, result.entities);
            } else if (value == "CIRCLE") {
                pos += 2;
                parseCircle(lines, pos, result.entities);
            } else if (value == "LWPOLYLINE") {
                pos += 2;
                parseLWPolyline(lines, pos, result.entities);
            } else {
                pos += 2;
                // Keep an explicit marker so import cannot silently lose geometry.
                DxfEntity entity; entity.type = DxfEntityType::Unsupported;
                while (pos + 1 < lines.size() && lines[pos] != "0") {
                    if (lines[pos] == "8") entity.layer = lines[pos + 1];
                    pos += 2;
                }
                result.entities.push_back(std::move(entity));
            }
            if (result.entities.size() > previousCount) {
                auto &entity = result.entities.back();
                entity.sourceKey = "dxf:record:" + std::to_string(entityStart / 2);
                for (auto group = entityStart + 2; group + 1 < pos; group += 2)
                    if (lines[group] == "5") entity.sourceKey = "dxf:" + lines[group + 1];
            }
        } else {
            pos += 2;
        }
    }

    // Build layer map
    for (const auto& entity : result.entities) {
        if (result.layerMap.find(entity.layer) == result.layerMap.end()) {
            result.layerMap[entity.layer] = classifyLayer(entity.layer);
        }
    }

    // Compute extents
    if (!result.entities.empty()) {
        result.extentsMin = {1e30, 1e30};
        result.extentsMax = {-1e30, -1e30};
        for (const auto& e : result.entities) {
            for (const auto& p : e.points) {
                result.extentsMin.x = std::min(result.extentsMin.x, p.x);
                result.extentsMin.y = std::min(result.extentsMin.y, p.y);
                result.extentsMax.x = std::max(result.extentsMax.x, p.x);
                result.extentsMax.y = std::max(result.extentsMax.y, p.y);
            }
        }
    }

    result.success = true;
    return result;
}

void DxfReader::parseLine(const std::vector<std::string>& lines, size_t& pos,
                          std::vector<DxfEntity>& entities) {
    DxfEntity entity;
    entity.type = DxfEntityType::Line;
    double x1 = 0, y1 = 0, x2 = 0, y2 = 0;

    while (pos + 1 < lines.size() && lines[pos] != "0") {
        int code = std::stoi(lines[pos]);
        const std::string& val = lines[pos + 1];
        switch (code) {
            case 8:  entity.layer = val; break;
            case 10: x1 = std::stod(val); break;
            case 20: y1 = std::stod(val); break;
            case 11: x2 = std::stod(val); break;
            case 21: y2 = std::stod(val); break;
        }
        pos += 2;
    }

    entity.points = {{x1, y1}, {x2, y2}};
    entities.push_back(entity);
}

void DxfReader::parseArc(const std::vector<std::string>& lines, size_t& pos,
                         std::vector<DxfEntity>& entities) {
    DxfEntity entity;
    entity.type = DxfEntityType::Arc;
    double cx = 0, cy = 0, r = 0, sa = 0, ea = 0;

    while (pos + 1 < lines.size() && lines[pos] != "0") {
        int code = std::stoi(lines[pos]);
        const std::string& val = lines[pos + 1];
        switch (code) {
            case 8:  entity.layer = val; break;
            case 10: cx = std::stod(val); break;
            case 20: cy = std::stod(val); break;
            case 40: r = std::stod(val); break;
            case 50: sa = std::stod(val); break;
            case 51: ea = std::stod(val); break;
        }
        pos += 2;
    }

    entity.center = {cx, cy};
    entity.radius = r;
    entity.startAngle = sa;
    entity.endAngle = ea;

    // Discretize arc to polyline
    double saRad = sa * M_PI / 180.0;
    double eaRad = ea * M_PI / 180.0;
    if (eaRad <= saRad) eaRad += 2.0 * M_PI;
    double sweep = eaRad - saRad;
    int numPts = std::max(8, static_cast<int>(sweep / (M_PI / 18.0)));
    if (arcSagittaMm_ > 0.0 && r > arcSagittaMm_) {
        const double dTheta = 2.0 * std::acos(std::clamp(1.0 - arcSagittaMm_ / r, -1.0, 1.0));
        numPts = std::clamp(static_cast<int>(std::ceil(sweep / std::max(1e-4, dTheta))), 8, 16384);
    }

    entity.points.reserve(numPts + 1);
    for (int i = 0; i <= numPts; i++) {
        double t = static_cast<double>(i) / numPts;
        double angle = saRad + t * sweep;
        entity.points.push_back({cx + r * std::cos(angle), cy + r * std::sin(angle)});
    }

    entities.push_back(entity);
}

void DxfReader::parseCircle(const std::vector<std::string>& lines, size_t& pos,
                            std::vector<DxfEntity>& entities) {
    DxfEntity entity;
    entity.type = DxfEntityType::Circle;
    double cx = 0, cy = 0, r = 0;

    while (pos + 1 < lines.size() && lines[pos] != "0") {
        int code = std::stoi(lines[pos]);
        const std::string& val = lines[pos + 1];
        switch (code) {
            case 8:  entity.layer = val; break;
            case 10: cx = std::stod(val); break;
            case 20: cy = std::stod(val); break;
            case 40: r = std::stod(val); break;
        }
        pos += 2;
    }

    entity.center = {cx, cy};
    entity.radius = r;
    entity.startAngle = 0.0;
    entity.endAngle = 360.0;

    // Discretize circle
    int numPts = 36;
    if (arcSagittaMm_ > 0.0 && r > arcSagittaMm_) {
        const double dTheta = 2.0 * std::acos(std::clamp(1.0 - arcSagittaMm_ / r, -1.0, 1.0));
        numPts = std::clamp(static_cast<int>(std::ceil(2.0 * M_PI / std::max(1e-4, dTheta))), 36, 16384);
    }
    entity.points.reserve(numPts);
    for (int i = 0; i < numPts; i++) {
        double angle = 2.0 * M_PI * i / numPts;
        entity.points.push_back({cx + r * std::cos(angle), cy + r * std::sin(angle)});
    }

    entities.push_back(entity);
}

void DxfReader::parseLWPolyline(const std::vector<std::string>& lines, size_t& pos,
                                std::vector<DxfEntity>& entities) {
    DxfEntity entity;
    entity.type = DxfEntityType::LWPolyline;
    double cx = 0, cy = 0, curBulge = 0.0;
    bool hasX = false;
    bool closed = false;

    while (pos + 1 < lines.size() && lines[pos] != "0") {
        int code = std::stoi(lines[pos]);
        const std::string& val = lines[pos + 1];
        switch (code) {
            case 8: entity.layer = val; break;
            case 70: closed = (std::stoi(val) & 1) != 0; break;
            // Any nonzero encoded bulge requires a curve producer, never a line.
            case 42: {
                const double b = std::stod(val);
                entity.hasBulge |= (std::abs(b) > 1e-12);
                curBulge = b;
                break;
            }
            case 10:
                if (hasX) {
                    entity.rawVertices.push_back({cx, cy});
                    entity.vertexBulges.push_back(curBulge);
                }
                cx = std::stod(val);
                cy = 0.0;
                curBulge = 0.0;
                hasX = true;
                break;
            case 20:
                cy = std::stod(val);
                break;
        }
        pos += 2;
    }
    if (hasX) {
        entity.rawVertices.push_back({cx, cy});
        entity.vertexBulges.push_back(curBulge);
    }
    entity.isClosedPolyline = closed;

    if (!entity.hasBulge || arcSagittaMm_ <= 0.0 || entity.rawVertices.size() < 2) {
        entity.points = entity.rawVertices;
        if (closed && !entity.points.empty()) entity.points.push_back(entity.points.front());
    } else {
        const std::size_t n = entity.rawVertices.size();
        const std::size_t segCount = closed ? n : (n - 1);
        entity.points.push_back(entity.rawVertices.front());
        for (std::size_t i = 0; i < segCount; ++i) {
            const Vec2 p0 = entity.rawVertices[i];
            const Vec2 p1 = entity.rawVertices[(i + 1) % n];
            const double b = (i < entity.vertexBulges.size()) ? entity.vertexBulges[i] : 0.0;
            const double dx = p1.x - p0.x;
            const double dy = p1.y - p0.y;
            const double chord = std::hypot(dx, dy);
            if (chord <= 1e-9) continue;
            if (std::abs(b) <= 1e-12) {
                entity.points.push_back(p1);
            } else {
                const double theta = 4.0 * std::atan(b);
                const double r = chord * (1.0 + b * b) / (4.0 * std::abs(b));
                const double cotHalf = (1.0 - b * b) / (2.0 * b);
                const double nx = -dy / chord;
                const double ny = dx / chord;
                const Vec2 center{0.5 * (p0.x + p1.x) + cotHalf * 0.5 * chord * nx,
                                  0.5 * (p0.y + p1.y) + cotHalf * 0.5 * chord * ny};
                const double dTheta = (r > arcSagittaMm_)
                    ? 2.0 * std::acos(std::clamp(1.0 - arcSagittaMm_ / r, -1.0, 1.0))
                    : (M_PI / 18.0);
                const int steps = std::clamp(static_cast<int>(std::ceil(std::abs(theta) / std::max(1e-4, dTheta))), 4, 4096);
                const Vec2 v0 = p0 - center;
                for (int s = 1; s < steps; ++s) {
                    const double ang = theta * (static_cast<double>(s) / static_cast<double>(steps));
                    entity.points.push_back({center.x + v0.x * std::cos(ang) - v0.y * std::sin(ang),
                                             center.y + v0.x * std::sin(ang) + v0.y * std::cos(ang)});
                }
                entity.points.push_back(p1);
            }
        }
    }

    entities.push_back(entity);
}

} // namespace ltc
