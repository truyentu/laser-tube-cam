#include "DxfReader.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>
#include <cmath>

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
                // Skip unknown entity
                while (pos + 1 < lines.size() && lines[pos] != "0") pos += 2;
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
    double cx = 0, cy = 0;
    bool hasX = false;

    while (pos + 1 < lines.size() && lines[pos] != "0") {
        int code = std::stoi(lines[pos]);
        const std::string& val = lines[pos + 1];
        switch (code) {
            case 8: entity.layer = val; break;
            case 10:
                if (hasX) {
                    entity.points.push_back({cx, cy});
                }
                cx = std::stod(val);
                hasX = true;
                break;
            case 20:
                cy = std::stod(val);
                break;
        }
        pos += 2;
    }
    if (hasX) {
        entity.points.push_back({cx, cy});
    }

    entities.push_back(entity);
}

} // namespace ltc
