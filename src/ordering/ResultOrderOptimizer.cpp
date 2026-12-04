#include "ResultOrderOptimizer.h"
#include <core/result_workflow.h>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <set>
#include <tuple>

namespace ltc {
namespace {
struct Entry {
    std::string key;
    int featureId = -1, parentId = -1, tier = 0, face = 0, cutoff = 0, cutoffPriority = 0;
    double x = 0, xMax = 0, clockwise = 0;
    std::string groupKey;
    std::string groupAnchorKey;
    int groupAnchorFeatureId = -1;
    int groupSeq = 0;
};

std::optional<CamFace> explicitSourceFace(const CutFeature &feature) {
    for (const auto &c : feature.sourceCurves.curves) {
        if (c.face.has_value()) return c.face;
    }
    return std::nullopt;
}

Vec3 outward(const CamProfile &p, Vec3 v, int &face, std::optional<CamFace> knownFace = std::nullopt) {
    const double h = p.heightMm / 2, w = p.widthMm / 2;
    Vec3 normal;
    if (knownFace && camIsDisjointOpenProfile(p.kind)) {
        if (*knownFace == CamFace::Web) {
            face = 1;
            return {0, 0, v.z < 0 ? -1. : 1.};
        }
        if (*knownFace == CamFace::Top) {
            face = 0;
            return {0, 1., 0};
        }
        if (*knownFace == CamFace::Bottom) {
            face = 2;
            return {0, -1., 0};
        }
    }
    if (p.kind == CamProfileKind::Circle) normal = {0, v.y, v.z};
    else if (p.kind == CamProfileKind::Ellipse) normal = {0, v.y / (h * h), v.z / (w * w)};
    else if (p.kind == CamProfileKind::HBeam &&
             std::abs(v.y) <= (h - p.wallMm) + 0.25 &&
             std::abs(v.z) <= effectiveWebThicknessMm(p) / 2 + camOpenWebFilletRadiusMm(p) + 1.5) {
        face = 1;
        return {0, 0, v.z < 0 ? -1. : 1.};
    } else if (p.kind == CamProfileKind::TSteel && v.y < h - 0.5 * p.wallMm) {
        face = 1;
        return {0, 0, v.z < 0 ? -1. : 1.};
    } else {
        const double r = p.kind == CamProfileKind::Stadium ? h : p.cornerRadiusMm;
        if (r > 0 && !camIsOpenProfile(p))
            normal = {0, v.y - std::clamp(v.y, -h + r, h - r), v.z - std::clamp(v.z, -w + r, w - r)};
        if (normal.length() <= tol::angleDeg) {
            if (std::abs(std::abs(v.y) - h) <= std::abs(std::abs(v.z) - w)) normal = {0, v.y < 0 ? -1. : 1., 0};
            else normal = {0, 0, v.z < 0 ? -1. : 1.};
        }
    }
    if (normal.length() <= tol::angleDeg) normal = {0, 1, 0};
    return normal / normal.length();
}

int faceRank(CamProfileKind kind, Vec3 n, int originalFace) {
    if (camIsDisjointOpenProfile(kind)) return originalFace == 1 ? 1 : (n.y >= 0 ? 0 : 2);
    if (camIsAngleLike(kind)) return std::abs(n.z) > std::abs(n.y) ? 0 : 1;
    if (camIsChannelLike(kind)) return std::abs(n.z) > std::abs(n.y) ? (n.z < 0 ? 0 : 2) : 1;
    if (kind == CamProfileKind::FlatSteel) return 0;
    return std::abs(n.y) >= std::abs(n.z) ? (n.y >= 0 ? 0 : 2) : (n.z >= 0 ? 1 : 3);
}

// Within every H-beam / T-steel end cutoff (Phase 1 free end AND Phase 3 chuck end):
// strictly cut Web (with R-fillet) FIRST (priority 0) -> Top/Bottom Flanges AFTER (priority 1, 2).
int cutoffWebBeforeFlangePriority(CamProfileKind kind, int originalFace, Vec3 stockNormal,
                                  std::optional<CamFace> knownFace) {
    if (!camIsDisjointOpenProfile(kind)) return 0;
    if (knownFace == CamFace::Web || originalFace == 1) return 0;
    if (knownFace == CamFace::Top) return 1;
    if (knownFace == CamFace::Bottom) return 2;
    return stockNormal.y >= 0.0 ? 1 : 2;
}

bool isDisjointWebContour(const CamProfile &p, const CutFeature &f, Vec3 centerLocal) {
    if (!camIsDisjointOpenProfile(p.kind)) return false;
    if (const auto kf = explicitSourceFace(f)) return *kf == CamFace::Web;
    int face = -1;
    (void)outward(p, centerLocal, face, std::nullopt);
    return face == 1;
}

std::optional<ResultOrderPlan> optimizeInternal(const TubeDocument &doc,
                                                const std::string &id,
                                                std::optional<double> segment,
                                                bool phase1FreeEndFirst,
                                                bool autoBandByFace,
                                                std::string *error) {
    const auto fail = [&](const std::string &message) -> std::optional<ResultOrderPlan> {
        if (error) *error = message;
        return {};
    };
    const auto guard = checkResultAction(doc.layerProject, id, ResultAction::Sort);
    if (!guard.allowed) return fail(guard.reason);
    if (segment && (!std::isfinite(*segment) || *segment <= 0))
        return fail("Segment length must be a positive finite number.");
    const auto &result = *std::find_if(doc.layerProject.results.begin(), doc.layerProject.results.end(),
                                       [&](const auto &r) { return r.id == id; });
    if (result.placementItems.empty()) return fail("Geometric sort requires placement geometry identity");

    ResultOrderPlan plan;
    std::vector<std::size_t> placementOrder(result.placementItems.size());
    for (std::size_t idx = 0; idx < placementOrder.size(); ++idx) placementOrder[idx] = idx;
    std::stable_sort(placementOrder.begin(), placementOrder.end(), [&](std::size_t a, std::size_t b) {
        return result.placementItems[a].offsetMm < result.placementItems[b].offsetMm;
    });
    for (const std::size_t pOrdIdx : placementOrder) {
        const auto &placement = result.placementItems[pOrdIdx];
        const auto source = std::find_if(doc.library.begin(), doc.library.end(),
                                         [&](const auto &s) { return s.id == placement.partId; });
        const auto binding = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                                          [&](const auto &p) { return p.id == placement.partId; });
        if (source == doc.library.end() || binding == doc.layerProject.parts.end())
            return fail("Sort source geometry is unavailable");
        const auto profile = camProfileFor(source->profile, source->seamAngle);
        if (!validPlacementRotation(profile.kind, placement.rotationDeg) ||
            (placement.flipZ && !canFlipPlacementZ(profile.kind)))
            return fail("Placement orientation is not a section symmetry");
        const double a = placement.rotationDeg * std::numbers::pi / 180.0;
        const double c = std::cos(a), s = std::sin(a);
        const double autoBandMm = std::clamp(
            std::max({profile.widthMm, profile.heightMm, profile.diameterMm, 60.0}) * 1.5, 80.0, 250.0);

        std::vector<Entry> entries;
        for (const auto &local : placement.contourIds) {
            const auto contour = std::find_if(binding->contours.begin(), binding->contours.end(),
                                              [&](const auto &v) { return v.localId == local; });
            const auto feature = std::find_if(source->features.features.begin(), source->features.features.end(),
                                              [&](const auto &v) { return std::to_string(v.id) == local; });
            if (contour == binding->contours.end() || feature == source->features.features.end() ||
                feature->boundary3D.points.empty())
                return fail("Sort contour geometry is unavailable");
            Vec3 center;
            double maxStockX = -std::numeric_limits<double>::infinity();
            for (const auto &pt : feature->boundary3D.points) {
                if (!std::isfinite(pt.x) || !std::isfinite(pt.y) || !std::isfinite(pt.z))
                    return fail("Sort contour geometry is nonfinite");
                center = center + pt;
                const double ptStockX = (placement.flipZ ? (placement.lengthMm - pt.x) : pt.x) + placement.offsetMm;
                maxStockX = std::max(maxStockX, ptStockX);
            }
            center = center / static_cast<double>(feature->boundary3D.points.size());
            const auto knownFace = explicitSourceFace(*feature);
            int face = -1;
            auto n = outward(profile, center, face, knownFace);
            if (placement.flipZ) {
                center = {placement.lengthMm - center.x, -center.y, center.z};
                n = {-n.x, -n.y, n.z};
            }
            const Vec3 normal{0, c * n.y - s * n.z, s * n.y + c * n.z};
            double angle = std::atan2(normal.y, normal.z) * 180.0 / std::numbers::pi;
            if (angle < 0) angle += 360.0;
            const auto layerIt = std::find_if(doc.layerProject.layers.begin(), doc.layerProject.layers.end(),
                                              [&](const auto &l) { return l.id == contour->layerId; });
            const bool isEngraveLayer = (layerIt != doc.layerProject.layers.end() &&
                                         layerIt->intent == LayerIntent::Engrave);
            const auto end = contour->cutoffEnd;
            const bool isCutoff = (contour->kind == ContourKind::Cutoff);
            const bool isFreeEndCutoff = isCutoff && end != CutoffEnd::Unknown &&
                                         ((end == CutoffEnd::End) == placement.flipZ);
            const bool isChuckEndCutoff = isCutoff && !isFreeEndCutoff;

            Entry e;
            e.key = placement.id + "/" + local;
            e.featureId = feature->id;
            e.parentId = feature->parentId;
            if (phase1FreeEndFirst) {
                if (isFreeEndCutoff) e.tier = 0; // Phase 1: Free-end cutoff
                else if (contour->kind == ContourKind::Mark || isEngraveLayer) e.tier = 1; // Phase 2A: Mark
                else if (isChuckEndCutoff) e.tier = 3; // Phase 3 (LAST): Chuck-end severing cutoff
                else e.tier = 2; // Phase 2B: Interior holes/slots (child-before-parent via topo sort)
            } else {
                // Legacy Wave 2B Sort along Y tier contract: Mark -> InnerHole -> Hole -> Cutoff(Free -> Chuck)
                e.tier = (contour->kind == ContourKind::Mark || isEngraveLayer) ? 0
                       : isCutoff ? 3
                       : (feature->parentId >= 0 ? 1 : 2);
            }
            e.face = faceRank(profile.kind, normal, face);
            e.cutoffPriority = isCutoff
                ? cutoffWebBeforeFlangePriority(profile.kind, face, normal, knownFace)
                : 0;
            e.x = center.x + placement.offsetMm;
            e.xMax = maxStockX;
            e.clockwise = angle;
            if (const auto fit = source->craft.contours.find(local); fit != source->craft.contours.end()) {
                if (fit->second.flycut && !fit->second.bridge) {
                    e.groupKey = "fly:" + fit->second.flycut->groupId;
                    e.groupSeq = fit->second.flycut->sequenceIndex;
                } else if (fit->second.bridge && fit->second.bridge->links.size() == 1) {
                    const auto &lnk = fit->second.bridge->links.front();
                    e.groupKey = "bridge:" + lnk.bridgeId;
                    e.groupSeq = lnk.isPrimary ? 0 : 1;
                }
            }
            if (e.groupKey.empty() && !contour->groupTag.empty()) {
                e.groupKey = "pctag:" + contour->groupTag;
                e.groupSeq = feature->id;
            }
            e.groupAnchorKey = e.key;
            e.groupAnchorFeatureId = e.featureId;
            e.cutoff = end == CutoffEnd::Unknown ? 1 : ((end == CutoffEnd::End) != placement.flipZ ? 1 : 0);
            entries.push_back(std::move(e));
        }

        struct GroupAnchor {
            int minSeq = std::numeric_limits<int>::max();
            int minTier = 3;
            int outerParentId = -1;
            int face = 0;
            double x = 0, xMax = 0, clockwise = 0;
            std::string anchorKey;
            int anchorFeatureId = -1;
            std::set<int> memberFeatures;
            std::size_t count = 0;
        };
        std::map<std::string, GroupAnchor> groupAnchors;
        for (const auto &e : entries) {
            if (e.groupKey.empty()) continue;
            auto &ga = groupAnchors[e.groupKey];
            ++ga.count;
            ga.minTier = std::min(ga.minTier, e.tier);
            ga.memberFeatures.insert(e.featureId);
            if (e.groupSeq < ga.minSeq) {
                ga.minSeq = e.groupSeq;
                ga.face = e.face;
                ga.x = e.x;
                ga.xMax = e.xMax;
                ga.clockwise = e.clockwise;
                ga.anchorKey = e.key;
                ga.anchorFeatureId = e.featureId;
            }
        }
        for (const auto &e : entries) {
            if (e.groupKey.empty()) continue;
            auto &ga = groupAnchors.at(e.groupKey);
            if (e.parentId >= 0 && !ga.memberFeatures.contains(e.parentId))
                ga.outerParentId = e.parentId;
        }
        for (auto &e : entries) {
            if (e.groupKey.empty()) continue;
            const auto &ga = groupAnchors.at(e.groupKey);
            if (ga.count < 2) {
                e.groupKey.clear();
                e.groupSeq = 0;
                continue;
            }
            e.tier = ga.minTier;
            e.face = ga.face;
            e.x = ga.x;
            e.xMax = ga.xMax;
            e.clockwise = ga.clockwise;
            e.groupAnchorKey = ga.anchorKey;
            e.groupAnchorFeatureId = ga.anchorFeatureId;
            if (ga.memberFeatures.contains(e.parentId))
                e.parentId = ga.outerParentId;
        }

        const auto isInteriorTier = [&](int tier) {
            return phase1FreeEndFirst ? (tier == 1 || tier == 2) : (tier < 3);
        };
        std::map<std::pair<int, double>, std::set<int>> activeFaces;
        if (segment) {
            for (const auto &e : entries) {
                if (isInteriorTier(e.tier)) {
                    activeFaces[{e.tier, std::floor(e.xMax / *segment)}].insert(e.face);
                }
            }
        }

        std::stable_sort(entries.begin(), entries.end(), [&](const Entry &a, const Entry &b) {
            if (a.tier != b.tier) return a.tier < b.tier;
            if (!isInteriorTier(a.tier)) {
                // Cutoff phase: Free-end before Chuck-end, and Web (with R-fillet) strictly BEFORE Flanges!
                // Use numeric featureId tie-break so multi-segment flange cutoffs (e.g. IDs 8,9,10 after
                // process differentiation) traverse monotonically instead of lexicographic "10" < "8".
                return std::tie(a.cutoff, a.cutoffPriority, a.xMax, a.groupAnchorFeatureId, a.groupSeq, a.featureId, a.key) <
                       std::tie(b.cutoff, b.cutoffPriority, b.xMax, b.groupAnchorFeatureId, b.groupSeq, b.featureId, b.key);
            }
            if (segment) {
                const double ba = std::floor(a.xMax / *segment), bb = std::floor(b.xMax / *segment);
                if (ba != bb) return ba < bb;
                if (!std::isfinite(ba) && a.xMax != b.xMax) return a.xMax < b.xMax;
                if (a.face != b.face) return a.face < b.face;
                const auto &faces = activeFaces.at({a.tier, ba});
                const auto activeIndex = std::distance(faces.begin(), faces.find(a.face));
                if (a.xMax != b.xMax) return activeIndex % 2 ? a.xMax > b.xMax : a.xMax < b.xMax;
                return std::tie(a.clockwise, a.groupAnchorKey, a.groupSeq, a.key) <
                       std::tie(b.clockwise, b.groupAnchorKey, b.groupSeq, b.key);
            }
            if (autoBandByFace) {
                const double ba = std::floor(a.xMax / autoBandMm), bb = std::floor(b.xMax / autoBandMm);
                if (ba != bb) return ba < bb;
                if (a.face != b.face) return a.face < b.face;
                return std::tie(a.xMax, a.clockwise, a.groupAnchorKey, a.groupSeq, a.key) <
                       std::tie(b.xMax, b.clockwise, b.groupAnchorKey, b.groupSeq, b.key);
            }
            return std::tie(a.xMax, a.clockwise, a.groupAnchorKey, a.groupSeq, a.key) <
                   std::tie(b.xMax, b.clockwise, b.groupAnchorKey, b.groupSeq, b.key);
        });

        // Stable topological extraction keeps arbitrarily deep children strictly before
        // their parent and rejects cycles instead of silently detaching material.
        while (!entries.empty()) {
            const auto next = std::find_if(entries.begin(), entries.end(), [&](const auto &candidate) {
                return std::none_of(entries.begin(), entries.end(),
                                    [&](const auto &other) { return other.parentId == candidate.featureId; });
            });
            if (next == entries.end()) return fail("Sort contour hierarchy contains a cycle");
            plan.order.push_back(next->key);
            entries.erase(next);
        }
    }

