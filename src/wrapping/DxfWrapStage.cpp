#include "DxfWrapStage.h"
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>

namespace ltc {
namespace {
bool isWrappingMicroDebris(const Contour2D &contour, double scale) {
    if (contour.points.empty()) return true;
    double minX = std::numeric_limits<double>::infinity();
    double maxX = -std::numeric_limits<double>::infinity();
    double minY = std::numeric_limits<double>::infinity();
    double maxY = -std::numeric_limits<double>::infinity();
    double polyLen = 0.0;
    for (std::size_t i = 0; i < contour.points.size(); ++i) {
        const Vec2 p{contour.points[i].x * scale, contour.points[i].y * scale};
        if (!std::isfinite(p.x) || !std::isfinite(p.y)) return false;
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
        if (i > 0) {
            polyLen += std::hypot(p.x - contour.points[i - 1].x * scale,
                                  p.y - contour.points[i - 1].y * scale);
        }
    }
    for (const auto &sc : contour.sourceCurves) {
        if (const auto *arc = std::get_if<SourceArc2D>(&sc.geometry)) {
            if (arc->radiusMm * scale >= 0.05) return false;
        }
    }
    return (maxX - minX) < 0.1 - 1e-6 && (maxY - minY) < 0.1 - 1e-6 && polyLen < 0.1 - 1e-6;
}
SourceCurve alignedSourceCurve(SourceCurve curve, const WrapAlignment &align, std::optional<double> reflectSMm) {
    const double radians = std::remainder(align.rotation, 360.) * std::acos(-1.) / 180.;
    const auto point = [&](Vec2 p) -> Vec2 {
        Vec2 ap{(p.x*std::cos(radians)-p.y*std::sin(radians))*align.scale+align.xOffset,
                (p.x*std::sin(radians)+p.y*std::cos(radians))*align.scale+align.yOffset};
        if (reflectSMm.has_value()) ap.y = 2.0 * (*reflectSMm) - ap.y;
        return ap;
    };
    std::visit([&](auto &geometry) {
        if constexpr (requires {geometry.start; geometry.end;}) {
            geometry.start = point(geometry.start); geometry.end = point(geometry.end);
            if constexpr (requires {geometry.center;}) {
                geometry.center = point(geometry.center); geometry.radiusMm *= align.scale;
                if (reflectSMm.has_value()) geometry.sweepDeg = -geometry.sweepDeg;
            }
        }
    }, curve.geometry);
    return curve;
}
}

DxfWrapOutput DxfWrapStage::execute(const ImportedGeometry& geom,
                                     const TubeProfile& profile,
                                     ISurfaceMapper& mapper) {
    DxfWrapOutput output;
    nextId_ = 1;

    if (!geom.isDXF()) {
        output.success = false;
        output.errorMessage = "Not a DXF import";
        return output;
    }

    const auto& align = geom.wrapAlignment;
    const auto &tiling=geom.tiling;
    const int copies=tiling.enabled?tiling.repeatCount:1;
    if(!std::isfinite(profile.perimeter())||profile.perimeter()<=0||
       !std::isfinite(align.scale)||align.scale<=0||!std::isfinite(align.rotation)||
       !std::isfinite(align.xOffset)||!std::isfinite(align.yOffset)||copies<=0||copies>100000||
       (tiling.enabled&&(!std::isfinite(tiling.repeatSpacing)||tiling.repeatSpacing<=0))) {
        output.errorMessage="Invalid or excessive DXF wrap/tiling recipe";return output;
    }
    std::size_t points=0,contours=0;
    const double radians=std::remainder(align.rotation,360.)*M_PI/180.;
    const double cosine=std::cos(radians),sine=std::sin(radians);
    const double lastOffset=(copies-1)*(tiling.enabled?tiling.repeatSpacing:0);
    for(const auto *group:{&geom.dxfCutContours,&geom.dxfEngraveContours,&geom.dxfMarkContours})
        for(const auto &contour:*group) {
            if(contour.points.size()>500000-points){output.errorMessage="DXF source exceeds geometry point budget";return output;}
            points+=contour.points.size();++contours;
            for(const auto &p:contour.points)if(!std::isfinite(p.x)||!std::isfinite(p.y)) {
                output.errorMessage="DXF source has nonfinite coordinates";return output;
            }
            for(const auto &p:contour.points) {
                const double x=(p.x*cosine-p.y*sine)*align.scale+align.xOffset;
                const double y=(p.x*sine+p.y*cosine)*align.scale+align.yOffset;
                if(!std::isfinite(x)||!std::isfinite(x+lastOffset)||!std::isfinite(y)||
                   std::abs(y/profile.perimeter())>1000000) {
                    output.errorMessage="DXF alignment exceeds supported geometry capacity";return output;
                }
            }
        }
    if(points>500000/static_cast<std::size_t>(copies)||contours>100000/static_cast<std::size_t>(copies)) {
        output.errorMessage="Repeated DXF exceeds geometry budget";return output;
    }

    bool filterDebris = false;
    if (geom.hasEndCutoffs) {
        for (const auto *group : {&geom.dxfCutContours, &geom.dxfEngraveContours, &geom.dxfMarkContours}) {
            for (const auto &c : *group) {
                if (!isWrappingMicroDebris(c, align.scale)) { filterDebris = true; break; }
            }
            if (filterDebris) break;
        }
    }

    const CamProfile cp = camProfileFor(profile);
    std::optional<double> reflectSMm;
    if (geom.hasEndCutoffs || geom.compensateExteriorChirality) {
        double minAlignedY = std::numeric_limits<double>::infinity();
        double maxAlignedY = -std::numeric_limits<double>::infinity();
        for (const auto *group : {&geom.dxfCutContours, &geom.dxfEngraveContours, &geom.dxfMarkContours}) {
            for (const auto &c : *group) {
                if (filterDebris && isWrappingMicroDebris(c, align.scale)) continue;
                for (const auto &p : c.points) {
                    const double y = (p.x * sine + p.y * cosine) * align.scale + align.yOffset;
                    minAlignedY = std::min(minAlignedY, y);
                    maxAlignedY = std::max(maxAlignedY, y);
                }
            }
        }
        if (minAlignedY <= maxAlignedY) {
            const double sCenter = 0.5 * (minAlignedY + maxAlignedY);
            if (camSurfaceExteriorChiralityAtS(cp, sCenter) < 0) {
                reflectSMm = sCenter;
            }
        }
    }

    for(int copy=0;copy<copies;++copy) {
    auto placed=align;placed.xOffset+=copy*(tiling.enabled?tiling.repeatSpacing:0);
    const std::size_t cutStartIdx = output.features.features.size();
    for (const auto& contour : geom.dxfCutContours) {
        if (filterDebris && isWrappingMicroDebris(contour, align.scale)) continue;
        auto feature = wrapContour(contour, mapper, placed, nextId_++,
                                    FeatureType::FreeformCutout, true, reflectSMm);
        validateBounds(feature, profile, output.warnings);
        output.features.features.push_back(feature);
    }
    if (geom.nestedHoleRecognition && output.features.features.size() > cutStartIdx + 1) {
        const std::size_t nCut = output.features.features.size() - cutStartIdx;
        auto polyAreaAbs = [](const std::vector<Vec2>& pts) {
            double a = 0.0;
            for (std::size_t i = 0; i < pts.size(); ++i) {
                const auto& p = pts[i];
                const auto& q = pts[(i + 1) % pts.size()];
                a += p.x * q.y - p.y * q.x;
            }
            return 0.5 * std::abs(a);
        };
        auto pointInPoly = [](Vec2 pt, const std::vector<Vec2>& poly) {
            bool inside = false;
            for (std::size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
                const auto& pi = poly[i];
                const auto& pj = poly[j];
                if (((pi.y > pt.y) != (pj.y > pt.y)) &&
                    (pt.x < (pj.x - pi.x) * (pt.y - pi.y) / (pj.y - pi.y) + pi.x)) {
                    inside = !inside;
                }
            }
            return inside;
        };
        std::vector<double> areas(nCut, 0.0);
        for (std::size_t i = 0; i < nCut; ++i) {
            const auto& f = output.features.features[cutStartIdx + i];
            if (f.isClosed && f.boundary2D.points.size() >= 3)
                areas[i] = polyAreaAbs(f.boundary2D.points);
        }
        // Order larger area last (inner contours cut before outer enclosing contour)
        std::vector<std::size_t> order(nCut);
        for (std::size_t i = 0; i < nCut; ++i) order[i] = i;
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            const auto& fa = output.features.features[cutStartIdx + a];
            const auto& fb = output.features.features[cutStartIdx + b];
            if (fa.isClosed && fb.isClosed && areas[a] > tol::coincident && areas[b] > areas[a] + tol::coincident) {
                if (pointInPoly(fa.boundary2D.points.front(), fb.boundary2D.points)) return true;
            }
            if (fa.isClosed && fb.isClosed && areas[b] > tol::coincident && areas[a] > areas[b] + tol::coincident) {
                if (pointInPoly(fb.boundary2D.points.front(), fa.boundary2D.points)) return false;
            }
            return a < b;
        });
        std::vector<CutFeature> reordered;
        reordered.reserve(nCut);
        const int baseId = output.features.features[cutStartIdx].id;
        for (std::size_t k = 0; k < nCut; ++k) {
            auto f = std::move(output.features.features[cutStartIdx + order[k]]);
            f.id = baseId + static_cast<int>(k);
            f.parentId = -1;
            reordered.push_back(std::move(f));
        }
        std::vector<double> reAreas(nCut, 0.0);
        for (std::size_t k = 0; k < nCut; ++k) {
            if (reordered[k].isClosed && reordered[k].boundary2D.points.size() >= 3)
                reAreas[k] = polyAreaAbs(reordered[k].boundary2D.points);
        }
        for (std::size_t k = 0; k < nCut; ++k) {
            if (!reordered[k].isClosed || reordered[k].boundary2D.points.size() < 3) continue;
            double bestParentArea = std::numeric_limits<double>::infinity();
            int bestParentId = -1;
            for (std::size_t m = 0; m < nCut; ++m) {
                if (m == k || !reordered[m].isClosed || reAreas[m] <= reAreas[k] + tol::coincident) continue;
                const bool allIn = std::all_of(
                    reordered[k].boundary2D.points.begin(),
                    reordered[k].boundary2D.points.end(),
                    [&](Vec2 pt) { return pointInPoly(pt, reordered[m].boundary2D.points); });
                if (allIn && reAreas[m] < bestParentArea) {
                    bestParentArea = reAreas[m];
                    bestParentId = reordered[m].id;
                }
            }
            reordered[k].parentId = bestParentId;
        }
        for (std::size_t k = 0; k < nCut; ++k) {
            output.features.features[cutStartIdx + k] = std::move(reordered[k]);
        }
    }

