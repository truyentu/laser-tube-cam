#include "CamCraftGeometry.h"
#include <core/cam_surface.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <set>

namespace ltc::craftdetail {
namespace {
using Polygon = std::vector<Vec2>;

double polySignedArea(const Polygon &p) {
    double a = 0.0;
    for (std::size_t i = 0; i < p.size(); ++i)
        a += cross(p[i], p[(i + 1) % p.size()]);
    return 0.5 * a;
}

bool pointInPoly(const Polygon &p, Vec2 v) {
    bool in = false;
    for (std::size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
        if (((p[i].y > v.y) != (p[j].y > v.y)) &&
            (v.x < (p[j].x - p[i].x) * (v.y - p[i].y) / (p[j].y - p[i].y) + p[i].x)) {
            in = !in;
        }
    }
    return in;
}

Polygon cleanPoly(Polygon p) {
    Polygon out;
    out.reserve(p.size());
    for (auto v : p) {
        if (out.empty() || (v - out.back()).length() > tol::coincident * 2.0)
            out.push_back(v);
    }
    if (out.size() > 1 && (out.front() - out.back()).length() <= tol::coincident * 2.0)
        out.pop_back();
    return out;
}

Result<Polygon, CamPathError> sampleClosedPoly(const CamContourPath &path) {
    Polygon out;
    for (const auto &s : path.segments) {
        int n = 1;
        if (const auto *arc = std::get_if<ChartArc>(&s.curve)) {
            const double angle = 2.0 * std::acos(std::clamp(1.0 - tol::chordCut / (4.0 * arc->radiusMm), -1.0, 1.0));
            n = std::max(4, static_cast<int>(std::ceil(std::abs(arc->sweepDeg) * std::numbers::pi / 180.0 / std::max(1e-3, angle))));
        }
        if (n > 4096 || out.size() + static_cast<std::size_t>(n) > 8192)
            return Result<Polygon, CamPathError>::err(error(CamPathIssue::LimitExceeded, "Contour polygon sampling budget exceeded"));
        for (int i = 0; i < n; ++i)
            out.push_back(point(s.curve, static_cast<double>(i) / static_cast<double>(n)));
    }
    return Result<Polygon, CamPathError>::ok(cleanPoly(std::move(out)));
}

std::optional<CamFace> resolvePreferredFaceForLine(const CamProfile &profile, Vec2 a, Vec2 b, std::optional<CamFace> hint = std::nullopt) {
    if (hint) return hint;
    if (!camHasSharpCorners(profile)) return std::nullopt;
    const Vec2 mid = (a + b) * 0.5;
    if (std::abs(a.y - b.y) <= tol::parallel) {
        if (evaluateCamSurface(profile, {mid.x, mid.y}, std::nullopt).isErr()) {
            return camdetail::faceAt(profile, mid.y + 1e-3);
        }
    }
    return camdetail::faceAt(profile, mid.y);
}

Check appendChartLine(const CamProfile &profile, CamContourPath &out, const std::string &key,
                      CamPathRole role, Vec2 a, Vec2 b, std::optional<CamFace> faceHint = std::nullopt) {
    if ((b - a).length() <= tol::coincident) {
        if (!out.segments.empty()) {
            // Snap previous segment end if tiny residual gap
            std::visit([&](auto &c) {
                if ((xy(c.end.chart) - b).length() <= tol::roundTrip &&
                    (xy(c.start.chart) - b).length() > tol::coincident * 2.0) {
                    const auto surf = evaluateCamSurface(profile, chart(b), c.end.face);
                    if (surf.isOk()) {
                        c.end.chart = chart(b);
                        c.end.normalLocal = surf.value().normal;
                    }
                }
            }, out.segments.back().curve);
        }
        return Check::ok(true);
    }
    const auto pref = resolvePreferredFaceForLine(profile, a, b, faceHint);
    SourceCurve curve{key, "", SourceLine2D{a, b}, pref};
    auto pieces = camdetail::splitPrimitive(profile, curve, role, tol::chordCut / 2.0, pref);
    if (pieces.isErr()) return Check::err(pieces.error());
    if (pieces.value().size() > budget - out.segments.size())
        return Check::err(error(CamPathIssue::LimitExceeded, "Special/Craft path exceeds segment budget"));
    for (auto &seg : pieces.takeValue())
        out.segments.push_back(std::move(seg));
    return Check::ok(true);
}

Check rebuildClosedPolygonPath(const CamProfile &profile, CamContourPath &path,
                               const Polygon &poly, const std::string &keySuffix) {
    Polygon p = cleanPoly(poly);
    if (p.size() < 3 || std::abs(polySignedArea(p)) <= tol::coincident * tol::coincident)
        return Check::err(error(CamPathIssue::InvalidGeometry, "Transformed contour collapsed"));
    const std::string baseKey = path.segments.empty() ? "craft" : path.segments.front().sourceKey + keySuffix;
    const auto fallbackFace = path.segments.empty() ? std::nullopt : camdetail::first(path.segments.front().curve).face;
    CamContourPath out = path;
    out.segments.clear();
    for (std::size_t i = 0; i < p.size(); ++i) {
        const auto ok = appendChartLine(profile, out, baseKey, CamPathRole::Cut,
                                        p[i], p[(i + 1) % p.size()], fallbackFace);
        if (ok.isErr()) return ok;
    }
    if (out.segments.empty())
        return Check::err(error(CamPathIssue::InvalidGeometry, "Transformed contour produced no segments"));
    path = std::move(out);
    return Check::ok(true);
}

Result<Polygon, CamPathError> booleanUnionSimple(const Polygon &a, const Polygon &b) {
    using Out = Result<Polygon, CamPathError>;
    if (a.size() < 3 || b.size() < 3)
        return Out::err(error(CamPathIssue::InvalidGeometry, "Missing polygon for envelope union"));
    if (a.size() * b.size() > 4000000)
        return Out::err(error(CamPathIssue::LimitExceeded, "Envelope union work budget exceeded"));

    const auto occupied = [&](Vec2 p) { return pointInPoly(a, p) || pointInPoly(b, p); };
    struct Edge { Vec2 a, b; };
    std::vector<Edge> edges;
    const auto collect = [&](const Polygon &p, const Polygon &q) {
        for (std::size_t i = 0; i < p.size(); ++i) {
            const auto start = p[i], d = p[(i + 1) % p.size()] - start;
            const double n = d.lengthSq();
            if (n <= tol::coincident * tol::coincident) continue;
            std::vector<double> cuts{0.0, 1.0};
            for (std::size_t j = 0; j < q.size(); ++j) {
                const auto v = q[j], e = q[(j + 1) % q.size()] - v;
                const double det = cross(d, e);
                if (std::abs(det) > tol::parallel * d.length() * e.length()) {
                    const double t = cross(v - start, e) / det;
                    const double u = cross(v - start, d) / det;
                    if (t > 0.0 && t < 1.0 && u >= -tol::parallel && u <= 1.0 + tol::parallel)
                        cuts.push_back(t);
                }
            }
            std::sort(cuts.begin(), cuts.end());
            for (std::size_t k = 1; k < cuts.size(); ++k) {
                auto v = start + d * cuts[k - 1], w = start + d * cuts[k];
                if ((w - v).length() <= tol::coincident) continue;
                const auto mid = (v + w) * 0.5;
                const auto normal = left(d).normalized() * std::min(1e-4, (w - v).length() * 1e-2);
                const bool l = occupied(mid + normal), r = occupied(mid - normal);
                if (l == r) continue;
                if (!l) std::swap(v, w);
                if (std::none_of(edges.begin(), edges.end(), [&](const Edge &ed) {
                        return (ed.a - v).length() <= tol::coincident * 2.0 &&
                               (ed.b - w).length() <= tol::coincident * 2.0;
                    })) {
                    edges.push_back({v, w});
                }
            }
        }
    };
    collect(a, b);
    collect(b, a);
    if (edges.empty()) {
        // Identical polygons: return `a` directly
        return Out::ok(a);
    }
    Polygon out{edges.front().a};
    auto end = edges.front().b;
    edges.erase(edges.begin());
    std::size_t guard = 0;
    while ((end - out.front()).length() > tol::coincident * 3.0 && guard++ < 16384) {
        out.push_back(end);
        auto best = edges.end();
        double bestDist = tol::coincident * 5.0;
        for (auto it = edges.begin(); it != edges.end(); ++it) {
            const double d = (it->a - end).length();
            if (d <= bestDist) { bestDist = d; best = it; }
        }
        if (best == edges.end()) break;
        end = best->b;
        edges.erase(best);
    }
    out = cleanPoly(std::move(out));
    if (out.size() >= 3 && std::abs(polySignedArea(out)) > tol::coincident * tol::coincident)
        return Out::ok(std::move(out));
    return Out::ok(a);
}

TubeProfile tubeProfileFromCamLocal(const CamProfile &p) {
    TubeProfile out;
    switch (p.kind) {
    case CamProfileKind::Circle: out.type = ProfileType::Round; break;
    case CamProfileKind::Square: out.type = ProfileType::Square; break;
    case CamProfileKind::Rectangle: out.type = ProfileType::Rectangular; break;
    case CamProfileKind::Ellipse: out.type = ProfileType::Ellipse; break;
    case CamProfileKind::Stadium: out.type = ProfileType::Stadium; break;
    case CamProfileKind::Angle: out.type = ProfileType::Angle; break;
    case CamProfileKind::Channel: out.type = ProfileType::Channel; break;
    case CamProfileKind::HBeam: out.type = ProfileType::HBeam; break;
    case CamProfileKind::HotRolledAngle: out.type = ProfileType::HotRolledAngle; break;
    case CamProfileKind::HotRolledChannel: out.type = ProfileType::HotRolledChannel; break;
    case CamProfileKind::FlatSteel: out.type = ProfileType::FlatSteel; break;
    case CamProfileKind::CSteel: out.type = ProfileType::CSteel; break;
    case CamProfileKind::TSteel: out.type = ProfileType::TSteel; break;
    }
    out.outerRadius = p.diameterMm * 0.5;
    out.width = p.widthMm;
    out.height = p.heightMm;
    out.cornerRadius = p.cornerRadiusMm;
    out.length = axialEnvelopeMaxMm(p);
    out.wallThickness = p.wallMm;
    out.webThickness = p.webThicknessMm;
    out.tipRadius = p.tipRadiusMm;
    out.flangeSlope = p.flangeSlope;
    out.flangeLength = p.flangeLengthMm;
    return out;
}

// Ray intersection from interior point (x, py, pz) along unit transverse vector (0, uy, uz)
// against the outer cross-section boundary of `profile`.
std::optional<Vec3> rayHitOuterSection(const CamProfile &profile, Vec3 origin, Vec3 dir) {
    if (std::hypot(dir.y, dir.z) < 0.5) return std::nullopt;
    if (profile.kind == CamProfileKind::Circle) {
        const double R = profile.diameterMm * 0.5;
        const double b = origin.y * dir.y + origin.z * dir.z;
        const double c = origin.y * origin.y + origin.z * origin.z - R * R;
        const double disc = b * b - c;
        if (disc < 0.0) return std::nullopt;
        const double t = -b + std::sqrt(disc);
        if (t < -tol::roundTrip) return std::nullopt;
        return Vec3{origin.x, origin.y + std::max(0.0, t) * dir.y, origin.z + std::max(0.0, t) * dir.z};
    }
    if (profile.kind == CamProfileKind::Ellipse) {
        const double a = profile.heightMm * 0.5; // Y semi-axis
        const double b = profile.widthMm * 0.5;  // Z semi-axis
        if (a <= 0.0 || b <= 0.0) return std::nullopt;
        const double A = (dir.y * dir.y) / (a * a) + (dir.z * dir.z) / (b * b);
        const double B = (origin.y * dir.y) / (a * a) + (origin.z * dir.z) / (b * b);
        const double C = (origin.y * origin.y) / (a * a) + (origin.z * origin.z) / (b * b) - 1.0;
        const double disc = B * B - A * C;
        if (disc < 0.0 || A <= 0.0) return std::nullopt;
        const double t = (-B + std::sqrt(disc)) / A;
        if (t < -tol::roundTrip) return std::nullopt;
        return Vec3{origin.x, origin.y + std::max(0.0, t) * dir.y, origin.z + std::max(0.0, t) * dir.z};
    }
    // Rounded/sharp rectangle or stadium: SDF march / bisection to outer skin
    const double halfH = profile.heightMm * 0.5;
    const double halfW = profile.widthMm * 0.5;
    const double r = (profile.kind == CamProfileKind::Stadium) ? halfH : profile.cornerRadiusMm;
    const auto sdf = [&](double y, double z) {
        const double qy = std::abs(y) - (halfH - r);
        const double qz = std::abs(z) - (halfW - r);
        const double outLen = std::hypot(std::max(qy, 0.0), std::max(qz, 0.0));
        const double inPart = std::min(std::max(qy, qz), 0.0);
        return outLen + inPart - r;
    };
    double lo = 0.0, hi = (halfH + halfW) * 2.5;
    if (sdf(origin.y + hi * dir.y, origin.z + hi * dir.z) < 0.0) return std::nullopt;
    for (int iter = 0; iter < 42; ++iter) {
        const double mid = 0.5 * (lo + hi);
        if (sdf(origin.y + mid * dir.y, origin.z + mid * dir.z) <= 0.0) lo = mid;
        else hi = mid;
    }
    const double t = 0.5 * (lo + hi);
    return Vec3{origin.x, origin.y + t * dir.y, origin.z + t * dir.z};
}

// Fits end-cut plane x = c0 + cy * y + cz * z from 3D points of a Cutoff path
struct EndPlaneModel {
    bool valid = false;
    double c0 = 0.0, cy = 0.0, cz = 0.0;
    double evalX(double y, double z) const { return c0 + cy * y + cz * z; }
};

EndPlaneModel fitCutoffPlane(const CamProfile &profile, const CamContourPath &path, double scrap) {
    EndPlaneModel m;
    const bool hasAnalyticTilt =
        (scrap < 0.0 ? (std::abs(profile.beginMiterDeg) > tol::angleDeg || std::abs(profile.beginBevelDeg) > tol::angleDeg)
                     : (std::abs(profile.endMiterDeg) > tol::angleDeg || std::abs(profile.endBevelDeg) > tol::angleDeg));
    if (hasAnalyticTilt) {
        const auto b0 = camEndBounds(profile, 0.0, 0.0);
        const auto by = camEndBounds(profile, 1.0, 0.0);
        const auto bz = camEndBounds(profile, 0.0, 1.0);
        m.c0 = scrap < 0.0 ? b0.first : b0.second;
        m.cy = (scrap < 0.0 ? by.first : by.second) - m.c0;
        m.cz = (scrap < 0.0 ? bz.first : bz.second) - m.c0;
        m.valid = true;
        return m;
    }
    // Fit least-squares plane x = c0 + cy * y + cz * z over sampled 3D cutoff nodes
    std::vector<Vec3> pts;
    double xMin = std::numeric_limits<double>::infinity();
    double xMax = -std::numeric_limits<double>::infinity();
    for (const auto &seg : path.segments) {
        const auto face = camdetail::first(seg.curve).face;
        for (double t : {0.0, 0.5, 1.0}) {
            const auto p2 = point(seg.curve, t);
            const auto sv = evaluateCamSurface(profile, chart(p2), face);
            if (sv.isOk()) {
                pts.push_back(sv.value().position);
                xMin = std::min(xMin, sv.value().position.x);
                xMax = std::max(xMax, sv.value().position.x);
            }
        }
    }
    if (pts.size() < 4 || (xMax - xMin) <= tol::gapClose) {
        return m; // Flat perpendicular end -> no miter tilt
    }
    double n = static_cast<double>(pts.size());
    double sx = 0, sy = 0, sz = 0;
    for (const auto &v : pts) { sx += v.x; sy += v.y; sz += v.z; }
    const double mx = sx / n, my = sy / n, mz = sz / n;
    double syy = 0, szz = 0, syz = 0, sxy = 0, sxz = 0;
    for (const auto &v : pts) {
        const double dy = v.y - my, dz = v.z - mz, dx = v.x - mx;
        syy += dy * dy; szz += dz * dz; syz += dy * dz;
        sxy += dx * dy; sxz += dx * dz;
    }
    const double det = syy * szz - syz * syz;
    if (std::abs(det) > 1e-6) {
        m.cy = (sxy * szz - sxz * syz) / det;
        m.cz = (sxz * syy - sxy * syz) / det;
    } else if (syy > szz && syy > 1e-6) {
        m.cy = sxy / syy; m.cz = 0.0;
    } else if (szz > 1e-6) {
        m.cy = 0.0; m.cz = sxz / szz;
    } else {
        return m;
    }
    m.c0 = mx - m.cy * my - m.cz * mz;
    m.valid = (std::hypot(m.cy, m.cz) > 1e-4);
    return m;
}

} // namespace

// ============================================================================
// SP-02: Inner contour
// ============================================================================
Check innerContour(const CamPart &part, CamContourPath &path, ContourKind kind, const InnerContourIntent &intent) {
    if (!intent.enabled) return Check::ok(true);
    const double axMax = axialEnvelopeMaxMm(part.profile);
    if (kind == ContourKind::Hole) {
        if (!path.closed)
            return Check::err(error(CamPathIssue::InvalidGeometry, "Inner contour requires a closed hole"));
        Polygon inner = cleanPoly(path.innerWallProjection);
        if (inner.size() < 3) {
            // Compute radial bore inner-wall projection onto the outer chart
            auto polyRes = sampleClosedPoly(path);
            if (polyRes.isErr()) return Check::err(polyRes.error());
            const auto &outerPoly = polyRes.value();
            TubeProfile tp = tubeProfileFromCamLocal(part.profile);
            auto mapper = GeometryFactory::createSurfaceMapper();
            mapper->setTubeProfile(tp);
            mapper->setSeamAngle(part.profile.seamAngleDeg);
            const double perim = camdetail::perimeter(part.profile);
            double prevS = outerPoly.front().y;
            inner.clear();
            for (const auto &uv : outerPoly) {
                const auto face = camdetail::faceAt(part.profile, uv.y);
                const auto sv = evaluateCamSurface(part.profile, chart(uv), face);
                if (sv.isErr()) return Check::err(sv.error());
                const Vec3 pIn = sv.value().position - sv.value().normal * part.profile.wallMm;
                Vec2 mapped = mapper->to2D(pIn);
                if (!camIsOpenProfile(part.profile) && perim > 0.0) {
                    mapped.y += std::round((prevS - mapped.y) / perim) * perim;
                    prevS = mapped.y;
                }
                mapped.x = std::clamp(mapped.x, tol::coincident * 2.0, axMax - tol::coincident * 2.0);
                inner.push_back(mapped);
            }
            inner = cleanPoly(std::move(inner));
        }
        if (inner.size() < 3)
            return Check::ok(true);
        if (polySignedArea(inner) * area(path) < 0.0)
            std::reverse(inner.begin(), inner.end());
        return rebuildClosedPolygonPath(part.profile, path, inner, ":inner");
    }
    if (kind == ContourKind::Cutoff) {
        const double scrap = cutoffScrapSign(part, path);
        const auto plane = fitCutoffPlane(part.profile, path, scrap);
        if (!plane.valid) return Check::ok(true); // Perpendicular end: inner == outer
        CamContourPath out = path;
        out.segments.clear();
        const auto evalInnerPt = [&](const CamPathSegment &seg, double t) -> Vec2 {
            const Vec2 p = point(seg.curve, t);
            const auto face = camdetail::first(seg.curve).face;
            const auto sv = evaluateCamSurface(part.profile, chart(p), face).value();
            const Vec3 inner3d = sv.position - sv.normal * part.profile.wallMm;
            const double xi = std::clamp(plane.evalX(inner3d.y, inner3d.z), 0.0, axMax);
            return {xi, p.y};
        };
        for (const auto &seg : path.segments) {
            const int n = std::max(1, static_cast<int>(std::ceil(length(seg.curve) / 1.5)));
            Vec2 prev = evalInnerPt(seg, 0.0);
            if (!out.segments.empty()) {
                auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":inner", CamPathRole::Cut,
                                          point(out.segments.back().curve, 1.0), prev, camdetail::first(seg.curve).face);
                if (ok.isErr()) return ok;
            }
            for (int j = 1; j <= n; ++j) {
                const Vec2 cur = evalInnerPt(seg, static_cast<double>(j) / static_cast<double>(n));
                auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":inner", CamPathRole::Cut,
                                          prev, cur, camdetail::first(seg.curve).face);
                if (ok.isErr()) return ok;
                prev = cur;
            }
        }
        if (path.closed && !out.segments.empty()) {
            const Vec2 targetEnd = point(out.segments.front().curve, 0.0) + closureDelta(path);
            auto ok = appendChartLine(part.profile, out, path.segments.back().sourceKey + ":inner", CamPathRole::Cut,
                                      point(out.segments.back().curve, 1.0), targetEnd,
                                      camdetail::first(path.segments.back().curve).face);
            if (ok.isErr()) return ok;
        }
        path = std::move(out);
        return Check::ok(true);
    }
    return Check::err(error(CamPathIssue::UnsupportedProducer, "Inner contour requires a Cut contour"));
}

