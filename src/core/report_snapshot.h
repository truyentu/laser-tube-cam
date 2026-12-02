#pragma once
#include "project_layers.h"
#include "system_config.h"
#include <map>
#include <utility>

namespace ltc {
enum class ReportStatus { Ready, Empty, Stale, Invalid, Busy };

struct ReportSource {
  std::string id, name, sectionKey, sectionLabel;
  double lengthMm = 0;
  int demand = 0;
  std::int64_t contourCount = -1;
  double cuttingLengthMm = -1.0;
  double unitPrice = 0.0;
};

struct ReportPart {
  ReportSource source;
  std::int64_t placed = 0, unplaced = 0, overplaced = 0;
  double unitPrice = 0.0;
  double totalPrice = 0.0;
};

struct ReportRow {
  std::string id, name, sectionKey, sectionLabel;
  int repeats = 0;
  std::int64_t partCount = 0;
  double stockLengthMm = 0, gapMm = 0, tailMm = 0;
  double spanMm = 0, capacityMm = 0, remnantMm = 0, utilization = 0;
  std::vector<std::pair<std::size_t, std::int64_t>> sourceCounts;
  std::int64_t contourCount = -1;
  double cuttingLengthMm = -1.0;
  double cutDistanceMm = -1.0;
  double singleTubePrice = 0.0;
  double totalPrice = 0.0;
};

struct ReportRowLiveMetrics {
  std::int64_t contourCount = 0;
  double cuttingLengthMm = 0.0;
};

struct ReportBuildOptions {
  bool enableLiveMetrics = false;
  std::string priceUnit = "CNY";
  std::map<std::string, std::string> cloneToOriginPartId{};
  std::map<std::string, ReportRowLiveMetrics> rowMetrics{};
};

// Detached quantities & optional live pricing/cutting metrics.
// Non-Ready states carry no numerical rows or totals for display.
struct ReportSnapshot {
  ReportStatus status = ReportStatus::Invalid;
  std::string reason;
  std::vector<ReportPart> parts;
  std::vector<ReportRow> rows;
  std::int64_t stockCount = 0, partCount = 0;
  double stockLengthMm = 0, spanMm = 0, remnantMm = 0, utilization = 0;
  bool hasLiveMetrics = false;
  std::string priceUnit = "CNY";
  std::string priceSymbol = "\xe5\x85\x83";
  std::int64_t totalContourCount = 0;
  double totalCuttingLengthMm = 0.0;
  double grandTotalPrice = 0.0;
};

ReportSnapshot buildReportSnapshot(const std::vector<ReportSource> &,
                                   const LayerProject &);

ReportSnapshot buildReportSnapshot(const std::vector<ReportSource> &,
                                   const LayerProject &,
                                   const ReportBuildOptions &);
} // namespace ltc
