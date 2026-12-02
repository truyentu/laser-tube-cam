#include "RecognitionStage.h"
#include "FeatureClassifier.h"
#include <core/tolerances.h>
#include <core/cam_surface.h>
#include <algorithm>
#include <cmath>

namespace ltc {

RecognitionOutput RecognitionStage::execute(ITubeAnalyzer& analyzer,
                                            const TubeProfile& profile,
                                            const ImportOptions& options) {
    RecognitionOutput output;
    nextFeatureId_ = 1;

    // NEW: Use boundary-edge detection (getCutLoops)
    auto cutLoops = analyzer.getCutLoops();

    // ALSO check inner wires on OUTER faces only (not inner tube surface)
    // Use isOuterSurface flag — based on normal direction, works for any wall thickness
    auto allFaces = analyzer.getFaces();
    for (const auto& face : allFaces) {
        if (face.isMainTubeFace && face.isOuterSurface) {
            auto innerLoops = analyzer.getInnerLoops(face.faceId);
            for (const auto& loop : innerLoops) {
                CutLoopInfo info;
                info.loopId = loop.loopId;
                info.bbox = loop.bbox;
                cutLoops.push_back(info);
            }
        }
    }

    // Deduplicate: same hole on multiple faces → keep only one
    // Use larger tolerance — same feature bbox centers may differ by up to 1mm
    // due to different parametric representations across split faces
    const double dedupTol = 1.0;  // 1mm — features closer than this are duplicates
    std::vector<CutLoopInfo> uniqueLoops;
    for (const auto& loop : cutLoops) {
        double cx = (loop.bbox.min.x + loop.bbox.max.x) / 2.0;
        double cy = (loop.bbox.min.y + loop.bbox.max.y) / 2.0;
        double cz = (loop.bbox.min.z + loop.bbox.max.z) / 2.0;
        double sx = loop.bbox.max.x - loop.bbox.min.x;
        double sy = loop.bbox.max.y - loop.bbox.min.y;
        double sz = loop.bbox.max.z - loop.bbox.min.z;

        bool isDuplicate = false;
        for (const auto& existing : uniqueLoops) {
            double ex = (existing.bbox.min.x + existing.bbox.max.x) / 2.0;
            double ey = (existing.bbox.min.y + existing.bbox.max.y) / 2.0;
            double ez = (existing.bbox.min.z + existing.bbox.max.z) / 2.0;
            double esx = existing.bbox.max.x - existing.bbox.min.x;
            double esy = existing.bbox.max.y - existing.bbox.min.y;
            double esz = existing.bbox.max.z - existing.bbox.min.z;
            double dist = std::sqrt((cx-ex)*(cx-ex) + (cy-ey)*(cy-ey) + (cz-ez)*(cz-ez));
            if (dist < dedupTol &&
                std::abs(sx - esx) < dedupTol &&
                std::abs(sy - esy) < dedupTol &&
                std::abs(sz - esz) < dedupTol) {
                isDuplicate = true;
                break;
            }
        }
        if (!isDuplicate) {
            uniqueLoops.push_back(loop);
        }
    }
    cutLoops = uniqueLoops;

    if (cutLoops.empty() && !options.onlyOuterWall) {
        // Final fallback: try all cylindrical faces
        auto mainFaces = findMainFaces(analyzer, profile);
        for (int faceId : mainFaces) {
            auto loops = analyzer.getInnerLoops(faceId);
            for (const auto& loop : loops) {
                CutLoopInfo info;
                info.loopId = loop.loopId;
                info.bbox = loop.bbox;
                cutLoops.push_back(info);
            }
        }
        if (!cutLoops.empty()) {
            output.warnings.push_back("Used inner-wire fallback method");
        }
    }

    if (cutLoops.empty()) {
        output.success = false;
        output.errorMessage = "No cut features detected";
        return output;
    }

    output.mainFaceCount = static_cast<int>(cutLoops.size());

    // Discretize each loop → CutFeature
    FeatureClassifier classifier;
    for (const auto& loop : cutLoops) {
        auto points = analyzer.discretizeLoop(loop.loopId, tol::chordCut);
        if (points.size() < 3) continue;

        CutFeature feature;
        feature.id = nextFeatureId_++;
        feature.origin = FeatureOrigin::FromSTEP;
        feature.boundary3D.points = points;
        feature.boundary3D.isClosed = true;
        feature.isThrough = true;
        feature.isClosed = true;
        feature.parentId = -1;
        feature.type = FeatureType::FreeformCutout;  // default, classify later
        // Reserve the remaining error budget for projection onto the stock chart.
        const double curvature=camTransverseCurvatureMax(camProfileFor(profile));
        const double spacing=curvature>0?std::min(tol::maxSegment,std::sqrt(tol::chordCut/curvature)):tol::maxSegment;
        const auto edges = analyzer.sourceLoopEdges(loop.loopId, tol::chordCut / 4, spacing);
        if (edges.isErr()) { output.errorMessage = edges.error().message; return output; }
        feature.sourceCurves.curves = edges.value();
        if (!options.onlyOuterWall) {
            feature.innerWallBoundary3D = analyzer.innerWallLoop(loop.loopId, tol::chordCut / 4);
        }

        output.features.features.push_back(feature);
    }

    // Detect end cuts by position
    classifier.detectEndCuts(output.features, profile);

    // Identify blind / scribed outer-wall pockets as Mark when identifyMarkingLayer is enabled
    if (options.identifyMarkingLayer && !options.onlyOuterWall) {
        for (auto& f : output.features.features) {
            if (!f.isEndCut() && f.innerWallBoundary3D.empty()) {
                f.type = FeatureType::Mark;
                f.isThrough = false;
            }
        }
    }

    // Nested hole recognition: order inner islands before enclosing outer holes and set parentId
    if (options.nestedHoleRecognition && output.features.features.size() > 1) {
        const double perim = std::max(1.0, profile.perimeter());
        const auto projectUnwrappedPoly = [&](const std::vector<Vec3>& pts3d) -> std::vector<Vec2> {
            std::vector<Vec2> poly;
            poly.reserve(pts3d.size());
            double prevS = 0.0;
            for (std::size_t i = 0; i < pts3d.size(); ++i) {
                const auto& v = pts3d[i];
                const double ang = std::atan2(v.z, v.y); // (-pi, pi]
                double s = (ang / (2.0 * 3.14159265358979323846)) * perim;
                if (s < 0.0) s += perim;
                if (i > 0) {
                    s = prevS + std::remainder(s - prevS, perim);
                }
                prevS = s;
                poly.push_back({v.x, s});
            }
            return poly;
        };
        const auto polyAreaAbs = [](const std::vector<Vec2>& pts) {
            double a = 0.0;
            for (std::size_t i = 0; i < pts.size(); ++i) {
                const auto& p = pts[i];
                const auto& q = pts[(i + 1) % pts.size()];
                a += p.x * q.y - p.y * q.x;
            }
            return 0.5 * std::abs(a);
        };
        const auto pointInPoly = [](Vec2 pt, const std::vector<Vec2>& poly) {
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

        std::vector<std::size_t> holeIndices;
        for (std::size_t i = 0; i < output.features.features.size(); ++i) {
            const auto& f = output.features.features[i];
            if (!f.isEndCut() && f.type != FeatureType::Mark && f.isClosed && f.boundary3D.points.size() >= 3) {
                holeIndices.push_back(i);
            }
        }
        if (holeIndices.size() >= 2) {
            const std::size_t nh = holeIndices.size();
            std::vector<std::vector<Vec2>> polys(nh);
            std::vector<double> areas(nh, 0.0);
            for (std::size_t k = 0; k < nh; ++k) {
                polys[k] = projectUnwrappedPoly(output.features.features[holeIndices[k]].boundary3D.points);
                areas[k] = polyAreaAbs(polys[k]);
            }
            const auto alignPolyTo = [&](std::vector<Vec2> child, double refY) {
                if (!child.empty()) {
                    const double shift = std::round((refY - child.front().y) / perim) * perim;
                    for (auto& pt : child) pt.y += shift;
                }
                return child;
            };
            std::vector<std::size_t> order(nh);
            for (std::size_t k = 0; k < nh; ++k) order[k] = k;
            std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                if (areas[a] > tol::coincident && areas[b] > areas[a] + tol::coincident) {
                    const auto ca = alignPolyTo(polys[a], polys[b].front().y);
                    if (pointInPoly(ca.front(), polys[b])) return true;
                }
                if (areas[b] > tol::coincident && areas[a] > areas[b] + tol::coincident) {
                    const auto cb = alignPolyTo(polys[b], polys[a].front().y);
                    if (pointInPoly(cb.front(), polys[a])) return false;
                }
                return a < b;
            });
            std::vector<CutFeature> sortedHoles;
            std::vector<std::vector<Vec2>> sortedPolys;
            std::vector<double> sortedAreas;
            sortedHoles.reserve(nh);
            sortedPolys.reserve(nh);
            sortedAreas.reserve(nh);
            for (std::size_t idx : order) {
                sortedHoles.push_back(std::move(output.features.features[holeIndices[idx]]));
                sortedPolys.push_back(std::move(polys[idx]));
                sortedAreas.push_back(areas[idx]);
            }
            for (std::size_t k = 0; k < nh; ++k) {
                output.features.features[holeIndices[k]] = std::move(sortedHoles[k]);
            }
            for (std::size_t i = 0; i < output.features.features.size(); ++i) {
                output.features.features[i].id = static_cast<int>(i) + 1;
                output.features.features[i].parentId = -1;
            }
            for (std::size_t k = 0; k < nh; ++k) {
                double bestArea = 1e30;
                int bestParentId = -1;
                for (std::size_t m = 0; m < nh; ++m) {
                    if (m == k || sortedAreas[m] <= sortedAreas[k] + tol::coincident) continue;
                    const auto ck = alignPolyTo(sortedPolys[k], sortedPolys[m].front().y);
                    const bool allIn = std::all_of(ck.begin(), ck.end(),
                                                   [&](Vec2 pt) { return pointInPoly(pt, sortedPolys[m]); });
                    if (allIn && sortedAreas[m] < bestArea) {
                        bestArea = sortedAreas[m];
                        bestParentId = output.features.features[holeIndices[m]].id;
                    }
                }
                output.features.features[holeIndices[k]].parentId = bestParentId;
            }
        }
    }

