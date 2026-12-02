#include "tube_profile.h"
#include "cam_surface.h"
#include <algorithm>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

namespace ltc {

CamProfile camProfileFor(const TubeProfile &p,double seam) {
    CamProfile out;
    switch(p.type) {
    case ProfileType::Round: out.kind=CamProfileKind::Circle; break;
    case ProfileType::Square: out.kind=CamProfileKind::Square; break;
    case ProfileType::Rectangular: out.kind=CamProfileKind::Rectangle; break;
    case ProfileType::Ellipse: out.kind=CamProfileKind::Ellipse; break;
    case ProfileType::Stadium: out.kind=CamProfileKind::Stadium; break;
    case ProfileType::Angle: out.kind=CamProfileKind::Angle; break;
    case ProfileType::Channel: out.kind=CamProfileKind::Channel; break;
    case ProfileType::HBeam: out.kind=CamProfileKind::HBeam; break;
    case ProfileType::HotRolledAngle: out.kind=CamProfileKind::HotRolledAngle; break;
    case ProfileType::HotRolledChannel: out.kind=CamProfileKind::HotRolledChannel; break;
    case ProfileType::FlatSteel: out.kind=CamProfileKind::FlatSteel; break;
    case ProfileType::CSteel: out.kind=CamProfileKind::CSteel; break;
    case ProfileType::TSteel: out.kind=CamProfileKind::TSteel; break;
    default: out.kind=static_cast<CamProfileKind>(-1); break;
    }
    out.diameterMm=p.isRound()?2*p.outerRadius:0; out.widthMm=p.width; out.heightMm=p.height;
    out.cornerRadiusMm=p.type==ProfileType::Stadium?p.height/2:p.cornerRadius;
    out.wallMm=p.type==ProfileType::FlatSteel?(p.wallThickness>0?p.wallThickness:p.height):p.wallThickness;
    out.lengthMm=p.length;out.seamAngleDeg=seam;
    out.webThicknessMm=p.webThickness;
    out.tipRadiusMm=p.tipRadius;
    out.flangeSlope=p.flangeSlope;
    out.flangeLengthMm=p.flangeLength;
    return out;
}

std::string stockSectionKey(const TubeProfile &p, bool differentiateThickness) {
    const double effWall = p.type == ProfileType::FlatSteel
        ? (p.wallThickness > 0 ? p.wallThickness : p.height)
        : p.wallThickness;
    if (!std::isfinite(effWall) || effWall <= 0) return {};
    std::ostringstream key;
    key.imbue(std::locale::classic());
    key << std::setprecision(std::numeric_limits<double>::max_digits10);
    if (p.isRound()) {
        if (!std::isfinite(p.outerRadius) || p.outerRadius <= effWall) return {};
        key << "round/" << p.outerRadius;
    } else if (p.isRectangular()) {
        if (!std::isfinite(p.width) || !std::isfinite(p.height) || !std::isfinite(p.cornerRadius) ||
            p.width <= 2*effWall || p.height <= 2*effWall ||
            p.cornerRadius < 0 || p.cornerRadius > std::min(p.width,p.height)/2 ||
            (p.type==ProfileType::Square && std::abs(p.width-p.height)>1e-9)) return {};
        key << (p.type==ProfileType::Square ? "square/" : "rect/")
            << p.width << '/' << p.height << '/' << (p.cornerRadius==0 ? 0.0 : p.cornerRadius);
    } else if (p.type == ProfileType::Ellipse || p.type == ProfileType::Stadium) {
        if (!std::isfinite(p.width) || !std::isfinite(p.height) ||
            p.width <= 2*effWall || p.height <= 2*effWall ||
            p.width < p.height || (p.type == ProfileType::Stadium && p.width <= p.height)) return {};
        key << (p.type == ProfileType::Ellipse ? "ellipse/" : "stadium/") << p.width << '/' << p.height;
    } else if(p.isOpenProfile()) {
        auto profile=camProfileFor(p);profile.lengthMm=1;
        if(camProfilePerimeter(profile).isErr())return {};
        if(p.type==ProfileType::Angle || p.type==ProfileType::Channel || p.type==ProfileType::HBeam) {
            key << (p.type==ProfileType::Angle?"angle/":p.type==ProfileType::Channel?"channel/":"hbeam/")
                << p.width << '/' << p.height << '/' << (p.cornerRadius==0?0.:p.cornerRadius);
            if(p.type==ProfileType::HBeam) {
                if (differentiateThickness) {
                    key << '/' << effWall << '/' << effectiveWebThicknessMm(profile);
                }
                return key.str();
            }
        } else if(p.type==ProfileType::HotRolledAngle) {
            key << "hr-angle/" << p.width << '/' << p.height << '/' << (p.cornerRadius==0?0.:p.cornerRadius)
                << '/' << (p.tipRadius==0?0.:p.tipRadius);
        } else if(p.type==ProfileType::HotRolledChannel) {
            key << "hr-channel/" << p.width << '/' << p.height << '/' << (p.cornerRadius==0?0.:p.cornerRadius)
                << '/' << (p.tipRadius==0?0.:p.tipRadius) << '/' << (p.flangeSlope==0?0.:p.flangeSlope);
            if (differentiateThickness) {
                key << '/' << effWall << '/' << effectiveWebThicknessMm(profile);
            }
            return key.str();
        } else if(p.type==ProfileType::FlatSteel) {
            key << "flat/" << p.width << '/' << p.height;
            return key.str();
        } else if(p.type==ProfileType::CSteel) {
            key << "csteel/" << p.width << '/' << p.height << '/' << (p.cornerRadius==0?0.:p.cornerRadius)
                << '/' << p.flangeLength;
        } else if(p.type==ProfileType::TSteel) {
            key << "tsteel/" << p.width << '/' << p.height << '/' << (p.cornerRadius==0?0.:p.cornerRadius);
            if (differentiateThickness) {
                key << '/' << effWall << '/' << effectiveWebThicknessMm(profile);
            }
            return key.str();
        }
    } else return {};
    if (differentiateThickness) {
        key << '/' << effWall;
    }
    return key.str();
}

double TubeProfile::perimeter() const {
    if(type==ProfileType::Angle || type==ProfileType::HotRolledAngle)return height+width;
    if(type==ProfileType::Channel || type==ProfileType::HotRolledChannel || type==ProfileType::CSteel)return 2*height+width;
    if(type==ProfileType::FlatSteel)return width;
    if(type==ProfileType::HBeam)return 2*width+height-2*wallThickness;
    if(type==ProfileType::TSteel)return width+height-wallThickness;
    if (isRound()) {
        return 2.0 * M_PI * outerRadius;
    }
    if (type == ProfileType::Ellipse) {
        const double a = std::max(width,height)/2, b = std::min(width,height)/2;
        return 4*a*std::comp_ellint_2(std::sqrt(std::max(0.0,1-b*b/(a*a))));
    }
    if (type == ProfileType::Stadium) return 2*(width-height)+M_PI*height;

    // Rectangular/Square: 2*(W + H) - 8*r + 2*pi*r
    if (cornerRadius <= 0.0) {
        return 2.0 * (width + height);
    }
    return 2.0 * (width + height) - 8.0 * cornerRadius + 2.0 * M_PI * cornerRadius;
}

} // namespace ltc
