#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace ltc {

enum class CircleExpressionMode {
    Diameter,
    Radius
};

enum class SystemUnitMode {
    Metric,
    Imperial
};

struct AlgorithmAccuracyConfig {
    int nonLineSegmentPoints = 100;
    double curvePointAngleDeg = 2.0;
    double identicalCoEdgeAccuracyMm = 0.1;
    double islandCoEdgeAccuracyMm = 0.1;
    double minCoEdgeAccuracyMm = 1.0;

    bool operator==(const AlgorithmAccuracyConfig &) const = default;
};

struct CuttingHeadTier {
    double bottomDiaMm = 10.0;
    double topDiaMm = 10.0;
    double heightMm = 10.0;

    bool operator==(const CuttingHeadTier &) const = default;
};

struct CuttingHeadPreset {
    std::string id;
    std::string name;
    bool builtIn = false;
    // Ordered top-to-bottom matching EmpowerTubekit "Cutting head para" table:
    // tiers.front() is the upper body; tiers.back() is the bottom nozzle tip.
    std::vector<CuttingHeadTier> tiers;
    std::string associated3DFile;

    bool operator==(const CuttingHeadPreset &) const = default;
};

struct SystemConfig {
    bool partThicknessDifferentiation = true;
    CircleExpressionMode circleExpression = CircleExpressionMode::Diameter;
    SystemUnitMode systemUnit = SystemUnitMode::Metric;
    AlgorithmAccuracyConfig accuracy{};
    bool simulateHeadInterference = true;
    std::string activeCuttingHeadName = "BC.BM03E.1002";
    std::vector<CuttingHeadPreset> customHeadPresets{};
    std::map<std::string, std::string> builtinAssociated3DFiles{};

    bool operator==(const SystemConfig &) const = default;
};

struct ReportQuotationConfig {
    std::string priceUnit = "CNY";
    std::vector<std::string> customCurrencies{};
    std::map<std::string, double> partUnitPrices{};

    bool operator==(const ReportQuotationConfig &) const = default;
};

struct ReportUserTemplate {
    std::string id;
    std::string name;
    std::string titleText = "Nest report";
    std::string remarkText = "Nest report";
    bool showPartInfo = true;
    bool showTubeInfo = true;
    bool showNestSummary = true;
    bool showNestList = true;
    bool showSectionNumber = false;
    bool showSectionThumbnail = true;
    bool showSectionName = true;
    bool showPartType = true;
    bool showTotalPartCount = true;
    bool colNumber = true;
    bool colPartName = true;
    bool colCount = true;
    bool colPartLength = true;
    bool colContourCount = false;
    bool colCuttingLength = false;
    bool colPrice = false;
    bool colThumbnail = false;

    bool operator==(const ReportUserTemplate &) const = default;
};

constexpr double kMmPerInch = 25.4;

const std::vector<CuttingHeadPreset> &builtinCuttingHeadPresets();
std::vector<CuttingHeadPreset> effectiveCuttingHeadCatalog(const SystemConfig &cfg);
std::optional<CuttingHeadPreset> findCuttingHeadPresetByName(const SystemConfig &cfg, const std::string &name);
CuttingHeadPreset resolveActiveCuttingHeadPreset(const SystemConfig &cfg);
bool isBuiltinCuttingHeadName(const std::string &name);
bool validateCuttingHeadPreset(const CuttingHeadPreset &preset, std::string *error = nullptr);
double cuttingHeadTotalHeightMm(const CuttingHeadPreset &preset);
double cuttingHeadMaxDiameterMm(const CuttingHeadPreset &preset);
double cuttingHeadRadiusAtHeightMm(const CuttingHeadPreset &preset, double uMmAboveTip);

double mmToSystemUnit(double valMm, SystemUnitMode unit);
double systemUnitToMm(double valInUnit, SystemUnitMode unit);
const char *systemUnitSuffix(SystemUnitMode unit);

std::vector<std::string> availablePriceUnits(const ReportQuotationConfig &cfg);
std::string currencySymbolForUnit(const std::string &priceUnit);

ReportUserTemplate builtinSimpleReportTemplate();
ReportUserTemplate builtinDetailedReportTemplate();

} // namespace ltc
