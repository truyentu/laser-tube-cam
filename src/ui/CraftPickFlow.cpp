#include "DocumentController.h"
#include <compensation/CamCraftProducer.h>
#include <compensation/CamCraftCheckLead.h>
#include <compensation/CamCraftGeometry.h>
#include <toolpath/CamPathProducer.h>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
namespace ltc {
LayerImpact DocumentController::mutateCraft(const std::vector<ContourRef> &refs,const std::function<bool(ContourCraftIntent &,const ContourRef &)> &mutate) {
    if(!canUseBasicCraft())throw LayerError("Choose an available source part with cut contours");
    LayerImpact impact;if(refs.empty())return impact;
    const auto workspace=layerWorkspace();const auto token=layerToken(doc_.layerProject,workspace);
    auto before=captureSnapshot();auto proposed=doc_;
    auto source=std::find_if(proposed.library.begin(),proposed.library.end(),[&](const auto &s){return s.id==workspace.partId;});
    auto binding=std::find_if(proposed.layerProject.parts.begin(),proposed.layerProject.parts.end(),[&](const auto &p){return p.id==workspace.partId;});
    if(source==proposed.library.end()||binding==proposed.layerProject.parts.end())throw LayerError("Source part unavailable");
    for(const auto &ref:refs) {
        const auto contour=std::find_if(binding->contours.begin(),binding->contours.end(),[&](const auto &c){return c.localId==ref.localId;});
        if(ref.partId!=binding->id||ref.epoch!=binding->epoch||contour==binding->contours.end())throw LayerError("Craft contour identity changed");
        if(contour->kind==ContourKind::Mark)continue;
        const auto layer=std::find_if(proposed.layerProject.layers.begin(),proposed.layerProject.layers.end(),[&](const auto &l){return l.id==contour->layerId;});
        if(layer==proposed.layerProject.layers.end()||layer->intent!=LayerIntent::Cut)continue;
        ++impact.matched;
        auto intent=source->craft.contours.contains(ref.localId)?source->craft.contours.at(ref.localId):ContourCraftIntent{};
        const auto previous=intent;mutate(intent,ref);
        if(intent==previous)continue;
        ++impact.changed;
        if(intent==ContourCraftIntent{})source->craft.contours.erase(ref.localId);else source->craft.contours[ref.localId]=std::move(intent);
    }
    if(!impact.changed)return impact;
    if(proposed.layerProject.contentRevision==std::numeric_limits<std::uint64_t>::max()||binding->craftRevision==std::numeric_limits<std::uint64_t>::max()||camOperationId_==std::numeric_limits<std::uint64_t>::max())throw LayerError("Craft revision exhausted");
    validateCraftState(source->craft,*binding);
    ++binding->craftRevision;++proposed.layerProject.contentRevision;
    impact.parts=1;impact.affectedParts.insert(binding->id);
    for(auto &r:proposed.layerProject.results)if(std::find(r.partIds.begin(),r.partIds.end(),binding->id)!=r.partIds.end()) {
        ++impact.results;if(r.locked)++impact.locked;r.stale.insert("CraftChanged");
    }
    auto request=snapshotCam(workspace.partId);request.part.craft=source->craft;request.part.craftRevision=binding->craftRevision;
    request.token={proposed.layerProject.generation,proposed.layerProject.contentRevision};request.operationId=++camOperationId_;
    const auto generated=generateCam(request);
    if(generated.isErr())throw LayerError(generated.error().path+": "+generated.error().message);
    if(layerToken(doc_.layerProject,layerWorkspace())!=token)throw LayerError("Context changed - retry Craft");
    proposed.camCache[workspace.partId]=generated.value().cache;
    if(!undoHistory_.empty()&&(undoHistory_.back().expectedGeneration!=before.document.layerProject.generation||undoHistory_.back().expectedRevision!=before.document.layerProject.contentRevision))undoHistory_.clear();
    doc_=std::move(proposed);undoHistory_.push_back({std::move(before),workspace,doc_.layerProject.generation,doc_.layerProject.contentRevision,true});redoHistory_.clear();
    cancelCamGeneration();finishLayerCommit(impact);emit camPresentationChanged();return impact;
}
LayerImpact DocumentController::placeContourStart(const ContourRef &ref,double ratio) {
    return mutateCraft({ref},[&](auto &i,const auto &){const auto s=i.start.value_or(StartIntent{});return applyManualStart(i,ratio,s.closureMode,s.closureLengthMm);});
}
LayerImpact DocumentController::placeContourMicrojoint(const ContourRef &ref,const ManualMicrojoint &joint) {
    return mutateCraft({ref},[&](auto &i,const auto &){return applyManualMicrojoint(i,joint);});
}
namespace {
std::vector<ContourRef> selectedCraftRefs(const DocumentController &controller) {
    return controller.layerWorkspace().selected;
}

std::vector<ContourRef> allPartCutRefs(const TubeDocument &doc, const std::string &partId) {
    std::vector<ContourRef> out;
    const auto part = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                                   [&](const auto &p) { return p.id == partId; });
    if (part == doc.layerProject.parts.end()) return out;
    for (const auto &c : part->contours) {
        if (c.kind == ContourKind::Mark) continue;
        const auto lay = std::find_if(doc.layerProject.layers.begin(), doc.layerProject.layers.end(),
                                      [&](const auto &l) { return l.id == c.layerId; });
        if (lay != doc.layerProject.layers.end() && lay->intent == LayerIntent::Cut)
            out.push_back({part->id, part->epoch, c.localId});
    }
    return out;
}

std::vector<ContourRef> filterRefsByKind(const TubeDocument &doc, const std::string &partId,
                                         const std::vector<ContourRef> &refs, ContourKind desiredKind,
                                         const char *mismatchMessage) {
    if (refs.empty()) return {};
    const auto part = std::find_if(doc.layerProject.parts.begin(), doc.layerProject.parts.end(),
                                   [&](const auto &p) { return p.id == partId; });
    if (part == doc.layerProject.parts.end()) throw LayerError("Source part unavailable");
    std::vector<ContourRef> filtered;
    for (const auto &ref : refs) {
        const auto c = std::find_if(part->contours.begin(), part->contours.end(),
                                    [&](const auto &b) { return b.localId == ref.localId; });
        if (c != part->contours.end() && c->kind == desiredKind) {
            const auto lay = std::find_if(doc.layerProject.layers.begin(), doc.layerProject.layers.end(),
                                          [&](const auto &l) { return l.id == c->layerId; });
            if (lay != doc.layerProject.layers.end() && lay->intent == LayerIntent::Cut)
                filtered.push_back(ref);
        }
    }
    if (filtered.empty()) throw LayerError(mismatchMessage);
    return filtered;
}

double chartPerim(const CamProfile &profile) {
    const auto p = camProfilePerimeter(profile);
    return p.isOk() ? p.value() : 0.0;
}

Vec2 segPointAt(const ChartCurve &curve, double u) {
    if (const auto *line = std::get_if<ChartLine>(&curve)) {
        const Vec2 s{line->start.chart.xMm, line->start.chart.sMm};
        const Vec2 e{line->end.chart.xMm, line->end.chart.sMm};
        return s + (e - s) * u;
    }
    const auto &arc = std::get<ChartArc>(curve);
    const Vec2 c{arc.center.xMm, arc.center.sMm};
    const Vec2 r0{arc.start.chart.xMm - c.x, arc.start.chart.sMm - c.y};
    const double a = std::atan2(r0.y, r0.x) + arc.sweepDeg * u * M_PI / 180.0;
    const double r = arc.radiusMm > 0.0 ? arc.radiusMm : r0.length();
    return {c.x + r * std::cos(a), c.y + r * std::sin(a)};
}

double segLen(const ChartCurve &curve) {
    if (const auto *line = std::get_if<ChartLine>(&curve)) {
        return std::hypot(line->end.chart.xMm - line->start.chart.xMm,
                          line->end.chart.sMm - line->start.chart.sMm);
    }
    const auto &arc = std::get<ChartArc>(curve);
    const double r = arc.radiusMm > 0.0 ? arc.radiusMm
        : std::hypot(arc.start.chart.xMm - arc.center.xMm, arc.start.chart.sMm - arc.center.sMm);
    return r * std::abs(arc.sweepDeg) * M_PI / 180.0;
}

std::vector<Vec2> sampleContourChartPoly(const CamContourPath &cp, double perim) {
    std::vector<Vec2> pts;
    double wrapShift = 0.0;
    for (std::size_t si = 0; si < cp.segments.size(); ++si) {
        const auto &seg = cp.segments[si];
        Vec2 s0 = segPointAt(seg.curve, 0.0);
        s0.y += wrapShift;
        if (!pts.empty() && perim > 0.0) {
            const double dy = s0.y - pts.back().y;
            if (std::abs(dy) > 0.5 * perim)
                wrapShift -= std::round(dy / perim) * perim;
        }
        const int n = std::max(2, static_cast<int>(std::ceil(segLen(seg.curve) / 1.0)));
        for (int i = 0; i < n; ++i) {
            Vec2 v = segPointAt(seg.curve, static_cast<double>(i) / static_cast<double>(n));
            v.y += wrapShift;
            if (pts.empty() || (v - pts.back()).length() > tol::coincident)
                pts.push_back(v);
        }
    }
    return pts;
}

std::optional<CamFace> dominantPathFace(const CamContourPath &cp) {
    std::map<CamFace, double> lenByFace;
    for (const auto &seg : cp.segments) {
        std::optional<CamFace> f;
        if (const auto *ln = std::get_if<ChartLine>(&seg.curve)) f = ln->start.face;
        else if (const auto *ar = std::get_if<ChartArc>(&seg.curve)) f = ar->start.face;
        if (f) lenByFace[*f] += segLen(seg.curve);
    }
    std::optional<CamFace> best;
    double bestLen = -1.0;
    for (const auto &[f, l] : lenByFace) {
        if (l > bestLen) {
            bestLen = l;
            best = f;
        }
    }
    return best;
}
} // namespace