    auto actual = plan.order, expected = result.order;
    std::sort(actual.begin(), actual.end());
    std::sort(expected.begin(), expected.end());
    if (actual != expected) return fail("Sort order is not a complete placement contour permutation");
    plan.changed = plan.order != result.order;
    return plan;
}
} // namespace

std::optional<ResultOrderPlan> sortResultAlongY(const TubeDocument &d, const std::string &id, std::string *e) {
    return optimizeInternal(d, id, std::nullopt, /*phase1FreeEndFirst=*/false, /*autoBandByFace=*/false, e);
}

std::optional<ResultOrderPlan> sortResultByFace(const TubeDocument &d, const std::string &id,
                                                double length, std::string *e) {
    return optimizeInternal(d, id, length, /*phase1FreeEndFirst=*/true, /*autoBandByFace=*/false, e);
}

std::optional<ResultOrderPlan> sortResultPhysicallySafe(const TubeDocument &d, const std::string &id,
                                                        std::optional<double> faceSegmentLengthMm,
                                                        std::string *e) {
    return optimizeInternal(d, id, faceSegmentLengthMm, /*phase1FreeEndFirst=*/true,
                            /*autoBandByFace=*/!faceSegmentLengthMm.has_value(), e);
}

SafeOrderAudit inspectResultCuttingOrderSafety(const TubeDocument &doc, const std::string &resultId) {
    SafeOrderAudit audit;
    const auto rIt = std::find_if(doc.layerProject.results.begin(), doc.layerProject.results.end(),
                                  [&](const auto &r) { return r.id == resultId; });
    if (rIt == doc.layerProject.results.end() || !rIt->stale.empty() || rIt->placementItems.empty()) {
        return audit;
    }

    struct Meta {
        std::size_t placementIndex = 0;
        double placementOffsetMm = 0.0;
        int featureId = -1;
        int parentId = -1;
        ContourKind kind = ContourKind::Hole;
        CutoffEnd cutoffEnd = CutoffEnd::Unknown;
        bool isInterior = false;
        bool isFreeEnd = false;
        bool isChuckEnd = false;
        bool suppressedByCoEdge = false;
        bool isDisjointOpen = false;
        bool isWeb = false;
        bool isFlange = false;
    };

    std::map<std::string, Meta> metaByKey;
    for (std::size_t pIdx = 0; pIdx < rIt->placementItems.size(); ++pIdx) {
        const auto &pl = rIt->placementItems[pIdx];
        const auto srcIt = std::find_if(doc.library.begin(), doc.library.end(),
                                        [&](const auto &s) { return s.id == pl.partId; });
        const auto partIt = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                                         [&](const auto &p) { return p.id == pl.partId; });
        if (srcIt == doc.library.end() || partIt == doc.layerProject.parts.end()) continue;
        const auto profile = camProfileFor(srcIt->profile, srcIt->seamAngle);
        const bool disjoint = camIsDisjointOpenProfile(profile.kind);
        for (const auto &local : pl.contourIds) {
            const auto cIt = std::find_if(partIt->contours.begin(), partIt->contours.end(),
                                          [&](const auto &b) { return b.localId == local; });
            const auto fIt = std::find_if(srcIt->features.features.begin(), srcIt->features.features.end(),
                                          [&](const auto &f) { return std::to_string(f.id) == local; });
            if (cIt == partIt->contours.end() || fIt == srcIt->features.features.end()) continue;
            Vec3 center;
            for (const auto &pt : fIt->boundary3D.points) center = center + pt;
            if (!fIt->boundary3D.points.empty())
                center = center / static_cast<double>(fIt->boundary3D.points.size());
            const bool isCutoff = (cIt->kind == ContourKind::Cutoff);
            const bool isFree = isCutoff && cIt->cutoffEnd != CutoffEnd::Unknown &&
                                ((cIt->cutoffEnd == CutoffEnd::End) == pl.flipZ);
            const bool isChuck = isCutoff && !isFree;
            const bool web = isCutoff && disjoint && isDisjointWebContour(profile, *fIt, center);
            const bool flange = isCutoff && disjoint && !web;
            Meta m;
            m.placementIndex = pIdx;
            m.placementOffsetMm = pl.offsetMm;
            m.featureId = fIt->id;
            m.parentId = fIt->parentId;
            m.kind = cIt->kind;
            m.cutoffEnd = cIt->cutoffEnd;
            m.isInterior = !isCutoff;
            m.isFreeEnd = isFree;
            m.isChuckEnd = isChuck;
            m.suppressedByCoEdge = (pIdx > 0 && pl.coEdgeWithPrev && isFree);
            m.isDisjointOpen = disjoint;
            m.isWeb = web;
            m.isFlange = flange;
            metaByKey.emplace(pl.id + "/" + local, m);
        }
    }

    struct PlacementTrack {
        std::size_t firstChuckIdx = std::numeric_limits<std::size_t>::max();
        std::size_t lastInteriorIdx = 0;
        bool hasInterior = false;
        std::map<int, std::size_t> featureOrderIdx;
        std::vector<std::pair<int, int>> childParentPairs;
        std::map<CutoffEnd, std::size_t> firstFlangeByEnd;
        std::map<CutoffEnd, std::size_t> lastWebByEnd;
    };
    std::map<std::size_t, PlacementTrack> tracks;

    for (std::size_t idx = 0; idx < rIt->order.size(); ++idx) {
        const auto mIt = metaByKey.find(rIt->order[idx]);
        if (mIt == metaByKey.end()) continue;
        const Meta &m = mIt->second;
        auto &tr = tracks[m.placementIndex];
        tr.featureOrderIdx[m.featureId] = idx;
        if (m.parentId >= 0) tr.childParentPairs.emplace_back(m.featureId, m.parentId);
        if (m.isInterior) {
            tr.hasInterior = true;
            tr.lastInteriorIdx = std::max(tr.lastInteriorIdx, idx);
        } else if (m.isChuckEnd && !m.suppressedByCoEdge) {
            tr.firstChuckIdx = std::min(tr.firstChuckIdx, idx);
        }
        if (m.isDisjointOpen && !m.suppressedByCoEdge) {
            if (m.isFlange) {
                if (!tr.firstFlangeByEnd.contains(m.cutoffEnd)) tr.firstFlangeByEnd[m.cutoffEnd] = idx;
                else tr.firstFlangeByEnd[m.cutoffEnd] = std::min(tr.firstFlangeByEnd[m.cutoffEnd], idx);
            } else if (m.isWeb) {
                if (!tr.lastWebByEnd.contains(m.cutoffEnd)) tr.lastWebByEnd[m.cutoffEnd] = idx;
                else tr.lastWebByEnd[m.cutoffEnd] = std::max(tr.lastWebByEnd[m.cutoffEnd], idx);
            }
        }
    }

    std::set<std::size_t> affectedPlacements;
    for (const auto &[pIdx, tr] : tracks) {
        if (tr.hasInterior && tr.firstChuckIdx < tr.lastInteriorIdx) {
            ++audit.chuckEndBeforeInteriorCount;
            affectedPlacements.insert(pIdx);
        }
        for (const auto &[childId, parentId] : tr.childParentPairs) {
            const auto cIdx = tr.featureOrderIdx.find(childId);
            const auto pOrd = tr.featureOrderIdx.find(parentId);
            if (cIdx != tr.featureOrderIdx.end() && pOrd != tr.featureOrderIdx.end() &&
                cIdx->second > pOrd->second) {
                ++audit.childAfterParentCount;
                affectedPlacements.insert(pIdx);
            }
        }
        for (const auto &[endKey, lastWebIdx] : tr.lastWebByEnd) {
            const auto flIt = tr.firstFlangeByEnd.find(endKey);
            if (flIt != tr.firstFlangeByEnd.end() && flIt->second < lastWebIdx) {
                ++audit.flangeBeforeWebCount;
                affectedPlacements.insert(pIdx);
            }
        }
        // Inter-placement check: a downstream placement's chuck-end cutoff cannot sever an
        // upstream placement while the upstream placement still has uncut interior holes/marks.
        if (tr.firstChuckIdx != std::numeric_limits<std::size_t>::max()) {
            const double myOffset = rIt->placementItems[pIdx].offsetMm;
            for (const auto &[otherIdx, otherTr] : tracks) {
                if (otherIdx == pIdx || !otherTr.hasInterior) continue;
                if (rIt->placementItems[otherIdx].offsetMm + tol::coincident < myOffset &&
                    tr.firstChuckIdx < otherTr.lastInteriorIdx) {
                    ++audit.chuckEndBeforeInteriorCount;
                    affectedPlacements.insert(otherIdx);
                }
            }
        }
    }

    audit.placementsAffected = static_cast<int>(affectedPlacements.size());
    audit.isSafe = (audit.chuckEndBeforeInteriorCount == 0 &&
                    audit.flangeBeforeWebCount == 0 &&
                    audit.childAfterParentCount == 0);
    return audit;
}