// ============================================================================
// SP-01: Intersect hole (Common / Vertical / Horizontal)
// ============================================================================
Check intersectHole(const CamPart &part, CamContourPath &path, ContourKind kind, const IntersectHoleIntent &intent) {
    const auto srcContour = std::find_if(part.contours.begin(), part.contours.end(),
        [&](const auto &c) { return c.ref == path.contour; });
    const bool allowOpen = srcContour != part.contours.end() && srcContour->openCut;
    if ((kind != ContourKind::Hole && !(allowOpen && kind == ContourKind::Cutoff)) || (!path.closed && !allowOpen))
        return Check::err(error(CamPathIssue::UnsupportedProducer, "Intersect hole requires a closed surface hole"));

    if (!path.closed && allowOpen) {
        // Manual p.55 workflow: PC-06 Curve segment -> SP-01 Intersect hole on open arc/segment
        std::vector<Vec2> openSamples;
        for (const auto &seg : path.segments) {
            const int n = std::max(2, static_cast<int>(std::ceil(length(seg.curve) / 1.5)));
            for (int k = (openSamples.empty() ? 0 : 1); k <= n; ++k) {
                openSamples.push_back(point(seg.curve, static_cast<double>(k) / static_cast<double>(n)));
            }
        }
        if (openSamples.size() < 2)
            return Check::err(error(CamPathIssue::InvalidGeometry, "Degenerate open curve for intersect hole"));
        Vec3 sumN{0.0, 0.0, 0.0};
        std::vector<Vec3> pts3D, norms3D;
        for (const auto &uv : openSamples) {
            const auto face = camdetail::faceAt(part.profile, uv.y);
            const auto sv = evaluateCamSurface(part.profile, chart(uv), face);
            if (sv.isErr()) return Check::err(sv.error());
            pts3D.push_back(sv.value().position);
            norms3D.push_back(sv.value().normal);
            sumN = sumN + sv.value().normal;
        }
        const double sumNLen = std::hypot(sumN.y, sumN.z);
        if (sumNLen < 1e-4)
            return Check::err(error(CamPathIssue::UnsupportedProducer, "Open curve spans full circumference; intersect hole infeasible"));
        const Vec3 meanN{0.0, sumN.y / sumNLen, sumN.z / sumNLen};
        Vec3 fixedDir = meanN;
        if (intent.mode == IntersectHoleMode::Vertical) {
            if (std::abs(meanN.y) < 0.25)
                return Check::err(error(CamPathIssue::UnsupportedProducer, "Vertical intersect hole requires a top/bottom-facing segment"));
            fixedDir = {0.0, meanN.y >= 0.0 ? 1.0 : -1.0, 0.0};
        } else if (intent.mode == IntersectHoleMode::Horizontal) {
            if (std::abs(meanN.z) < 0.25)
                return Check::err(error(CamPathIssue::UnsupportedProducer, "Horizontal intersect hole requires a left/right-facing segment"));
            fixedDir = {0.0, 0.0, meanN.z >= 0.0 ? 1.0 : -1.0};
        }
        for (const auto &n : norms3D) {
            if (n.dot(fixedDir) < 0.05)
                return Check::err(error(CamPathIssue::UnsupportedProducer, "Open curve wraps past grazing angle for fixed-chuck intersect cutting"));
        }
        if (camIsOpenProfile(part.profile)) return Check::ok(true);
        TubeProfile tp = tubeProfileFromCamLocal(part.profile);
        auto mapper = GeometryFactory::createSurfaceMapper();
        mapper->setTubeProfile(tp);
        mapper->setSeamAngle(part.profile.seamAngleDeg);
        const double perim = camdetail::perimeter(part.profile);
        const double axMax = axialEnvelopeMaxMm(part.profile);
        double prevS = openSamples.front().y;
        std::vector<Vec2> projected;
        for (std::size_t i = 0; i < pts3D.size(); ++i) {
            const Vec3 pIn = pts3D[i] - norms3D[i] * part.profile.wallMm;
            const auto hit = rayHitOuterSection(part.profile, pIn, fixedDir);
            Vec2 uv = hit ? mapper->to2D(*hit) : openSamples[i];
            if (perim > 0.0) {
                uv.y += std::round((prevS - uv.y) / perim) * perim;
                prevS = uv.y;
            }
            uv.x = std::clamp(uv.x, tol::coincident * 2.0, axMax - tol::coincident * 2.0);
            if (projected.empty() || (uv - projected.back()).length() > tol::coincident * 2.0)
                projected.push_back(uv);
        }
        if (projected.size() < 2) return Check::ok(true);
        CamContourPath out = path;
        out.segments.clear();
        const std::string baseKey = path.segments.front().sourceKey + ":intersect";
        for (std::size_t i = 1; i < projected.size(); ++i) {
            auto ok = appendChartLine(part.profile, out, baseKey, CamPathRole::Cut,
                                      projected[i - 1], projected[i]);
            if (ok.isErr()) return ok;
        }
        out.closed = false;
        path = std::move(out);
        return Check::ok(true);
    }

    auto polyRes = sampleClosedPoly(path);
    if (polyRes.isErr()) return Check::err(polyRes.error());
    const Polygon &outerPoly = polyRes.value();
    if (outerPoly.size() < 3)
        return Check::err(error(CamPathIssue::InvalidGeometry, "Degenerate hole contour"));

    std::vector<Vec3> pts3D, norms3D;
    pts3D.reserve(outerPoly.size());
    norms3D.reserve(outerPoly.size());
    Vec3 sumN{0.0, 0.0, 0.0};
    for (const auto &uv : outerPoly) {
        const auto face = camdetail::faceAt(part.profile, uv.y);
        const auto sv = evaluateCamSurface(part.profile, chart(uv), face);
        if (sv.isErr()) return Check::err(sv.error());
        pts3D.push_back(sv.value().position);
        norms3D.push_back(sv.value().normal);
        sumN = sumN + sv.value().normal;
    }
    const double sumNLen = std::hypot(sumN.y, sumN.z);
    if (sumNLen < 1e-4)
        return Check::err(error(CamPathIssue::UnsupportedProducer, "Hole spans full 360-deg circumference; fixed-chuck intersect hole is infeasible"));
    const Vec3 meanN{0.0, sumN.y / sumNLen, sumN.z / sumNLen};

    // Newell normal of 3D loop to detect oblique axial tilt for Common mode
    Vec3 newell{0.0, 0.0, 0.0};
    for (std::size_t i = 0; i < pts3D.size(); ++i) {
        const Vec3 &u = pts3D[i];
        const Vec3 &v = pts3D[(i + 1) % pts3D.size()];
        newell.x += (u.y - v.y) * (u.z + v.z);
        newell.y += (u.z - v.z) * (u.x + v.x);
        newell.z += (u.x - v.x) * (u.y + v.y);
    }

    Vec3 fixedDir{0.0, 1.0, 0.0};
    if (intent.mode == IntersectHoleMode::Vertical) {
        if (std::abs(meanN.y) < 0.25)
            return Check::err(error(CamPathIssue::UnsupportedProducer, "Vertical intersect hole requires a top/bottom-facing hole"));
        fixedDir = {0.0, meanN.y >= 0.0 ? 1.0 : -1.0, 0.0};
    } else if (intent.mode == IntersectHoleMode::Horizontal) {
        if (std::abs(meanN.z) < 0.25)
            return Check::err(error(CamPathIssue::UnsupportedProducer, "Horizontal intersect hole requires a left/right-facing hole"));
        fixedDir = {0.0, 0.0, meanN.z >= 0.0 ? 1.0 : -1.0};
    } else {
        // Common: perpendicular to graphic plane; fails closed on steep axial bevels (ADR-001 / SP-01)
        if (newell.length() > 1e-5 && std::abs(newell.x) > 0.22 * newell.length()) {
            return Check::err(error(CamPathIssue::UnsupportedProducer,
                "Common intersect hole is unavailable for oblique axially-tilted holes in 4-axis mode; use Vertical/Horizontal or Max cutting"));
        }
        fixedDir = meanN;
    }

    for (const auto &n : norms3D) {
        if (n.dot(fixedDir) < 0.05) {
            return Check::err(error(CamPathIssue::UnsupportedProducer,
                "Selected hole wraps past grazing angle for fixed-chuck intersect cutting"));
        }
    }

    if (camIsOpenProfile(part.profile)) {
        // Planar open-profile web/flange with matching normal: path unchanged, fixed normal active
        return Check::ok(true);
    }

    TubeProfile tp = tubeProfileFromCamLocal(part.profile);
    auto mapper = GeometryFactory::createSurfaceMapper();
    mapper->setTubeProfile(tp);
    mapper->setSeamAngle(part.profile.seamAngleDeg);
    const double perim = camdetail::perimeter(part.profile);
    const double axMax = axialEnvelopeMaxMm(part.profile);
    const double refS = outerPoly.front().y;

    // Build inner-wall 3D points (either from OCCT innerWallProjection or radial wall thickness)
    std::vector<Vec3> inner3D;
    const Polygon cleanInner = cleanPoly(path.innerWallProjection);
    if (cleanInner.size() >= 3) {
        for (const auto &uv : cleanInner) {
            const auto face = camdetail::faceAt(part.profile, uv.y);
            const auto sv = evaluateCamSurface(part.profile, chart(uv), face);
            if (sv.isOk())
                inner3D.push_back(sv.value().position - sv.value().normal * part.profile.wallMm);
        }
    }
    if (inner3D.size() < 3) {
        inner3D.clear();
        for (std::size_t i = 0; i < pts3D.size(); ++i)
            inner3D.push_back(pts3D[i] - norms3D[i] * part.profile.wallMm);
    }

    Polygon projectedClearance;
    projectedClearance.reserve(inner3D.size());
    double prevClearanceS = refS;
    for (const auto &pIn : inner3D) {
        const auto hit = rayHitOuterSection(part.profile, pIn, fixedDir);
        if (!hit) continue;
        Vec2 uv = mapper->to2D(*hit);
        if (perim > 0.0) {
            uv.y += std::round((prevClearanceS - uv.y) / perim) * perim;
            prevClearanceS = uv.y;
        }
        uv.x = std::clamp(uv.x, tol::coincident * 2.0, axMax - tol::coincident * 2.0);
        projectedClearance.push_back(uv);
    }
    projectedClearance = cleanPoly(std::move(projectedClearance));
    if (projectedClearance.size() < 3) return Check::ok(true);

    // Check if projected clearance differs meaningfully from outerPoly
    bool differs = false;
    for (const auto &pt : projectedClearance) {
        if (!pointInPoly(outerPoly, pt)) { differs = true; break; }
    }
    if (!differs) return Check::ok(true);

    auto united = booleanUnionSimple(outerPoly, projectedClearance);
    if (united.isErr()) return Check::err(united.error());
    Polygon resultPoly = united.takeValue();
    if (polySignedArea(resultPoly) * area(path) < 0.0)
        std::reverse(resultPoly.begin(), resultPoly.end());
    return rebuildClosedPolygonPath(part.profile, path, resultPoly, ":intersect");
}