LayerImpact DocumentController::clearCraft(CraftClearKind kind) {
    auto refs = selectedCraftRefs(*this);
    if (refs.empty()) return {};
    const auto w = layerWorkspace();
    const auto source = std::find_if(doc_.library.begin(), doc_.library.end(),
                                     [&](const auto &s) { return s.id == w.partId; });
    const auto binding = std::find_if(doc_.layerProject.parts.begin(), doc_.layerProject.parts.end(),
                                      [&](const auto &p) { return p.id == w.partId; });
    if (source != doc_.library.end() && binding != doc_.layerProject.parts.end()) {
        std::set<std::string> wantedIds;
        for (const auto &r : refs) wantedIds.insert(r.localId);

        // Expand Flycut groups & Bridge partners so clearing one member never leaves an invalid orphan
        std::set<std::string> flycutGroups;
        std::set<std::string> clearedBridges;
        for (const auto &r : refs) {
            const auto it = source->craft.contours.find(r.localId);
            if (it == source->craft.contours.end()) continue;
            const auto &ci = it->second;
            if (ci.flycut && (kind == CraftClearKind::All ||
                (kind == CraftClearKind::ArcFlycut && ci.flycut->kind == FlycutKind::Arc) ||
                (kind == CraftClearKind::SquareHoleFlycut && ci.flycut->kind == FlycutKind::SquareHole))) {
                flycutGroups.insert(ci.flycut->groupId);
            }
            if (ci.bridge && (kind == CraftClearKind::All || kind == CraftClearKind::Bridge)) {
                for (const auto &lnk : ci.bridge->links) {
                    clearedBridges.insert(lnk.bridgeId);
                    wantedIds.insert(lnk.partnerLocalId);
                }
            }
        }
        if (!flycutGroups.empty()) {
            for (const auto &[cid, ci] : source->craft.contours) {
                if (ci.flycut && flycutGroups.contains(ci.flycut->groupId))
                    wantedIds.insert(cid);
            }
        }
        if (wantedIds.size() > refs.size()) {
            refs.clear();
            for (const auto &c : binding->contours) {
                if (wantedIds.contains(c.localId))
                    refs.push_back({binding->id, binding->epoch, c.localId});
            }
        }
        if (!clearedBridges.empty() && kind == CraftClearKind::All) {
            // If All is cleared on only one partner of a bridge, strip only the shared bridge links on unselected partners
            const std::set<std::string> directSelected = [&] {
                std::set<std::string> s;
                for (const auto &r : selectedCraftRefs(*this)) s.insert(r.localId);
                return s;
            }();
            return mutateCraft(refs, [&](auto &i, const auto &ref) {
                if (directSelected.contains(ref.localId) || flycutGroups.size() > 0 && i.flycut && flycutGroups.contains(i.flycut->groupId) && directSelected.contains(ref.localId)) {
                    return applyCraftClear(i, CraftClearKind::All);
                }
                bool changed = false;
                if (i.flycut && flycutGroups.contains(i.flycut->groupId)) {
                    i.flycut.reset();
                    changed = true;
                }
                if (i.bridge) {
                    const auto beforeSz = i.bridge->links.size();
                    std::erase_if(i.bridge->links, [&](const BridgeLinkSpec &l) {
                        return clearedBridges.contains(l.bridgeId);
                    });
                    if (i.bridge->links.empty()) i.bridge.reset();
                    if (!i.bridge || i.bridge->links.size() != beforeSz) changed = true;
                }
                return changed;
            });
        }
    }
    return mutateCraft(refs,[&](auto &i,const auto &){return applyCraftClear(i,kind);});
}

LayerImpact DocumentController::applyIntersectHole(IntersectHoleMode mode) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    const auto w = layerWorkspace();
    const auto rawRefs = selectedCraftRefs(*this);
    if (rawRefs.empty()) return {};
    const auto refs = filterRefsByKind(doc_, w.partId, rawRefs, ContourKind::Hole,
                                       "Intersect hole requires at least one selected Hole contour");
    return mutateCraft(refs, [&](auto &i, const auto &) {
        const IntersectHoleIntent next{mode};
        if (i.intersectHole == next) return false;
        i.intersectHole = next;
        return true;
    });
}

LayerImpact DocumentController::applyInnerContour() {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    const auto refs = selectedCraftRefs(*this);
    if (refs.empty()) return {};
    return mutateCraft(refs, [&](auto &i, const auto &) {
        const InnerContourIntent next{true};
        if (i.innerContour == next) return false;
        i.innerContour = next;
        return true;
    });
}

LayerImpact DocumentController::clearInnerContour(bool allCurrentPart) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    const auto w = layerWorkspace();
    const auto refs = allCurrentPart ? allPartCutRefs(doc_, w.partId) : selectedCraftRefs(*this);
    if (refs.empty()) return {};
    return mutateCraft(refs, [&](auto &i, const auto &) {
        return applyCraftClear(i, CraftClearKind::InnerContour);
    });
}

