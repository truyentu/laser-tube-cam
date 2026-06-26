#include "OrderingStage.h"
#include <algorithm>
#include <map>
#include <set>
#include <cmath>
#include <cfloat>
#include <numeric>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

// --- Distance & Cost (public) ---

double OrderingStage::travelDistance(double axialA, double angularA,
                                     double axialB, double angularB,
                                     double perimeter) const {
    double dx = axialA - axialB;

    // Angular wrap-around: convert degrees to mm on circumference
    double mmA = angularA / 360.0 * perimeter;
    double mmB = angularB / 360.0 * perimeter;
    double dRaw = std::abs(mmA - mmB);
    double dy = std::min(dRaw, perimeter - dRaw);

    return std::sqrt(dx * dx + dy * dy);
}

double OrderingStage::thermalPenalty(double axialA, double angularA,
                                     double axialB, double angularB,
                                     double minDist, double perimeter) const {
    if (minDist <= 0.0) return 0.0;
    double dist = travelDistance(axialA, angularA, axialB, angularB, perimeter);
    if (dist >= minDist) return 0.0;
    return (minDist - dist) / minDist;
}

double OrderingStage::edgeCost(double axialA, double angularA,
                                double axialB, double angularB,
                                const OrderingParams& params,
                                double perimeter) const {
    double travel = travelDistance(axialA, angularA, axialB, angularB, perimeter);
    double thermal = 0.0;
    if (params.thermalAware) {
        thermal = thermalPenalty(axialA, angularA, axialB, angularB,
                                params.thermalMinDist, perimeter);
    }
    return params.travelWeight * travel + params.thermalWeight * thermal;
}

// --- Priority ---

CutPriority OrderingStage::assignPriority(const CutFeature& feature,
                                           const FeatureList& all,
                                           const MachineConfig& machine,
                                           const OrderingParams& params) const {
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark)
        return CutPriority::EngraveMark;

    if (feature.isEndCut())
        return CutPriority::EndCut;

    if (params.clampZoneDefer && feature.axialPosition < machine.chuckGripLength)
        return CutPriority::ClampZone;

    if (feature.isInner())
        return CutPriority::InnerFeature;

    // Size-based classification
    double featureSize = feature.bbox2D.width();
    if (feature.type == FeatureType::CircularHole && featureSize < params.smallHoleThreshold)
        return CutPriority::SmallHole;

    if (feature.type == FeatureType::OvalHole || feature.type == FeatureType::RectSlot)
        return CutPriority::MediumFeature;

    if (feature.type == FeatureType::FreeformCutout ||
        feature.type == FeatureType::CopeCut ||
        feature.type == FeatureType::MiterCut)
        return CutPriority::LargeFeature;

    return CutPriority::MediumFeature;
}

int OrderingStage::assignPriorityLegacy(const CutFeature& feature,
                                         const FeatureList& all) const {
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark)
        return 0;
    if (feature.isInner())
        return 1;
    for (const auto& f : all.features) {
        if (f.parentId == feature.id) return 10;
    }
    if (feature.isEndCut())
        return 100;
    return 5;
}

// --- Axial Grouping ---

std::vector<OrderingStage::AxialBin> OrderingStage::buildAxialBins(
    const FeatureList& features,
    double threshold,
    const MachineConfig& machine) {

    // Collect non-end-cut features with their axial positions
    struct FeaturePos {
        int id;
        double axialPos;
    };
    std::vector<FeaturePos> items;
    for (const auto& f : features.features) {
        if (!f.enabled) continue;  // skip disabled features
        if (!f.isEndCut()) {
            items.push_back({f.id, f.axialPosition});
        }
    }

    if (items.empty()) return {};

    // Sort by axial position
    std::sort(items.begin(), items.end(),
              [](const FeaturePos& a, const FeaturePos& b) {
                  return a.axialPos < b.axialPos;
              });

    // Greedy binning
    std::vector<AxialBin> bins;
    AxialBin current;
    current.startX = items[0].axialPos;
    current.endX = items[0].axialPos;
    current.featureIds.push_back(items[0].id);

    for (size_t i = 1; i < items.size(); i++) {
        if (items[i].axialPos - current.endX <= threshold) {
            current.endX = items[i].axialPos;
            current.featureIds.push_back(items[i].id);
        } else {
            bins.push_back(current);
            current = AxialBin{};
            current.startX = items[i].axialPos;
            current.endX = items[i].axialPos;
            current.featureIds.push_back(items[i].id);
        }
    }
    bins.push_back(current);

    // Order bins: far from chuck first (descending X)
    std::reverse(bins.begin(), bins.end());

    return bins;
}

