#include "OrderingStage.h"
#include <algorithm>
#include <map>
#include <set>
#include <cmath>
#include <cfloat>

namespace ltc {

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
        for (const auto& op : output.orderedPaths.paths) {
            if (op.featureId == p.featureId) { found = true; break; }
        }
        if (!found) output.orderedPaths.paths.push_back(p);
    }

    insertRapids(output.orderedPaths);

    output.success = true;
    return output;
}

int OrderingStage::assignPriority(const CutFeature& feature,
                                   const FeatureList& all) const {
    // Lower = cut first
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark)
        return 0;

    if (feature.isInner())
        return 1;

    // Check if this feature HAS children
    for (const auto& f : all.features) {
        if (f.parentId == feature.id) return 10;
    }

    if (feature.isEndCut())
        return 100;

    return 5;
}

std::vector<int> OrderingStage::computeOrder(const FeatureList& features,
                                              const ProcessParams& params) {
    std::map<int, std::vector<int>> priorityGroups;
    for (const auto& f : features.features) {
        int prio = assignPriority(f, features);
        priorityGroups[prio].push_back(f.id);
    }

    std::vector<int> result;
    for (auto& [prio, ids] : priorityGroups) {
        if (params.optimizeTravel && ids.size() > 1) {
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