std::vector<int> sortPartFeaturesPhysicallySafe(const LibraryPart &source,
                                                const LayerPart &binding,
                                                const std::array<ProjectLayer, 8> *layers) {
    const auto profile = camProfileFor(source.profile, source.seamAngle);
    const double autoBandMm = std::clamp(
        std::max({profile.widthMm, profile.heightMm, profile.diameterMm, 60.0}) * 1.5, 80.0, 250.0);

    std::vector<Entry> entries;
    for (const auto &feature : source.features.features) {
        if (!feature.enabled || feature.boundary3D.points.empty()) continue;
        const std::string local = std::to_string(feature.id);
        const auto contour = std::find_if(binding.contours.begin(), binding.contours.end(),
                                          [&](const auto &b) { return b.localId == local; });
        const ContourKind kind = (contour != binding.contours.end())
            ? contour->kind
            : (feature.isEndCut() ? ContourKind::Cutoff
               : (feature.type == FeatureType::Mark || feature.type == FeatureType::Engrave)
                     ? ContourKind::Mark
                     : ContourKind::Hole);
        const CutoffEnd end = (contour != binding.contours.end())
            ? contour->cutoffEnd
            : (feature.isEndCut()
                   ? (feature.axialPosition <= source.profile.length * 0.5 ? CutoffEnd::Start : CutoffEnd::End)
                   : CutoffEnd::Unknown);
        bool isEngraveLayer = false;
        if (layers && contour != binding.contours.end()) {
            const auto lIt = std::find_if(layers->begin(), layers->end(),
                                          [&](const auto &l) { return l.id == contour->layerId; });
            isEngraveLayer = (lIt != layers->end() && lIt->intent == LayerIntent::Engrave);
        }

        Vec3 center;
        double maxX = -std::numeric_limits<double>::infinity();
        for (const auto &pt : feature.boundary3D.points) {
            center = center + pt;
            maxX = std::max(maxX, pt.x);
        }
        center = center / static_cast<double>(feature.boundary3D.points.size());
        const auto knownFace = explicitSourceFace(feature);
        int face = -1;
        const Vec3 normal = outward(profile, center, face, knownFace);
        double angle = std::atan2(normal.y, normal.z) * 180.0 / std::numbers::pi;
        if (angle < 0.0) angle += 360.0;

        const bool isCutoff = (kind == ContourKind::Cutoff);
        const bool isFreeEnd = isCutoff && end == CutoffEnd::Start;

        Entry e;
        e.key = local;
        e.featureId = feature.id;
        e.parentId = feature.parentId;
        if (isFreeEnd) e.tier = 0;
        else if (kind == ContourKind::Mark || isEngraveLayer) e.tier = 1;
        else if (isCutoff) e.tier = 3;
        else e.tier = 2;
        e.face = faceRank(profile.kind, normal, face);
        e.cutoffPriority = isCutoff
            ? cutoffWebBeforeFlangePriority(profile.kind, face, normal, knownFace)
            : 0;
        e.x = center.x;
        e.xMax = maxX;
        e.clockwise = angle;
        e.cutoff = isFreeEnd ? 0 : 1;
        if (const auto fit = source.craft.contours.find(local); fit != source.craft.contours.end()) {
            if (fit->second.flycut && !fit->second.bridge) {
                e.groupKey = "fly:" + fit->second.flycut->groupId;
                e.groupSeq = fit->second.flycut->sequenceIndex;
            } else if (fit->second.bridge && fit->second.bridge->links.size() == 1) {
                const auto &lnk = fit->second.bridge->links.front();
                e.groupKey = "bridge:" + lnk.bridgeId;
                e.groupSeq = lnk.isPrimary ? 0 : 1;
            }
        }
        if (e.groupKey.empty() && contour != binding.contours.end() && !contour->groupTag.empty()) {
            e.groupKey = "pctag:" + contour->groupTag;
            e.groupSeq = feature.id;
        }
        e.groupAnchorKey = e.key;
        e.groupAnchorFeatureId = e.featureId;
        entries.push_back(std::move(e));
    }

    struct PartGroupAnchor {
        int minSeq = std::numeric_limits<int>::max();
        int minTier = 3;
        int outerParentId = -1;
        int face = 0;
        double xMax = 0.0, clockwise = 0.0;
        std::string anchorKey;
        int anchorFeatureId = -1;
        std::set<int> memberFeatures;
        std::size_t count = 0;
    };
    std::map<std::string, PartGroupAnchor> groupAnchors;
    for (const auto &e : entries) {
        if (e.groupKey.empty()) continue;
        auto &ga = groupAnchors[e.groupKey];
        ++ga.count;
        ga.minTier = std::min(ga.minTier, e.tier);
        ga.memberFeatures.insert(e.featureId);
        if (e.groupSeq < ga.minSeq) {
            ga.minSeq = e.groupSeq;
            ga.face = e.face;
            ga.xMax = e.xMax;
            ga.clockwise = e.clockwise;
            ga.anchorKey = e.key;
            ga.anchorFeatureId = e.featureId;
        }
    }
    for (const auto &e : entries) {
        if (e.groupKey.empty()) continue;
        auto &ga = groupAnchors.at(e.groupKey);
        if (e.parentId >= 0 && !ga.memberFeatures.contains(e.parentId))
            ga.outerParentId = e.parentId;
    }
    for (auto &e : entries) {
        if (e.groupKey.empty()) continue;
        const auto &ga = groupAnchors.at(e.groupKey);
        if (ga.count < 2) {
            e.groupKey.clear();
            e.groupSeq = 0;
            continue;
        }
        e.tier = ga.minTier;
        e.face = ga.face;
        e.xMax = ga.xMax;
        e.clockwise = ga.clockwise;
        e.groupAnchorKey = ga.anchorKey;
        e.groupAnchorFeatureId = ga.anchorFeatureId;
        if (ga.memberFeatures.contains(e.parentId))
            e.parentId = ga.outerParentId;
    }

    std::stable_sort(entries.begin(), entries.end(), [&](const Entry &a, const Entry &b) {
        if (a.tier != b.tier) return a.tier < b.tier;
        if (a.tier == 0 || a.tier == 3) {
            return std::tie(a.cutoff, a.cutoffPriority, a.xMax, a.groupAnchorFeatureId, a.groupSeq, a.featureId) <
                   std::tie(b.cutoff, b.cutoffPriority, b.xMax, b.groupAnchorFeatureId, b.groupSeq, b.featureId);
        }
        const double ba = std::floor(a.xMax / autoBandMm), bb = std::floor(b.xMax / autoBandMm);
        if (ba != bb) return ba < bb;
        if (a.face != b.face) return a.face < b.face;
        return std::tie(a.xMax, a.clockwise, a.groupAnchorFeatureId, a.groupSeq, a.featureId) <
               std::tie(b.xMax, b.clockwise, b.groupAnchorFeatureId, b.groupSeq, b.featureId);
    });

    std::vector<int> orderedIds;
    orderedIds.reserve(entries.size());
    while (!entries.empty()) {
        const auto next = std::find_if(entries.begin(), entries.end(), [&](const auto &candidate) {
            return std::none_of(entries.begin(), entries.end(),
                                [&](const auto &other) { return other.parentId == candidate.featureId; });
        });
        if (next == entries.end()) {
            orderedIds.push_back(entries.front().featureId);
            entries.erase(entries.begin());
        } else {
            orderedIds.push_back(next->featureId);
            entries.erase(next);
        }
    }
    return orderedIds;
}

ResultOrderPlan stepResultContourOrder(const std::vector<std::string> &order,
                                       const std::string &key, StaticOrderStep step) {
    ResultOrderPlan out{order, false};
    const auto found = std::find(out.order.begin(), out.order.end(), key);
    if (key.empty() || found == out.order.end()) return out;
    const auto index = static_cast<std::size_t>(found - out.order.begin());
    auto target = index;
    switch (step) {
    case StaticOrderStep::MoveFirst: target = 0; break;
    case StaticOrderStep::MoveEarlier: if (index > 0) target = index - 1; break;
    case StaticOrderStep::MoveLater: if (index + 1 < order.size()) target = index + 1; break;
    case StaticOrderStep::MoveLast: target = order.size() - 1; break;
    }
    if (target == index) return out;
    const auto selected = *found;
    out.order.erase(found);
    out.order.insert(out.order.begin() + target, selected);
    out.changed = true;
    return out;
}
} // namespace ltc