// --- NN with Thermal ---

std::vector<int> OrderingStage::nnWithThermal(const std::vector<int>& ids,
                                               const FeatureList& features,
                                               const OrderingParams& params,
                                               double perimeter) {
    if (ids.size() <= 1) return ids;

    std::vector<int> result;
    std::set<int> remaining(ids.begin(), ids.end());
    double curX = 0.0, curA = 0.0;

    while (!remaining.empty()) {
        int bestId = -1;
        double bestCost = DBL_MAX;

        for (int id : remaining) {
            const CutFeature* f = features.findById(id);
            if (!f) continue;
            double cost = edgeCost(curX, curA,
                                   f->axialPosition, f->angularPosition,
                                   params, perimeter);
            if (cost < bestCost) {
                bestCost = cost;
                bestId = id;
            }
        }

        if (bestId < 0) break;
        result.push_back(bestId);
        const CutFeature* f = features.findById(bestId);
        if (f) {
            curX = f->axialPosition;
            curA = f->angularPosition;
        }
        remaining.erase(bestId);
    }

    return result;
}

// --- 2-opt ---

std::vector<int> OrderingStage::twoOptImprove(const std::vector<int>& order,
                                               const FeatureList& features,
                                               const OrderingParams& params,
                                               double perimeter) {
    if (order.size() < 4) return order;

    std::vector<int> result = order;
    int n = static_cast<int>(result.size());
    const double epsilon = 1e-6;
    int maxIterations = 100;

    // Helper: get position of feature by index in result
    auto getPos = [&](int idx) -> std::pair<double, double> {
        const CutFeature* f = features.findById(result[idx]);
        if (!f) return {0, 0};
        return {f->axialPosition, f->angularPosition};
    };

    for (int iter = 0; iter < maxIterations; iter++) {
        bool improved = false;
        for (int i = 0; i < n - 2; i++) {
            for (int j = i + 2; j < n - 1; j++) {
                auto [ax_i, an_i] = getPos(i);
                auto [ax_i1, an_i1] = getPos(i + 1);
                auto [ax_j, an_j] = getPos(j);
                auto [ax_j1, an_j1] = getPos(j + 1);

                double oldCost = edgeCost(ax_i, an_i, ax_i1, an_i1, params, perimeter)
                               + edgeCost(ax_j, an_j, ax_j1, an_j1, params, perimeter);
                double newCost = edgeCost(ax_i, an_i, ax_j, an_j, params, perimeter)
                               + edgeCost(ax_i1, an_i1, ax_j1, an_j1, params, perimeter);

                if (newCost < oldCost - epsilon) {
                    std::reverse(result.begin() + i + 1, result.begin() + j + 1);
                    improved = true;
                }
            }
        }
        if (!improved) break;
    }

    return result;
}

// --- Constraint Validation ---