// ============================================================================
// SP-03: Weldseam compensation (Section anti-interference & Seam avoidance)
// ============================================================================
Check weldseam(const CamPart &part, CamContourPath &path, ContourKind kind, const WeldseamCompensationIntent &intent) {
    const double axMax = axialEnvelopeMaxMm(part.profile);
    const double perim = camdetail::perimeter(part.profile);

    if (intent.mode == WeldseamMode::SectionAntiInterference) {
        if (kind != ContourKind::Cutoff)
            return Check::ok(true);
        const double scrap = cutoffScrapSign(part, path);
        const auto plane = fitCutoffPlane(part.profile, path, scrap);
        if (!plane.valid) {
            // Check local saddle slope along 3D cutoff curve (e.g., Quick create ConcaveArc)
            double xLo = std::numeric_limits<double>::infinity(), xHi = -std::numeric_limits<double>::infinity();
            for (const auto &seg : path.segments) {
                xLo = std::min({xLo, point(seg.curve, 0.0).x, point(seg.curve, 1.0).x});
                xHi = std::max({xHi, point(seg.curve, 0.0).x, point(seg.curve, 1.0).x});
            }
            if (xHi - xLo <= tol::gapClose) return Check::ok(true);
            // Saddle curve: retreat steepest slope portions by wallMm * |dx/ds|
            CamContourPath out = path;
            out.segments.clear();
            for (const auto &seg : path.segments) {
                const int n = std::max(1, static_cast<int>(std::ceil(length(seg.curve) / 1.5)));
                const double ds = std::max(0.2, length(seg.curve) / n);
                const auto evalSaddle = [&](double t) -> Vec2 {
                    const Vec2 p = point(seg.curve, t);
                    const Vec2 tg = tangent(seg.curve, t);
                    const double slope = std::abs(tg.y) > 0.1 ? std::min(3.0, std::abs(tg.x / tg.y)) : 0.0;
                    const double trim = part.profile.wallMm * slope * 0.5;
                    const double xSafe = std::clamp(p.x - scrap * trim, 0.0, axMax);
                    (void)ds;
                    return {xSafe, p.y};
                };
                Vec2 a = evalSaddle(0.0);
                if (!out.segments.empty()) {
                    auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":weld", CamPathRole::Cut,
                                              point(out.segments.back().curve, 1.0), a, camdetail::first(seg.curve).face);
                    if (ok.isErr()) return ok;
                }
                for (int j = 1; j <= n; ++j) {
                    const Vec2 b = evalSaddle(static_cast<double>(j) / static_cast<double>(n));
                    auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":weld", CamPathRole::Cut,
                                              a, b, camdetail::first(seg.curve).face);
                    if (ok.isErr()) return ok;
                    a = b;
                }
            }
            if (path.closed && !out.segments.empty()) {
                const Vec2 endPt = point(out.segments.front().curve, 0.0) + closureDelta(path);
                auto ok = appendChartLine(part.profile, out, path.segments.back().sourceKey + ":weld", CamPathRole::Cut,
                                          point(out.segments.back().curve, 1.0), endPt,
                                          camdetail::first(path.segments.back().curve).face);
                if (ok.isErr()) return ok;
            }
            path = std::move(out);
            return Check::ok(true);
        }

        // Exact 4-axis miter anti-interference: trim protruding inner/outer wall mismatch
        // On 80x80 R5 t2 L200 Left Z=45 deg: shifts x_min from 0 -> +2.0 mm => Length 198 mm!
        CamContourPath out = path;
        out.segments.clear();
        const auto ext = [&](const CamPathSegment &seg, double t) -> Vec2 {
            const Vec2 p = point(seg.curve, t);
            const auto face = camdetail::first(seg.curve).face;
            const auto sv = evaluateCamSurface(part.profile, chart(p), face).value();
            const Vec3 inner = sv.position - sv.normal * part.profile.wallMm;
            const double xi = plane.evalX(inner.y, inner.z);
            const double value = std::max(-scrap * p.x, -scrap * xi);
            return {std::clamp(-scrap * value, 0.0, axMax), p.y};
        };
        for (const auto &seg : path.segments) {
            const int n = std::max(1, static_cast<int>(std::ceil(length(seg.curve) / 1.0)));
            Vec2 a = ext(seg, 0.0);
            if (!out.segments.empty()) {
                auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":weld", CamPathRole::Cut,
                                          point(out.segments.back().curve, 1.0), a, camdetail::first(seg.curve).face);
                if (ok.isErr()) return ok;
            }
            for (int j = 1; j <= n; ++j) {
                const Vec2 b = ext(seg, static_cast<double>(j) / static_cast<double>(n));
                auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":weld", CamPathRole::Cut,
                                          a, b, camdetail::first(seg.curve).face);
                if (ok.isErr()) return ok;
                a = b;
            }
        }
        if (path.closed && !out.segments.empty()) {
            const Vec2 endPt = point(out.segments.front().curve, 0.0) + closureDelta(path);
            auto ok = appendChartLine(part.profile, out, path.segments.back().sourceKey + ":weld", CamPathRole::Cut,
                                      point(out.segments.back().curve, 1.0), endPt,
                                      camdetail::first(path.segments.back().curve).face);
            if (ok.isErr()) return ok;
        }
        path = std::move(out);
        return Check::ok(true);
    }

    // Longitudinal weldseam avoidance / relief notch around seamAngleDeg
    if (intent.seamWidthMm <= tol::coincident || intent.offsetDepthMm <= tol::coincident || perim <= 0.0)
        return Check::ok(true);
    double sSeam = std::fmod((intent.seamAngleDeg / 360.0) * perim, perim);
    if (sSeam < 0.0) sSeam += perim;
    const double halfW = std::min(intent.seamWidthMm * 0.5, perim * 0.2);

    if (kind == ContourKind::Cutoff && !camIsOpenProfile(part.profile)) {
        const double scrap = cutoffScrapSign(part, path);
        const double depth = std::min(intent.offsetDepthMm, axMax * 0.25);
        CamContourPath out = path;
        out.segments.clear();
        const auto notchPoint = [&](Vec2 p) -> Vec2 {
            const double dist = std::abs(std::remainder(p.y - sSeam, perim));
            if (dist <= halfW) {
                const double factor = 1.0 - 0.15 * (dist / std::max(1e-6, halfW));
                return {std::clamp(p.x - scrap * depth * factor, 0.0, axMax), p.y};
            }
            return p;
        };
        for (const auto &seg : path.segments) {
            const int n = std::max(2, static_cast<int>(std::ceil(length(seg.curve) / std::max(0.5, halfW * 0.5))));
            Vec2 a = notchPoint(point(seg.curve, 0.0));
            if (!out.segments.empty()) {
                auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":seam", CamPathRole::Cut,
                                          point(out.segments.back().curve, 1.0), a, camdetail::first(seg.curve).face);
                if (ok.isErr()) return ok;
            }
            for (int j = 1; j <= n; ++j) {
                const Vec2 b = notchPoint(point(seg.curve, static_cast<double>(j) / static_cast<double>(n)));
                auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":seam", CamPathRole::Cut,
                                          a, b, camdetail::first(seg.curve).face);
                if (ok.isErr()) return ok;
                a = b;
            }
        }
        if (path.closed && !out.segments.empty()) {
            const Vec2 endPt = point(out.segments.front().curve, 0.0) + closureDelta(path);
            auto ok = appendChartLine(part.profile, out, path.segments.back().sourceKey + ":seam", CamPathRole::Cut,
                                      point(out.segments.back().curve, 1.0), endPt,
                                      camdetail::first(path.segments.back().curve).face);
            if (ok.isErr()) return ok;
        }
        path = std::move(out);
        return Check::ok(true);
    }

    if (kind == ContourKind::Hole && path.closed && !camIsOpenProfile(part.profile)) {
        auto polyRes = sampleClosedPoly(path);
        if (polyRes.isErr()) return Check::err(polyRes.error());
        const Polygon &poly = polyRes.value();
        bool touchesSeam = false;
        Vec2 center{0.0, 0.0};
        for (std::size_t i = 0; i < poly.size(); ++i) {
            const Vec2 va = poly[i], vb = poly[(i + 1) % poly.size()];
            center = center + va;
            const double da = std::remainder(va.y - sSeam, perim);
            const double db = da + (vb.y - va.y);
            if (std::abs(da) <= halfW || std::abs(db) <= halfW || (da * db <= 0.0))
                touchesSeam = true;
        }
        if (!touchesSeam) return Check::ok(true);
        center = center / static_cast<double>(poly.size());
        // Shift hole slightly clear of the weld bead or widen locally
        const double signedDist = std::remainder(center.y - sSeam, perim);
        const double pushDir = signedDist >= 0.0 ? 1.0 : -1.0;
        Polygon shifted;
        shifted.reserve(poly.size());
        for (auto v : poly) {
            v.y += pushDir * intent.offsetDepthMm;
            shifted.push_back(v);
        }
        return rebuildClosedPolygonPath(part.profile, path, shifted, ":seam");
    }
    return Check::ok(true);
}