LayerImpact DocumentController::compensateAllSections(bool allCurrentPartWhenUnselected) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    const auto w = layerWorkspace();
    auto candidates = selectedCraftRefs(*this);
    if (candidates.empty()) {
        if (!allCurrentPartWhenUnselected) return {};
        candidates = allPartCutRefs(doc_, w.partId);
    }
    if (candidates.empty()) return {};

    // Filter to angled / non-planar Cutoff contours so perpendicular 90° ends and holes are skipped cleanly
    auto req = snapshotCam(w.partId);
    std::shared_ptr<const CamSourcePaths> rawPaths;
    if (req.cached && matchesCamInputs(*req.cached, req, true)) {
        rawPaths = req.cached->raw;
    } else {
        auto built = produceCamPaths(req.part, req.layers, req.curves, req.layerRevision);
        if (built.isErr()) throw LayerError(built.error().path + ": " + built.error().message);
        rawPaths = std::make_shared<const CamSourcePaths>(built.takeValue());
    }
    if (req.part.profile.wallMm <= tol::coincident || camIsOpenProfile(req.part.profile))
        return {};

    std::vector<ContourRef> eligible;
    for (const auto &ref : candidates) {
        const auto cIt = std::find_if(req.part.contours.begin(), req.part.contours.end(),
                                      [&](const auto &c) { return c.ref.localId == ref.localId; });
        if (cIt == req.part.contours.end() || cIt->kind != ContourKind::Cutoff) continue;
        const auto pIt = std::find_if(rawPaths->paths.begin(), rawPaths->paths.end(),
                                      [&](const auto &p) { return p.contour.localId == ref.localId; });
        if (pIt == rawPaths->paths.end() || pIt->segments.empty()) continue;
        double minX = std::numeric_limits<double>::infinity();
        double maxX = -std::numeric_limits<double>::infinity();
        for (const auto &seg : pIt->segments) {
            for (double u : {0.0, 0.5, 1.0}) {
                const double x = segPointAt(seg.curve, u).x;
                minX = std::min(minX, x);
                maxX = std::max(maxX, x);
            }
        }
        if ((maxX - minX) > tol::coincident * 5.0)
            eligible.push_back(ref);
    }
    if (eligible.empty()) return {};

    return mutateCraft(eligible, [&](auto &i, const auto &) {
        WeldseamCompensationIntent next;
        next.mode = WeldseamMode::SectionAntiInterference;
        if (i.weldseam == next && !i.splicing) return false;
        i.splicing.reset();
        i.weldseam = next;
        return true;
    });
}

LayerImpact DocumentController::applyWeldseamAvoidance(double seamAngleDeg, double seamWidthMm,
                                                       double offsetDepthMm, bool allCurrentPart) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (!std::isfinite(seamAngleDeg) || std::abs(seamAngleDeg) > 360.0 ||
        !std::isfinite(seamWidthMm) || seamWidthMm <= 0.0 || seamWidthMm > 50.0 ||
        !std::isfinite(offsetDepthMm) || offsetDepthMm < 0.0 || offsetDepthMm > 50.0) {
        throw LayerError("Invalid weldseam avoidance parameters");
    }
    const auto w = layerWorkspace();
    const auto refs = allCurrentPart ? allPartCutRefs(doc_, w.partId) : selectedCraftRefs(*this);
    if (refs.empty()) return {};
    return mutateCraft(refs, [&](auto &i, const auto &) {
        WeldseamCompensationIntent next{WeldseamMode::SeamAvoidance, seamAngleDeg, seamWidthMm, offsetDepthMm};
        if (i.weldseam == next && !i.splicing) return false;
        i.splicing.reset();
        i.weldseam = next;
        return true;
    });
}

LayerImpact DocumentController::applyMaleFemaleSplicing(SplicingKind kind, double offsetCutMm) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (!std::isfinite(offsetCutMm) || offsetCutMm < 0.0 || offsetCutMm > 50.0)
        throw LayerError("Offset cut must be between 0 and 50 mm");
    const auto w = layerWorkspace();
    const auto rawRefs = selectedCraftRefs(*this);
    if (rawRefs.empty())
        throw LayerError("Select an angled cutoff contour on a rectangular/square tube first");

    auto req = snapshotCam(w.partId);
    if (req.part.profile.kind != CamProfileKind::Rectangle && req.part.profile.kind != CamProfileKind::Square)
        throw LayerError("Male and female splicing requires a Square or Rectangular tube");

    std::shared_ptr<const CamSourcePaths> rawPaths;
    if (req.cached && matchesCamInputs(*req.cached, req, true)) {
        rawPaths = req.cached->raw;
    } else {
        auto built = produceCamPaths(req.part, req.layers, req.curves, req.layerRevision);
        if (built.isErr()) throw LayerError(built.error().path + ": " + built.error().message);
        rawPaths = std::make_shared<const CamSourcePaths>(built.takeValue());
    }

    std::vector<ContourRef> angledCutoffs;
    for (const auto &ref : rawRefs) {
        const auto cIt = std::find_if(req.part.contours.begin(), req.part.contours.end(),
                                      [&](const auto &c) { return c.ref.localId == ref.localId; });
        if (cIt == req.part.contours.end() || cIt->kind != ContourKind::Cutoff) continue;
        const auto pIt = std::find_if(rawPaths->paths.begin(), rawPaths->paths.end(),
                                      [&](const auto &p) { return p.contour.localId == ref.localId; });
        if (pIt == rawPaths->paths.end() || pIt->segments.empty()) continue;
        double minX = std::numeric_limits<double>::infinity();
        double maxX = -std::numeric_limits<double>::infinity();
        for (const auto &seg : pIt->segments) {
            for (double u : {0.0, 0.5, 1.0}) {
                const double x = segPointAt(seg.curve, u).x;
                minX = std::min(minX, x);
                maxX = std::max(maxX, x);
            }
        }
        if ((maxX - minX) > tol::coincident * 5.0)
            angledCutoffs.push_back(ref);
    }
    if (angledCutoffs.empty())
        throw LayerError("Male and female splicing requires an angled miter cutoff contour");

    return mutateCraft(angledCutoffs, [&](auto &i, const auto &) {
        const MaleFemaleSplicingIntent next{kind, offsetCutMm};
        if (i.splicing == next && !i.weldseam) return false;
        i.weldseam.reset();
        i.splicing = next;
        return true;
    });
}

LayerImpact DocumentController::applyGridCutoff(bool offsetStart, double startOffsetMm, int countX, int countY) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (!std::isfinite(startOffsetMm) || startOffsetMm < 0.0 ||
        countX < 0 || countY < 0 || (countX == 0 && countY == 0) || countX > 100 || countY > 100) {
        throw LayerError("Invalid Grid cutoff parameters");
    }
    const auto w = layerWorkspace();
    const auto rawRefs = selectedCraftRefs(*this);
    if (rawRefs.empty()) return {};
    const auto refs = filterRefsByKind(doc_, w.partId, rawRefs, ContourKind::Hole,
                                       "Grid cutoff requires at least one selected Hole contour");
    return mutateCraft(refs, [&](auto &i, const auto &) {
        CutoffChopIntent next;
        next.mode = CutoffChopMode::Grid;
        next.offsetStart = offsetStart;
        next.startOffsetMm = offsetStart ? startOffsetMm : 0.0;
        next.gridCountX = countX;
        next.gridCountY = countY;
        if (i.cutoff == next) return false;
        i.cutoff = std::move(next);
        return true;
    });
}

