#include "nest_solver_highs.h"
#include "cam_surface.h"
#include "tolerances.h"

#ifdef _MSC_VER
#pragma warning(push, 0)
#endif
#include <Highs.h>
#ifdef _MSC_VER
#pragma warning(pop)
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <numbers>
#include <numeric>
#include <tuple>

namespace ltc {

namespace {

void pushUniqueDeg(std::vector<double> &vec, double rawDeg) {
    double a = std::fmod(rawDeg, 360.0);
    if (a < 0.0) a += 360.0;
    if (std::abs(a - 360.0) <= 1e-6) a = 0.0;
    if (std::none_of(vec.begin(), vec.end(), [&](double ex) {
            return std::abs(std::remainder(ex - a, 360.0)) <= 1e-3;
        })) {
        vec.push_back(a);
    }
}

void collectPartEndPhases(const CamPart &pt, double extraRot, bool flipZ, std::vector<double> &phases) {
    double corrRot = 0.0;
    bool corrMir = false;
    for (const auto &st : pt.source.partCorrections) {
        if (st.kind == PartCorrectionOpKind::MirrorYoz) corrMir = !corrMir;
        else if (st.kind == PartCorrectionOpKind::RotateSection) corrRot += st.rotateAngleDeg;
    }
    for (const auto &sf : pt.source.smartFeatures) {
        if (sf.hidden) continue;
        if (const auto *ae = std::get_if<SmartArcEnd>(&sf.data)) {
            double ph = ae->rotateXDeg;
            if (corrMir) ph = -ph;
            ph += corrRot;
            if (flipZ) ph = 180.0 - ph;
            phases.push_back(ph + extraRot);
        } else if (const auto *pc = std::get_if<SmartPlaneCut>(&sf.data)) {
            const Vec3 n = smartPlaneCutNormal(*pc);
            if (std::hypot(n.y, n.z) > 1e-6) {
                double ph = std::atan2(n.z, n.y) * 180.0 / std::numbers::pi;
                if (corrMir) ph = -ph;
                ph += corrRot;
                if (flipZ) ph = 180.0 - ph;
                phases.push_back(ph + extraRot);
            }
        }
    }
}

bool partHasStraightPlanarEnds(const HighsNestSectionPart &sp) {
    if (!sp.hasProfile) return true;
    const auto &pt = sp.sourcePart;
    const auto &prof = pt.profile;
    if (pt.source.kind != CamSourceKind::Parametric) return false;
    if (std::abs(prof.beginMiterDeg) > tol::angleDeg ||
        std::abs(prof.endMiterDeg) > tol::angleDeg ||
        std::abs(prof.beginBevelDeg) > tol::angleDeg ||
        std::abs(prof.endBevelDeg) > tol::angleDeg) {
        return false;
    }
    if (camPartHas3DEndOrSplicing(pt) || !pt.craft.contours.empty()) {
        return false;
    }
    for (const auto &c : pt.contours) {
        if (c.kind == ContourKind::Cutoff && !c.planar) return false;
    }
    return true;
}

std::uint64_t hashCountsAndState(const std::vector<int> &counts, std::size_t state) {
    std::uint64_t h = 14695981039346656037ULL ^ static_cast<std::uint64_t>(state);
    h *= 1099511628211ULL;
    for (int c : counts) {
        h ^= static_cast<std::uint64_t>(static_cast<std::uint32_t>(c));
        h *= 1099511628211ULL;
    }
    return h;
}

struct CandidateBarPattern {
    std::size_t stockRowIdx = 0;
    std::vector<int> counts;
    double usedSpanMm = 0.0;
    int coEdgeCount = 0;
    std::vector<ResultPlacement> placements;
    int warmStartRepeats = 0;
};

struct BeamNode {
    std::size_t lastState = 0;
    double lastOffsetMm = 0.0;
    double usedSpanMm = 0.0;
    double dualValue = 0.0;
    int coEdgeCount = 0;
    bool inTailPhase = false;
    std::vector<int> counts;
    std::vector<std::size_t> stateSeq;
    std::vector<bool> tailSeq;
};

ResultPlacement materializeFirstPlacement(
    const HighsNestSectionPart &part,
    const NestOrientedState &st,
    bool placedInTail) {
    ResultPlacement pl;
    pl.partId = part.input.id;
    pl.contourIds = part.contourIds;
    pl.lengthMm = part.input.lengthMm;
    pl.offsetMm = 0.0;
    pl.rotationDeg = st.rotationDeg;
    pl.flipZ = st.flipZ;
    pl.placedInTail = placedInTail;
    return pl;
}

std::vector<ResultPlacement> materializeSequence(
    const NestRequest &request,
    const std::vector<HighsNestSectionPart> &parts,
    const SegsInfoMatrix &segs,
    const std::vector<std::size_t> &stateSeq,
    const std::vector<bool> &tailSeq,
    double &outUsedSpan,
    int &outCoEdges) {
    outUsedSpan = 0.0;
    outCoEdges = 0;
    std::vector<ResultPlacement> out;
    if (stateSeq.empty()) return out;
    out.reserve(stateSeq.size());

    const auto &s0 = segs.states[stateSeq.front()];
    out.push_back(materializeFirstPlacement(parts[s0.partIdx], s0, !tailSeq.empty() && tailSeq.front()));
    outUsedSpan = out.front().lengthMm;

    for (std::size_t k = 1; k < stateSeq.size(); ++k) {
        const std::size_t u = stateSeq[k - 1];
        const std::size_t v = stateSeq[k];
        const auto &sv = segs.states[v];
        const auto &tr = segs.at(u, v);
        if (!tr.valid) {
            out.clear();
            outUsedSpan = 0.0;
            outCoEdges = 0;
            return out;
        }
        const bool isTail = (k < tailSeq.size()) && tailSeq[k];
        ResultPlacement pl = materializeFirstPlacement(parts[sv.partIdx], sv, isTail);
        pl.coEdgeWithPrev = tr.identicalCoEdge;
        pl.islandCoEdgeWithPrev = tr.islandCoEdge;
        if (tr.islandCoEdge) {
            pl.islandToolpath = request.islandToolpath;
        }
        if (tr.identicalCoEdge || tr.islandCoEdge) {
            ++outCoEdges;
        }
        const double step = isTail ? tr.tailStepMm : tr.stepMm;
        pl.offsetMm = out.back().offsetMm + step;
        outUsedSpan = std::max(outUsedSpan, pl.offsetMm + pl.lengthMm);
        out.push_back(std::move(pl));
    }
    return out;
}

void applyMaterialSaveTailReorder(
    const NestRequest &request,
    const std::vector<HighsNestSectionPart> &parts,
    const SegsInfoMatrix &segs,
    double usableBar,
    CandidateBarPattern &pat) {
    if (!request.tailPolicy.enabled ||
        request.tailPolicy.strategyPrefer == TailStrategyPrefer::Condition ||
        pat.placements.size() < 2) {
        return;
    }
    std::vector<std::size_t> bodyParts;
    std::vector<std::size_t> tailParts;
    for (const auto &pl : pat.placements) {
        const auto it = std::find_if(parts.begin(), parts.end(),
                                     [&](const auto &sp) { return sp.input.id == pl.partId; });
        if (it == parts.end()) return;
        const std::size_t idx = static_cast<std::size_t>(std::distance(parts.begin(), it));
        if (it->qualifiesForTail) tailParts.push_back(idx);
        else bodyParts.push_back(idx);
    }
    if (tailParts.empty() || bodyParts.empty()) return;

    std::stable_sort(tailParts.begin(), tailParts.end(), [&](std::size_t a, std::size_t b) {
        return request.tailPolicy.preference == TailPartPreference::ShortPart
            ? (parts[a].input.lengthMm < parts[b].input.lengthMm)
            : (parts[a].input.lengthMm > parts[b].input.lengthMm);
    });
    const std::size_t tailStart = bodyParts.size();
    bodyParts.insert(bodyParts.end(), tailParts.begin(), tailParts.end());

    // Greedily pick best orientation per step using SegsInfo
    std::vector<std::size_t> chosenStates;
    std::vector<bool> tailFlags;
    chosenStates.reserve(bodyParts.size());
    tailFlags.reserve(bodyParts.size());
    double curOffset = 0.0;
    double curUsed = 0.0;
    for (std::size_t pos = 0; pos < bodyParts.size(); ++pos) {
        const std::size_t pIdx = bodyParts[pos];
        const bool isTail = (pos >= tailStart);
        if (segs.statesByPart[pIdx].empty()) return;
        if (pos == 0) {
            chosenStates.push_back(segs.statesByPart[pIdx].front());
            tailFlags.push_back(isTail);
            curOffset = 0.0;
            curUsed = parts[pIdx].input.lengthMm;
            if (curUsed > usableBar + tol::coincident) return;
        } else {
            const std::size_t prevSt = chosenStates.back();
            bool found = false;
            std::size_t bestSt = 0;
            double bestUsed = std::numeric_limits<double>::infinity();
            double bestOff = 0.0;
            int bestRank = -1;
            for (std::size_t candSt : segs.statesByPart[pIdx]) {
                const auto &tr = segs.at(prevSt, candSt);
                if (!tr.valid) continue;
                const double step = isTail ? tr.tailStepMm : tr.stepMm;
                const double nextOff = curOffset + step;
                const double nextUsed = std::max(curUsed, nextOff + parts[pIdx].input.lengthMm);
                if (nextUsed > usableBar + tol::coincident) continue;
                if (!found || nextUsed < bestUsed - tol::angleDeg ||
                    (std::abs(nextUsed - bestUsed) <= tol::angleDeg && tr.coEdgeRank > bestRank)) {
                    found = true;
                    bestSt = candSt;
                    bestUsed = nextUsed;
                    bestOff = nextOff;
                    bestRank = tr.coEdgeRank;
                }
            }
            if (!found) return;
            chosenStates.push_back(bestSt);
            tailFlags.push_back(isTail);
            curOffset = bestOff;
            curUsed = bestUsed;
        }
    }
    double reUsed = 0.0;
    int reCoEdges = 0;
    auto rePlacements = materializeSequence(request, parts, segs, chosenStates, tailFlags, reUsed, reCoEdges);
    if (!rePlacements.empty() && reUsed <= usableBar + tol::coincident) {
        pat.placements = std::move(rePlacements);
        pat.usedSpanMm = reUsed;
        pat.coEdgeCount = reCoEdges;
    }
}

} // namespace

SegsInfoMatrix buildSegsInfoMatrix(
    const NestRequest &request,
    const std::vector<HighsNestSectionPart> &parts) {
    SegsInfoMatrix mat;
    mat.statesByPart.resize(parts.size());

    const bool allStraightPlanarEnds =
        std::all_of(parts.begin(), parts.end(), [](const auto &sp) { return partHasStraightPlanarEnds(sp); });

    for (std::size_t i = 0; i < parts.size(); ++i) {
        const auto &sp = parts[i];
        std::vector<double> baseAngles{0.0};
        std::vector<bool> flips{false};
        if (!allStraightPlanarEnds) {
            if (sp.hasProfile && !request.disableYRotation) {
                const auto kind = sp.sourcePart.profile.kind;
                if (kind == CamProfileKind::Circle || kind == CamProfileKind::Square) {
                    baseAngles = {0.0, 90.0, 180.0, 270.0};
                } else if (canFlipPlacementZ(kind)) {
                    baseAngles = {0.0, 180.0};
                }
            }
            if (sp.hasProfile && !request.disableZRotation && canFlipPlacementZ(sp.sourcePart.profile.kind)) {
                flips.push_back(true);
            }
        }

        for (bool fl : flips) {
            std::vector<double> angles = baseAngles;
            if (sp.hasProfile && sp.sourcePart.profile.kind == CamProfileKind::Circle &&
                request.freeCircleRotation && !request.disableYRotation) {
                const auto currLeft = camPlacementEndPlanes(sp.sourcePart.profile, 0.0, fl).first;
                for (std::size_t prevIdx = 0; prevIdx < parts.size(); ++prevIdx) {
                    if (!parts[prevIdx].hasProfile) continue;
                    for (bool prevFl : {false, true}) {
                        if (prevFl && (request.disableZRotation || !canFlipPlacementZ(parts[prevIdx].sourcePart.profile.kind))) {
                            continue;
                        }
                        for (double prevAng : {0.0, 90.0, 180.0, 270.0}) {
                            const auto prevRight = camPlacementEndPlanes(parts[prevIdx].sourcePart.profile, prevAng, prevFl).second;
                            if (std::hypot(prevRight.ky, prevRight.kz) > tol::parallel &&
                                std::hypot(currLeft.ky, currLeft.kz) > tol::parallel) {
                                const double matchAng =
                                    (std::atan2(prevRight.kz, prevRight.ky) - std::atan2(currLeft.kz, currLeft.ky)) *
                                    180.0 / std::numbers::pi;
                                pushUniqueDeg(angles, matchAng);
                            }
                        }
                        if (camPartHas3DEndOrSplicing(parts[prevIdx].sourcePart) ||
                            camPartHas3DEndOrSplicing(sp.sourcePart)) {
                            std::vector<double> pA{0.0}, pB{0.0};
                            collectPartEndPhases(parts[prevIdx].sourcePart, 0.0, prevFl, pA);
                            collectPartEndPhases(sp.sourcePart, 0.0, fl, pB);
                            for (double a : pA) {
                                for (double b : pB) {
                                    for (double off : {0.0, 90.0, 180.0, 270.0}) {
                                        pushUniqueDeg(angles, (a - b) + off);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            for (double ang : angles) {
                const std::size_t stIdx = mat.states.size();
                mat.states.push_back({i, ang, fl});
                mat.statesByPart[i].push_back(stIdx);
            }
        }
    }

    const std::size_t S = mat.states.size();
    mat.transitions.resize(S * S);
    const double effTailGapBase = (request.tailPolicy.enabled && request.tailPolicy.tailIntervalMm > 0.0)
        ? request.tailPolicy.tailIntervalMm
        : request.gapMm;

    for (std::size_t u = 0; u < S; ++u) {
        const auto &su = mat.states[u];
        const auto &pu = parts[su.partIdx];
        const ResultPlacement prevPl = materializeFirstPlacement(pu, su, false);

        for (std::size_t v = 0; v < S; ++v) {
            const auto &sv = mat.states[v];
            const auto &pv = parts[sv.partIdx];
            ResultPlacement currPl = materializeFirstPlacement(pv, sv, false);

            SegsTransitionEntry tr;
            if (pu.hasProfile && pv.hasProfile && request.identicalCommonLine &&
                canCoEdgeJoin(pu.sourcePart, prevPl, pv.sourcePart, currPl,
                              request.accuracy.identicalCoEdgeAccuracyMm)) {
                tr.identicalCoEdge = true;
                tr.coEdgeRank = 2;
            } else if (pu.hasProfile && pv.hasProfile && request.islandCommonLine &&
                       canIslandCoEdgeJoin(pu.sourcePart, prevPl, pv.sourcePart, currPl,
                                           request.islandSamePartsOnly,
                                           request.accuracy.islandCoEdgeAccuracyMm,
                                           request.accuracy.minCoEdgeAccuracyMm,
                                           request.accuracy.identicalCoEdgeAccuracyMm)) {
                tr.islandCoEdge = true;
                tr.coEdgeRank = 1;
            }

            const bool shared = tr.identicalCoEdge || tr.islandCoEdge;
            const double touch = (pu.hasProfile && pv.hasProfile)
                ? deltaTouchPart(pu.sourcePart, prevPl, pv.sourcePart, currPl)
                : pu.input.lengthMm;
            const double stepBody = touch + (shared ? 0.0 : request.gapMm);
            const double stepTail = touch + (shared ? 0.0 : effTailGapBase);
            if (stepBody >= -tol::coincident && stepTail >= -tol::coincident) {
                tr.valid = true;
                tr.stepMm = std::max(0.0, stepBody);
                tr.tailStepMm = std::max(0.0, stepTail);
            }
            mat.transitions[u * S + v] = tr;
        }
    }
    return mat;
}

std::vector<HighsNestBarSolution> solveSectionNestWithHighs(
    const NestRequest &request,
    const std::vector<HighsNestSectionPart> &parts,
    const std::vector<int> &demands,
    const std::vector<NestStockRow> &stockRows,
    const std::vector<HighsNestBarSolution> &ffdWarmStart) {
    if (parts.empty() || stockRows.empty()) {
        return ffdWarmStart;
    }

    int totalDemand = 0;
    std::size_t activePartTypes = 0;
    for (int d : demands) {
        if (d > 0) {
            totalDemand += d;
            ++activePartTypes;
        }
    }
    if (activePartTypes == 0) {
        return ffdWarmStart;
    }
    if (totalDemand <= 1 && !ffdWarmStart.empty()) {
        return ffdWarmStart;
    }

    const bool hasWarmStart = !ffdWarmStart.empty();
    int ffdTotalBars = std::numeric_limits<int>::max();
    double ffdTotalStockLenMm = std::numeric_limits<double>::infinity();
    int ffdTotalCoEdges = -1;
    if (hasWarmStart) {
        ffdTotalBars = 0;
        ffdTotalStockLenMm = 0.0;
        ffdTotalCoEdges = 0;
        for (const auto &b : ffdWarmStart) {
            ffdTotalBars += b.repeats;
            ffdTotalStockLenMm += static_cast<double>(b.repeats) * stockRows[b.stockRowIdx].lengthMm;
            int barCo = 0;
            for (std::size_t k = 1; k < b.placements.size(); ++k) {
                if (b.placements[k].coEdgeWithPrev || b.placements[k].islandCoEdgeWithPrev) ++barCo;
            }
            ffdTotalCoEdges += b.repeats * barCo;
        }
        if (ffdTotalBars <= 1 && stockRows.size() == 1 && !request.prioritizeUtilization) {
            return ffdWarmStart;
        }
        // Continuous volume lower-bound certificate for straight planar-ended single-stock sections:
        // when no two parts can axially overlap (deltaTouchPart >= L_prev), no integer solution can use
        // fewer bars than ceil(sum(d_i * L_i) / usableBar).
        if (stockRows.size() == 1 && !request.prioritizeUtilization &&
            std::all_of(parts.begin(), parts.end(), [](const auto &sp) { return partHasStraightPlanarEnds(sp); })) {
            const double usableBar = stockRows[0].lengthMm - request.reservedTailMm;
            if (usableBar > tol::coincident) {
                double minSpanSum = 0.0;
                for (std::size_t i = 0; i < parts.size(); ++i) {
                    if (demands[i] > 0) {
                        minSpanSum += static_cast<double>(demands[i]) * parts[i].input.lengthMm;
                    }
                }
                const int volLowerBoundBars = static_cast<int>(std::ceil((minSpanSum / usableBar) - 1e-6));
                if (ffdTotalBars <= volLowerBoundBars) {
                    return ffdWarmStart;
                }
            }
        }
    }

    const SegsInfoMatrix segs = buildSegsInfoMatrix(request, parts);
    if (segs.states.empty()) {
        return ffdWarmStart;
    }

    const bool anyTailQual = std::any_of(parts.begin(), parts.end(), [](const auto &p) { return p.qualifiesForTail; });
    const bool anyBodyQual = std::any_of(parts.begin(), parts.end(), [](const auto &p) { return !p.qualifiesForTail; });
    const bool useTailCondition =
        request.tailPolicy.enabled &&
        request.tailPolicy.strategyPrefer == TailStrategyPrefer::Condition &&
        anyTailQual && anyBodyQual;

    // Pattern pool deduplicated by (stockRowIdx, counts) keeping highest coEdgeCount then lowest usedSpanMm
    std::vector<CandidateBarPattern> pool;
    std::map<std::pair<std::size_t, std::vector<int>>, std::size_t> poolIndex;

    auto addOrImprovePattern = [&](CandidateBarPattern cand, bool preserveWarmStart) {
        if (cand.placements.empty()) return;
        const double usableBar = stockRows[cand.stockRowIdx].lengthMm - request.reservedTailMm;
        if (cand.usedSpanMm > usableBar + tol::coincident) return;
        for (std::size_t i = 0; i < parts.size(); ++i) {
            if (cand.counts[i] < 0 || cand.counts[i] > demands[i]) return;
        }
        const int sumCounts = std::accumulate(cand.counts.begin(), cand.counts.end(), 0);
        if (sumCounts <= 0) return;

        applyMaterialSaveTailReorder(request, parts, segs, usableBar, cand);

        const std::pair<std::size_t, std::vector<int>> key{cand.stockRowIdx, cand.counts};
        const auto it = poolIndex.find(key);
        if (it == poolIndex.end()) {
            const std::size_t idx = pool.size();
            poolIndex.emplace(key, idx);
            pool.push_back(std::move(cand));
        } else {
            auto &existing = pool[it->second];
            if (preserveWarmStart && cand.warmStartRepeats > 0) {
                existing.warmStartRepeats += cand.warmStartRepeats;
                existing.placements = std::move(cand.placements);
                existing.usedSpanMm = cand.usedSpanMm;
                existing.coEdgeCount = cand.coEdgeCount;
            } else if (existing.warmStartRepeats == 0) {
                if (cand.coEdgeCount > existing.coEdgeCount ||
                    (cand.coEdgeCount == existing.coEdgeCount && cand.usedSpanMm < existing.usedSpanMm - tol::gapClose)) {
                    existing.placements = std::move(cand.placements);
                    existing.usedSpanMm = cand.usedSpanMm;
                    existing.coEdgeCount = cand.coEdgeCount;
                }
            }
        }
    };

    // 1. Insert exact FFD warm-start basis patterns
    for (const auto &b : ffdWarmStart) {
        CandidateBarPattern pat;
        pat.stockRowIdx = b.stockRowIdx;
        pat.counts = b.counts;
        pat.usedSpanMm = b.usedSpanMm;
        pat.placements = b.placements;
        pat.warmStartRepeats = b.repeats;
        for (std::size_t k = 1; k < b.placements.size(); ++k) {
            if (b.placements[k].coEdgeWithPrev || b.placements[k].islandCoEdgeWithPrev) {
                ++pat.coEdgeCount;
            }
        }
        const std::pair<std::size_t, std::vector<int>> key{pat.stockRowIdx, pat.counts};
        const auto it = poolIndex.find(key);
        if (it == poolIndex.end()) {
            poolIndex.emplace(key, pool.size());
            pool.push_back(std::move(pat));
        } else {
            pool[it->second].warmStartRepeats += pat.warmStartRepeats;
        }
    }

    // Pricing DP over SegsInfoMatrix for a given dual vector `pi`
    auto runBeamPricingForRow = [&](std::size_t rowIdx, const std::vector<double> &pi, std::size_t beamWidth) {
        if (stockRows[rowIdx].available <= 0) return;
        const double usableBar = stockRows[rowIdx].lengthMm - request.reservedTailMm;
        if (usableBar <= tol::coincident) return;

        std::vector<BeamNode> currentBeam;
        for (std::size_t i = 0; i < parts.size(); ++i) {
            if (demands[i] <= 0 || parts[i].input.lengthMm > usableBar + tol::coincident) continue;
            // Try up to 2 distinct initial flipZ states per part (flipZ=false and flipZ=true if available)
            bool triedFlipFalse = false, triedFlipTrue = false;
            for (std::size_t stIdx : segs.statesByPart[i]) {
                const bool fl = segs.states[stIdx].flipZ;
                if (!fl && triedFlipFalse) continue;
                if (fl && triedFlipTrue) continue;
                if (!fl) triedFlipFalse = true;
                else triedFlipTrue = true;

                BeamNode n;
                n.lastState = stIdx;
                n.lastOffsetMm = 0.0;
                n.usedSpanMm = parts[i].input.lengthMm;
                n.dualValue = pi[i];
                n.inTailPhase = useTailCondition && parts[i].qualifiesForTail;
                n.counts.assign(parts.size(), 0);
                n.counts[i] = 1;
                n.stateSeq = {stIdx};
                n.tailSeq = {n.inTailPhase};
                currentBeam.push_back(std::move(n));
            }
        }

        auto harvestNode = [&](const BeamNode &n) {
            CandidateBarPattern pat;
            pat.stockRowIdx = rowIdx;
            pat.counts = n.counts;
            pat.placements = materializeSequence(
                request, parts, segs, n.stateSeq, n.tailSeq, pat.usedSpanMm, pat.coEdgeCount);
            if (!pat.placements.empty()) {
                addOrImprovePattern(std::move(pat), false);
            }
        };

        for (const auto &n : currentBeam) harvestNode(n);

        const int maxItemsPerBar = std::min(totalDemand, 64);
        for (int depth = 1; depth < maxItemsPerBar && !currentBeam.empty(); ++depth) {
            std::vector<BeamNode> nextBeam;
            nextBeam.reserve(currentBeam.size() * std::min<std::size_t>(parts.size(), 6));

            for (const auto &node : currentBeam) {
                bool extendedAny = false;
                for (std::size_t j = 0; j < parts.size(); ++j) {
                    if (node.counts[j] >= demands[j]) continue;
                    if (useTailCondition && node.inTailPhase && !parts[j].qualifiesForTail) continue;
                    const bool markTail = useTailCondition && parts[j].qualifiesForTail;

                    bool foundBest = false;
                    std::size_t bestV = 0;
                    double bestOff = 0.0;
                    double bestUsed = std::numeric_limits<double>::infinity();
                    int bestRank = -1;

                    for (std::size_t v : segs.statesByPart[j]) {
                        const auto &tr = segs.at(node.lastState, v);
                        if (!tr.valid) continue;
                        const double step = markTail ? tr.tailStepMm : tr.stepMm;
                        const double nextOff = node.lastOffsetMm + step;
                        const double nextUsed = std::max(node.usedSpanMm, nextOff + parts[j].input.lengthMm);
                        if (nextUsed > usableBar + tol::coincident) continue;
                        if (!foundBest || nextUsed < bestUsed - tol::angleDeg ||
                            (std::abs(nextUsed - bestUsed) <= tol::angleDeg && tr.coEdgeRank > bestRank)) {
                            foundBest = true;
                            bestV = v;
                            bestOff = nextOff;
                            bestUsed = nextUsed;
                            bestRank = tr.coEdgeRank;
                        }
                    }

                    if (!foundBest) continue;
                    extendedAny = true;
                    BeamNode nxt = node;
                    nxt.lastState = bestV;
                    nxt.lastOffsetMm = bestOff;
                    nxt.usedSpanMm = bestUsed;
                    nxt.coEdgeCount += (bestRank > 0 ? 1 : 0);
                    nxt.dualValue += pi[j] + 1e-4 * static_cast<double>(bestRank);
                    nxt.inTailPhase = node.inTailPhase || markTail;
                    ++nxt.counts[j];
                    nxt.stateSeq.push_back(bestV);
                    nxt.tailSeq.push_back(markTail);
                    nextBeam.push_back(std::move(nxt));
                }
                if (!extendedAny) {
                    harvestNode(node);
                }
            }

            if (nextBeam.empty()) break;

            // Sort by highest dualValue, then smallest usedSpanMm for identical value
            std::sort(nextBeam.begin(), nextBeam.end(), [](const BeamNode &a, const BeamNode &b) {
                if (std::abs(a.dualValue - b.dualValue) > 1e-7) return a.dualValue > b.dualValue;
                if (std::abs(a.usedSpanMm - b.usedSpanMm) > 1e-5) return a.usedSpanMm < b.usedSpanMm;
                return a.counts > b.counts;
            });

            // Deduplicate by (counts, lastState) keeping best usedSpanMm using flat hash table
            std::vector<BeamNode> pruned;
            pruned.reserve(std::min(beamWidth, nextBeam.size()));
            constexpr std::size_t kHashMask = 255;
            std::array<std::vector<std::size_t>, kHashMask + 1> buckets;
            std::vector<BeamNode> acceptedAll;
            acceptedAll.reserve(nextBeam.size());
            for (auto &cand : nextBeam) {
                const std::uint64_t h = hashCountsAndState(cand.counts, cand.lastState);
                auto &bkt = buckets[static_cast<std::size_t>(h) & kHashMask];
                bool dominated = false;
                for (std::size_t exIdx : bkt) {
                    auto &ex = acceptedAll[exIdx];
                    if (ex.lastState == cand.lastState && ex.counts == cand.counts) {
                        if (ex.usedSpanMm <= cand.usedSpanMm + 1e-5) {
                            dominated = true;
                        } else {
                            ex.usedSpanMm = cand.usedSpanMm;
                        }
                        break;
                    }
                }
                if (dominated) continue;
                bkt.push_back(acceptedAll.size());
                acceptedAll.push_back(cand);
                pruned.push_back(std::move(cand));
                if (pruned.size() >= beamWidth) break;
            }
            for (std::size_t h = 0; h < std::min<std::size_t>(6, pruned.size()); ++h) {
                harvestNode(pruned[h]);
            }
            currentBeam = std::move(pruned);
        }
    };

    const std::size_t seedBeamW = (parts.size() >= 6) ? 24 : 96;
    const std::size_t cgBeamW = (parts.size() >= 6) ? 16 : 64;

    // Initial seed pricing with length-proportional weights & unit-count weights
    std::vector<double> lengthWeights(parts.size(), 0.0);
    std::vector<double> unitWeights(parts.size(), 1.0);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        lengthWeights[i] = parts[i].input.lengthMm;
    }
    for (std::size_t r = 0; r < stockRows.size(); ++r) {
        runBeamPricingForRow(r, lengthWeights, seedBeamW);
        if (parts.size() > 1) {
            runBeamPricingForRow(r, unitWeights, cgBeamW);
        }
    }

    // Build active demand row mapping
    std::vector<std::size_t> activeParts;
    std::vector<int> partToRow(parts.size(), -1);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (demands[i] > 0) {
            partToRow[i] = static_cast<int>(activeParts.size());
            activeParts.push_back(i);
        }
    }
    const HighsInt numDemandRows = static_cast<HighsInt>(activeParts.size());
    const HighsInt numStockRows = static_cast<HighsInt>(stockRows.size());
    const HighsInt totalRows = numDemandRows + numStockRows;

    auto buildLpModel = [&](bool integerVars) -> HighsLp {
        HighsLp lp;
        lp.sense_ = ObjSense::kMinimize;
        lp.num_col_ = static_cast<HighsInt>(pool.size());
        lp.num_row_ = totalRows;
        lp.col_cost_.resize(pool.size());
        lp.col_lower_.assign(pool.size(), 0.0);
        lp.col_upper_.resize(pool.size());
        lp.row_lower_.resize(static_cast<std::size_t>(totalRows), 0.0);
        lp.row_upper_.resize(static_cast<std::size_t>(totalRows), 0.0);

        for (HighsInt r = 0; r < numDemandRows; ++r) {
            const double d = static_cast<double>(demands[activeParts[static_cast<std::size_t>(r)]]);
            lp.row_lower_[static_cast<std::size_t>(r)] = d;
            lp.row_upper_[static_cast<std::size_t>(r)] = d;
        }
        for (HighsInt k = 0; k < numStockRows; ++k) {
            const HighsInt r = numDemandRows + k;
            lp.row_lower_[static_cast<std::size_t>(r)] = 0.0;
            lp.row_upper_[static_cast<std::size_t>(r)] =
                static_cast<double>(std::max(0, stockRows[static_cast<std::size_t>(k)].available));
        }

        lp.a_matrix_.format_ = MatrixFormat::kColwise;
        lp.a_matrix_.num_col_ = lp.num_col_;
        lp.a_matrix_.num_row_ = lp.num_row_;
        lp.a_matrix_.start_.clear();
        lp.a_matrix_.index_.clear();
        lp.a_matrix_.value_.clear();
        lp.a_matrix_.start_.reserve(pool.size() + 1);

        for (std::size_t p = 0; p < pool.size(); ++p) {
            const auto &pat = pool[p];
            lp.col_upper_[p] = static_cast<double>(std::max(0, stockRows[pat.stockRowIdx].available));
            lp.col_cost_[p] = stockRows[pat.stockRowIdx].lengthMm + 1e-2 -
                              1e-4 * static_cast<double>(pat.coEdgeCount);
            lp.a_matrix_.start_.push_back(static_cast<HighsInt>(lp.a_matrix_.index_.size()));
            for (HighsInt r = 0; r < numDemandRows; ++r) {
                const int cnt = pat.counts[activeParts[static_cast<std::size_t>(r)]];
                if (cnt > 0) {
                    lp.a_matrix_.index_.push_back(r);
                    lp.a_matrix_.value_.push_back(static_cast<double>(cnt));
                }
            }
            lp.a_matrix_.index_.push_back(numDemandRows + static_cast<HighsInt>(pat.stockRowIdx));
            lp.a_matrix_.value_.push_back(1.0);
        }
        lp.a_matrix_.start_.push_back(static_cast<HighsInt>(lp.a_matrix_.index_.size()));

        if (integerVars) {
            lp.integrality_.assign(pool.size(), HighsVarType::kInteger);
        }
        return lp;
    };

    // 2. Up to 5 Gilmore-Gomory LP relaxation column-generation pricing rounds
    std::vector<double> solvedColValues;
    bool certifiedIntegralByLp = false;
    double convergedLpObj = 0.0;
    bool hasConvergedLpObj = false;
    {
        Highs lpSolver;
        lpSolver.setOptionValue("output_flag", false);
        lpSolver.setOptionValue("threads", HighsInt{1});
        lpSolver.setOptionValue("parallel", "off");
        lpSolver.setOptionValue("random_seed", HighsInt{0});
        lpSolver.setOptionValue("solver", "simplex");
        lpSolver.setOptionValue("time_limit", 0.10);

        for (int cgRound = 0; cgRound < 5 && pool.size() < 1200; ++cgRound) {
            const std::size_t prevPoolSize = pool.size();
            lpSolver.setOptionValue("presolve", (pool.size() <= 256 && totalRows <= 64) ? "off" : "choose");
            if (lpSolver.passModel(buildLpModel(false)) != HighsStatus::kOk) break;
            if (lpSolver.run() != HighsStatus::kOk) break;
            const bool lpOptimal = (lpSolver.getModelStatus() == HighsModelStatus::kOptimal);
            const auto &sol = lpSolver.getSolution();
            if (sol.row_dual.size() < static_cast<std::size_t>(totalRows)) break;

            std::vector<double> dualPi(parts.size(), 0.0);
            bool anyPositiveDual = false;
            for (HighsInt r = 0; r < numDemandRows; ++r) {
                const double dualVal = std::max(0.0, sol.row_dual[static_cast<std::size_t>(r)]);
                dualPi[activeParts[static_cast<std::size_t>(r)]] = dualVal;
                if (dualVal > 1e-6) anyPositiveDual = true;
            }
            if (anyPositiveDual) {
                for (std::size_t k = 0; k < stockRows.size(); ++k) {
                    runBeamPricingForRow(k, dualPi, cgBeamW);
                }
            }
            if (!anyPositiveDual || pool.size() == prevPoolSize) {
                // Converged: if the LP relaxation optimum is already integer-feasible,
                // LP duality (z_LP* <= z_MILP*) certifies 100% global MILP optimality directly.
                if (lpOptimal && sol.col_value.size() == pool.size()) {
                    convergedLpObj = lpSolver.getInfo().objective_function_value;
                    hasConvergedLpObj = std::isfinite(convergedLpObj);
                    const bool allInt = std::all_of(
                        sol.col_value.begin(), sol.col_value.end(), [](double v) {
                            return std::isfinite(v) && v >= -1e-5 &&
                                   std::abs(v - std::round(v)) <= 1e-5;
                        });
                    if (allInt) {
                        solvedColValues = sol.col_value;
                        certifiedIntegralByLp = true;
                    }
                }
                break;
            }
        }
    }

    // 3. Solve Master MILP with deterministic HiGHS settings + FFD Warm-Start Basis when LP is fractional
    if (!certifiedIntegralByLp) {
        Highs mipSolver;
        mipSolver.setOptionValue("output_flag", false);
        mipSolver.setOptionValue("threads", HighsInt{1});
        mipSolver.setOptionValue("parallel", "off");
        mipSolver.setOptionValue("random_seed", HighsInt{0});
        mipSolver.setOptionValue("time_limit", 0.50);
        mipSolver.setOptionValue("mip_rel_gap", 0.0);
        if (pool.size() <= 128 && totalRows <= 64) {
            mipSolver.setOptionValue("mip_detect_symmetry", false);
        }

        HighsLp milpModel = buildLpModel(true);
        if (hasConvergedLpObj && stockRows.size() == 1) {
            const double maxColCost = stockRows[0].lengthMm + 1e-2;
            if (maxColCost > 1e-6) {
                const double minBarsLb = std::ceil((convergedLpObj / maxColCost) - 1e-7);
                const std::size_t stockRowPos = static_cast<std::size_t>(numDemandRows);
                if (minBarsLb > 0.0 && minBarsLb <= milpModel.row_upper_[stockRowPos] + 1e-9) {
                    milpModel.row_lower_[stockRowPos] =
                        std::min(milpModel.row_upper_[stockRowPos], minBarsLb);
                    if (!request.prioritizeUtilization) {
                        mipSolver.setOptionValue("objective_target", minBarsLb * maxColCost + 1e-3);
                    }
                }
            }
        }

        if (mipSolver.passModel(std::move(milpModel)) != HighsStatus::kOk) {
            return ffdWarmStart;
        }

        if (hasWarmStart) {
            std::vector<HighsInt> wsIndices;
            std::vector<double> wsValues;
            wsIndices.reserve(pool.size());
            wsValues.reserve(pool.size());
            for (std::size_t p = 0; p < pool.size(); ++p) {
                wsIndices.push_back(static_cast<HighsInt>(p));
                wsValues.push_back(static_cast<double>(pool[p].warmStartRepeats));
            }
            mipSolver.setSolution(static_cast<HighsInt>(wsIndices.size()), wsIndices.data(), wsValues.data());
        }

        const HighsStatus runStatus = mipSolver.run();
        if (runStatus == HighsStatus::kError) {
            return ffdWarmStart;
        }
        const HighsModelStatus modelStatus = mipSolver.getModelStatus();
        if (modelStatus != HighsModelStatus::kOptimal &&
            modelStatus != HighsModelStatus::kTimeLimit &&
            modelStatus != HighsModelStatus::kSolutionLimit) {
            return ffdWarmStart;
        }

        const auto &mipSol = mipSolver.getSolution();
        if (mipSol.col_value.size() != pool.size()) {
            return ffdWarmStart;
        }
        solvedColValues = mipSol.col_value;
    }

    // 4. Strictly verify integer feasibility, stock bounds, and strict improvement over FFD
    std::vector<int> verifyDemand(parts.size(), 0);
    std::vector<int> verifyStock(stockRows.size(), 0);
    int milpTotalBars = 0;
    double milpTotalStockLenMm = 0.0;
    int milpTotalCoEdges = 0;
    std::vector<HighsNestBarSolution> milpBars;

    for (std::size_t p = 0; p < pool.size(); ++p) {
        const double rawX = solvedColValues[p];
        if (!std::isfinite(rawX) || rawX < -1e-4) return ffdWarmStart;
        const int x = static_cast<int>(std::llround(rawX));
        if (std::abs(rawX - static_cast<double>(x)) > 1e-3) return ffdWarmStart;
        if (x == 0) continue;
        if (x < 0 || x > 9999) return ffdWarmStart;

        const auto &pat = pool[p];
        verifyStock[pat.stockRowIdx] += x;
        if (verifyStock[pat.stockRowIdx] > stockRows[pat.stockRowIdx].available) {
            return ffdWarmStart;
        }
        for (std::size_t i = 0; i < parts.size(); ++i) {
            verifyDemand[i] += pat.counts[i] * x;
        }
        milpTotalBars += x;
        milpTotalStockLenMm += static_cast<double>(x) * stockRows[pat.stockRowIdx].lengthMm;
        milpTotalCoEdges += x * pat.coEdgeCount;

        HighsNestBarSolution bar;
        bar.stockRowIdx = pat.stockRowIdx;
        bar.repeats = x;
        bar.usedSpanMm = pat.usedSpanMm;
        bar.placements = pat.placements;
        bar.counts = pat.counts;
        milpBars.push_back(std::move(bar));
    }

    for (std::size_t i = 0; i < parts.size(); ++i) {
        if (verifyDemand[i] != demands[i]) {
            return ffdWarmStart;
        }
    }
    if (milpBars.empty()) {
        return ffdWarmStart;
    }

    const bool strictlyLessStockLen = (milpTotalStockLenMm < ffdTotalStockLenMm - 1e-3);
    const bool sameLenFewerBars =
        (std::abs(milpTotalStockLenMm - ffdTotalStockLenMm) <= 1e-3) && (milpTotalBars < ffdTotalBars);
    const bool sameBarsMoreCoEdges =
        request.prioritizeUtilization &&
        (std::abs(milpTotalStockLenMm - ffdTotalStockLenMm) <= 1e-3) &&
        (milpTotalBars == ffdTotalBars) &&
        (milpTotalCoEdges > ffdTotalCoEdges);

    if (!strictlyLessStockLen && !sameLenFewerBars && !sameBarsMoreCoEdges) {
        return ffdWarmStart;
    }

    // Order emitted bars deterministically: highest utilization first, then larger repeats
    std::stable_sort(milpBars.begin(), milpBars.end(), [&](const HighsNestBarSolution &a, const HighsNestBarSolution &b) {
        const double utilA = a.usedSpanMm / std::max(1.0, stockRows[a.stockRowIdx].lengthMm);
        const double utilB = b.usedSpanMm / std::max(1.0, stockRows[b.stockRowIdx].lengthMm);
        if (std::abs(utilA - utilB) > 1e-6) return utilA > utilB;
        return a.repeats > b.repeats;
    });

    return milpBars;
}

} // namespace ltc