// ============================================================================
// SP-04: Male and female splicing (Rectangular angled miter L-joint)
// ============================================================================
Check splicing(const CamPart &part, CamContourPath &path, ContourKind kind, const MaleFemaleSplicingIntent &intent) {
    if (kind != ContourKind::Cutoff || !path.closed)
        return Check::err(error(CamPathIssue::UnsupportedProducer, "Male and female splicing requires a closed cutoff contour"));
    if (part.profile.kind != CamProfileKind::Rectangle && part.profile.kind != CamProfileKind::Square)
        return Check::err(error(CamPathIssue::UnsupportedProducer, "Male and female splicing is only supported on rectangular/square tubes"));

    const double scrap = cutoffScrapSign(part, path);
    const auto plane = fitCutoffPlane(part.profile, path, scrap);
    if (!plane.valid)
        return Check::err(error(CamPathIssue::UnsupportedProducer, "Male and female splicing requires an angled miter cutoff"));

    const double axMax = axialEnvelopeMaxMm(part.profile);
    const double tWall = part.profile.wallMm;
    const double maxSafeOffset = std::min(part.profile.widthMm, part.profile.heightMm) * 0.25;
    if (intent.offsetCutMm > maxSafeOffset)
        return Check::err(error(CamPathIssue::InvalidGeometry, "Offset cut exceeds safe section quarter-width"));

    // Determine tip & heel axial bounds along the cutoff
    double progMin = std::numeric_limits<double>::infinity();
    double progMax = -std::numeric_limits<double>::infinity();
    for (const auto &seg : path.segments) {
        for (double t : {0.0, 0.5, 1.0}) {
            const double prog = -scrap * point(seg.curve, t).x; // increases into part interior
            progMin = std::min(progMin, prog); // outer acute tip
            progMax = std::max(progMax, prog); // inner obtuse heel
        }
    }
    const double span = progMax - progMin;
    if (span <= tol::gapClose)
        return Check::err(error(CamPathIssue::UnsupportedProducer, "Selected cutoff has insufficient miter span for splicing"));

    const double slopeMag = std::hypot(plane.cy, plane.cz);
    const double tenonStep = tWall * std::max(0.5, slopeMag);
    const double halfH = part.profile.heightMm * 0.5;
    const double halfW = part.profile.widthMm * 0.5;
    const double cornerBand = std::max(part.profile.cornerRadiusMm, tWall) + std::max(0.5, intent.offsetCutMm);

    const auto evalSpliced = [&](const CamPathSegment &seg, double u) -> Vec2 {
        const Vec2 p = point(seg.curve, u);
        const auto face = camdetail::first(seg.curve).face;
        const auto sv = evaluateCamSurface(part.profile, chart(p), face).value();
        const Vec3 inner = sv.position - sv.normal * tWall;
        const double xi = plane.evalX(inner.y, inner.z);

        const double progOut = -scrap * p.x;
        const double progIn = -scrap * xi;
        const double rel = std::clamp((progOut - progMin) / span, 0.0, 1.0);
        const bool nearCorner = (std::abs(std::abs(sv.position.y) - halfH) <= cornerBand &&
                                 std::abs(std::abs(sv.position.z) - halfW) <= cornerBand);
        const bool onCheek = (rel > 0.15 && rel < 0.85);
        const bool onHeel = (rel >= 0.85);

        double targetProg = progOut;
        switch (intent.kind) {
        case SplicingKind::Male:
            // Preserve outer tip (`progMin`, keeping overall length 200 mm), step heel & corner overcut inward
            if (onHeel) targetProg = progOut + tenonStep + intent.offsetCutMm;
            else if (nearCorner && rel > 0.08) targetProg = progOut + intent.offsetCutMm;
            break;
        case SplicingKind::Female:
            // Recess sloped cheek faces & corners to receive Male tenon while keeping outer tip
            if (onCheek) targetProg = progOut + tenonStep + intent.offsetCutMm;
            else if (nearCorner && rel > 0.08) targetProg = progOut + intent.offsetCutMm * 0.5;
            break;
        case SplicingKind::HalfWeldHalfMale:
            if (rel >= 0.5) targetProg = std::max(progOut, progIn) + (onHeel ? intent.offsetCutMm : 0.0);
            else if (nearCorner && rel > 0.08) targetProg = progOut + intent.offsetCutMm;
            break;
        case SplicingKind::HalfWeldHalfFemale:
            if (rel >= 0.5) targetProg = std::max(progOut, progIn) + (onCheek ? tenonStep * 0.5 + intent.offsetCutMm : 0.0);
            else if (onCheek) targetProg = progOut + tenonStep + intent.offsetCutMm;
            break;
        }
        const double xOut = std::clamp(-scrap * targetProg, 0.0, axMax);
        return {xOut, p.y};
    };

    CamContourPath out = path;
    out.segments.clear();
    for (const auto &seg : path.segments) {
        const int n = std::max(2, static_cast<int>(std::ceil(length(seg.curve) / 1.0)));
        Vec2 a = evalSpliced(seg, 0.0);
        if (!out.segments.empty()) {
            auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":splice", CamPathRole::Cut,
                                      point(out.segments.back().curve, 1.0), a, camdetail::first(seg.curve).face);
            if (ok.isErr()) return ok;
        }
        for (int j = 1; j <= n; ++j) {
            const Vec2 b = evalSpliced(seg, static_cast<double>(j) / static_cast<double>(n));
            auto ok = appendChartLine(part.profile, out, seg.sourceKey + ":splice", CamPathRole::Cut,
                                      a, b, camdetail::first(seg.curve).face);
            if (ok.isErr()) return ok;
            a = b;
        }
    }
    if (path.closed && !out.segments.empty()) {
        const Vec2 endPt = point(out.segments.front().curve, 0.0) + closureDelta(path);
        auto ok = appendChartLine(part.profile, out, path.segments.back().sourceKey + ":splice", CamPathRole::Cut,
                                  point(out.segments.back().curve, 1.0), endPt,
                                  camdetail::first(path.segments.back().curve).face);
        if (ok.isErr()) return ok;
    }
    path = std::move(out);
    return Check::ok(true);
}