bool OrderingStage::validateAndRepair(std::vector<int>& order,
                                       const FeatureList& features,
                                       std::vector<std::string>& warnings) {
    bool repaired = false;

    // Check 1: Inner before outer (child before parent)
    for (size_t i = 0; i < order.size(); i++) {
        const CutFeature* f = features.findById(order[i]);
        if (!f || f->parentId < 0) continue;

        // Find parent position
        int parentPos = -1;
        for (size_t j = 0; j < order.size(); j++) {
            if (order[j] == f->parentId) { parentPos = static_cast<int>(j); break; }
        }

        if (parentPos >= 0 && parentPos < static_cast<int>(i)) {
            // Parent appears before child — swap
            int childId = order[i];
            order.erase(order.begin() + i);
            order.insert(order.begin() + parentPos, childId);
            warnings.push_back("Repaired: child feature " + std::to_string(childId)
                             + " moved before parent " + std::to_string(f->parentId));
            repaired = true;
            i = 0; // restart scan
        }
    }

    // Check 2: End cuts must be at end
    std::vector<int> endCuts;
    std::vector<int> nonEndCuts;
    for (int id : order) {
        const CutFeature* f = features.findById(id);
        if (f && f->isEndCut()) endCuts.push_back(id);
        else nonEndCuts.push_back(id);
    }

    if (!endCuts.empty()) {
        // Check if end cuts are already at end
        bool endCutsAtEnd = true;
        size_t endStart = order.size() - endCuts.size();
        for (size_t i = 0; i < endCuts.size(); i++) {
            if (order[endStart + i] != endCuts[i]) {
                endCutsAtEnd = false;
                break;
            }
        }
        if (!endCutsAtEnd) {
            order.clear();
            order.insert(order.end(), nonEndCuts.begin(), nonEndCuts.end());
            order.insert(order.end(), endCuts.begin(), endCuts.end());
            warnings.push_back("Repaired: moved end cuts to end of sequence");
            repaired = true;
        }
    }

    return repaired;
}

// --- Main Execute (new) ---

OrderingOutput OrderingStage::execute(const ToolpathSet& compensatedPaths,
                                       FeatureList& features,
                                       const ProcessParams& params,
                                       const MachineConfig& machine,
                                       double tubePerimeter) {
    OrderingOutput output;

    if (compensatedPaths.paths.empty()) {
        output.success = false;
        output.errorMessage = "No paths to order";
        return output;
    }

    const auto& op = params.ordering;

    // Step 1: Build axial bins
    auto bins = buildAxialBins(features, op.axialGroupThreshold, machine);

    // Step 2: For each bin, classify by priority and order within groups
    std::vector<int> finalOrder;

    for (auto& bin : bins) {
        // Classify features in this bin
        std::map<CutPriority, std::vector<int>> priorityGroups;
        for (int id : bin.featureIds) {
            const CutFeature* f = features.findById(id);
            if (!f) continue;
            CutPriority prio = assignPriority(*f, features, machine, op);
            priorityGroups[prio].push_back(id);
        }

        // Order within each priority group
        for (auto& [prio, ids] : priorityGroups) {
            if (ids.size() <= 1) {
                finalOrder.insert(finalOrder.end(), ids.begin(), ids.end());
            } else if (op.optimizeTravel) {
                auto ordered = nnWithThermal(ids, features, op, tubePerimeter);
                ordered = twoOptImprove(ordered, features, op, tubePerimeter);
                finalOrder.insert(finalOrder.end(), ordered.begin(), ordered.end());
            } else {
                finalOrder.insert(finalOrder.end(), ids.begin(), ids.end());
            }
        }
    }

    // Step 3: Append end cuts (always last)
    for (const auto& f : features.features) {
        if (!f.enabled) continue;
        if (f.isEndCut()) {
            finalOrder.push_back(f.id);
        }
    }

    // Step 4: Validate and repair
    validateAndRepair(finalOrder, features, output.warnings);

    // Step 5: Map order to toolpath set
    std::map<int, const Toolpath*> pathByFeature;
    for (const auto& p : compensatedPaths.paths) {
        pathByFeature[p.featureId] = &p;
    }

    for (int featureId : finalOrder) {
        auto it = pathByFeature.find(featureId);
        if (it != pathByFeature.end()) {
            output.orderedPaths.paths.push_back(*(it->second));
        }
    }

    // Safety: add any paths not in order
    for (const auto& p : compensatedPaths.paths) {
        bool found = false;
        for (const auto& op2 : output.orderedPaths.paths) {
            if (op2.featureId == p.featureId) { found = true; break; }
        }
        if (!found) output.orderedPaths.paths.push_back(p);
    }

    // Step 6: Insert rapids
    insertRapids(output.orderedPaths);

    // Step 7: Set prevFeatureEndUV for thermal-aware start point selection
    for (size_t i = 0; i < output.orderedPaths.paths.size(); i++) {
        CutFeature* feat = features.findById(output.orderedPaths.paths[i].featureId);
        if (!feat) continue;

        if (i == 0) {
            feat->hasPrevFeatureEnd = false;
        } else {
            const auto& prevPath = output.orderedPaths.paths[i - 1];
            if (!prevPath.points.empty()) {
                // Find last non-rapid point for meaningful position
                const auto& lastPt = prevPath.points.back();
                feat->prevFeatureEndUV = {lastPt.x, lastPt.a / 360.0 * tubePerimeter};
                feat->hasPrevFeatureEnd = true;
            } else {
                feat->hasPrevFeatureEnd = false;
            }
        }
    }

    output.success = true;
    return output;
}