LayerImpact DocumentController::applyCornerCutoff(bool offsetStart, double startOffsetMm,
                                                  bool doubleLines, double distanceMm) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (!std::isfinite(startOffsetMm) || startOffsetMm < 0.0 ||
        !std::isfinite(distanceMm) || distanceMm < 0.0) {
        throw LayerError("Invalid Conner cutoff parameters");
    }
    const auto w = layerWorkspace();
    const auto rawRefs = selectedCraftRefs(*this);
    if (rawRefs.empty()) return {};
    const auto refs = filterRefsByKind(doc_, w.partId, rawRefs, ContourKind::Hole,
                                       "Conner cutoff requires at least one selected Hole contour");
    return mutateCraft(refs, [&](auto &i, const auto &) {
        CutoffChopIntent next;
        next.mode = CutoffChopMode::Corner;
        next.offsetStart = offsetStart;
        next.startOffsetMm = offsetStart ? startOffsetMm : 0.0;
        next.cornerDouble = doubleLines;
        next.cornerDistanceMm = distanceMm;
        if (i.cutoff == next) return false;
        i.cutoff = std::move(next);
        return true;
    });
}

LayerImpact DocumentController::addManualCutoffChord(const ContourRef &ref, Vec2 startChart, Vec2 endChart) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (!std::isfinite(startChart.x) || !std::isfinite(startChart.y) ||
        !std::isfinite(endChart.x) || !std::isfinite(endChart.y) ||
        (endChart - startChart).length() <= tol::coincident) {
        throw LayerError("Manual cutoff requires two distinct points across a Hole contour");
    }
    const auto w = layerWorkspace();
    const auto refs = filterRefsByKind(doc_, w.partId, {ref}, ContourKind::Hole,
                                       "Manual cutoff requires a Hole contour");
    const auto req = snapshotCam(w.partId);
    const double perim = chartPerim(req.part.profile);
    if (!camIsOpenProfile(req.part.profile) && perim > 0.0) {
        endChart.y += std::round((startChart.y - endChart.y) / perim) * perim;
    }
    if ((endChart - startChart).length() <= tol::coincident) {
        throw LayerError("Manual cutoff requires two distinct points across a Hole contour");
    }
    return mutateCraft(refs, [&](auto &i, const auto &) {
        CutoffChopIntent next = i.cutoff.value_or(CutoffChopIntent{});
        if (next.mode != CutoffChopMode::Manual) {
            next = CutoffChopIntent{};
            next.mode = CutoffChopMode::Manual;
        }
        next.manualLines.push_back({startChart, endChart});
        i.cutoff = std::move(next);
        return true;
    });
}

