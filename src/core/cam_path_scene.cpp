#include "cam_path_scene.h"

#include "cam_path_sampling.h"
#include "cam_path_validation.h"
#include "cam_surface.h"
#include "process_differentiation.h"
#include "tolerances.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <set>

namespace ltc {
namespace {
using Check = Result<bool, CamPathError>;

CamPathError error(CamPathIssue code, std::string path, const char *message) {
    return {code, std::move(path), message};
}

Check checkLayers(const CamPart& part, const std::vector<CamLayer> &layers,
                  const CamSourcePaths &raw, const CamSourcePaths &crafted) {
    if (layers.size() != 8)
        return Check::err(error(CamPathIssue::InvalidIdentity, "/layers",
                                "Current scene requires the fixed eight-layer catalogue"));
    std::set<LayerId> ids;
    for (const auto &layer : layers) {
        if (!isValidStableId(layer.id) || !ids.insert(layer.id).second ||
            (layer.intent != LayerIntent::Cut && layer.intent != LayerIntent::Engrave))
            return Check::err(error(CamPathIssue::InvalidIdentity, "/layers",
                                    "Layer catalogue contains an invalid or duplicate identity"));
    }
    for (const auto *paths : {&raw, &crafted}) {
        for (const auto &path : paths->paths) {
            const auto contour = std::find_if(part.contours.begin(), part.contours.end(),
                [&](const auto& c) { return c.ref == path.contour; });
            const auto layer = std::find_if(layers.begin(), layers.end(),
                [&](const auto& l) { return l.id == path.layerId; });
            if (!ids.contains(path.layerId) || contour == part.contours.end() ||
                contour->layerId != path.layerId || layer->intent != path.intent)
                return Check::err(error(CamPathIssue::InvalidIdentity, "/paths/layerId",
                                        "Path layer or intent differs from its assigned current layer"));
        }
    }
    return Check::ok(true);
}

Check checkIdentity(const CamPart &part, const CamSourcePaths &paths,
                    bool raw, const CamSourcePaths &crafted) {
    if (paths.partId != part.id || paths.stamp.partId != part.id ||
        paths.stamp.topologyEpoch != part.topologyEpoch || paths.profile != part.profile)
        return Check::err(error(CamPathIssue::StaleInput, "/paths/stamp",
                                "Path source does not belong to the current part"));
    if (paths.layerRevision != crafted.layerRevision)
        return Check::err(error(CamPathIssue::StaleInput, "/paths/layerRevision",
                                "Path layer revision is stale"));
    if (paths.sourceDigest != crafted.sourceDigest ||
        (part.source.kind == CamSourceKind::Parametric && paths.sourceDigest) ||
        (part.source.kind != CamSourceKind::Parametric &&
            (!paths.sourceDigest || paths.sourceDigest->size() != 64 ||
             !std::all_of(paths.sourceDigest->begin(), paths.sourceDigest->end(),
                [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); }))))
        return Check::err(error(CamPathIssue::InvalidIdentity, "/paths/sourceDigest",
                                "Raw and crafted provenance do not identify the same source"));
    if (raw && paths.stamp.geometryRevision != part.geometryRevision)
        return Check::err(error(CamPathIssue::StaleInput, "/paths/stamp/geometryRevision",
                                "Raw geometry revision is stale"));
    if (raw && paths.stamp.demand <= 0)
        return Check::err(error(CamPathIssue::InvalidIdentity, "/paths/stamp/demand",
                                "Raw demand stamp is invalid"));
    if (!raw && (paths.stamp.geometryRevision != part.geometryRevision ||
                 paths.stamp.demand != part.demand ||
                 paths.stamp.craftRevision != part.craftRevision))
        return Check::err(error(CamPathIssue::StaleInput, "/crafted/stamp",
                                "Crafted path is not for the current authoring revision"));
    if (raw && paths.producerSignature != "g4-raw-chart-v1/bounded-xyz-v1")
        return Check::err(error(CamPathIssue::UnsupportedProducer, "/raw/producerSignature",
                                "Expected the checked raw path producer"));
    if (!raw && paths.producerSignature != "g4-raw-chart-v1/bounded-xyz-v1" &&
        paths.producerSignature != "g4-craft-chart-v1")
        return Check::err(error(CamPathIssue::UnsupportedProducer, "/crafted/producerSignature",
                                "Unsupported crafted path producer"));
    return Check::ok(true);
}

Check checkCoverage(const CamPart &part, const CamSourcePaths &paths, bool raw) {
    std::set<std::string> expected, seen, inventory;
    std::vector<std::string> expectedIds;
    for (const auto &contour : part.contours) {
        if (contour.ref.partId != part.id || contour.ref.epoch != part.topologyEpoch ||
            !isValidStableId(contour.ref.localId) || !inventory.insert(contour.ref.localId).second)
            return Check::err(error(CamPathIssue::InvalidIdentity, "/part/contours",
                                    "Part contains an invalid qualified contour"));
        if (contour.enabled) expected.insert(contour.ref.localId);
        expectedIds.push_back(contour.ref.localId);
    }
    if (paths.stamp.contourIds != expectedIds)
        return Check::err(error(CamPathIssue::StaleInput, "/paths/stamp/contourIds",
                                "Path inventory stamp differs from the current part"));
    for (const auto &path : paths.paths) {
        if (path.contour.partId != part.id || path.contour.epoch != part.topologyEpoch ||
            !expected.contains(path.contour.localId) || !seen.insert(path.contour.localId).second)
            return Check::err(error(CamPathIssue::InvalidIdentity, "/paths/contour",
                                    "Path contains a foreign or duplicate contour"));
        if (path.segments.empty())
            return Check::err(error(CamPathIssue::MissingPath, "/paths/segments",
                                    "Enabled contour has no path segments"));
        for (const auto &segment : path.segments) {
            const bool knownRole = segment.role == CamPathRole::Cut || segment.role == CamPathRole::Engrave ||
                segment.role == CamPathRole::LeadIn || segment.role == CamPathRole::LeadOut || segment.role == CamPathRole::MicrojointGap;
            if (!knownRole || (segment.role == CamPathRole::Engrave && path.intent != LayerIntent::Engrave) ||
                (segment.role != CamPathRole::Engrave && path.intent == LayerIntent::Engrave))
                return Check::err(error(CamPathIssue::InvalidGeometry, "/paths/role",
                                        "Path role does not match its process intent"));
            const auto valid = validateChartCurve(paths.profile, segment.curve);
            if (valid.isErr()) return valid;
            if (segment.sourceKey.empty())
                return Check::err(error(CamPathIssue::InvalidIdentity, "/paths/sourceKey",
                                        "Path segment is missing source provenance"));
            if (raw && segment.role != (path.intent == LayerIntent::Cut ? CamPathRole::Cut
                                                                         : CamPathRole::Engrave))
                return Check::err(error(CamPathIssue::InvalidGeometry, "/raw/role",
                                        "Raw path contains a crafted role"));
        }
    }
    if (seen != expected)
        return Check::err(error(CamPathIssue::MissingPath, "/paths",
                                "Path coverage is incomplete for the current part"));
    return Check::ok(true);
}

Result<std::size_t, CamPathError> countPaths(const CamSourcePaths &paths,
                                             LayerIntent fallback, std::size_t limit) {
    using Out = Result<std::size_t, CamPathError>;
    std::size_t total = 0;
    for (const auto &path : paths.paths) {
        for (const auto &segment : path.segments) {
            const auto count = countCamSegmentSamples(paths.profile, segment,
                                                       path.intent == LayerIntent::Cut ||
                                                       path.intent == LayerIntent::Engrave
                                                           ? path.intent
                                                           : fallback,
                                                       limit - total);
            if (count.isErr()) return Out::err(count.error());
            if (count.value() > limit - total)
                return Out::err(error(CamPathIssue::LimitExceeded, "/scene",
                                      "Scene sample budget exceeded"));
            total += count.value();
        }
    }
    return Out::ok(total);
}
} // namespace

