#pragma once

#include "tube_profile.h"
#include "cam_surface.h"
#include "smart_draw.h"
#include "system_config.h"
#include <cstddef>
#include <vector>

namespace ltc {

// Một lỗ khoét trên bề mặt ống (parametric). Vị trí theo (x dọc ống, a góc chu vi).
struct HoleSpec {
    enum Kind { Round, Rect };

    Kind    kind = Round;
    double  x = 0.0;          // vị trí dọc ống (mm), trong [0, length]
    double  a = 0.0;          // góc quanh chu vi (deg)
    double  diameter = 0.0;   // dùng khi kind == Round
    double  width = 0.0;      // dùng khi kind == Rect
    double  height = 0.0;     // dùng khi kind == Rect
    bool    through = true;   // true = xuyên thành; false = khắc (marking)

    bool isValid(double tubeLength) const {
        if (x < 0.0 || x > tubeLength) return false;
        if (kind == Round) return diameter > 0.0;
        return width > 0.0 && height > 0.0;
    }
};

// Đặc tả để vẽ 1 part parametric (không import STEP). Core-only, KHÔNG OCCT.
struct PartDrawSpec {
    TubeProfile           profile;
    std::vector<HoleSpec> holes;
    // Rotations of the two cutoff planes; these never tilt the cutting head.
    double beginMiterDeg=0, beginBevelDeg=0, endMiterDeg=0, endBevelDeg=0;
    bool authoredInSmartDraw = false;
    std::vector<SmartDrawFeature> smartFeatures;
    AlgorithmAccuracyConfig authoringAccuracy{};

    CamProfile camProfile(double seam=0) const {
        auto p=camProfileFor(profile,seam);
        p.beginMiterDeg=beginMiterDeg; p.beginBevelDeg=beginBevelDeg;
        p.endMiterDeg=endMiterDeg; p.endBevelDeg=endBevelDeg; return p;
    }

    bool isValid() const {
        if (stockSectionKey(profile).empty() || !std::isfinite(profile.length)) return false;
        if (camProfilePerimeter(camProfile()).isErr()) return false;
        // Profile phải hợp lệ
        if (profile.length <= 0.0) return false;
        const double effWall = (profile.type == ProfileType::FlatSteel && profile.wallThickness <= 0.0)
            ? profile.height : profile.wallThickness;
        if (effWall <= 0.0) return false;

        if (profile.isRound()) {
            if (profile.outerRadius <= 0.0) return false;
            // Thành phải mỏng hơn bán kính (còn lỗ trong)
            if (profile.wallThickness >= profile.outerRadius) return false;
        } else if (!profile.isOpenProfile()) {
            if (profile.width <= 0.0 || profile.height <= 0.0) return false;
            // Thành mỏng hơn nửa cạnh nhỏ nhất
            double halfMin = 0.5 * (profile.width < profile.height
                                        ? profile.width : profile.height);
            if (profile.wallThickness >= halfMin) return false;
        }

        // Mọi lỗ phải nằm trong ống
        for (const auto& h : holes) {
            if (!h.isValid(profile.length)) return false;
        }

        std::size_t totalSmartInstances = 0;
        for (const auto& f : smartFeatures) {
            if (!validateSmartDrawFeature(f, profile)) return false;
            totalSmartInstances += smartFeatureInstanceCount(f);
            if (totalSmartInstances > kMaxSmartDrawExpandedInstances) return false;
        }
        return true;
    }
};

} // namespace ltc
