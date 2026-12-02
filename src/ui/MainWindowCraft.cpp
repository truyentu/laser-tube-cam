#include "MainWindow.h"
#include <compensation/CamCraftProducer.h>
#include <toolpath/CamContourPointPicker.h>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <limits>
namespace ltc {
namespace {
Vec2 projectWorldToChart(const CamProfile &profile, const Vec3 &pt) {
    const auto perimRes = camProfilePerimeter(profile);
    const double perim = perimRes.isOk() ? perimRes.value() : 0.0;
    const double axMax = axialEnvelopeMaxMm(profile);
    const double xClamped = std::clamp(pt.x, 0.0, axMax);
    if (perim <= 0.0) return {xClamped, 0.0};

    auto evalPos = [&](double s) -> Result<SurfaceValue, CamPathError> {
        auto r = evaluateCamSurface(profile, {xClamped, s}, std::nullopt);
        if (r.isOk()) return r;
        for (CamFace f : {CamFace::Top, CamFace::Right, CamFace::Bottom, CamFace::Left}) {
            r = evaluateCamSurface(profile, {xClamped, s}, f);
            if (r.isOk()) return r;
        }
        return r;
    };

    double bestS = 0.0;
    double bestDistSq = std::numeric_limits<double>::infinity();
    constexpr int kCoarse = 240;
    for (int i = 0; i < kCoarse; ++i) {
        const double s = perim * static_cast<double>(i) / static_cast<double>(kCoarse);
        const auto sv = evalPos(s);
        if (sv.isErr()) continue;
        const double d2 = (sv.value().position - pt).lengthSq();
        if (d2 < bestDistSq) {
            bestDistSq = d2;
            bestS = s;
        }
    }

    double step = perim / static_cast<double>(kCoarse);
    for (int iter = 0; iter < 24; ++iter) {
        for (double dir : {-1.0, 1.0}) {
            double candS = bestS + dir * step;
            if (!camIsOpenProfile(profile)) {
                candS = std::fmod(candS, perim);
                if (candS < 0.0) candS += perim;
            } else {
                candS = std::clamp(candS, 0.0, perim);
            }
            const auto sv = evalPos(candS);
            if (sv.isOk()) {
                const double d2 = (sv.value().position - pt).lengthSq();
                if (d2 < bestDistSq) {
                    bestDistSq = d2;
                    bestS = candS;
                }
            }
        }
        step *= 0.5;
    }
    return {xClamped, bestS};
}
} // namespace

void MainWindow::setupCraftPicking() {
    connect(viewer_,&TubeViewerWidget::craftPointPicked,this,[this](const Vec3 &point,const std::optional<ContourRef> &preferred,double width,bool moveStart) {
        if(!controller_->canUseBasicCraft()){viewer_->setCraftPickMode(CraftPickMode::None);return;}
        const auto presentation=controller_->camPathPresentation();
        if(!presentation.available()||!presentation.cache||!presentation.cache->raw)return;
        auto referencePart=presentation.cache->part;
        const bool includeStart=viewer_->craftPickMode()!=CraftPickMode::StartPick;
        for(auto &[id,intent]:referencePart.craft.contours) {
            intent.lead.reset();
            intent.microjoint.reset();
            if(!includeStart)intent.start.reset();
        }
        const auto reference=applyCamCraft(referencePart,*presentation.cache->raw);
        if(reference.isErr()) { appendLog(QString::fromStdString(reference.error().message)); return; }
        const auto hit=projectPointToCamContours(referencePart,reference.value(),point,viewer_->craftPickToleranceMm(),preferred);
        if(!hit){appendLog("Click a cut contour within the picking tolerance");return;}
        try {
            if(viewer_->craftPickMode()==CraftPickMode::StartPick)controller_->placeContourStart(hit->contour,hit->normalizedRatio);
            else if(viewer_->craftPickMode()==CraftPickMode::MicrojointPick)controller_->placeContourMicrojoint(hit->contour,{hit->normalizedRatio,width,moveStart});
        }catch(const LayerError &error){appendLog(QString::fromUtf8(error.what()));}
    });

    connect(viewer_, &TubeViewerWidget::craftSegmentPicked, this,
            [this](CraftPickMode mode, const Vec3 &startPt, const std::optional<ContourRef> &startRef,
                   const Vec3 &endPt, const std::optional<ContourRef> &endRef) {
        if (!controller_->canUseBasicCraft()) {
            viewer_->setCraftPickMode(CraftPickMode::None);
            return;
        }
        const auto presentation = controller_->camPathPresentation();
        if (!presentation.available() || !presentation.cache || !presentation.cache->crafted) return;
        const auto &part = presentation.cache->part;
        const auto perimRes = camProfilePerimeter(part.profile);
        const double perim = perimRes.isOk() ? perimRes.value() : 0.0;
        const Vec2 chartStart = projectWorldToChart(part.profile, startPt);
        Vec2 chartEnd = projectWorldToChart(part.profile, endPt);
        if (!camIsOpenProfile(part.profile) && perim > 0.0) {
            chartEnd.y += std::round((chartStart.y - chartEnd.y) / perim) * perim;
        }
        try {
            if (mode == CraftPickMode::ManualCutoffPick) {
                auto isHoleRef = [&](const std::optional<ContourRef> &r) -> bool {
                    if (!r) return false;
                    const auto it = std::find_if(part.contours.begin(), part.contours.end(),
                                                 [&](const auto &c) { return c.ref.localId == r->localId; });
                    return it != part.contours.end() && it->kind == ContourKind::Hole && it->enabled;
                };
                std::optional<ContourRef> target = isHoleRef(startRef) ? startRef
                                                 : (isHoleRef(endRef) ? endRef : std::nullopt);
                if (!target) {
                    // Check if segment chartStart -> chartEnd crosses any enabled Hole contour in chart space
                    const Vec2 g = chartEnd - chartStart;
                    const double gLen = g.length();
                    if (gLen > tol::coincident * 2.0) {
                        for (const auto &cp : presentation.cache->crafted->paths) {
                            if (!isHoleRef(cp.contour) || cp.segments.empty()) continue;
                            std::vector<Vec2> poly;
                            for (const auto &seg : cp.segments) {
                                if (seg.role != CamPathRole::Cut) continue;
                                if (const auto *ln = std::get_if<ChartLine>(&seg.curve)) {
                                    poly.push_back({ln->start.chart.xMm, ln->start.chart.sMm});
                                } else if (const auto *ar = std::get_if<ChartArc>(&seg.curve)) {
                                    poly.push_back({ar->start.chart.xMm, ar->start.chart.sMm});
                                }
                            }
                            if (poly.size() < 3) continue;
                            if (!camIsOpenProfile(part.profile) && perim > 0.0) {
                                double meanS = 0.0;
                                for (const auto &v : poly) meanS += v.y;
                                meanS /= static_cast<double>(poly.size());
                                const double sh = std::round((0.5 * (chartStart.y + chartEnd.y) - meanS) / perim) * perim;
                                for (auto &v : poly) v.y += sh;
                            }
                            bool crossed = false;
                            for (std::size_t i = 0; i < poly.size(); ++i) {
                                const Vec2 a = poly[i], e = poly[(i + 1) % poly.size()] - a;
                                const double el = e.length();
                                if (el <= tol::coincident) continue;
                                const double det = g.x * e.y - g.y * e.x;
                                if (std::abs(det) > tol::parallel * gLen * el) {
                                    const Vec2 ap = a - chartStart;
                                    const double t = (ap.x * e.y - ap.y * e.x) / det;
                                    const double u = (ap.x * g.y - ap.y * g.x) / det;
                                    if (t >= -0.02 && t <= 1.02 && u >= -0.02 && u <= 1.02) {
                                        crossed = true;
                                        break;
                                    }
                                }
                            }
                            if (crossed) {
                                target = cp.contour;
                                break;
                            }
                        }
                    }
                }
                if (!target) {
                    const auto hit = projectPointToCamContours(
                        part, *presentation.cache->crafted, startPt,
                        std::max(12.0, viewer_->craftPickToleranceMm() * 2.0), std::nullopt);
                    if (hit && isHoleRef(hit->contour)) target = hit->contour;
                }
                if (!target) {
                    appendLog("Click across an eligible Hole contour for Manual cutoff");
                    return;
                }
                controller_->addManualCutoffChord(*target, chartStart, chartEnd);
                appendLog("Command: Manual cutoff");
            } else if (mode == CraftPickMode::BridgePick) {
                if (startRef && endRef && startRef->localId != endRef->localId) {
                    controller_->applyContourBridge(*startRef, *endRef, chartStart, chartEnd,
                                                    pendingBridgeMaxDistanceMm_, pendingBridgeWidthMm_);
                } else {
                    controller_->applyBridgeGesture(chartStart, chartEnd,
                                                    pendingBridgeMaxDistanceMm_, pendingBridgeWidthMm_);
                }
                appendLog("Command: Bridge");
            }
        } catch (const LayerError &error) {
            appendLog(QString::fromUtf8(error.what()));
        }
    });

    connect(viewer_, &TubeViewerWidget::partCorrectionPointPicked, this,
            [this](CraftPickMode mode, const Vec3 &pt, const std::optional<ContourRef> &ref,
                   Qt::KeyboardModifiers mods) {
        const auto w = controller_->layerWorkspace();
        if (w.busy || w.resultContext || w.partId.empty()) {
            viewer_->setCraftPickMode(CraftPickMode::None);
            return;
        }
        if (mode == CraftPickMode::DrawTextPick) {
            if (!pendingDrawTextDraft_.has_value()) {
                viewer_->setCraftPickMode(CraftPickMode::None);
                return;
            }
            const CamProfile cp = camProfileFor(controller_->doc().profile, controller_->doc().seamAngle);
            const Vec2 chartPt = projectWorldToChart(cp, pt);
            PartCorrectionStep step;
            step.kind = PartCorrectionOpKind::DrawText;
            step.fontFamily = pendingDrawTextDraft_->fontFamily.toStdString();
            step.text = pendingDrawTextDraft_->text.toStdString();
            step.textHeightMm = pendingDrawTextDraft_->heightMm;
            step.layerId = pendingDrawTextDraft_->layerId;
            step.rotate90 = pendingDrawTextDraft_->rotate90;
            step.disruptText = pendingDrawTextDraft_->disruptText;
            step.placementChart = chartPt;
            step.groupId = QString("g%1").arg(controller_->layerProject().contentRevision + 1).toStdString();
            step.glyphContours = DocumentController::generateDrawTextGlyphContours(
                controller_->doc().profile, controller_->doc().seamAngle,
                pendingDrawTextDraft_->fontFamily, pendingDrawTextDraft_->text,
                pendingDrawTextDraft_->heightMm, pendingDrawTextDraft_->layerId,
                pendingDrawTextDraft_->rotate90, chartPt);
            QString err;
            bool noOp = false;
            if (!controller_->applyPartCorrectionToCurrentPart(step, &err, &noOp)) {
                appendLog(err);
                return;
            }
            pendingDrawTextDraft_.reset();
            viewer_->setCraftPickMode(CraftPickMode::None);
            appendLog(noOp ? QStringLiteral("Cancel") : QStringLiteral("Complete"));
            if (!noOp) refreshViewport(true);
            return;
        }
        if (mode == CraftPickMode::CurveSegmentPick) {
            QString err;
            if (!controller_->compileCamPaths(w.partId, &err)) {
                appendLog(err);
                return;
            }
            const auto presentation = controller_->camPathPresentation();
            if (!presentation.available() || !presentation.cache || !presentation.cache->crafted) return;
            const auto &part = presentation.cache->part;
            const auto hit = projectPointToCamContours(part, *presentation.cache->crafted,
                                                       pt, viewer_->craftPickToleranceMm(), ref);
            if (!hit) return; // Surface/background miss -> clean no-op, stay in CurveSegmentPick
            PartCorrectionStep step;
            step.kind = PartCorrectionOpKind::CurveSegment;
            step.targetLocalId = hit->contour.localId;
            step.splitChart = projectWorldToChart(part.profile, pt);
            step.splitRatio = hit->normalizedRatio;
            step.ctrlReverse = mods.testFlag(Qt::ControlModifier);
            bool noOp = false;
            if (!controller_->applyPartCorrectionToCurrentPart(step, &err, &noOp)) {
                appendLog(err);
                return;
            }
            if (!noOp) {
                controller_->compileCamPaths(w.partId, &err);
                refreshViewport(true);
                refreshCraftPickContext();
                viewer_->setCraftPickMode(CraftPickMode::CurveSegmentPick);
            }
            return;
        }
    });

    connect(viewer_, &TubeViewerWidget::partCorrectionWrapSegmentPicked, this,
            [this](const Vec3 &startPt, const Vec3 &endPt, Qt::KeyboardModifiers mods) {
        const auto w = controller_->layerWorkspace();
        if (w.busy || w.resultContext || w.partId.empty()) {
            viewer_->setCraftPickMode(CraftPickMode::None);
            return;
        }
        const CamProfile cp = camProfileFor(controller_->doc().profile, controller_->doc().seamAngle);
        PartCorrectionStep step;
        step.kind = PartCorrectionOpKind::WrappingLine;
        step.startChart = projectWorldToChart(cp, startPt);
        step.endChart = projectWorldToChart(cp, endPt);
        step.shiftAlternateRoute = mods.testFlag(Qt::ShiftModifier);
        step.layerId = w.activeLayerId;
        QString err;
        bool noOp = false;
        if (!controller_->applyPartCorrectionToCurrentPart(step, &err, &noOp)) {
            appendLog(err);
            return;
        }
        if (!noOp) {
            controller_->compileCamPaths(w.partId, &err);
            refreshViewport(true);
            refreshCraftPickContext();
            viewer_->setCraftPickMode(CraftPickMode::WrappingLinePick);
        }
    });

    connect(viewer_, &TubeViewerWidget::partCorrectionPickCancelled, this,
            [this](CraftPickMode mode) {
        if (mode == CraftPickMode::DrawTextPick) {
            pendingDrawTextDraft_.reset();
            appendLog(QStringLiteral("Cancel:Draw text"));
        } else if (mode == CraftPickMode::WrappingLinePick) {
            appendLog(QStringLiteral("Cancel draw wrapping line"));
        } else if (mode == CraftPickMode::CurveSegmentPick) {
            appendLog(QStringLiteral("Cancel curve segment"));
        }
    });
}
void MainWindow::beginCraftPicking(CraftOperation operation) {
    if(!controller_->canUseBasicCraft())return;
    QString error;
    if(!controller_->compileCamPaths(controller_->layerWorkspace().partId,&error)){appendLog(error);return;}
    refreshCraftPickContext();
    viewer_->setCraftPickMode(operation==CraftOperation::Start?CraftPickMode::StartPick:CraftPickMode::MicrojointPick);
}
void MainWindow::beginTwoPointCraftPick(CraftPickMode mode, double maxDistanceMm, double widthMm) {
    if (!controller_->canUseBasicCraft()) return;
    QString error;
    if (!controller_->compileCamPaths(controller_->layerWorkspace().partId, &error)) {
        appendLog(error);
        return;
    }
    pendingBridgeMaxDistanceMm_ = maxDistanceMm;
    pendingBridgeWidthMm_ = widthMm;
    refreshCraftPickContext();
    viewer_->setCraftPickMode(mode);
}
void MainWindow::refreshCraftPickContext() {
    const auto w=controller_->layerWorkspace();
    const auto token=QString("%1/%2/%3/%4").arg(controller_->layerProject().generation).arg(QString::fromStdString(w.partId)).arg(w.resultContext).arg(QString::fromStdString(w.resultId));
    const bool hasActiveSourcePart = !w.busy && !w.resultContext &&
        std::any_of(controller_->layerProject().parts.begin(),
                    controller_->layerProject().parts.end(),
                    [&](const auto &p) { return p.id == w.partId; });
    viewer_->setCraftPickContext(token, controller_->canUseBasicCraft() || hasActiveSourcePart);
}
}