Result<CamPathScene, CamPathError> buildCamPathScene(
    const CamPart &part, const std::vector<CamLayer> &layers,
    const CamSourcePaths &raw, const CamSourcePaths &crafted,
    std::size_t maxSamples,
    const ProcessLabelsConfig *processLabels) {
    using Out = Result<CamPathScene, CamPathError>;
    const auto layerCheck = checkLayers(part, layers, raw, crafted);
    if (layerCheck.isErr()) return Out::err(layerCheck.error());
    const auto rawIdentity = checkIdentity(part, raw, true, crafted);
    if (rawIdentity.isErr()) return Out::err(rawIdentity.error());
    const auto craftedIdentity = checkIdentity(part, crafted, false, crafted);
    if (craftedIdentity.isErr()) return Out::err(craftedIdentity.error());
    if (raw.stamp.topologyEpoch != crafted.stamp.topologyEpoch ||
        raw.stamp.geometryRevision != crafted.stamp.geometryRevision ||
        raw.stamp.contourIds != crafted.stamp.contourIds || raw.profile != crafted.profile)
        return Out::err(error(CamPathIssue::StaleInput, "/paths/stamp",
                              "Raw and crafted paths do not share the current source identity"));
    const auto rawCoverage = checkCoverage(part, raw, true);
    if (rawCoverage.isErr()) return Out::err(rawCoverage.error());
    const auto craftedCoverage = checkCoverage(part, crafted, false);
    if (craftedCoverage.isErr()) return Out::err(craftedCoverage.error());
    const auto rawCount = countPaths(raw, LayerIntent::Cut, maxSamples);
    if (rawCount.isErr()) return Out::err(rawCount.error());
    if (rawCount.value() > maxSamples)
        return Out::err(error(CamPathIssue::LimitExceeded, "/scene",
                              "Raw scene sample budget exceeded"));
    const auto craftedCount = countPaths(crafted, LayerIntent::Cut,
                                         maxSamples - rawCount.value());
    if (craftedCount.isErr()) return Out::err(craftedCount.error());
    CamPathScene scene;
    scene.partId = part.id;
    scene.stamp = crafted.stamp;
    scene.layers = layers;
    for (const auto& contour : part.contours) {
        if (!contour.groupTag.empty()) {
            scene.groupTags.emplace(contour.ref, contour.groupTag);
        }
        const auto intent = part.craft.contours.find(contour.ref.localId);
        if (contour.enabled && contour.kind != ContourKind::Mark &&
            intent != part.craft.contours.end() &&
            ((intent->second.compensation && (intent->second.compensation->allowExtended ||
              std::abs(intent->second.compensation->distance) > tol::coincident)) ||
             (intent->second.move && (std::abs(intent->second.move->dxMm)>tol::coincident ||
                                     std::abs(intent->second.move->dyMm)>tol::coincident)) ||
             intent->second.innerContour.has_value() ||
             intent->second.intersectHole.has_value() ||
             intent->second.weldseam.has_value() ||
             intent->second.splicing.has_value()))
            scene.compensationReferences.insert(contour.ref);
    }
    std::map<ContourRef, Vec3> intersectDisplayNormals;
    for (const auto &path : crafted.paths) {
        const auto intentIt = part.craft.contours.find(path.contour.localId);
        if (intentIt == part.craft.contours.end() || !intentIt->second.intersectHole) continue;
        Vec3 sumN{0.0, 0.0, 0.0};
        for (const auto &seg : path.segments) {
            std::visit([&](const auto &c) {
                sumN = sumN + c.start.normalLocal + c.end.normalLocal;
            }, seg.curve);
        }
        const auto mode = intentIt->second.intersectHole->mode;
        Vec3 dir{0.0, 1.0, 0.0};
        if (mode == IntersectHoleMode::Vertical) {
            dir = {0.0, sumN.y >= 0.0 ? 1.0 : -1.0, 0.0};
        } else if (mode == IntersectHoleMode::Horizontal) {
            dir = {0.0, 0.0, sumN.z >= 0.0 ? 1.0 : -1.0};
        } else {
            Vec3 trans{0.0, sumN.y, sumN.z};
            dir = trans.length() > 1e-6 ? trans.normalized() : Vec3{0.0, 1.0, 0.0};
        }
        intersectDisplayNormals[path.contour] = dir;
    }
    const auto hasCutLayer2 = std::any_of(layers.begin(), layers.end(), [](const CamLayer &l) {
        return l.id == layerId(2) && l.intent == LayerIntent::Cut;
    });
    const bool autoHBeamRootLayer2 =
        hasCutLayer2 &&
        (part.profile.kind == CamProfileKind::HBeam || part.profile.kind == CamProfileKind::TSteel) &&
        camOpenWebFilletRadiusMm(part.profile) > 0.0 &&
        !part.source.appliedProcessLabels.has_value();
    const double hBeamRootHalfZ = autoHBeamRootLayer2
        ? 0.5 * hBeamRootZoneWidthMm(part.profile, processLabels ? *processLabels : ProcessLabelsConfig{}, true)
        : 0.0;
    const auto splitSegmentByFlangeRoot = [&](const std::vector<SurfaceValue> &nodes,
                                              const std::vector<Vec3> &perNodeNormals,
                                              double halfZ)
        -> std::vector<std::tuple<std::vector<SurfaceValue>, std::vector<Vec3>, bool>> {
        using Piece = std::tuple<std::vector<SurfaceValue>, std::vector<Vec3>, bool>;
        std::vector<Piece> out;
        if (nodes.size() < 2 || halfZ <= 1e-4) return out;
        const bool hasPN = perNodeNormals.size() == nodes.size();
        const auto normVec = [](Vec3 v) -> Vec3 {
            v.x = 0.0;
            const double len = std::hypot(v.y, v.z);
            return len > 1e-12 ? Vec3{0.0, v.y / len, v.z / len} : Vec3{0.0, 1.0, 0.0};
        };
        const auto lerpNode = [&](const SurfaceValue &a, const SurfaceValue &b, double t) -> SurfaceValue {
            SurfaceValue v;
            v.position = a.position + (b.position - a.position) * t;
            v.normal = normVec(a.normal + (b.normal - a.normal) * t);
            v.aDeg = std::lerp(a.aDeg, b.aDeg, t);
            return v;
        };
        const auto appendSub = [&](const SurfaceValue &pA, const SurfaceValue &pB,
                                   const Vec3 &nA, const Vec3 &nB, bool inRoot) {
            if ((pB.position - pA.position).length() < 1e-6) return;
            if (!out.empty() && std::get<2>(out.back()) == inRoot &&
                (std::get<0>(out.back()).back().position - pA.position).length() <= 1e-5) {
                std::get<0>(out.back()).push_back(pB);
                if (hasPN) std::get<1>(out.back()).push_back(nB);
            } else {
                std::vector<SurfaceValue> ns{pA, pB};
                std::vector<Vec3> pns;
                if (hasPN) pns = {nA, nB};
                out.emplace_back(std::move(ns), std::move(pns), inRoot);
            }
        };
        for (std::size_t i = 1; i < nodes.size(); ++i) {
            const SurfaceValue &a = nodes[i - 1];
            const SurfaceValue &b = nodes[i];
            const Vec3 na = hasPN ? perNodeNormals[i - 1] : Vec3{0.0, 1.0, 0.0};
            const Vec3 nb = hasPN ? perNodeNormals[i] : Vec3{0.0, 1.0, 0.0};
            const double za = a.position.z;
            const double zb = b.position.z;
            const double dz = zb - za;
            std::vector<double> cuts{0.0, 1.0};
            if (std::abs(dz) > 1e-9) {
                for (double bound : {-halfZ, halfZ}) {
                    const double t = (bound - za) / dz;
                    if (t > 1e-7 && t < 1.0 - 1e-7) cuts.push_back(t);
                }
            }
            std::sort(cuts.begin(), cuts.end());
            for (std::size_t k = 1; k < cuts.size(); ++k) {
                const double t0 = cuts[k - 1], t1 = cuts[k];
                if (t1 - t0 <= 1e-8) continue;
                const double zMid = za + dz * (0.5 * (t0 + t1));
                const bool inRoot = std::abs(zMid) <= halfZ + 1e-6;
                const SurfaceValue pA = (t0 <= 1e-9) ? a : lerpNode(a, b, t0);
                const SurfaceValue pB = (t1 >= 1.0 - 1e-9) ? b : lerpNode(a, b, t1);
                const Vec3 pNa = hasPN ? ((t0 <= 1e-9) ? na : normVec(na + (nb - na) * t0)) : Vec3{};
                const Vec3 pNb = hasPN ? ((t1 >= 1.0 - 1e-9) ? nb : normVec(na + (nb - na) * t1)) : Vec3{};
                appendSub(pA, pB, pNa, pNb, inRoot);
            }
        }
        return out;
    };
    const auto append = [&](const CamSourcePaths &paths, bool rawReference) -> Check {
        for (const auto &path : paths.paths) {
            const auto contourIt = std::find_if(part.contours.begin(), part.contours.end(),
                [&](const auto &c) { return c.ref == path.contour; });
            const bool isCutoffContour = (contourIt != part.contours.end() && contourIt->kind == ContourKind::Cutoff);
            const auto normIt = intersectDisplayNormals.find(path.contour);
            const std::optional<Vec3> overrideNormal =
                (!rawReference && normIt != intersectDisplayNormals.end())
                    ? std::optional<Vec3>{normIt->second}
                    : std::nullopt;
            for (const auto &segment : path.segments) {
                const auto sampled = sampleCamSegment(paths.profile, segment, path.intent,
                                                      maxSamples - scene.segments.size());
                if (sampled.isErr()) return Check::err(sampled.error());
                const bool cyanProc = !rawReference &&
                    (segment.sourceKey.find(":cutoff_chop:") != std::string::npos ||
                     segment.sourceKey.find(":flycut_cut:") != std::string::npos);
                const bool cyanLnk = !rawReference &&
                    (segment.sourceKey.find(":cutoff_link:") != std::string::npos ||
                     segment.sourceKey.find(":flycut_link:") != std::string::npos);
                std::optional<LayerId> segLayerOv;
                if (!rawReference) {
                    const auto tagPos = segment.sourceKey.find(":pclayer=");
                    if (tagPos != std::string::npos) {
                        const std::size_t valStart = tagPos + 9;
                        const std::size_t valEnd = segment.sourceKey.find(':', valStart);
                        const std::string cand = segment.sourceKey.substr(
                            valStart, valEnd == std::string::npos ? std::string::npos : (valEnd - valStart));
                        if (std::any_of(layers.begin(), layers.end(), [&](const auto &l) { return l.id == cand; })) {
                            segLayerOv = cand;
                        }
                    }
                }
                std::optional<Vec3> effOverrideNormal = overrideNormal;
                if (!rawReference && !effOverrideNormal) {
                    if (segment.sourceKey.find(":pcinorm_v+") != std::string::npos) effOverrideNormal = Vec3{0.0, 1.0, 0.0};
                    else if (segment.sourceKey.find(":pcinorm_v-") != std::string::npos) effOverrideNormal = Vec3{0.0, -1.0, 0.0};
                    else if (segment.sourceKey.find(":pcinorm_h+") != std::string::npos) effOverrideNormal = Vec3{0.0, 0.0, 1.0};
                    else if (segment.sourceKey.find(":pcinorm_h-") != std::string::npos) effOverrideNormal = Vec3{0.0, 0.0, -1.0};
                    else if (const auto apos = segment.sourceKey.find(":pcinorm_a="); apos != std::string::npos) {
                        const std::size_t vs = apos + 11;
                        const std::size_t ve = segment.sourceKey.find(':', vs);
                        const std::string sub = segment.sourceKey.substr(vs, ve == std::string::npos ? std::string::npos : (ve - vs));
                        try {
                            const double rad = (std::stod(sub) * 1e-3) * std::numbers::pi / 180.0;
                            effOverrideNormal = Vec3{0.0, std::cos(rad), std::sin(rad)};
                        } catch (...) {}
                    }
                }
                std::vector<Vec3> perNodeNormals;
                if (!rawReference && !effOverrideNormal && part.source.contourVectors &&
                    !part.source.contourVectors->nodes.empty()) {
                    const auto &vpNodes = part.source.contourVectors->nodes;
                    std::vector<ContourVectorNode> sorted = vpNodes;
                    std::sort(sorted.begin(), sorted.end(), [](const auto &a, const auto &b) { return a.sRatio < b.sRatio; });
                    const bool isOpen = camIsOpenProfile(paths.profile);
                    perNodeNormals.reserve(sampled.value().nodes.size());
                    for (const auto &ndVal : sampled.value().nodes) {
                        if (isOpen) {
                            perNodeNormals.push_back(
                                evaluateOpenProfileVectorNormal(paths.profile, *part.source.contourVectors,
                                                                ndVal.position, ndVal.normal));
                            continue;
                        }
                        double ratio = std::fmod(ndVal.aDeg / 360.0, 1.0);
                        if (ratio < 0.0) ratio += 1.0;
                        double interpDeg = sorted.front().angleDeg;
                        if (sorted.size() == 1) {
                            interpDeg = sorted.front().angleDeg;
                        } else {
                            bool bracketed = false;
                            for (std::size_t k = 1; k < sorted.size(); ++k) {
                                if (ratio >= sorted[k - 1].sRatio && ratio <= sorted[k].sRatio) {
                                    const double span = sorted[k].sRatio - sorted[k - 1].sRatio;
                                    const double t = span > 1e-9 ? (ratio - sorted[k - 1].sRatio) / span : 0.0;
                                    const double dAng = std::remainder(sorted[k].angleDeg - sorted[k - 1].angleDeg, 360.0);
                                    interpDeg = sorted[k - 1].angleDeg + dAng * t;
                                    bracketed = true;
                                    break;
                                }
                            }
                            if (!bracketed) {
                                const auto &lastN = sorted.back();
                                const auto &firstN = sorted.front();
                                const double span = (1.0 - lastN.sRatio) + firstN.sRatio;
                                const double dist = ratio >= lastN.sRatio ? (ratio - lastN.sRatio) : (1.0 - lastN.sRatio + ratio);
                                const double t = span > 1e-9 ? dist / span : 0.0;
                                const double dAng = std::remainder(firstN.angleDeg - lastN.angleDeg, 360.0);
                                interpDeg = lastN.angleDeg + dAng * t;
                            }
                        }
                        const double rad = interpDeg * std::numbers::pi / 180.0;
                        perNodeNormals.push_back(Vec3{0.0, std::cos(rad), std::sin(rad)});
                    }
                }
                const auto segFace = std::visit([](const auto &c) { return c.start.face; }, segment.curve);
                const bool splitForHBeamRoot = autoHBeamRootLayer2 && !rawReference &&
                    isCutoffContour && path.layerId == layerId(1) &&
                    segment.role == CamPathRole::Cut && !segLayerOv.has_value() &&
                    !cyanProc && !cyanLnk &&
                    (segFace == CamFace::Top || segFace == CamFace::Bottom);
                if (splitForHBeamRoot) {
                    auto pieces = splitSegmentByFlangeRoot(sampled.value().nodes, perNodeNormals, hBeamRootHalfZ);
                    if (!pieces.empty()) {
                        for (auto &[subNodes, subPerNodeN, inRoot] : pieces) {
                            scene.segments.push_back({path.contour, path.layerId, segment.role,
                                                      rawReference, cyanProc, cyanLnk,
                                                      effOverrideNormal, std::move(subNodes),
                                                      inRoot ? std::optional<LayerId>{layerId(2)} : segLayerOv,
                                                      std::move(subPerNodeN)});
                        }
                        continue;
                    }
                }
                scene.segments.push_back({path.contour, path.layerId, segment.role,
                                          rawReference, cyanProc, cyanLnk,
                                          effOverrideNormal, sampled.value().nodes,
                                          segLayerOv, std::move(perNodeNormals)});
            }
        }
        return Check::ok(true);
    };
    const auto rawAppend = append(raw, true);
    if (rawAppend.isErr()) return Out::err(rawAppend.error());
    const auto craftedAppend = append(crafted, false);
    if (craftedAppend.isErr()) return Out::err(craftedAppend.error());
    return Out::ok(std::move(scene));
}
} // namespace ltc