LayerImpact DocumentController::applyArcFlycut(double fittingAccuracyMm, double maxIntervalMm,
                                               bool sortAlongY, bool bySegment,
                                               double segmentLengthMm, bool bySurface) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (!std::isfinite(fittingAccuracyMm) || fittingAccuracyMm < 0.0001 || fittingAccuracyMm > 10.0 ||
        !std::isfinite(maxIntervalMm) || maxIntervalMm <= 0.0 ||
        (bySegment && (!std::isfinite(segmentLengthMm) || segmentLengthMm <= 0.0))) {
        throw LayerError("Selected parameters do not meet Arc flycut requirements");
    }
    const auto w = layerWorkspace();
    const auto rawRefs = selectedCraftRefs(*this);
    if (rawRefs.empty())
        throw LayerError("Select at least two circular holes for Arc flycut");
    const auto holeRefs = filterRefsByKind(doc_, w.partId, rawRefs, ContourKind::Hole,
                                           "Arc flycut requires circular Hole contours");

    auto req = snapshotCam(w.partId);
    std::shared_ptr<const CamSourcePaths> rawPaths;
    if (req.cached && matchesCamInputs(*req.cached, req, true)) {
        rawPaths = req.cached->raw;
    } else {
        auto built = produceCamPaths(req.part, req.layers, req.curves, req.layerRevision);
        if (built.isErr()) throw LayerError(built.error().path + ": " + built.error().message);
        rawPaths = std::make_shared<const CamSourcePaths>(built.takeValue());
    }
    const double perim = chartPerim(req.part.profile);

    struct HoleNode {
        ContourRef ref;
        Vec2 center{0.0, 0.0};
        double radius = 0.0;
        std::optional<CamFace> face;
    };
    std::vector<HoleNode> candidates;
    for (const auto &ref : holeRefs) {
        const auto pIt = std::find_if(rawPaths->paths.begin(), rawPaths->paths.end(),
                                      [&](const auto &p) { return p.contour.localId == ref.localId; });
        if (pIt == rawPaths->paths.end() || !pIt->closed || pIt->segments.empty()) continue;
        const auto poly = sampleContourChartPoly(*pIt, perim);
        if (poly.size() < 6) continue;

        // Check circularity: no sharp corners > 42 deg & bounded radial deviation
        double minX = 1e30, maxX = -1e30, minY = 1e30, maxY = -1e30;
        for (const auto &v : poly) {
            minX = std::min(minX, v.x); maxX = std::max(maxX, v.x);
            minY = std::min(minY, v.y); maxY = std::max(maxY, v.y);
        }
        const double spanX = maxX - minX, spanY = maxY - minY;
        if (spanX <= tol::gapClose || spanY <= tol::gapClose) continue;
        const double aspect = spanX / spanY;
        if (aspect < 0.65 || aspect > 1.55) continue;

        bool hasSharpCorner = false;
        for (std::size_t i = 0; i < poly.size(); ++i) {
            const Vec2 prev = poly[(i + poly.size() - 1) % poly.size()];
            const Vec2 curr = poly[i];
            const Vec2 next = poly[(i + 1) % poly.size()];
            const Vec2 e1 = (curr - prev), e2 = (next - curr);
            if (e1.length() <= tol::coincident * 2.0 || e2.length() <= tol::coincident * 2.0) continue;
            const double cosA = std::clamp(e1.normalized().dot(e2.normalized()), -1.0, 1.0);
            if (std::acos(cosA) * 180.0 / M_PI > 48.0) { hasSharpCorner = true; break; }
        }
        if (hasSharpCorner) continue;

        const Vec2 center{(minX + maxX) * 0.5, (minY + maxY) * 0.5};
        const double meanR = 0.25 * (spanX + spanY);
        double maxRadErr = 0.0;
        for (const auto &v : poly) {
            const double rx = (v.x - center.x) / (0.5 * spanX);
            const double ry = (v.y - center.y) / (0.5 * spanY);
            maxRadErr = std::max(maxRadErr, std::abs(std::hypot(rx, ry) - 1.0) * meanR);
        }
        if (maxRadErr > std::max(0.25, meanR * 0.12)) continue;

        const std::optional<CamFace> domFace = dominantPathFace(*pIt);
        candidates.push_back({ref, center, meanR, domFace});
    }
    if (candidates.size() < 2)
        throw LayerError("Selected contours do not meet Arc flycut requirements");

    if (!camIsOpenProfile(req.part.profile) && perim > 0.0) {
        const double refY = candidates.front().center.y;
        for (auto &c : candidates) {
            c.center.y += std::round((refY - c.center.y) / perim) * perim;
        }
    }

    double minAxial = std::numeric_limits<double>::infinity();
    for (const auto &c : candidates) minAxial = std::min(minAxial, c.center.x - c.radius);

    // Connected components respecting surface & segment band & maxIntervalMm
    const std::size_t n = candidates.size();
    std::vector<bool> visited(n, false);
    std::map<std::string, FlycutContourIntent> assigned;
    std::uint64_t nextGroupNum = doc_.nextStableId;

    for (std::size_t i = 0; i < n; ++i) {
        if (visited[i]) continue;
        std::vector<std::size_t> comp;
        std::vector<std::size_t> queue{i};
        visited[i] = true;
        const int bandI = bySegment
            ? static_cast<int>(std::floor(((candidates[i].center.x - candidates[i].radius) - minAxial) / (segmentLengthMm + 1e-6)))
            : 0;
        while (!queue.empty()) {
            const std::size_t u = queue.back();
            queue.pop_back();
            comp.push_back(u);
            for (std::size_t v = 0; v < n; ++v) {
                if (visited[v]) continue;
                if (bySurface && candidates[v].face != candidates[u].face) continue;
                if (bySegment) {
                    const int bandV = static_cast<int>(
                        std::floor(((candidates[v].center.x - candidates[v].radius) - minAxial) / (segmentLengthMm + 1e-6)));
                    if (bandV != bandI) continue;
                }
                double dy = candidates[v].center.y - candidates[u].center.y;
                if (!camIsOpenProfile(req.part.profile) && perim > 0.0)
                    dy = std::remainder(dy, perim);
                const double dist = std::hypot(candidates[v].center.x - candidates[u].center.x, dy);
                if (dist <= maxIntervalMm + 1e-2) {
                    visited[v] = true;
                    queue.push_back(v);
                }
            }
        }
        if (comp.size() < 2) continue;

        // Serpentine ordering along X (rows of constant Y) or along Y (columns of constant X)
        const double rowTol = std::max(1.0, candidates[comp.front()].radius * 0.75);
        std::sort(comp.begin(), comp.end(), [&](std::size_t a, std::size_t b) {
            const double secA = sortAlongY ? candidates[a].center.x : candidates[a].center.y;
            const double secB = sortAlongY ? candidates[b].center.x : candidates[b].center.y;
            if (std::abs(secA - secB) > rowTol) return secA < secB;
            const double priA = sortAlongY ? candidates[a].center.y : candidates[a].center.x;
            const double priB = sortAlongY ? candidates[b].center.y : candidates[b].center.x;
            return priA < priB;
        });

        // Reverse odd rows/columns for U-turn serpentine routing
        std::size_t stripeStart = 0;
        int stripeIdx = 0;
        while (stripeStart < comp.size()) {
            std::size_t stripeEnd = stripeStart + 1;
            const double refSec = sortAlongY ? candidates[comp[stripeStart]].center.x
                                             : candidates[comp[stripeStart]].center.y;
            while (stripeEnd < comp.size()) {
                const double curSec = sortAlongY ? candidates[comp[stripeEnd]].center.x
                                                 : candidates[comp[stripeEnd]].center.y;
                if (std::abs(curSec - refSec) > rowTol) break;
                ++stripeEnd;
            }
            if (stripeIdx % 2 == 1)
                std::reverse(comp.begin() + static_cast<std::ptrdiff_t>(stripeStart),
                             comp.begin() + static_cast<std::ptrdiff_t>(stripeEnd));
            stripeStart = stripeEnd;
            ++stripeIdx;
        }

        const std::string groupId = "fly-arc-" + std::to_string(nextGroupNum++);
        for (std::size_t k = 0; k < comp.size(); ++k) {
            const auto &cur = candidates[comp[k]];
            Vec2 dir = sortAlongY ? Vec2{0.0, 1.0} : Vec2{1.0, 0.0};
            if (k + 1 < comp.size()) {
                const auto &nxt = candidates[comp[k + 1]];
                Vec2 d{nxt.center.x - cur.center.x, nxt.center.y - cur.center.y};
                if (!camIsOpenProfile(req.part.profile) && perim > 0.0)
                    d.y = std::remainder(d.y, perim);
                if (d.length() > tol::coincident) dir = d.normalized();
            } else if (k > 0) {
                const auto &prv = candidates[comp[k - 1]];
                Vec2 d{cur.center.x - prv.center.x, cur.center.y - prv.center.y};
                if (!camIsOpenProfile(req.part.profile) && perim > 0.0)
                    d.y = std::remainder(d.y, perim);
                if (d.length() > tol::coincident) dir = d.normalized();
            }
            // Tangent point 90 deg right of travel direction
            const double entryDeg = std::atan2(-dir.x, dir.y) * 180.0 / M_PI;

            FlycutContourIntent fi;
            fi.kind = FlycutKind::Arc;
            fi.groupId = groupId;
            fi.sequenceIndex = static_cast<int>(k);
            fi.groupSize = static_cast<int>(comp.size());
            fi.sortAlongY = sortAlongY;
            fi.fittingAccuracyMm = fittingAccuracyMm;
            fi.maxIntervalMm = maxIntervalMm;
            fi.bySegment = bySegment;
            fi.segmentLengthMm = segmentLengthMm;
            fi.bySurface = bySurface;
            fi.entryAngleDeg = entryDeg;
            assigned[cur.ref.localId] = std::move(fi);
        }
    }

    if (assigned.empty())
        throw LayerError("Selected contours do not meet Arc flycut requirements");

    std::vector<ContourRef> targetRefs;
    for (const auto &c : candidates) {
        if (assigned.contains(c.ref.localId)) targetRefs.push_back(c.ref);
    }
    const auto impact = mutateCraft(targetRefs, [&](auto &i, const auto &ref) {
        const auto &next = assigned.at(ref.localId);
        if (i.flycut == next) return false;
        i.flycut = next;
        return true;
    });
    if (impact.changed) doc_.nextStableId = std::max(doc_.nextStableId, nextGroupNum);
    return impact;
}