// ============================================================================
// GP-06: Cutoff / Chop (Grid, Corner, Manual)
// ============================================================================
namespace {
std::vector<std::pair<Vec2, Vec2>> clipHorizontalLineToPoly(const Polygon &poly, double sVal) {
    std::vector<double> xs;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Vec2 a = poly[i], b = poly[(i + 1) % poly.size()];
        if ((a.y <= sVal && b.y > sVal) || (b.y <= sVal && a.y > sVal)) {
            const double t = (sVal - a.y) / (b.y - a.y);
            xs.push_back(a.x + t * (b.x - a.x));
        }
    }
    std::sort(xs.begin(), xs.end());
    std::vector<std::pair<Vec2, Vec2>> chords;
    for (std::size_t i = 0; i + 1 < xs.size(); i += 2) {
        if (xs[i + 1] - xs[i] > tol::coincident * 10.0)
            chords.push_back({{xs[i], sVal}, {xs[i + 1], sVal}});
    }
    return chords;
}

std::vector<std::pair<Vec2, Vec2>> clipVerticalLineToPoly(const Polygon &poly, double xVal) {
    std::vector<double> ys;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Vec2 a = poly[i], b = poly[(i + 1) % poly.size()];
        if ((a.x <= xVal && b.x > xVal) || (b.x <= xVal && a.x > xVal)) {
            const double t = (xVal - a.x) / (b.x - a.x);
            ys.push_back(a.y + t * (b.y - a.y));
        }
    }
    std::sort(ys.begin(), ys.end());
    std::vector<std::pair<Vec2, Vec2>> chords;
    for (std::size_t i = 0; i + 1 < ys.size(); i += 2) {
        if (ys[i + 1] - ys[i] > tol::coincident * 10.0)
            chords.push_back({{xVal, ys[i]}, {xVal, ys[i + 1]}});
    }
    return chords;
}

double distToPolyBoundary(const Polygon &poly, Vec2 q) {
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Vec2 a = poly[i], e = poly[(i + 1) % poly.size()] - a;
        const double el2 = e.lengthSq();
        const double u = el2 > tol::coincident * tol::coincident ? std::clamp((q - a).dot(e) / el2, 0.0, 1.0) : 0.0;
        best = std::min(best, (q - (a + e * u)).length());
    }
    return best;
}