// --- Legacy Execute (backward-compatible) ---

OrderingOutput OrderingStage::execute(const ToolpathSet& compensatedPaths,
                                       const FeatureList& features,
                                       const ProcessParams& params) {
    OrderingOutput output;

    if (compensatedPaths.paths.empty()) {
        output.success = false;
        output.errorMessage = "No paths to order";
        return output;
    }

    auto order = computeOrder(features, params);

    std::map<int, const Toolpath*> pathByFeature;
    for (const auto& p : compensatedPaths.paths) {
        pathByFeature[p.featureId] = &p;
    }

    for (int featureId : order) {
        auto it = pathByFeature.find(featureId);
        if (it != pathByFeature.end()) {
            output.orderedPaths.paths.push_back(*(it->second));
        }
    }

    // Add any paths not in order (safety)
    for (const auto& p : compensatedPaths.paths) {
        bool found = false;
        for (const auto& op2 : output.orderedPaths.paths) {
            if (op2.featureId == p.featureId) { found = true; break; }
        }
        if (!found) output.orderedPaths.paths.push_back(p);
    }

    insertRapids(output.orderedPaths);

    output.success = true;
    return output;
}

std::vector<int> OrderingStage::computeOrder(const FeatureList& features,
                                              const ProcessParams& params) {
    std::map<int, std::vector<int>> priorityGroups;
    for (const auto& f : features.features) {
        if (!f.enabled) continue;
        int prio = assignPriorityLegacy(f, features);
        priorityGroups[prio].push_back(f.id);
    }

    std::vector<int> result;
    for (auto& [prio, ids] : priorityGroups) {
        if (params.ordering.optimizeTravel && ids.size() > 1) {
            auto ordered = nearestNeighbor(ids, features);
            result.insert(result.end(), ordered.begin(), ordered.end());
        } else {
            result.insert(result.end(), ids.begin(), ids.end());
        }
    }

    return result;
}

std::vector<int> OrderingStage::nearestNeighbor(const std::vector<int>& ids,
                                                 const FeatureList& features) {
    std::vector<int> result;
    std::set<int> remaining(ids.begin(), ids.end());
    Vec2 current{0, 0};

    while (!remaining.empty()) {
        int nearest = -1;
        double minDist = DBL_MAX;

        for (int id : remaining) {
            const CutFeature* f = features.findById(id);
            if (!f) continue;
            double dx = f->axialPosition - current.x;
            double dy = f->angularPosition - current.y;
            double d = std::sqrt(dx*dx + dy*dy);
            if (d < minDist) {
                minDist = d;
                nearest = id;
            }
        }

        if (nearest < 0) break;
        result.push_back(nearest);
        const CutFeature* f = features.findById(nearest);
        if (f) current = {f->axialPosition, f->angularPosition};
        remaining.erase(nearest);
    }

    return result;
}

void OrderingStage::insertRapids(ToolpathSet& set) {
    for (auto& path : set.paths) {
        if (path.points.empty()) continue;

        CLPoint rapid;
        rapid.x = path.points[0].x;
        rapid.a = path.points[0].a;
        rapid.feedrate = 0;
        rapid.power = 0;
        rapid.pointType = CLPoint::Rapid;
        path.points.insert(path.points.begin(), rapid);
    }
}

} // namespace ltc