LayerImpact DocumentController::applySquareFlycut(double allowableDeviationMm, bool sortAlongY,
                                                  bool bySegment, double segmentLengthMm, bool bySurface) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (!std::isfinite(allowableDeviationMm) || allowableDeviationMm < 0.001 || allowableDeviationMm > 100.0 ||
        (bySegment && (!std::isfinite(segmentLengthMm) || segmentLengthMm <= 0.0))) {
        throw LayerError("Selected parameters do not meet Square hole flycut requirements");
    }
    const auto w = layerWorkspace();
    const auto rawRefs = selectedCraftRefs(*this);
    if (rawRefs.empty())
        throw LayerError("Select at least two rectangular holes for Square hole flycut");
    const auto holeRefs = filterRefsByKind(doc_, w.partId, rawRefs, ContourKind::Hole,
                                           "Square hole flycut requires sharp rectangular Hole contours");

    auto req = snapshotCam(w.partId);
    std::shared_ptr<const CamSourcePaths> rawPaths;
    if (req.cached && matchesCamInputs(*req.cached, req, true)) {
        rawPaths = req.cached->raw;
    } else {
        auto built = produceCamPaths(req.part, req.layers, req.curves, req.layerRevision);
        if (built.isErr()) throw LayerError(built.error().path + ": " + built.error().message);
        rawPaths = std::make_shared<const CamSourcePaths>(built.takeValue());
    }
    const double perim = chartPerim(req.part.profile);

    struct RectNode {
        ContourRef ref;
        Vec2 center{0.0, 0.0};
        double minX = 0.0, maxX = 0.0, minY = 0.0, maxY = 0.0;
        std::optional<CamFace> face;
    };
    std::vector<RectNode> candidates;
    for (const auto &ref : holeRefs) {
        const auto pIt = std::find_if(rawPaths->paths.begin(), rawPaths->paths.end(),
                                      [&](const auto &p) { return p.contour.localId == ref.localId; });
        if (pIt == rawPaths->paths.end() || !pIt->closed || pIt->segments.empty()) continue;
        // Reject chamfered/filleted rectangles with ChartArc corners
        bool hasArcCorner = false;
        for (const auto &seg : pIt->segments) {
            if (std::holds_alternative<ChartArc>(seg.curve)) { hasArcCorner = true; break; }
        }
        if (hasArcCorner) continue;

        const auto poly = sampleContourChartPoly(*pIt, perim);
        if (poly.size() < 4) continue;
        double minX = 1e30, maxX = -1e30, minY = 1e30, maxY = -1e30;
        for (const auto &v : poly) {
            minX = std::min(minX, v.x); maxX = std::max(maxX, v.x);
            minY = std::min(minY, v.y); maxY = std::max(maxY, v.y);
        }
        const double spanX = maxX - minX, spanY = maxY - minY;
        if (spanX <= tol::gapClose || spanY <= tol::gapClose) continue;

        // Every sampled point must lie on one of the 4 bounding box walls (reject circles, diagonals & chamfered corners)
        bool allOnBoxWalls = true;
        const double wallTol = std::max(0.15, std::min(spanX, spanY) * 0.04);
        for (const auto &v : poly) {
            const double dx = std::min(std::abs(v.x - minX), std::abs(v.x - maxX));
            const double dy = std::min(std::abs(v.y - minY), std::abs(v.y - maxY));
            if (std::min(dx, dy) > wallTol) { allOnBoxWalls = false; break; }
        }
        if (!allOnBoxWalls) continue;

        const std::optional<CamFace> domFace = dominantPathFace(*pIt);
        candidates.push_back({ref, {(minX + maxX) * 0.5, (minY + maxY) * 0.5}, minX, maxX, minY, maxY, domFace});
    }
    if (candidates.size() < 2)
        throw LayerError("Selected contours do not meet Square hole flycut requirements");

    if (!camIsOpenProfile(req.part.profile) && perim > 0.0) {
        const double refY = candidates.front().center.y;
        for (auto &c : candidates) {
            const double yShift = std::round((refY - c.center.y) / perim) * perim;
            c.center.y += yShift;
            c.minY += yShift;
            c.maxY += yShift;
        }
    }

    double minLowerExtent = std::numeric_limits<double>::infinity();
    for (const auto &c : candidates) minLowerExtent = std::min(minLowerExtent, c.minX);

    // Partition by surface & lower-extent segment (R152)
    struct PartitionKey {
        int faceKey = 0;
        int segBand = 0;
        auto operator<=>(const PartitionKey &) const = default;
    };
    std::map<PartitionKey, std::vector<std::size_t>> partitions;
    for (std::size_t i = 0; i < candidates.size(); ++i) {
        const int fk = bySurface ? (candidates[i].face ? static_cast<int>(*candidates[i].face) : -1) : 0;
        const int sb = bySegment
            ? static_cast<int>(std::floor((candidates[i].minX - minLowerExtent) / (segmentLengthMm + 1e-6)))
            : 0;
        partitions[{fk, sb}].push_back(i);
    }

    std::map<std::string, FlycutContourIntent> assigned;
    std::uint64_t nextGroupNum = doc_.nextStableId;

    for (auto &[pkey, idxs] : partitions) {
        (void)pkey;
        if (idxs.size() < 2) continue;

        // Sort using allowableDeviationMm to group collinear stripes (R27)
        std::sort(idxs.begin(), idxs.end(), [&](std::size_t a, std::size_t b) {
            const double secA = sortAlongY ? candidates[a].minX : candidates[a].minY;
            const double secB = sortAlongY ? candidates[b].minX : candidates[b].minY;
            if (std::abs(secA - secB) > allowableDeviationMm + 1e-6) return secA < secB;
            const double priA = sortAlongY ? candidates[a].center.y : candidates[a].center.x;
            const double priB = sortAlongY ? candidates[b].center.y : candidates[b].center.x;
            return priA < priB;
        });

        std::size_t stripeStart = 0;
        int stripeIdx = 0;
        while (stripeStart < idxs.size()) {
            std::size_t stripeEnd = stripeStart + 1;
            const double refSec = sortAlongY ? candidates[idxs[stripeStart]].minX
                                             : candidates[idxs[stripeStart]].minY;
            while (stripeEnd < idxs.size()) {
                const double curSec = sortAlongY ? candidates[idxs[stripeEnd]].minX
                                                 : candidates[idxs[stripeEnd]].minY;
                if (std::abs(curSec - refSec) > allowableDeviationMm + 1e-6) break;
                ++stripeEnd;
            }
            if (stripeIdx % 2 == 1)
                std::reverse(idxs.begin() + static_cast<std::ptrdiff_t>(stripeStart),
                             idxs.begin() + static_cast<std::ptrdiff_t>(stripeEnd));
            stripeStart = stripeEnd;
            ++stripeIdx;
        }

        const std::string groupId = "fly-sq-" + std::to_string(nextGroupNum++);
        for (std::size_t k = 0; k < idxs.size(); ++k) {
            FlycutContourIntent fi;
            fi.kind = FlycutKind::SquareHole;
            fi.groupId = groupId;
            fi.sequenceIndex = static_cast<int>(k);
            fi.groupSize = static_cast<int>(idxs.size());
            fi.sortAlongY = sortAlongY;
            fi.allowableDeviationMm = allowableDeviationMm;
            fi.bySegment = bySegment;
            fi.segmentLengthMm = segmentLengthMm;
            fi.bySurface = bySurface;
            assigned[candidates[idxs[k]].ref.localId] = std::move(fi);
        }
    }

    if (assigned.empty())
        throw LayerError("Selected contours do not meet Square hole flycut requirements");

    std::vector<ContourRef> targetRefs;
    for (const auto &c : candidates) {
        if (assigned.contains(c.ref.localId)) targetRefs.push_back(c.ref);
    }
    const auto impact = mutateCraft(targetRefs, [&](auto &i, const auto &ref) {
        const auto &next = assigned.at(ref.localId);
        if (i.flycut == next) return false;
        i.flycut = next;
        return true;
    });
    if (impact.changed) doc_.nextStableId = std::max(doc_.nextStableId, nextGroupNum);
    return impact;
}

LayerImpact DocumentController::applyContourBridge(const ContourRef &a, const ContourRef &b,
                                                   Vec2 pickStart, Vec2 pickEnd,
                                                   double maxDistanceMm, double widthMm) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (a.localId == b.localId || a.partId != b.partId)
        throw LayerError("Bridge requires two distinct contours on the same part");
    if (!std::isfinite(maxDistanceMm) || maxDistanceMm <= 0.0 ||
        !std::isfinite(widthMm) || widthMm < 0.0) {
        throw LayerError("Bridge requires Max distance > 0 and Bridge width >= 0");
    }
    if (doc_.nextStableId == std::numeric_limits<std::uint64_t>::max())
        throw LayerError("Bridge ID capacity reached");

    const auto w = layerWorkspace();
    const auto req = snapshotCam(w.partId);
    const double perim = chartPerim(req.part.profile);
    if (!camIsOpenProfile(req.part.profile) && perim > 0.0 &&
        (pickEnd - pickStart).length() > tol::coincident * 5.0) {
        pickEnd.y += std::round((pickStart.y - pickEnd.y) / perim) * perim;
    }

    const std::string bridgeId = "bridge-" + std::to_string(doc_.nextStableId);
    const BridgeLinkSpec primaryLink{bridgeId, b.localId, true, pickStart, pickEnd, maxDistanceMm, widthMm};
    const BridgeLinkSpec partnerLink{bridgeId, a.localId, false, pickStart, pickEnd, maxDistanceMm, widthMm};

    const auto impact = mutateCraft({a, b}, [&](auto &i, const auto &ref) {
        if (!i.bridge) i.bridge = BridgeContourIntent{};
        i.bridge->links.push_back(ref.localId == a.localId ? primaryLink : partnerLink);
        return true;
    });
    if (impact.changed) ++doc_.nextStableId;
    return impact;
}