    for (const auto& contour : geom.dxfEngraveContours) {
        if (filterDebris && isWrappingMicroDebris(contour, align.scale)) continue;
        auto feature = wrapContour(contour, mapper, placed, nextId_++,
                                    FeatureType::Engrave, false, reflectSMm);
        validateBounds(feature, profile, output.warnings);
        output.features.features.push_back(feature);
    }

    for (const auto& contour : geom.dxfMarkContours) {
        if (filterDebris && isWrappingMicroDebris(contour, align.scale)) continue;
        auto feature = wrapContour(contour, mapper, placed, nextId_++,
                                    FeatureType::Mark, false, reflectSMm);
        output.features.features.push_back(feature);
    }
    }

    for(const auto &f:output.features.features)for(const auto &p:f.boundary3D.points)
        if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)) {
            output.features={};output.errorMessage="DXF transform exceeds finite geometry bounds";return output;
        }

    if (!camIsOpenProfile(cp) && camHasSharpCorners(cp)) {
        const double perim = profile.perimeter();
        const double probeStep = std::min(0.01, std::min(cp.widthMm, cp.heightMm) * 0.1);
        const auto sharpFaceAt = [&](double s) -> CamFace {
            double u = std::fmod(s, perim);
            if (u < 0.0) u += perim;
            if (u < cp.widthMm) return CamFace::Bottom;
            if (u < cp.widthMm + cp.heightMm) return CamFace::Right;
            if (u < 2.0 * cp.widthMm + cp.heightMm) return CamFace::Top;
            return CamFace::Left;
        };
        for (auto &f : output.features.features) {
            if (f.sourceCurves.curves.size() < 2) continue;
            bool updated = false;
            for (auto &curve : f.sourceCurves.curves) {
                if (curve.face.has_value()) continue;
                const auto *line = std::get_if<SourceLine2D>(&curve.geometry);
                if (!line || std::abs(line->start.y - line->end.y) > tol::parallel) continue;
                const double midX = 0.5 * (line->start.x + line->end.x);
                const double midY = 0.5 * (line->start.y + line->end.y);
                if (!evaluateCamSurface(cp, {midX, midY}, std::nullopt).isErr()) continue;
                bool hasPos = false, hasNeg = false;
                for (const auto &pt : f.boundary2D.points) {
                    const double dy = pt.y - midY;
                    if (dy > tol::roundTrip && dy < perim * 0.5) hasPos = true;
                    if (dy < -tol::roundTrip && dy > -perim * 0.5) hasNeg = true;
                }
                if (hasPos && !hasNeg) {
                    curve.face = sharpFaceAt(midY + probeStep);
                    updated = true;
                } else if (hasNeg && !hasPos) {
                    curve.face = sharpFaceAt(midY - probeStep);
                    updated = true;
                }
            }
            if (updated) f.boundary2D.sourceCurves = f.sourceCurves.curves;
        }
    }

    if (geom.hasEndCutoffs) {
        if (!std::isfinite(profile.length) || profile.length <= tol::gapClose) {
            output.features = {};
            output.errorMessage = "Invalid tube length for wrapped end cutoffs";
            return output;
        }
        const double perim = profile.perimeter();
        const int segments = std::clamp(static_cast<int>(std::ceil(perim / tol::maxSegment)), 32, 512);
        std::vector<double> arcs;
        arcs.reserve(static_cast<std::size_t>(segments) + 9);
        for (int i = 0; i <= segments; ++i) {
            arcs.push_back(perim * static_cast<double>(i) / static_cast<double>(segments));
        }
        if (camHasSharpCorners(cp)) {
            for (double b : {profile.width, profile.width + profile.height, 2.0 * profile.width + profile.height}) {
                arcs.push_back(b);
            }
        } else if (profile.isRectangular() || profile.type == ProfileType::Stadium) {
            const double r = profile.type == ProfileType::Stadium ? profile.height * 0.5 : profile.cornerRadius;
            if (r > 0.0) {
                const double fw = std::max(0.0, profile.width - 2.0 * r);
                const double fh = std::max(0.0, profile.height - 2.0 * r);
                const double q = 0.5 * M_PI * r;
                double acc = 0.0;
                for (double step : {fw, q, fh, q, fw, q, fh}) {
                    acc += step;
                    arcs.push_back(acc);
                }
            }
        }
        std::sort(arcs.begin(), arcs.end());
        arcs.erase(std::unique(arcs.begin(), arcs.end(),
            [](double a, double b) { return std::abs(a - b) <= 1e-9; }), arcs.end());

        const auto makeEndCutoff = [&](int id, double xEnd, const char *key) -> CutFeature {
            CutFeature cutoff;
            cutoff.id = id;
            cutoff.type = FeatureType::StraightEndCut;
            cutoff.origin = FeatureOrigin::FromDXF;
            cutoff.axialPosition = xEnd;
            cutoff.isThrough = true;
            cutoff.isClosed = true;
            cutoff.enabled = true;
            cutoff.parentId = -1;
            cutoff.boundary2D.isClosed = true;
            cutoff.boundary3D.isClosed = true;
            cutoff.boundary2D.points.reserve(arcs.size());
            cutoff.boundary3D.points.reserve(arcs.size());
            for (double s : arcs) {
                const Vec2 uv{xEnd, s};
                Vec3 xyz = mapper.to3D(uv);
                xyz.x = xEnd;
                cutoff.boundary2D.points.push_back(uv);
                cutoff.boundary3D.points.push_back(xyz);
            }
            cutoff.sourceCurves.curves.push_back({key, "", SourceLine2D{{xEnd, 0.0}, {xEnd, perim}}});
            cutoff.boundary2D.sourceCurves = cutoff.sourceCurves.curves;
            return cutoff;
        };

        std::map<int, int> idRemap;
        std::vector<CutFeature> combined;
        combined.reserve(output.features.features.size() + 2);
        combined.push_back(makeEndCutoff(1, 0.0, "wrap:cutoff:start"));
        int currentId = 2;
        for (auto &f : output.features.features) {
            idRemap[f.id] = currentId;
            f.id = currentId++;
            combined.push_back(std::move(f));
        }
        for (std::size_t k = 1; k < combined.size(); ++k) {
            if (combined[k].parentId >= 0) {
                const auto it = idRemap.find(combined[k].parentId);
                combined[k].parentId = (it != idRemap.end()) ? it->second : -1;
            }
        }
        combined.push_back(makeEndCutoff(currentId, profile.length, "wrap:cutoff:end"));
        output.features.features = std::move(combined);
    }

    output.success = true;
    return output;
}