std::vector<std::pair<Vec2, Vec2>> clipSegmentToPoly(const Polygon &poly, Vec2 a, Vec2 b) {
    const Vec2 d = b - a;
    const double segLen = d.length();
    if (segLen <= tol::coincident * 4.0 || poly.size() < 3) return {};

    std::vector<double> ts{0.0, 1.0};
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Vec2 p0 = poly[i], e = poly[(i + 1) % poly.size()] - p0;
        const double el = e.length();
        if (el <= tol::coincident) continue;
        const double det = cross(d, e);
        if (std::abs(det) > tol::parallel * segLen * el) {
            const double t = cross(p0 - a, e) / det;
            const double u = cross(p0 - a, d) / det;
            if (t > 0.0 && t < 1.0 && u >= -1e-5 && u <= 1.0 + 1e-5)
                ts.push_back(t);
        }
    }
    std::sort(ts.begin(), ts.end());
    std::vector<double> uniq;
    for (double t : ts) {
        if (uniq.empty() || t - uniq.back() > 1e-6) uniq.push_back(t);
    }

    std::vector<std::pair<Vec2, Vec2>> out;
    bool active = false;
    double curStartT = 0.0;
    for (std::size_t k = 0; k + 1 < uniq.size(); ++k) {
        const double t0 = uniq[k], t1 = uniq[k + 1];
        if ((t1 - t0) * segLen <= tol::coincident * 4.0) continue;
        const Vec2 mid = a + d * (0.5 * (t0 + t1));
        const bool inside = pointInPoly(poly, mid) || distToPolyBoundary(poly, mid) <= 0.08;
        if (inside && !active) {
            active = true;
            curStartT = t0;
        } else if (!inside && active) {
            if ((t0 - curStartT) * segLen > tol::coincident * 10.0)
                out.push_back({a + d * curStartT, a + d * t0});
            active = false;
        }
    }
    if (active && (uniq.back() - curStartT) * segLen > tol::coincident * 10.0) {
        out.push_back({a + d * curStartT, a + d * uniq.back()});
    }
    return out;
}
} // namespace

Check cutoffChop(const CamPart &part, CamContourPath &path, ContourKind kind,
                 const CutoffChopIntent &intent, const CamContourPath &holeBoundary) {
    if (kind != ContourKind::Hole || !holeBoundary.closed)
        return Check::err(error(CamPathIssue::UnsupportedProducer, "Cutoff chop requires a closed surface hole"));

    auto polyRes = sampleClosedPoly(holeBoundary);
    if (polyRes.isErr()) return Check::err(polyRes.error());
    const Polygon &poly = polyRes.value();
    if (poly.size() < 3)
        return Check::err(error(CamPathIssue::InvalidGeometry, "Hole polygon is degenerate"));

    double xMin = poly.front().x, xMax = poly.front().x;
    double sMin = poly.front().y, sMax = poly.front().y;
    for (const auto &v : poly) {
        xMin = std::min(xMin, v.x); xMax = std::max(xMax, v.x);
        sMin = std::min(sMin, v.y); sMax = std::max(sMax, v.y);
    }

    std::vector<std::pair<Vec2, Vec2>> chords;
    if (intent.mode == CutoffChopMode::Grid) {
        for (int i = 1; i <= intent.gridCountX; ++i) {
            const double sVal = sMin + (sMax - sMin) * (static_cast<double>(i) / static_cast<double>(intent.gridCountX + 1));
            auto c = clipHorizontalLineToPoly(poly, sVal);
            chords.insert(chords.end(), c.begin(), c.end());
        }
        for (int j = 1; j <= intent.gridCountY; ++j) {
            const double xVal = xMin + (xMax - xMin) * (static_cast<double>(j) / static_cast<double>(intent.gridCountY + 1));
            auto c = clipVerticalLineToPoly(poly, xVal);
            chords.insert(chords.end(), c.begin(), c.end());
        }
    } else if (intent.mode == CutoffChopMode::Corner) {
        if (part.profile.kind == CamProfileKind::Circle || part.profile.kind == CamProfileKind::Ellipse ||
            part.profile.kind == CamProfileKind::Stadium) {
            return Check::err(error(CamPathIssue::UnsupportedProducer, "Conner cutoff is unsupported on round/oval tubes"));
        }
        const double perim = camdetail::perimeter(part.profile);
        std::vector<double> cornerS;
        if (camIsOpenProfile(part.profile)) {
            if (camIsAngleLike(part.profile.kind)) cornerS.push_back(part.profile.heightMm);
            else if (camIsChannelLike(part.profile.kind)) {
                cornerS.push_back(part.profile.heightMm);
                cornerS.push_back(part.profile.heightMm + part.profile.widthMm);
            }
        } else {
            const double rArc = (0.5 * std::numbers::pi) * part.profile.cornerRadiusMm;
            const double flatW = part.profile.widthMm - 2.0 * part.profile.cornerRadiusMm;
            const double flatH = part.profile.heightMm - 2.0 * part.profile.cornerRadiusMm;
            // Corner midpoints in unwrapped perimeter
            std::vector<double> baseCorners;
            if (part.profile.cornerRadiusMm <= tol::coincident) {
                baseCorners = {0.0, part.profile.widthMm, part.profile.widthMm + part.profile.heightMm,
                               2.0 * part.profile.widthMm + part.profile.heightMm};
            } else {
                baseCorners = {flatW + 0.5 * rArc,
                               flatW + rArc + flatH + 0.5 * rArc,
                               2.0 * flatW + 2.0 * rArc + flatH + 0.5 * rArc,
                               2.0 * flatW + 3.0 * rArc + 2.0 * flatH + 0.5 * rArc};
            }
            const double t0 = std::floor(sMin / perim) - 1.0;
            const double t1 = std::ceil(sMax / perim) + 1.0;
            for (double turn = t0; turn <= t1; ++turn) {
                for (double bc : baseCorners) {
                    const double sc = turn * perim + bc;
                    if (sc > sMin + tol::coincident * 10.0 && sc < sMax - tol::coincident * 10.0)
                        cornerS.push_back(sc);
                }
            }
        }
        if (cornerS.empty())
            return Check::err(error(CamPathIssue::UnsupportedProducer, "Selected hole does not cross a section corner"));

        const double dist = std::max(0.0, intent.cornerDistanceMm);
        const double halfChamfer = 0.25 * std::numbers::pi * part.profile.cornerRadiusMm;
        for (double sc : cornerS) {
            if (!intent.cornerDouble) {
                const double sTarget = sc + intent.cornerDistanceMm;
                auto c = clipHorizontalLineToPoly(poly, sTarget);
                chords.insert(chords.end(), c.begin(), c.end());
            } else {
                const double dEff = std::max(0.5, halfChamfer + dist);
                for (double sTarget : {sc - dEff, sc + dEff}) {
                    auto c = clipHorizontalLineToPoly(poly, sTarget);
                    chords.insert(chords.end(), c.begin(), c.end());
                }
            }
        }
    } else {
        const double perim = camdetail::perimeter(part.profile);
        const double polyMeanS = 0.5 * (sMin + sMax);
        for (const auto &ln : intent.manualLines) {
            Vec2 a = ln.start, b = ln.end;
            if (!camIsOpenProfile(part.profile) && perim > 0.0) {
                b.y += std::round((a.y - b.y) / perim) * perim;
                const double shift = std::round((polyMeanS - 0.5 * (a.y + b.y)) / perim) * perim;
                a.y += shift;
                b.y += shift;
            }
            if ((b - a).length() <= tol::coincident * 4.0) continue;
            auto clipped = clipSegmentToPoly(poly, a, b);
            chords.insert(chords.end(), clipped.begin(), clipped.end());
        }
    }

    if (chords.empty())
        return Check::err(error(CamPathIssue::InvalidGeometry, "Cutoff produced no valid internal chop lines"));

    const double retreat = intent.offsetStart ? std::max(0.0, intent.startOffsetMm) : 0.0;
    std::vector<std::pair<Vec2, Vec2>> finalChords;
    for (auto [a, b] : chords) {
        const Vec2 dir = b - a;
        const double len = dir.length();
        if (len <= retreat + tol::coincident * 4.0) continue;
        if (retreat > 0.0) a = a + (dir / len) * retreat;
        finalChords.push_back({a, b});
    }
    if (finalChords.empty())
        return Check::err(error(CamPathIssue::InvalidGeometry, "Cutoff offset exceeds hole chord length"));

    const std::string baseKey = path.segments.front().sourceKey;
    const Vec2 holeEntry = point(path.segments.front().curve, 0.0);
    CamContourPath prefix = path;
    prefix.segments.clear();
    for (std::size_t i = 0; i < finalChords.size(); ++i) {
        auto ok = appendChartLine(part.profile, prefix,
                                  baseKey + ":cutoff_chop:" + std::to_string(i + 1),
                                  CamPathRole::Cut, finalChords[i].first, finalChords[i].second);
        if (ok.isErr()) return ok;
        const Vec2 nextStart = (i + 1 < finalChords.size()) ? finalChords[i + 1].first : holeEntry;
        if ((nextStart - finalChords[i].second).length() > tol::coincident) {
            ok = appendChartLine(part.profile, prefix,
                                 baseKey + ":cutoff_link:" + std::to_string(i + 1),
                                 CamPathRole::MicrojointGap, finalChords[i].second, nextStart);
            if (ok.isErr()) return ok;
        }
    }
    if (prefix.segments.size() > budget - path.segments.size())
        return Check::err(error(CamPathIssue::LimitExceeded, "Cutoff chop exceeds segment budget"));
    prefix.segments.insert(prefix.segments.end(), path.segments.begin(), path.segments.end());
    path.segments = std::move(prefix.segments);
    return Check::ok(true);
}