LayerImpact DocumentController::applyBridgeGesture(Vec2 pickStart, Vec2 pickEnd,
                                                   double maxDistanceMm, double widthMm) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    if (!std::isfinite(maxDistanceMm) || maxDistanceMm <= 0.0 ||
        !std::isfinite(widthMm) || widthMm < 0.0) {
        throw LayerError("Bridge requires Max distance > 0 and Bridge width >= 0");
    }
    const auto w = layerWorkspace();
    auto req = snapshotCam(w.partId);
    std::shared_ptr<const CamSourcePaths> curPaths;
    if (const auto cached = camPaths(w.partId)) {
        curPaths = cached;
    } else if (req.cached && matchesCamInputs(*req.cached, req, true)) {
        curPaths = req.cached->raw;
    } else {
        auto built = produceCamPaths(req.part, req.layers, req.curves, req.layerRevision);
        if (built.isErr()) throw LayerError(built.error().path + ": " + built.error().message);
        curPaths = std::make_shared<const CamSourcePaths>(built.takeValue());
    }
    const double perim = chartPerim(req.part.profile);
    if (!camIsOpenProfile(req.part.profile) && perim > 0.0) {
        pickEnd.y += std::round((pickStart.y - pickEnd.y) / perim) * perim;
    }
    if ((pickEnd - pickStart).length() <= tol::coincident * 2.0)
        throw LayerError("Pick two distinct points across two curves to bridge");

    // Find crossings / closest points of segment pickStart -> pickEnd against all eligible Cut contours
    struct HitCandidate {
        ContourRef ref;
        double gestureT = 0.0;
        double perpDist = 0.0;
        Vec2 hitPt{0.0, 0.0};
    };
    std::vector<HitCandidate> hits;
    const Vec2 g = pickEnd - pickStart;
    const double gLenSq = g.lengthSq();
    const double gLen = std::sqrt(gLenSq);

    for (const auto &c : req.part.contours) {
        if (!c.enabled || c.kind == ContourKind::Mark) continue;
        const auto lay = std::find_if(req.layers.begin(), req.layers.end(),
                                      [&](const auto &l) { return l.id == c.layerId; });
        if (lay == req.layers.end() || lay->intent != LayerIntent::Cut) continue;
        const auto pIt = std::find_if(curPaths->paths.begin(), curPaths->paths.end(),
                                      [&](const auto &p) { return p.contour.localId == c.ref.localId; });
        if (pIt == curPaths->paths.end() || pIt->segments.empty()) continue;

        auto poly = sampleContourChartPoly(*pIt, perim);
        if (poly.size() < 3) continue;
        if (!camIsOpenProfile(req.part.profile) && perim > 0.0) {
            double meanY = 0.0;
            for (const auto &v : poly) meanY += v.y;
            meanY /= static_cast<double>(poly.size());
            const double shift = std::round((0.5 * (pickStart.y + pickEnd.y) - meanY) / perim) * perim;
            for (auto &v : poly) v.y += shift;
        }

        const std::size_t edgeCount = pIt->closed ? poly.size() : (poly.size() - 1);
        double bestDist = std::numeric_limits<double>::infinity();
        double bestT = 0.5;
        Vec2 bestPt{0.0, 0.0};

        for (std::size_t i = 0; i < edgeCount; ++i) {
            const Vec2 a = poly[i], b = poly[(i + 1) % poly.size()];
            const Vec2 e = b - a;
            const double el = e.length();
            if (el <= tol::coincident) continue;
            const double det = g.x * e.y - g.y * e.x;
            if (std::abs(det) > tol::parallel * gLen * el) {
                const Vec2 ap = a - pickStart;
                const double t = (ap.x * e.y - ap.y * e.x) / det;
                const double u = (ap.x * g.y - ap.y * g.x) / det;
                if (t >= -0.05 && t <= 1.05 && u >= -0.02 && u <= 1.02) {
                    const Vec2 xPt = pickStart + g * std::clamp(t, 0.0, 1.0);
                    if (0.0 < bestDist) {
                        bestDist = 0.0;
                        bestT = std::clamp(t, 0.0, 1.0);
                        bestPt = xPt;
                    }
                }
            }
            if (bestDist > 0.0) {
                for (double sampleU : {0.0, 0.5, 1.0}) {
                    const Vec2 q = a + e * sampleU;
                    const double t = std::clamp((q - pickStart).dot(g) / gLenSq, 0.0, 1.0);
                    const Vec2 proj = pickStart + g * t;
                    const double d = (q - proj).length();
                    if (d < bestDist) {
                        bestDist = d;
                        bestT = t;
                        bestPt = q;
                    }
                }
            }
        }
        if (bestDist <= std::max(2.0, widthMm * 1.5)) {
            hits.push_back({c.ref, bestT, bestDist, bestPt});
        }
    }

    if (hits.size() < 2)
        throw LayerError("Gesture did not cross two eligible closed contours");

    std::sort(hits.begin(), hits.end(), [](const HitCandidate &a, const HitCandidate &b) {
        if (std::abs(a.perpDist - b.perpDist) > 0.5) return a.perpDist < b.perpDist;
        return a.gestureT < b.gestureT;
    });

    // Find best consecutive crossed pair within maxDistanceMm
    std::sort(hits.begin(), hits.end(), [](const HitCandidate &a, const HitCandidate &b) {
        return a.gestureT < b.gestureT;
    });
    for (std::size_t i = 0; i + 1 < hits.size(); ++i) {
        const double gap = (hits[i + 1].hitPt - hits[i].hitPt).length();
        if (gap <= maxDistanceMm + tol::roundTrip) {
            return applyContourBridge(hits[i].ref, hits[i + 1].ref, pickStart, pickEnd, maxDistanceMm, widthMm);
        }
    }
    throw LayerError("Distance between crossed curves exceeds Max bridge distance");
}

LayerImpact DocumentController::bridgeSelectedContours(double maxDistanceMm, double widthMm) {
    if (!canUseBasicCraft()) throw LayerError("Choose an available source part with cut contours");
    const auto w = layerWorkspace();
    const auto refs = selectedCraftRefs(*this);
    if (refs.size() != 2)
        throw LayerError("Select two contours to bridge directly, or click Confirm to pick two points");
    return applyContourBridge(refs[0], refs[1], {0.0, 0.0}, {0.0, 0.0}, maxDistanceMm, widthMm);
}