CutFeature DxfWrapStage::wrapContour(const Contour2D& contour,
                                      ISurfaceMapper& mapper,
                                      const WrapAlignment& align, int id,
                                      FeatureType type, bool isThrough,
                                      std::optional<double> reflectSMm) {
    CutFeature feature;
    feature.id = id;
    feature.type = type;
    feature.origin = FeatureOrigin::FromDXF;
    feature.isThrough = isThrough;
    feature.isClosed = contour.isClosed;
    feature.parentId = -1;

    // Apply alignment to 2D points
    std::vector<Vec2> alignedPoints;
    alignedPoints.reserve(contour.points.size());
    const double radians=std::remainder(align.rotation,360.)*M_PI/180.;
    const double cosine=std::cos(radians),sine=std::sin(radians);
    for (const auto& p : contour.points) {
        Vec2 ap;
        ap.x = (p.x*cosine-p.y*sine)*align.scale+align.xOffset;
        ap.y = (p.x*sine+p.y*cosine)*align.scale+align.yOffset;
        if (reflectSMm.has_value()) ap.y = 2.0 * (*reflectSMm) - ap.y;
        alignedPoints.push_back(ap);
    }

    // Wrap: 2D → 3D
    auto points3D = mapper.batchTo3D(alignedPoints);
    feature.boundary3D.points = points3D;
    feature.boundary3D.isClosed = contour.isClosed;

    // Store boundary2D (aligned version)
    feature.boundary2D.points = alignedPoints;
    feature.boundary2D.isClosed = contour.isClosed;
    for (const auto &curve : contour.sourceCurves)
        feature.sourceCurves.curves.push_back(alignedSourceCurve(curve, align, reflectSMm));
    feature.boundary2D.sourceCurves = feature.sourceCurves.curves;

    return feature;
}

void DxfWrapStage::validateBounds(const CutFeature& feature,
                                   const TubeProfile& profile,
                                   std::vector<std::string>& warnings) {
    for (const auto& p : feature.boundary3D.points) {
        if (p.x < 0 || p.x > profile.length) {
            warnings.push_back("Feature " + std::to_string(feature.id) +
                " extends beyond tube length");
            return;
        }
    }
}

} // namespace ltc