// ============================================================================
// GP-10: Bridge (Two-half keyhole closed union keeping both contour IDs valid)
// ============================================================================
namespace {
struct PolySampleAt {
    double arcLen = 0.0;
    Vec2 pt{0.0, 0.0};
    Vec2 tang{1.0, 0.0};
};

PolySampleAt closestOrCrossingOnPoly(const Polygon &poly, Vec2 p1, Vec2 p2) {
    double total = 0.0;
    std::vector<double> cum(poly.size() + 1, 0.0);
    for (std::size_t i = 0; i < poly.size(); ++i) {
        total += (poly[(i + 1) % poly.size()] - poly[i]).length();
        cum[i + 1] = total;
    }
    const Vec2 gesture = p2 - p1;
    const bool hasGesture = gesture.length() > tol::coincident * 5.0;

    // 1. Prefer exact intersection with segment p1 -> p2 closest to segment midpoint
    bool foundHit = false;
    double bestHitParam = std::numeric_limits<double>::infinity();
    PolySampleAt best{};
    const Vec2 gMid = (p1 + p2) * 0.5;
    if (hasGesture) {
        for (std::size_t i = 0; i < poly.size(); ++i) {
            const Vec2 a = poly[i], e = poly[(i + 1) % poly.size()] - a;
            if (e.length() <= tol::coincident) continue;
            const double det = cross(gesture, e);
            if (std::abs(det) <= tol::parallel * gesture.length() * e.length()) continue;
            const double t = cross(a - p1, e) / det;
            const double u = cross(a - p1, gesture) / det;
            if (t >= -0.02 && t <= 1.02 && u >= -0.01 && u <= 1.01) {
                const Vec2 hit = p1 + gesture * std::clamp(t, 0.0, 1.0);
                const double distMid = (hit - gMid).length();
                if (distMid < bestHitParam) {
                    bestHitParam = distMid;
                    foundHit = true;
                    best.pt = hit;
                    best.tang = e.normalized();
                    best.arcLen = cum[i] + std::clamp(u, 0.0, 1.0) * e.length();
                }
            }
        }
    }
    if (foundHit) return best;

    // 2. Fallback: closest point on polygon to segment p1 -> p2
    double bestDist = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < poly.size(); ++i) {
        const Vec2 a = poly[i], b = poly[(i + 1) % poly.size()];
        const Vec2 e = b - a;
        const double el2 = e.lengthSq();
        if (el2 <= tol::coincident * tol::coincident) continue;
        for (Vec2 q : {p1, gMid, p2}) {
            const double u = std::clamp((q - a).dot(e) / el2, 0.0, 1.0);
            const Vec2 cand = a + e * u;
            const double d = (cand - q).length();
            if (d < bestDist) {
                bestDist = d;
                best.pt = cand;
                best.tang = e.normalized();
                best.arcLen = cum[i] + u * std::sqrt(el2);
            }
        }
    }
    return best;
}

Polygon sliceClosedPolyOpen(const Polygon &poly, double centerArc, double gapWidth) {
    std::vector<double> cum(poly.size() + 1, 0.0);
    for (std::size_t i = 0; i < poly.size(); ++i)
        cum[i + 1] = cum[i] + (poly[(i + 1) % poly.size()] - poly[i]).length();
    const double total = cum.back();
    if (total <= tol::coincident) return poly;

    const auto evalAt = [&](double s) -> Vec2 {
        double u = std::fmod(s, total);
        if (u < 0.0) u += total;
        auto it = std::upper_bound(cum.begin(), cum.end(), u);
        std::size_t idx = (it == cum.begin()) ? 0 : static_cast<std::size_t>(std::distance(cum.begin(), it) - 1);
        if (idx >= poly.size()) idx = poly.size() - 1;
        const double segLen = cum[idx + 1] - cum[idx];
        const double t = segLen > tol::coincident ? std::clamp((u - cum[idx]) / segLen, 0.0, 1.0) : 0.0;
        return poly[idx] + (poly[(idx + 1) % poly.size()] - poly[idx]) * t;
    };

    const double halfGap = std::clamp(gapWidth * 0.5, 0.0, total * 0.4);
    const double startS = centerArc + halfGap;
    const double span = std::max(tol::coincident * 4.0, total - 2.0 * halfGap);

    Polygon out;
    out.push_back(evalAt(startS));
    // Collect original vertex arclengths unwrapped into (startS, startS + span)
    std::vector<double> interiorS;
    for (std::size_t i = 0; i < poly.size(); ++i) {
        for (int turn = -1; turn <= 2; ++turn) {
            const double sv = cum[i] + turn * total;
            if (sv > startS + tol::coincident * 2.0 && sv < startS + span - tol::coincident * 2.0)
                interiorS.push_back(sv);
        }
    }
    std::sort(interiorS.begin(), interiorS.end());
    for (double sv : interiorS) {
        const Vec2 v = evalAt(sv);
        if ((v - out.back()).length() > tol::coincident * 2.0)
            out.push_back(v);
    }
    const Vec2 endPt = evalAt(startS + span);
    if ((endPt - out.back()).length() > tol::coincident * 2.0)
        out.push_back(endPt);
    return out;
}
} // namespace

Check applyBridges(const CamPart &part, CamSourcePaths &paths) {
    std::map<std::string, CamContourPath *> byId;
    for (auto &p : paths.paths)
        byId[p.contour.localId] = &p;

    std::set<std::string> handledBridgeIds;
    const double perim = camdetail::perimeter(part.profile);

    for (const auto &[localId, intent] : part.craft.contours) {
        if (!intent.bridge) continue;
        for (const auto &lnk : intent.bridge->links) {
            if (!lnk.isPrimary || !handledBridgeIds.insert(lnk.bridgeId).second) continue;
            auto itA = byId.find(localId);
            auto itB = byId.find(lnk.partnerLocalId);
            if (itA == byId.end() || itB == byId.end())
                return Check::err(error(CamPathIssue::InvalidIdentity, "Bridge partner contour is missing or disabled"));
            CamContourPath &pathA = *itA->second;
            CamContourPath &pathB = *itB->second;
            if (pathA.segments.empty() || pathB.segments.empty())
                return Check::err(error(CamPathIssue::InvalidGeometry, "Bridge contour has empty path"));

            if (!pathA.closed && !pathB.closed) {
                // Second bridge across an already-bridged keyhole union: split the combined closed
                // keyhole loop into two disjoint closed C-loops stored in pathA and pathB (R113).
                Polygon merged;
                auto appendOpen = [&](const CamContourPath &cp) {
                    for (const auto &seg : cp.segments) {
                        const int n = std::max(1, static_cast<int>(std::ceil(length(seg.curve) / 1.0)));
                        for (int i = 0; i < n; ++i) {
                            const Vec2 v = point(seg.curve, static_cast<double>(i) / static_cast<double>(n));
                            if (merged.empty() || (v - merged.back()).length() > tol::coincident)
                                merged.push_back(v);
                        }
                    }
                };
                appendOpen(pathA);
                appendOpen(pathB);
                if (merged.size() >= 2 && (merged.front() - merged.back()).length() <= tol::gapClose)
                    merged.pop_back();
                if (merged.size() < 4)
                    return Check::err(error(CamPathIssue::InvalidGeometry, "Degenerate keyhole loop for second bridge"));

                Vec2 p2Start = lnk.pickStart, p2End = lnk.pickEnd;
                if (!camIsOpenProfile(part.profile) && perim > 0.0) {
                    p2End.y += std::round((p2Start.y - p2End.y) / perim) * perim;
                    double meanM = 0.0;
                    for (const auto &v : merged) meanM += v.y;
                    meanM /= static_cast<double>(merged.size());
                    const double gShift = std::round((meanM - 0.5 * (p2Start.y + p2End.y)) / perim) * perim;
                    p2Start.y += gShift;
                    p2End.y += gShift;
                }
                const auto h1 = closestOrCrossingOnPoly(merged, p2Start, p2Start);
                const auto h2 = closestOrCrossingOnPoly(merged, p2End, p2End);
                const double gap2 = (h2.pt - h1.pt).length();
                if (gap2 <= tol::coincident * 4.0 || gap2 > lnk.maxDistanceMm + tol::roundTrip) {
                    return Check::err(error(CamPathIssue::InvalidGeometry,
                        "Second bridge distance invalid or exceeds Max bridge distance"));
                }
                std::vector<double> cum(merged.size() + 1, 0.0);
                for (std::size_t i = 0; i < merged.size(); ++i)
                    cum[i + 1] = cum[i] + (merged[(i + 1) % merged.size()] - merged[i]).length();
                const double total = cum.back();
                const auto evalAt = [&](double s) -> Vec2 {
                    double u = std::fmod(s, total);
                    if (u < 0.0) u += total;
                    auto it = std::upper_bound(cum.begin(), cum.end(), u);
                    std::size_t idx = (it == cum.begin()) ? 0 : static_cast<std::size_t>(std::distance(cum.begin(), it) - 1);
                    if (idx >= merged.size()) idx = merged.size() - 1;
                    const double segL = cum[idx + 1] - cum[idx];
                    const double t = segL > tol::coincident ? std::clamp((u - cum[idx]) / segL, 0.0, 1.0) : 0.0;
                    return merged[idx] + (merged[(idx + 1) % merged.size()] - merged[idx]) * t;
                };
                double sLo = std::min(h1.arcLen, h2.arcLen);
                double sHi = std::max(h1.arcLen, h2.arcLen);
                const double hw = std::clamp(lnk.widthMm * 0.5, 0.0, std::min(sHi - sLo, total - (sHi - sLo)) * 0.35);
                auto sampleArcSpan = [&](double s0, double s1) -> Polygon {
                    Polygon sub;
                    sub.push_back(evalAt(s0));
                    for (int turn = 0; turn <= 1; ++turn) {
                        for (std::size_t i = 0; i < merged.size(); ++i) {
                            const double sv = cum[i] + turn * total;
                            if (sv > s0 + tol::coincident * 2.0 && sv < s1 - tol::coincident * 2.0)
                                sub.push_back(evalAt(sv));
                        }
                    }
                    sub.push_back(evalAt(s1));
                    return sub;
                };
                const Polygon loop1 = sampleArcSpan(sLo + hw, sHi - hw);
                const Polygon loop2 = sampleArcSpan(sHi + hw, sLo + total - hw);
                if (loop1.size() < 3 || loop2.size() < 3)
                    return Check::err(error(CamPathIssue::InvalidGeometry, "Second bridge consumes split loop"));
                pathA.closed = true;
                pathB.closed = true;
                auto ok1 = rebuildClosedPolygonPath(part.profile, pathA, loop1, ":bridge2a");
                if (ok1.isErr()) return ok1;
                auto ok2 = rebuildClosedPolygonPath(part.profile, pathB, loop2, ":bridge2b");
                if (ok2.isErr()) return ok2;
                continue;
            }

            auto polyARes = sampleClosedPoly(pathA);
            auto polyBRes = sampleClosedPoly(pathB);
            if (polyARes.isErr()) return Check::err(polyARes.error());
            if (polyBRes.isErr()) return Check::err(polyBRes.error());
            Polygon polyA = polyARes.takeValue();
            Polygon polyB = polyBRes.takeValue();
            if (polyA.size() < 3 || polyB.size() < 3)
                return Check::err(error(CamPathIssue::InvalidGeometry, "Bridge requires closed contours"));

            // Align periodic branch of polyB and pick gesture to polyA
            double meanSA = 0.0;
            for (const auto &v : polyA) meanSA += v.y;
            meanSA /= static_cast<double>(polyA.size());
            if (!camIsOpenProfile(part.profile) && perim > 0.0) {
                double meanSB = 0.0;
                for (const auto &v : polyB) meanSB += v.y;
                meanSB /= static_cast<double>(polyB.size());
                const double shift = std::round((meanSA - meanSB) / perim) * perim;
                if (std::abs(shift) > tol::coincident) {
                    for (auto &v : polyB) v.y += shift;
                }
            }

            Vec2 pStart = lnk.pickStart, pEnd = lnk.pickEnd;
            if (!camIsOpenProfile(part.profile) && perim > 0.0 && (pEnd - pStart).length() > tol::coincident * 5.0) {
                pEnd.y += std::round((pStart.y - pEnd.y) / perim) * perim;
                const double gShift = std::round((meanSA - 0.5 * (pStart.y + pEnd.y)) / perim) * perim;
                pStart.y += gShift;
                pEnd.y += gShift;
            }
            if ((pEnd - pStart).length() <= tol::coincident * 5.0) {
                // Direct 2-contour pair mode: find closest facing points between polyA and polyB
                double minDist = std::numeric_limits<double>::infinity();
                for (const auto &va : polyA) {
                    for (const auto &vb : polyB) {
                        const double d = (vb - va).length();
                        if (d < minDist) { minDist = d; pStart = va; pEnd = vb; }
                    }
                }
            }

            const auto hitA = closestOrCrossingOnPoly(polyA, pStart, pEnd);
            auto hitB = closestOrCrossingOnPoly(polyB, pStart, pEnd);
            const double gapDist = (hitB.pt - hitA.pt).length();
            if (gapDist > lnk.maxDistanceMm + tol::roundTrip) {
                return Check::err(error(CamPathIssue::InvalidGeometry,
                    "Distance between curves exceeds Max bridge distance"));
            }

            // Ensure anti-parallel tangents at the facing bridge gap so bridge side-walls never cross
            if (hitB.tang.dot(hitA.tang) > 0.0) {
                std::reverse(polyB.begin(), polyB.end());
                hitB = closestOrCrossingOnPoly(polyB, pStart, pEnd);
            }

            const Polygon openA = sliceClosedPolyOpen(polyA, hitA.arcLen, lnk.widthMm);
            const Polygon openB = sliceClosedPolyOpen(polyB, hitB.arcLen, lnk.widthMm);
            if (openA.size() < 2 || openB.size() < 2)
                return Check::err(error(CamPathIssue::InvalidGeometry, "Bridge width consumes entire contour"));

            const std::string keyA = pathA.segments.front().sourceKey + ":bridge";
            const std::string keyB = pathB.segments.front().sourceKey + ":bridge";

            CamContourPath builtA = pathA;
            builtA.segments.clear();
            builtA.closed = false;
            for (std::size_t i = 0; i + 1 < openA.size(); ++i) {
                auto ok = appendChartLine(part.profile, builtA, keyA, CamPathRole::Cut, openA[i], openA[i + 1]);
                if (ok.isErr()) return ok;
            }
            // Bridge side-wall 1: end of openA -> start of openB
            {
                auto ok = appendChartLine(part.profile, builtA, keyA + ":wall1", CamPathRole::Cut,
                                          openA.back(), openB.front());
                if (ok.isErr()) return ok;
            }

            CamContourPath builtB = pathB;
            builtB.segments.clear();
            builtB.closed = false;
            for (std::size_t i = 0; i + 1 < openB.size(); ++i) {
                auto ok = appendChartLine(part.profile, builtB, keyB, CamPathRole::Cut, openB[i], openB[i + 1]);
                if (ok.isErr()) return ok;
            }
            // Bridge side-wall 2: end of openB -> start of openA
            {
                auto ok = appendChartLine(part.profile, builtB, keyB + ":wall2", CamPathRole::Cut,
                                          openB.back(), openA.front());
                if (ok.isErr()) return ok;
            }

            pathA = std::move(builtA);
            pathB = std::move(builtB);
        }
    }
    return Check::ok(true);
}