double DocumentController::effectivePartLengthMm(const std::string &partId) const {
    const auto src = std::find_if(doc_.library.begin(), doc_.library.end(),
                                  [&](const auto &p) { return p.id == partId; });
    if (src == doc_.library.end()) return doc_.profile.length;
    const bool hasWeldSection = std::any_of(src->craft.contours.begin(), src->craft.contours.end(),
        [](const auto &kv) {
            return kv.second.weldseam && kv.second.weldseam->mode == WeldseamMode::SectionAntiInterference;
        });
    if (!hasWeldSection) return src->profile.length;

    const auto cached = doc_.camCache.find(partId);
    if (cached != doc_.camCache.end() && cached->second && cached->second->crafted &&
        !cached->second->crafted->paths.empty()) {
        double minX = std::numeric_limits<double>::infinity();
        double maxX = -std::numeric_limits<double>::infinity();
        for (const auto &cp : cached->second->crafted->paths) {
            for (const auto &seg : cp.segments) {
                if (seg.role != CamPathRole::Cut) continue;
                for (double u : {0.0, 0.5, 1.0}) {
                    const double x = segPointAt(seg.curve, u).x;
                    minX = std::min(minX, x);
                    maxX = std::max(maxX, x);
                }
            }
        }
        if (std::isfinite(minX) && std::isfinite(maxX) && maxX > minX)
            return maxX - minX;
    }

    // Fallback before camCache warm-up (e.g. right after openProject / restoreSnapshot)
    const double tWall = src->profile.wallThickness;
    if (tWall <= tol::coincident) return src->profile.length;

    double partMinX = 0.0;
    double partMaxX = src->profile.length;
    for (const auto &f : src->features.features) {
        if (!f.isEndCut() || f.boundary3D.points.empty()) continue;
        const auto it = src->craft.contours.find(std::to_string(f.id));
        if (it == src->craft.contours.end() || !it->second.weldseam ||
            it->second.weldseam->mode != WeldseamMode::SectionAntiInterference)
            continue;
        double fMinX = 1e30, fMaxX = -1e30;
        double fMinY = 1e30, fMaxY = -1e30, fMinZ = 1e30, fMaxZ = -1e30;
        for (const auto &pt : f.boundary3D.points) {
            fMinX = std::min(fMinX, pt.x); fMaxX = std::max(fMaxX, pt.x);
            fMinY = std::min(fMinY, pt.y); fMaxY = std::max(fMaxY, pt.y);
            fMinZ = std::min(fMinZ, pt.z); fMaxZ = std::max(fMaxZ, pt.z);
        }
        const double span = fMaxX - fMinX;
        if (span <= tol::coincident * 5.0) continue;
        const double transverseSpan = std::max(tol::gapClose,
            (fMaxY - fMinY >= fMaxZ - fMinZ) ? (fMaxY - fMinY) : (fMaxZ - fMinZ));
        // Compute exact slope tan|beta| along the actual tilted cross-section axis
        const double nPts = static_cast<double>(f.boundary3D.points.size());
        double sx = 0.0, sy = 0.0, sz = 0.0;
        for (const auto &v : f.boundary3D.points) { sx += v.x; sy += v.y; sz += v.z; }
        const double mx = sx / nPts, my = sy / nPts, mz = sz / nPts;
        double syy = 0.0, szz = 0.0, syz = 0.0, sxy = 0.0, sxz = 0.0;
        for (const auto &v : f.boundary3D.points) {
            const double dy = v.y - my, dz = v.z - mz, dx = v.x - mx;
            syy += dy * dy; szz += dz * dz; syz += dy * dz;
            sxy += dx * dy; sxz += dx * dz;
        }
        double slopeMag = span / transverseSpan;
        const double det = syy * szz - syz * syz;
        if (std::abs(det) > 1e-6) {
            const double cy = (sxy * szz - sxz * syz) / det;
            const double cz = (sxz * syy - sxy * syz) / det;
            slopeMag = std::hypot(cy, cz);
        } else if (syy > szz && syy > 1e-6) {
            slopeMag = std::abs(sxy / syy);
        } else if (szz > 1e-6) {
            slopeMag = std::abs(sxz / szz);
        }
        const double trim = tWall * slopeMag;
        if (f.axialPosition <= src->profile.length * 0.5)
            partMinX = std::max(partMinX, fMinX + trim);
        else
            partMaxX = std::min(partMaxX, fMaxX - trim);
    }
    return std::max(tol::gapClose, partMaxX - partMinX);
}
LayerImpact DocumentController::moveCraft(const MoveIntent &delta) {
    return mutateCraft(selectedCraftRefs(*this),[&](auto &i,const auto &){return applyCraftMove(i,delta);});
}
LayerImpact DocumentController::reverseCraft(WindingTarget target) {
    const ReverseIntent value{target!=WindingTarget::Toggle,target};
    return mutateCraft(selectedCraftRefs(*this),[&](auto &i,const auto &){return applyCraftReverse(i,value);});
}
LayerImpact DocumentController::applyLeadOutsidePlate(double inMm,double outMm) {
    if(!std::isfinite(inMm)||!std::isfinite(outMm)||inMm<0||outMm<0)
        throw LayerError("Outside plate lead lengths must be finite and non-negative");
    return mutateCraft(selectedCraftRefs(*this),[&](auto &i,const auto &) {
        if(!i.lead)i.lead=LeadIntent{};
        if(std::abs(i.lead->outsidePlateInMm-inMm)<=1e-12&&std::abs(i.lead->outsidePlateOutMm-outMm)<=1e-12)return false;
        i.lead->outsidePlateInMm=inMm;i.lead->outsidePlateOutMm=outMm;return true;
    });
}
LayerImpact DocumentController::flipLead(bool enabled) {
    return mutateCraft(selectedCraftRefs(*this),[&](auto &i,const auto &){return applyOuterInnerFlip(i,enabled);});
}
LayerImpact DocumentController::setCraftClosure(ClosureMode mode,double lengthMm) {
    return mutateCraft(selectedCraftRefs(*this),[&](auto &i,const auto &){return applyCraftClosure(i,mode,lengthMm);});
}
bool DocumentController::checkLead(QString *error) const {
    try {
        const auto w=layerWorkspace();
        const auto source=std::find_if(doc_.library.begin(),doc_.library.end(),[&](const auto &p){return p.id==w.partId;});
        if(source==doc_.library.end())throw LayerError("Source part unavailable");
        const auto raw=doc_.camCache.find(w.partId);
        if(raw==doc_.camCache.end()||!raw->second||!raw->second->raw)throw LayerError("CAM paths are not current; Apply first");
        CamPart part=raw->second->part;
        const auto issues=checkPartLeads(part,*raw->second->raw);
        if(error) {
            if(issues.empty()) *error="Lead geometry is valid";
            else { *error=QString("%1 lead issue(s)").arg(issues.size()); for(const auto &item:issues) *error+=QString("\n%1: %2").arg(QString::fromStdString(item.contour.localId),QString::fromStdString(item.reason)); }
        }
        return true;
    } catch(const std::exception &ex) { if(error)*error=QString::fromUtf8(ex.what()); return false; }
}
bool DocumentController::autoAdjustLeads(QString *error) {
    try {
        const auto w=layerWorkspace();
        const auto found=doc_.camCache.find(w.partId);
        if(found==doc_.camCache.end()||!found->second||!found->second->raw)throw LayerError("CAM paths are not current; Apply first");
        const auto issues=checkPartLeads(found->second->part,*found->second->raw);
        if(issues.empty()){if(error)*error="No lead issues found";return true;}
        const auto adjusted=autoAdjustPartLeads(found->second->part,*found->second->raw);
        if(adjusted.isErr())throw LayerError(adjusted.error().message);
        std::map<std::string,std::optional<LeadIntent>> desired;
        for(const auto &item:issues) desired[item.contour.localId]=adjusted.value().craft.contours.at(item.contour.localId).lead;
        std::vector<ContourRef> refs=w.selected;
        if(refs.empty())for(const auto &item:issues)refs.push_back(item.contour);
        const auto impact=mutateCraft(refs,[&](auto &intent,const auto &ref){
            const auto it=desired.find(ref.localId);if(it==desired.end()||intent.lead==it->second)return false;intent.lead=it->second;return true;});
        if(error)*error=impact.changed?QString("Adjusted %1 lead contour(s)").arg(impact.changed):QString("No selected lead changed");
        return true;
    } catch(const std::exception &ex) {if(error)*error=QString::fromUtf8(ex.what());return false;}
}
}