    // Step 4: Find optimal seam angle
    output.seamAngle = profile.isRound()?findOptimalSeamAngle(output.features.features, profile):0;

    output.success = true;
    return output;
}

std::vector<int> RecognitionStage::findMainFaces(ITubeAnalyzer& analyzer,
                                                  const TubeProfile& profile) {
    auto faces = analyzer.getFaces();
    std::vector<int> mainFaces;

    if (profile.isRound()) {
        int bestFace = -1;
        double bestSize = 0;
        for (const auto& f : faces) {
            if (f.surfaceType == SurfaceType::Cylindrical) {
                double size = f.bbox.sizeX() * f.bbox.sizeY() * f.bbox.sizeZ();
                if (size > bestSize) {
                    bestSize = size;
                    bestFace = f.faceId;
                }
            }
        }
        if (bestFace >= 0) mainFaces.push_back(bestFace);
    } else {
        std::vector<std::pair<double, int>> planarFaces;
        for (const auto& f : faces) {
            if (f.surfaceType == SurfaceType::Planar) {
                double size = f.bbox.sizeX() * std::max(f.bbox.sizeY(), f.bbox.sizeZ());
                planarFaces.push_back({size, f.faceId});
            }
        }
        std::sort(planarFaces.rbegin(), planarFaces.rend());
        const int maxFaces = std::min(4, static_cast<int>(planarFaces.size()));
        for (int i = 0; i < maxFaces; i++) {
            mainFaces.push_back(planarFaces[i].second);
        }
    }

    return mainFaces;
}

double RecognitionStage::findOptimalSeamAngle(const std::vector<CutFeature>& features,
                                               const TubeProfile& /*profile*/) {
    if (features.empty()) return 0.0;

    std::vector<double> angles;
    for (const auto& f : features) {
        angles.push_back(f.angularPosition);
    }
    std::sort(angles.begin(), angles.end());

    double maxGap = 0;
    double seamAngle = 0;
    for (size_t i = 0; i < angles.size(); i++) {
        size_t next = (i + 1) % angles.size();
        double gap = (next == 0) ? (360.0 - angles.back() + angles.front())
                                  : (angles[next] - angles[i]);
        if (gap > maxGap) {
            maxGap = gap;
            double midAngle = angles[i] + gap / 2.0;
            if (midAngle >= 360.0) midAngle -= 360.0;
            seamAngle = midAngle;
        }
    }
    return seamAngle;
}

} // namespace ltc
