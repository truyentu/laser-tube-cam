#include "CompensationStage.h"
#include <core/cut_side.h>
#include <core/tolerances.h>
#include <cmath>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace ltc {

CompensationOutput CompensationStage::execute(const ToolpathSet& rawPaths,
                                               const FeatureList& features,
                                               const ProcessParams& params,
                                               const TubeProfile& profile,
                                               ICurveOperations& curveOps) {
    CompensationOutput output;

    for (const auto& raw : rawPaths.paths) {
        const CutFeature* feature = features.findById(raw.featureId);
        if (!feature || !feature->enabled) {
            if (!feature)
                output.warnings.push_back("Feature " + std::to_string(raw.featureId) + " not found");
            output.compensatedPaths.paths.push_back(raw);
            continue;
        }

        auto compensated = compensatePath(raw, *feature, params, profile,
                                           curveOps, output.warnings);
        output.compensatedPaths.paths.push_back(compensated);
    }

    output.success = true;
    return output;
}

Toolpath CompensationStage::compensatePath(const Toolpath& raw,
                                            const CutFeature& feature,
                                            const ProcessParams& params,
                                            const TubeProfile& profile,
                                            ICurveOperations& curveOps,
                                            std::vector<std::string>& warnings) {
    Toolpath result = raw;

    // Skip compensation for engrave/mark
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark) {
        result.isCompensated = false;
        return result;
    }

    // Kerf offset. Hướng đến từ MỘT nguồn duy nhất: resolveCutSide() chọn bên
    // phế, wasteNormal() đổi nó thành hướng. Không tự suy lại ở đây.
    //
    // Code cũ giả định "left of tangent = inward cho contour CW" — SAI. Với CW
    // theo quy ước types.h:6 thì {-t.y, t.x} trỏ RA NGOÀI. Xem ví dụ số tính tay
    // trong core/cut_side.h. Sai này làm mọi lỗ cắt ra to hơn thiết kế.
    const CutSide side = resolveCutSide(feature, params.cutSide);

    if (feature.isClosed && result.points.size() >= 3) {
        const double offsetDist = params.kerf.width / 2.0;

        if (offsetDist > tol::coincident) {
            double perim = profile.perimeter();
            size_t n = result.points.size();

            // Remove closing point if present (last == first) — offset as pure loop
            bool hadClose = false;
            if (n >= 3 &&
                std::abs(result.points.back().x - result.points.front().x) < tol::coincident &&
                std::abs(result.points.back().a - result.points.front().a) < tol::coincident) {
                result.points.pop_back();
                n = result.points.size();
                hadClose = true;
            }
            if (n < 3) { return result; }

            // Work in UV space (x, a_as_arc_length)
            std::vector<Vec2> uvPts;
            uvPts.reserve(n);
            for (const auto& cl : result.points) {
                uvPts.push_back({cl.x, cl.a / 360.0 * perim});
            }

            // ĐO chiều quay từ chính dữ liệu, không giả định. ToolpathStage hiện
            // force CW, nhưng đo thì đúng cả khi điều đó thay đổi.
            Contour2D loop;
            loop.points = uvPts;
            loop.isClosed = true;
            const ContourDirection dir = (loop.signedArea() > 0.0)
                                             ? ContourDirection::CW
                                             : ContourDirection::CCW;

            std::vector<Vec2> offsetPts;
            offsetPts.reserve(n);
            for (size_t i = 0; i < n; i++) {
                size_t prev = (i == 0) ? n - 1 : i - 1;
                size_t next = (i + 1) % n;

                Vec2 d1 = (uvPts[i] - uvPts[prev]).normalized();
                Vec2 d2 = (uvPts[next] - uvPts[i]).normalized();
                Vec2 n1 = wasteNormal(d1, dir, side);
                Vec2 n2 = wasteNormal(d2, dir, side);
                Vec2 avgN = (n1 + n2).normalized();
                double dot = n1.dot(avgN);
                if (std::abs(dot) < 0.1) dot = 1.0;  // góc gãy — bỏ hiệu chỉnh miter

                offsetPts.push_back(uvPts[i] + avgN * (offsetDist / dot));
            }

            // Write back to CLPoints
            for (size_t i = 0; i < n; i++) {
                result.points[i].x = offsetPts[i].x;
                result.points[i].a = offsetPts[i].y / perim * 360.0;
            }

            // Re-add closing point if we removed one
            if (hadClose && !result.points.empty()) {
                CLPoint closePoint = result.points.front();
                closePoint.pointType = CLPoint::Cut;
                result.points.push_back(closePoint);
            }

            result.isCompensated = true;
        }
    }

    // Add lead-in/out
    if (feature.isClosed && result.points.size() >= 3) {
        addLeadIn(result, feature, params.leadInOut, profile, curveOps, side);
        // Lead-out (overcut) only for holes/cutouts, not end cuts
        if (feature.type != FeatureType::CopeCut &&
            feature.type != FeatureType::StraightEndCut &&
            feature.type != FeatureType::AngledEndCut) {
            addLeadOut(result, params.leadInOut, profile);
        }
    }

    return result;
}