// ============================================================================
// GP-08: Flycut (Arc flycut & Square hole flycut)
// ============================================================================
Check applyFlycutGroups(const CamPart &part, CamSourcePaths &paths) {
    struct GroupMember {
        int seq = 0;
        FlycutContourIntent spec;
        CamContourPath *path = nullptr;
    };
    std::map<std::string, std::vector<GroupMember>> groups;
    for (auto &p : paths.paths) {
        const auto it = part.craft.contours.find(p.contour.localId);
        if (it == part.craft.contours.end() || !it->second.flycut) continue;
        groups[it->second.flycut->groupId].push_back({it->second.flycut->sequenceIndex, *it->second.flycut, &p});
    }
    if (groups.empty()) return Check::ok(true);

    const double perim = camdetail::perimeter(part.profile);

    for (auto &[gid, members] : groups) {
        std::sort(members.begin(), members.end(), [](const GroupMember &a, const GroupMember &b) {
            return a.seq < b.seq;
        });
        if (members.size() < 2) continue;

        Vec2 prevExit{0.0, 0.0};
        bool hasPrevExit = false;

        for (std::size_t idx = 0; idx < members.size(); ++idx) {
            CamContourPath &path = *members[idx].path;
            const auto &spec = members[idx].spec;
            if (path.segments.empty())
                return Check::err(error(CamPathIssue::MissingPath, "Flycut member has empty path"));

            // Align periodic s branch to previous member in group
            if (hasPrevExit && !camIsOpenProfile(part.profile) && perim > 0.0) {
                const Vec2 curStart = point(path.segments.front().curve, 0.0);
                const double shift = std::round((prevExit.y - curStart.y) / perim) * perim;
                if (std::abs(shift) > tol::coincident) {
                    for (auto &seg : path.segments) {
                        std::visit([&](auto &c) {
                            c.start.chart.sMm += shift;
                            c.end.chart.sMm += shift;
                            if constexpr (requires { c.center; }) c.center.sMm += shift;
                        }, seg.curve);
                    }
                }
            }

            if (spec.kind == FlycutKind::Arc) {
                // Rotate start to match tangent entry angle
                auto polyRes = sampleClosedPoly(path);
                if (polyRes.isOk() && polyRes.value().size() >= 3) {
                    Vec2 center{0.0, 0.0};
                    for (const auto &v : polyRes.value()) center = center + v;
                    center = center / static_cast<double>(polyRes.value().size());
                    const double targetRad = spec.entryAngleDeg * std::numbers::pi / 180.0;
                    double bestArc = 0.0, bestAngDiff = 1e9, acc = 0.0;
                    for (const auto &seg : path.segments) {
                        const double sl = length(seg.curve);
                        for (int k = 0; k < 16; ++k) {
                            const double t = static_cast<double>(k) / 16.0;
                            const Vec2 p = point(seg.curve, t) - center;
                            const double ang = std::atan2(p.y, p.x);
                            const double diff = std::abs(std::remainder(ang - targetRad, 2.0 * std::numbers::pi));
                            if (diff < bestAngDiff) { bestAngDiff = diff; bestArc = acc + t * sl; }
                        }
                        acc += sl;
                    }
                    auto rotOk = rotateStart(part.profile, path, bestArc);
                    if (rotOk.isErr()) return rotOk;
                }
                for (auto &seg : path.segments) {
                    if (seg.sourceKey.find(":flycut_cut:") == std::string::npos)
                        seg.sourceKey += ":flycut_cut:" + gid;
                }
                const auto cIt = part.craft.contours.find(path.contour.localId);
                if (cIt != part.craft.contours.end() && cIt->second.start &&
                    cIt->second.start->closureMode != ClosureMode::Seal) {
                    auto clOk = closure(part.profile, path, *cIt->second.start);
                    if (clOk.isErr()) return clOk;
                }
            } else {
                // SquareHole flycut: emit collinear scan edges with cyan tags (`closed = false`)
                auto polyRes = sampleClosedPoly(path);
                if (polyRes.isErr()) return Check::err(polyRes.error());
                Polygon poly = polyRes.takeValue();
                if (poly.size() < 4)
                    return Check::err(error(CamPathIssue::InvalidGeometry, "Square hole flycut requires rectangular contour"));
                // Start from corner closest to prevExit (or min x, min y for first)
                std::size_t bestStart = 0;
                double bestMetric = std::numeric_limits<double>::infinity();
                for (std::size_t k = 0; k < poly.size(); ++k) {
                    const double m = hasPrevExit ? (poly[k] - prevExit).length() : (poly[k].x + poly[k].y);
                    if (m < bestMetric) { bestMetric = m; bestStart = k; }
                }
                std::rotate(poly.begin(), poly.begin() + static_cast<std::ptrdiff_t>(bestStart), poly.end());
                const std::string baseKey = path.segments.front().sourceKey + ":flycut_cut:" + gid;
                CamContourPath sq = path;
                sq.segments.clear();
                sq.closed = false;
                for (std::size_t k = 0; k < poly.size(); ++k) {
                    auto ok = appendChartLine(part.profile, sq, baseKey, CamPathRole::Cut,
                                              poly[k], poly[(k + 1) % poly.size()]);
                    if (ok.isErr()) return ok;
                }
                path = std::move(sq);
            }

            const Vec2 curEntry = point(path.segments.front().curve, 0.0);
            const Vec2 curExit = point(path.segments.back().curve, 1.0);
            if (hasPrevExit && (curEntry - prevExit).length() > tol::coincident) {
                CamContourPath linkPrefix = path;
                linkPrefix.segments.clear();
                auto ok = appendChartLine(part.profile, linkPrefix,
                                          path.segments.front().sourceKey + ":flycut_link:" + gid,
                                          CamPathRole::MicrojointGap, prevExit, curEntry);
                if (ok.isErr()) return ok;
                linkPrefix.segments.insert(linkPrefix.segments.end(), path.segments.begin(), path.segments.end());
                path.segments = std::move(linkPrefix.segments);
            }
            prevExit = curExit;
            hasPrevExit = true;
        }
    }
    return Check::ok(true);
}

} // namespace ltc::craftdetail
