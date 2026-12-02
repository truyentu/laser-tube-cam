#include "report_snapshot.h"
#include "result_workflow.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>

namespace ltc {
namespace {
ReportSnapshot unavailable(ReportStatus status, const std::string &reason) {
  ReportSnapshot result;
  result.status = status;
  result.reason = reason;
  return result;
}
bool addCount(std::int64_t &total, std::int64_t count) {
  if (count < 0 || total > std::numeric_limits<std::int64_t>::max() - count) return false;
  total += count;
  return true;
}
bool product(std::int64_t a, std::int64_t b, std::int64_t &value) {
  if (a < 0 || b < 0 || (b && a > std::numeric_limits<std::int64_t>::max() / b)) return false;
  value = a * b;
  return true;
}
} // namespace

ReportSnapshot buildReportSnapshot(const std::vector<ReportSource> &sources,
                                   const LayerProject &project) {
  return buildReportSnapshot(sources, project, ReportBuildOptions{});
}

ReportSnapshot buildReportSnapshot(const std::vector<ReportSource> &sources,
                                   const LayerProject &project,
                                   const ReportBuildOptions &options) {
  if (project.results.empty())
    return unavailable(ReportStatus::Empty,
                       "No nesting results. Complete Nest before opening a report.");
  if (std::any_of(project.results.begin(), project.results.end(),
                  [](const auto &r) { return !r.stale.empty(); }))
    return unavailable(ReportStatus::Stale,
                       "Nesting results are stale. Rebuild affected results before viewing report totals.");
  const auto invalid = [](const std::string &reason) { return unavailable(ReportStatus::Invalid, reason); };

  std::map<std::string, const LayerPart *> sourceParts;
  std::size_t nonCloneProjectParts = 0;
  for (const auto &part : project.parts) {
    if (part.id.empty() || !sourceParts.emplace(part.id, &part).second)
      return invalid("Source identity is invalid.");
    if (!options.cloneToOriginPartId.contains(part.id)) {
      ++nonCloneProjectParts;
    }
  }
  if (sources.size() != nonCloneProjectParts)
    return invalid("Report source registry does not match Library.");

  ReportSnapshot out;
  out.status = ReportStatus::Ready;
  out.reason = "All nesting results - read-only";
  out.hasLiveMetrics = options.enableLiveMetrics;
  out.priceUnit = options.priceUnit.empty() ? "CNY" : options.priceUnit;
  out.priceSymbol = currencySymbolForUnit(out.priceUnit);

  std::map<std::string, std::size_t> indices;
  for (const auto &source : sources) {
    const auto part = sourceParts.find(source.id);
    if (source.id.empty() || !indices.emplace(source.id, out.parts.size()).second ||
        !std::isfinite(source.lengthMm) || source.lengthMm <= 0 || source.demand < 0 ||
        !std::isfinite(source.unitPrice) || source.unitPrice < 0.0 ||
        source.sectionKey.empty() || part == sourceParts.end() ||
        partStockSection(*part->second) != source.sectionKey)
      return invalid("Source identity, length, section or demand is invalid.");
    ReportPart rp;
    rp.source = source;
    rp.placed = 0;
    rp.unplaced = source.demand;
    rp.overplaced = 0;
    rp.unitPrice = source.unitPrice;
    rp.totalPrice = 0.0;
    out.parts.push_back(std::move(rp));
  }

  auto resolveSourceIndex = [&](const std::string &partId) -> std::optional<std::size_t> {
    const auto direct = indices.find(partId);
    if (direct != indices.end()) return direct->second;
    const auto cloneIt = options.cloneToOriginPartId.find(partId);
    if (cloneIt != options.cloneToOriginPartId.end()) {
      const auto orig = indices.find(cloneIt->second);
      if (orig != indices.end()) return orig->second;
    }
    return std::nullopt;
  };

  std::set<std::string> resultIds;
  for (const auto &result : project.results) {
    if (result.id.empty() || !resultIds.insert(result.id).second || !result.stock ||
        !validResultStock(*result.stock) || result.placementItems.empty() ||
        result.placementItems.size() != result.partIds.size() ||
        result.placements <= 0 || static_cast<std::size_t>(result.placements) != result.placementItems.size())
      return invalid("Stock identity, placements, repeats or accounting is invalid.");

    const auto &stock = *result.stock;
    ReportRow row;
    row.id = result.id;
    row.name = stock.name.empty() ? result.id : stock.name;
    row.repeats = stock.repeats;
    row.stockLengthMm = stock.lengthMm;
    row.gapMm = stock.gapMm;
    row.tailMm = stock.reservedTailMm;
    row.capacityMm = stock.lengthMm - stock.reservedTailMm;
    row.partCount = result.placements;
    if (options.enableLiveMetrics) {
      row.cutDistanceMm = stock.reservedTailMm;
      const auto mIt = options.rowMetrics.find(result.id);
      if (mIt != options.rowMetrics.end()) {
        row.contourCount = mIt->second.contourCount;
        row.cuttingLengthMm = mIt->second.cuttingLengthMm;
      } else {
        row.contourCount = 0;
        row.cuttingLengthMm = 0.0;
      }
    }

    std::set<std::string> placementIds;
    double maxEndOffset = 0.0;
    double prevOffset = -1.0;
    for (std::size_t i = 0; i < result.placementItems.size(); ++i) {
      const auto &placement = result.placementItems[i];
      const auto resolvedIdx = resolveSourceIndex(placement.partId);
      const auto rawPartIt = sourceParts.find(placement.partId);
      if (!resolvedIdx || rawPartIt == sourceParts.end() ||
          placement.partId != result.partIds[i] || placement.id.empty() ||
          !placementIds.insert(placement.id).second)
        return invalid("A placement has invalid or missing source ownership.");

      const auto &source = sources[*resolvedIdx];
      const bool isClone = options.cloneToOriginPartId.contains(placement.partId);
      if (!std::isfinite(placement.lengthMm) || !std::isfinite(placement.offsetMm) ||
          !std::isfinite(placement.rotationDeg) || placement.lengthMm <= 0.0 ||
          (!isClone && std::abs(placement.lengthMm - source.lengthMm) > .001))
        return invalid("Placement length or offset disagrees with its source and stock.");

      if (i == 0) {
        if (placement.offsetMm < -0.001)
          return invalid("Placement length or offset disagrees with its source and stock.");
      } else {
        if (placement.offsetMm <= prevOffset + 1e-6)
          return invalid("Placement length or offset disagrees with its source and stock.");
      }
      prevOffset = placement.offsetMm;
      maxEndOffset = std::max(maxEndOffset, placement.offsetMm + placement.lengthMm);

      if (row.sectionKey.empty()) {
        row.sectionKey = source.sectionKey;
        row.sectionLabel = source.sectionLabel;
      }
      if (row.sectionKey != source.sectionKey ||
          partStockSection(*rawPartIt->second) != row.sectionKey)
        return invalid("A stock contains incompatible sections.");

      auto count = std::find_if(row.sourceCounts.begin(), row.sourceCounts.end(),
                                [&](const auto &item) { return item.first == *resolvedIdx; });
      if (count == row.sourceCounts.end())
        row.sourceCounts.emplace_back(*resolvedIdx, 1);
      else if (!addCount(count->second, 1))
        return invalid("Report counts exceed numeric capacity.");
    }

    if (!result.sectionPartId.empty()) {
      const auto anchorIdx = resolveSourceIndex(result.sectionPartId);
      if (!anchorIdx || sources[*anchorIdx].sectionKey != row.sectionKey)
        return invalid("Result stock section ownership is unavailable.");
    }

    if (!std::isfinite(maxEndOffset) || maxEndOffset > row.capacityMm + .001 ||
        std::abs(maxEndOffset - stock.usedSpanMm) > .001)
      return invalid("Placements exceed usable stock or disagree with producer span.");

    row.spanMm = maxEndOffset;
    row.remnantMm = stock.lengthMm - maxEndOffset;
    row.utilization = (maxEndOffset / stock.lengthMm) * 100.;

    double singleBarPrice = 0.0;
    for (const auto &[index, count] : row.sourceCounts) {
      std::int64_t placed = 0;
      if (!product(count, row.repeats, placed) || !addCount(out.parts[index].placed, placed))
        return invalid("Report counts exceed numeric capacity.");
      singleBarPrice += static_cast<double>(count) * out.parts[index].unitPrice;
    }
    row.singleTubePrice = singleBarPrice;
    row.totalPrice = singleBarPrice * static_cast<double>(row.repeats);
    if (!std::isfinite(row.singleTubePrice) || !std::isfinite(row.totalPrice))
      return invalid("Report totals exceed numeric capacity.");

    std::int64_t placed = 0;
    if (!product(row.partCount, row.repeats, placed) || !addCount(out.partCount, placed) ||
        !addCount(out.stockCount, row.repeats))
      return invalid("Report counts exceed numeric capacity.");

    out.stockLengthMm += stock.lengthMm * row.repeats;
    out.spanMm += row.spanMm * row.repeats;
    out.remnantMm += row.remnantMm * row.repeats;
    out.grandTotalPrice += row.totalPrice;
    if (options.enableLiveMetrics) {
      std::int64_t rowContoursTotal = 0;
      if (!product(std::max<std::int64_t>(0, row.contourCount), row.repeats, rowContoursTotal) ||
          !addCount(out.totalContourCount, rowContoursTotal))
        return invalid("Report counts exceed numeric capacity.");
      out.totalCuttingLengthMm += std::max(0.0, row.cuttingLengthMm) * static_cast<double>(row.repeats);
    }
    if (!std::isfinite(out.stockLengthMm) || !std::isfinite(out.spanMm) ||
        !std::isfinite(out.remnantMm) || !std::isfinite(out.grandTotalPrice) ||
        !std::isfinite(out.totalCuttingLengthMm))
      return invalid("Report totals exceed numeric capacity.");

    out.rows.push_back(std::move(row));
  }

  for (auto &part : out.parts) {
    part.unplaced = std::max(std::int64_t{0}, static_cast<std::int64_t>(part.source.demand) - part.placed);
    part.overplaced = std::max(std::int64_t{0}, part.placed - part.source.demand);
    part.totalPrice = static_cast<double>(part.placed) * part.unitPrice;
    if (!std::isfinite(part.totalPrice))
      return invalid("Report totals exceed numeric capacity.");
  }
  out.utilization = (out.spanMm / out.stockLengthMm) * 100.;
  return out;
}
} // namespace ltc