void CompensationStage::addLeadIn(Toolpath& path, const CutFeature& feature,
                                   const LeadInOutParams& leadParams,
                                   const TubeProfile& profile,
                                   ICurveOperations& /*curveOps*/,
                                   CutSide resolvedSide) {
    if (leadParams.leadInType == LeadInOutParams::None) return;
    if (path.points.size() < 2) return;

    // Skip lead-in for non-through features
    if (feature.type == FeatureType::Engrave || feature.type == FeatureType::Mark) return;

    double perim = profile.perimeter();
    Vec2 entry{path.points[0].x, path.points[0].a / 360.0 * perim};
    Vec2 next{path.points[1].x, path.points[1].a / 360.0 * perim};
    Vec2 tangent = (next - entry).normalized();

    // Lead-in = đoạn thẳng vuông góc từ điểm mồi tới điểm vào.
    // Điểm mồi PHẢI nằm trong vùng phế — dùng cùng wasteNormal() như kerf offset
    // để hai thứ không bao giờ lệch nhau. Mồi vào phần giữ lại sẽ làm hỏng cạnh
    // thành phẩm: lỗ mồi rộng hơn kerf, xỉ bám, vùng ảnh hưởng nhiệt rộng.
    //
    // resolvedSide đã gồm cả override của user và các loại end cut/cope mà khối
    // if/else cũ liệt kê tay — xem resolveCutSide() trong core/cut_side.h.
    // Chiều quay đo từ dữ liệu, không giả định (như ở compensatePath).
    Contour2D loop;
    loop.points.reserve(path.points.size());
    for (const auto& cl : path.points) {
        loop.points.push_back({cl.x, cl.a / 360.0 * perim});
    }
    loop.isClosed = true;
    const ContourDirection dir = (loop.signedArea() > 0.0) ? ContourDirection::CW
                                                           : ContourDirection::CCW;

    const Vec2 normal = wasteNormal(tangent, dir, resolvedSide);

    double leadLength = leadParams.leadInLength;
    Vec2 piercePoint = entry + normal * leadLength;

    // Lead-in: pierce → entry (2 points, straight line perpendicular to contour)
    CLPoint pierceCL;
    pierceCL.x = piercePoint.x;
    pierceCL.a = piercePoint.y / perim * 360.0;
    pierceCL.feedrate = path.points[0].feedrate * 0.5;
    pierceCL.power = path.points[0].power;
    pierceCL.pointType = CLPoint::Pierce;

    CLPoint leadEndCL;
    leadEndCL.x = entry.x;
    leadEndCL.a = entry.y / perim * 360.0;
    leadEndCL.feedrate = path.points[0].feedrate * 0.5;
    leadEndCL.power = path.points[0].power;
    leadEndCL.pointType = CLPoint::LeadIn;

    path.points.insert(path.points.begin(), {pierceCL, leadEndCL});
    path.hasLeadIn = true;
}

void CompensationStage::addLeadOut(Toolpath& path, const LeadInOutParams& leadParams,
                                    const TubeProfile& profile) {
    if (leadParams.overcut <= 0) return;
    if (path.points.size() < 3) return;

    double R = profile.outerRadius;

    int cutStart = 0;
    for (int i = 0; i < static_cast<int>(path.points.size()); i++) {
        if (path.points[i].pointType == CLPoint::Cut) {
            cutStart = i;
            break;
        }
    }

    double accumulated = 0;
    int idx = cutStart + 1;
    while (accumulated < leadParams.overcut && idx < static_cast<int>(path.points.size())) {
        double dx = path.points[idx].x - path.points[idx-1].x;
        double da = (path.points[idx].a - path.points[idx-1].a) * M_PI / 180.0 * R;
        accumulated += std::sqrt(dx*dx + da*da);

        CLPoint pt = path.points[idx];
        pt.pointType = CLPoint::LeadOut;
        path.points.push_back(pt);
        idx++;
    }
    path.hasLeadOut = true;
}

} // namespace ltc
