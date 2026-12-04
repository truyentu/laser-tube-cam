#include "cam_surface.h"
#include "cam_project.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>
#include <numbers>
#include <core/tolerances.h>

namespace ltc {
namespace {
CamPathError error(CamPathIssue code, const char *path, const char *message) {
    return {code, path, message};
}

Result<double, CamPathError> checkedPerimeter(const CamProfile &p) {
    using Out = Result<double, CamPathError>;
    if (p.kind != CamProfileKind::Circle && p.kind != CamProfileKind::Rectangle &&
        p.kind != CamProfileKind::Square && p.kind != CamProfileKind::Ellipse && p.kind != CamProfileKind::Stadium && !camIsOpenProfile(p))
        return Out::err(error(CamPathIssue::UnsupportedProducer, "/profile/kind", "Unsupported surface profile"));
    for (const double v : {p.diameterMm, p.widthMm, p.heightMm, p.cornerRadiusMm,
            p.lengthMm, p.wallMm, p.seamAngleDeg, p.beginMiterDeg, p.beginBevelDeg,
            p.endMiterDeg, p.endBevelDeg, p.webThicknessMm,
            p.tipRadiusMm, p.flangeSlope, p.flangeLengthMm})
        if (!std::isfinite(v))
            return Out::err(error(CamPathIssue::InvalidGeometry, "/profile", "Profile values must be finite"));
    if (p.diameterMm < 0 || p.widthMm < 0 || p.heightMm < 0 || p.cornerRadiusMm < 0 ||
        p.tipRadiusMm < 0 || p.flangeSlope < 0 || p.flangeLengthMm < 0 ||
        p.lengthMm <= 0 || p.wallMm <= 0 || std::abs(p.seamAngleDeg) > 360)
        return Out::err(error(CamPathIssue::InvalidGeometry, "/profile", "Invalid profile dimensions or seam"));
    const bool round = p.kind == CamProfileKind::Circle;
    const double minimum = round ? p.diameterMm : std::min(p.widthMm, p.heightMm);
    if (minimum <= 0 || p.webThicknessMm<0 || (!camIsOpenProfile(p) && (p.wallMm >= minimum / 2 || p.cornerRadiusMm > minimum / 2)) ||
        (p.kind == CamProfileKind::Square && std::abs(p.widthMm - p.heightMm) > tol::coincident))
        return Out::err(error(CamPathIssue::InvalidGeometry, "/profile", "Invalid section or wall thickness"));
    if(camIsOpenProfile(p)) {
        const double w=p.widthMm,h=p.heightMm,d=p.wallMm,r=p.cornerRadiusMm,d2=effectiveWebThicknessMm(p);
        double maxR=0;
        if(p.kind==CamProfileKind::Angle) {
            if(w<=d || h<=d)return Out::err(error(CamPathIssue::InvalidGeometry,"/profile","Angle legs must exceed thickness"));
            maxR=std::min(w-d,h-d);
        } else if(p.kind==CamProfileKind::HotRolledAngle) {
            if(w<=d || h<=d || p.tipRadiusMm>=d || r+p.tipRadiusMm>=std::min(w-d,h-d))
                return Out::err(error(CamPathIssue::InvalidGeometry,"/profile","Hot-rolled angle dimensions/radii invalid"));
            maxR=std::min(w-d,h-d);
        } else if(p.kind==CamProfileKind::Channel) {
            if(w<=2*d || h<=d)return Out::err(error(CamPathIssue::InvalidGeometry,"/profile","Channel has no open trough"));
            maxR=std::min(h-d,(w-2*d)/2);
        } else if(p.kind==CamProfileKind::HotRolledChannel) {
            const double theta = std::atan(p.flangeSlope);
            const double deltaT = 0.5 * std::max(0.0, h - d2 - (r + p.tipRadiusMm) * (1.0 - std::sin(theta))) * p.flangeSlope;
            if(w<=2*d || h<=d2 || p.tipRadiusMm>=d || p.flangeSlope>0.5 ||
               r+p.tipRadiusMm>=std::min(h-d2,(w-2*d)/2) ||
               (d - deltaT - p.tipRadiusMm * std::cos(theta)) <= 1e-4 ||
               2.0 * (d + deltaT + r * std::cos(theta)) >= w - 1e-4)
                return Out::err(error(CamPathIssue::InvalidGeometry,"/profile","Hot-rolled channel dimensions/radii invalid"));
            maxR=std::min(h-d2,(w-2*d)/2);
        } else if(p.kind==CamProfileKind::FlatSteel) {
            if(w<=0 || h<=0 || std::abs(d-h)>tol::coincident || r>0)
                return Out::err(error(CamPathIssue::InvalidGeometry,"/profile","Flat steel requires positive width and wallMm == heightMm"));
            maxR=1.0;
        } else if(p.kind==CamProfileKind::CSteel) {
            if(w<=2*d || h<=2*d || p.flangeLengthMm<=d || 2*p.flangeLengthMm>=w)
                return Out::err(error(CamPathIssue::InvalidGeometry,"/profile","C-steel requires d < flangeLength < width/2 and height > 2*d"));
            maxR=std::min({(h-2*d)/2, p.flangeLengthMm-d, (w-2*d)/2});
        } else if(p.kind==CamProfileKind::TSteel) {
            if(w<=d2 || h<=d)
                return Out::err(error(CamPathIssue::InvalidGeometry,"/profile","T-steel has no clear web/flange span"));
            maxR=std::min((w-d2)/2, h-d);
        } else {
            if(w<=d2 || h<=2*d)return Out::err(error(CamPathIssue::InvalidGeometry,"/profile","H-beam has no clear web/flange span"));
            maxR=std::min((w-d2)/2,(h-2*d)/2);
        }
        if(p.kind!=CamProfileKind::FlatSteel && r>=maxR)
            return Out::err(error(CamPathIssue::InvalidGeometry,"/profile/cornerRadiusMm","Root fillet exceeds section domain"));
    }
    if (!round && std::abs(p.seamAngleDeg) > tol::angleDeg)
        return Out::err(error(CamPathIssue::UnsupportedProducer, "/profile", "Non-round seam is unsupported"));
    if ((p.kind == CamProfileKind::Ellipse && (p.widthMm < p.heightMm || p.cornerRadiusMm != 0)) ||
        (p.kind == CamProfileKind::Stadium && (p.widthMm <= p.heightMm ||
            std::abs(p.cornerRadiusMm-p.heightMm/2) > tol::coincident)))
        return Out::err(error(CamPathIssue::InvalidGeometry, "/profile", "Invalid ellipse or stadium dimensions/radius"));
    for (const double angle : {p.beginMiterDeg, p.beginBevelDeg, p.endMiterDeg, p.endBevelDeg})
        if (std::abs(angle) >= 90)
            return Out::err(error(CamPathIssue::InvalidGeometry, "/profile", "End-plane angle must be inside (-90,90)"));
    const auto slope=[](double a){return std::tan(a*std::numbers::pi/180);};
    const double left=camSectionSupport(p,slope(p.beginMiterDeg),slope(p.beginBevelDeg));
    const double right=camSectionSupport(p,slope(p.endMiterDeg),slope(p.endBevelDeg));
    const double crossing=camIsOpenProfile(p)?camSectionSupport(p,slope(p.beginMiterDeg)-slope(p.endMiterDeg),
        slope(p.beginBevelDeg)-slope(p.endBevelDeg)):left+right;
    if (!std::isfinite(crossing) || crossing+tol::gapClose >= p.lengthMm)
        return Out::err(error(CamPathIssue::InvalidGeometry, "/profile", "Left and right end cut planes intersect within the tube section"));
    double perimeter = round ? std::numbers::pi * p.diameterMm :
        2 * (p.widthMm + p.heightMm) - (8-2*std::numbers::pi)*p.cornerRadiusMm;
    if(p.kind==CamProfileKind::Stadium) perimeter=2*(p.widthMm-p.heightMm)+std::numbers::pi*p.heightMm;
    if(camIsAngleLike(p.kind))perimeter=p.heightMm+p.widthMm;
    if(camIsChannelLike(p.kind))perimeter=2*p.heightMm+p.widthMm;
    if(p.kind==CamProfileKind::FlatSteel)perimeter=p.widthMm;
    if(p.kind==CamProfileKind::HBeam)perimeter=2*p.widthMm+p.heightMm-2*p.wallMm;
    if(p.kind==CamProfileKind::TSteel)perimeter=p.widthMm+p.heightMm-p.wallMm;
    if(p.kind==CamProfileKind::Ellipse) {
        const double a=p.widthMm/2,b=p.heightMm/2;
        perimeter=4*a*std::comp_ellint_2(std::sqrt(std::max(0.,1-b*b/(a*a))));
    }
    if (!std::isfinite(perimeter) || perimeter <= 0)
        return Out::err(error(CamPathIssue::InvalidGeometry, "/profile", "Surface perimeter overflow"));
    return Out::ok(perimeter);
}

double faceCoordinate(double u, double perimeter, std::size_t face) {
    // The two incident faces at the seam use different chart representatives.
    if (face == 3 && u <= tol::roundTrip) return u + perimeter;
    if (face == 0 && perimeter - u <= tol::roundTrip) return u - perimeter;
    return u;
}

Result<std::size_t, CamPathError> selectFace(double u, double perimeter,
    const std::array<double, 5> &bounds, std::optional<CamFace> face) {
    using Out = Result<std::size_t, CamPathError>;
    if (face && (*face < CamFace::Bottom || *face > CamFace::Left))
        return Out::err(error(CamPathIssue::InvalidGeometry, "/point/face", "Unknown surface face"));
    std::size_t selected = 0, matches = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        if (face && static_cast<std::size_t>(*face) != i) continue;
        const double local = faceCoordinate(u, perimeter, i);
        if (local >= bounds[i] - tol::roundTrip && local <= bounds[i + 1] + tol::roundTrip) {
            selected = i;
            ++matches;
        }
    }
    if (matches != 1)
        return Out::err(error(CamPathIssue::InvalidGeometry, "/point/face", "Point needs a matching, unambiguous face"));
    return Out::ok(selected);
}

Result<SurfaceValue, CamPathError> rectangleValue(const CamProfile &p, ChartPoint point,
    double perimeter, double aDeg, std::optional<CamFace> face) {
    using Out = Result<SurfaceValue, CamPathError>;
    const std::array<double, 5> bounds{0, p.widthMm, p.widthMm + p.heightMm,
        2 * p.widthMm + p.heightMm, perimeter};
    double u = std::fmod(point.sMm, perimeter);
    if (u < 0) u += perimeter;
    const auto selected = selectFace(u, perimeter, bounds, face);
    if (selected.isErr()) return Out::err(selected.error());
    const auto i = selected.value();
    const double local = std::clamp(faceCoordinate(u, perimeter, i), bounds[i], bounds[i + 1]);
    const double t = local - bounds[i], halfW = p.widthMm / 2, halfH = p.heightMm / 2;
    const std::array<Vec3, 4> positions{{{point.xMm, -halfH, -halfW + t},
        {point.xMm, -halfH + t, halfW}, {point.xMm, halfH, halfW - t},
        {point.xMm, halfH - t, -halfW}}};
    const std::array<Vec3, 4> normals{{{0, -1, 0}, {0, 0, 1}, {0, 1, 0}, {0, 0, -1}}};
    return Out::ok({positions[i], normals[i], aDeg});
}
} // namespace

bool camHasSharpCorners(const CamProfile &p) {
    return camIsOpenProfile(p) || ((p.kind==CamProfileKind::Square || p.kind==CamProfileKind::Rectangle) && p.cornerRadiusMm==0);
}
std::optional<std::pair<double,double>> camOpenFaceInterval(const CamProfile &p,CamFace face) {
    const double w=p.widthMm,h=p.heightMm;
    if(camIsAngleLike(p.kind)) {
        if(face==CamFace::Left)return std::pair{0.,h};
        if(face==CamFace::Bottom)return std::pair{h,h+w};
    } else if(camIsChannelLike(p.kind)) {
        if(face==CamFace::Left)return std::pair{0.,h};
        if(face==CamFace::Top)return std::pair{h,h+w};
        if(face==CamFace::Right)return std::pair{h+w,2*h+w};
    } else if(p.kind==CamProfileKind::FlatSteel) {
        if(face==CamFace::Top)return std::pair{0.,w};
    } else if(p.kind==CamProfileKind::HBeam) {
        if(face==CamFace::Top)return std::pair{0.,w};
        if(face==CamFace::Bottom)return std::pair{w,2*w};
        if(face==CamFace::Web)return std::pair{2*w,2*w+h-2*p.wallMm};
    } else if(p.kind==CamProfileKind::TSteel) {
        if(face==CamFace::Top)return std::pair{0.,w};
        if(face==CamFace::Web)return std::pair{w,w+h-p.wallMm};
    }
    return std::nullopt;
}
std::pair<double,double> camOpenFaceStockInterval(const CamProfile &p,CamFace face) {
    auto bounds=camOpenFaceInterval(p,face);
    if(!bounds)return {1.,0.};
    auto [lo,hi]=*bounds;
    if(camIsAngleLike(p.kind)) {
        if(face==CamFace::Left)lo-=kOpenTipExtensionLimitMm;
        if(face==CamFace::Bottom)hi+=kOpenTipExtensionLimitMm;
    } else if(camIsChannelLike(p.kind)) {
        if(face==CamFace::Left)lo-=kOpenTipExtensionLimitMm;
        if(face==CamFace::Right)hi+=kOpenTipExtensionLimitMm;
    } else if(p.kind==CamProfileKind::FlatSteel) {
        lo-=kOpenTipExtensionLimitMm;hi+=kOpenTipExtensionLimitMm;
    } else if(p.kind==CamProfileKind::HBeam && face!=CamFace::Web) {
        lo-=kOpenTipExtensionLimitMm;hi+=kOpenTipExtensionLimitMm;
    } else if(p.kind==CamProfileKind::TSteel) {
        if(face==CamFace::Top){lo-=kOpenTipExtensionLimitMm;hi+=kOpenTipExtensionLimitMm;}
        else if(face==CamFace::Web){lo-=kOpenTipExtensionLimitMm;}
    }
    return {lo,hi};
}
double camOpenWebFilletRadiusMm(const CamProfile &p) {
    if (p.kind != CamProfileKind::HBeam && p.kind != CamProfileKind::TSteel) return 0.0;
    const double r = p.cornerRadiusMm;
    if (!std::isfinite(r) || r <= tol::coincident / 100.0) return 0.0;
    const double v = effectiveWebThicknessMm(p) * 0.5;
    const double flangeLeg = p.widthMm * 0.5 - v;
    const double webSpan = (p.kind == CamProfileKind::HBeam)
        ? (p.heightMm - 2.0 * p.wallMm)
        : (p.heightMm - p.wallMm);
    const double maxR = 0.48 * std::min(flangeLeg, webSpan);
    return (maxR > tol::coincident / 100.0 && r < maxR) ? r : 0.0;
}
double camOpenWebFilletClearanceMm(const CamProfile &p) {
    const double r = camOpenWebFilletRadiusMm(p);
    if (r <= 0.0) return 0.0;
    // Climb up to 62 deg along the root fillet cylinder (88.3% of R transverse span,
    // >53% of R elevation), eliminating the fillet gap while keeping bounded |d2z/dy2|
    // and collision-free 4-axis nozzle clearance even for wide custom heads in narrow throats.
    constexpr double kMaxClimbRad = 62.0 * std::numbers::pi / 180.0;
    const double geoClearance = r * (1.0 - std::sin(kMaxClimbRad));
    const double minSafeClearance = std::min(0.25 * r, 0.25);
    return std::min(0.45 * r, std::max(geoClearance, minSafeClearance));
}
std::pair<double,double> camOpenWebActiveInterval(const CamProfile &p) {
    const auto base = camOpenFaceInterval(p, CamFace::Web);
    if (!base) return {1.0, 0.0};
    auto [lo, hi] = *base;
    const double clearance = camOpenWebFilletClearanceMm(p);
    if (clearance > 0.0) {
        if (p.kind == CamProfileKind::HBeam) lo += clearance;
        hi -= clearance;
    }
    return {lo, hi};
}
double camOpenWebFilletZ(const CamProfile &p, double y) {
    const double v = effectiveWebThicknessMm(p) * 0.5;
    const double r = camOpenWebFilletRadiusMm(p);
    if (r <= 0.0) return v;
    const double hInner = p.heightMm * 0.5 - p.wallMm;
    double dy = 0.0;
    if (y > hInner - r) {
        dy = std::clamp(y - (hInner - r), 0.0, r);
    } else if (p.kind == CamProfileKind::HBeam && y < -hInner + r) {
        dy = std::clamp((-hInner + r) - y, 0.0, r);
    }
    if (dy <= 0.0) return v;
    return v + r - std::sqrt(std::max(0.0, r * r - dy * dy));
}
double camOpenWebFilletCurvatureAtS(const CamProfile &p, double sMm) {
    const double r = camOpenWebFilletRadiusMm(p);
    if (r <= 0.0) return 0.0;
    const double hInner = p.heightMm * 0.5 - p.wallMm;
    const double y = (p.kind == CamProfileKind::HBeam)
        ? (-hInner + (sMm - 2.0 * p.widthMm))
        : (-p.heightMm * 0.5 + (sMm - p.widthMm));
    double dy = 0.0;
    if (y > hInner - r) {
        dy = y - (hInner - r);
    } else if (p.kind == CamProfileKind::HBeam && y < -hInner + r) {
        dy = (-hInner + r) - y;
    }
    if (dy <= tol::roundTrip) return 0.0;
    const double maxDy = std::max(0.0, r - 0.5 * camOpenWebFilletClearanceMm(p));
    dy = std::min(dy, maxDy);
    const double rem = std::max(1e-6, r * r - dy * dy);
    return (r * r) / (rem * std::sqrt(rem));
}
double camEllipseArcLength(double a,double b,double theta) {
    // Restrict the incomplete integral to [0,pi/2]: MSVC's implementation
    // can return NaN for an argument just across pi from atan2 round-off.
    const double turn=2*std::numbers::pi,quarterAngle=std::numbers::pi/2;
    const double winding=std::floor(theta/turn),u=theta-winding*turn;
    const double e=std::sqrt(std::max(0.,1-b*b/(a*a)));
    const double quarter=a*std::comp_ellint_2(e);
    const int quadrant=std::min(3,static_cast<int>(u/quarterAngle));
    const double alpha=std::clamp(u-quadrant*quarterAngle,0.,quarterAngle);
    const double partial=quadrant%2?quarter-a*std::ellint_2(e,quarterAngle-alpha):a*std::ellint_2(e,alpha);
    return winding*4*quarter+quadrant*quarter+partial;
}
Result<double,CamPathError> camProfilePerimeter(const CamProfile &p) { return checkedPerimeter(p); }
double camSectionSupport(const CamProfile &p,double ky,double kz) {
    if(camIsAngleLike(p.kind)) {
        const double h=p.heightMm/2,w=p.widthMm/2,d=p.wallMm;
        const std::array<std::pair<double,double>,6> vertices{{{h,-w},{h,-w+d},{-h+d,-w+d},{-h+d,w},{-h,w},{-h,-w}}};
        double support=-INFINITY;
        for(auto [y,z]:vertices)support=std::max(support,ky*y+kz*z);
        return support;
    }
    if(p.kind==CamProfileKind::TSteel) {
        const double h=p.heightMm/2,w=p.widthMm/2,d=p.wallMm,v=effectiveWebThicknessMm(p)/2;
        const std::array<std::pair<double,double>,8> vertices{{{h-d,-w},{h,-w},{h,w},{h-d,w},{h-d,v},{-h,v},{-h,-v},{h-d,-v}}};
        double support=-INFINITY;
        for(auto [y,z]:vertices)support=std::max(support,ky*y+kz*z);
        return support;
    }
    if(camIsChannelLike(p.kind) || p.kind==CamProfileKind::HBeam || p.kind==CamProfileKind::FlatSteel)
        return p.heightMm/2*std::abs(ky)+p.widthMm/2*std::abs(kz);
    if(p.kind==CamProfileKind::Circle) return p.diameterMm/2*std::hypot(ky,kz);
    if(p.kind==CamProfileKind::Ellipse) return std::hypot(p.heightMm/2*ky,p.widthMm/2*kz);
    const double r=p.kind==CamProfileKind::Stadium?p.heightMm/2:p.cornerRadiusMm;
    return (p.heightMm/2-r)*std::abs(ky)+(p.widthMm/2-r)*std::abs(kz)+r*std::hypot(ky,kz);
}
std::pair<double,double> camEndBounds(const CamProfile &p,double y,double z) {
    const auto k=[](double a){return std::tan(a*std::numbers::pi/180);};
    const double ly=k(p.beginMiterDeg),lz=k(p.beginBevelDeg),ry=k(p.endMiterDeg),rz=k(p.endBevelDeg);
    const double shift=camSectionSupport(p,-ly,-lz);
    return {shift+ly*y+lz*z,p.lengthMm+shift+ry*y+rz*z};
}
double axialEnvelopeMaxMm(const CamProfile &p) {
    const auto k=[](double a){return std::tan(a*std::numbers::pi/180);};
    return p.lengthMm+camSectionSupport(p,-k(p.beginMiterDeg),-k(p.beginBevelDeg))+
        camSectionSupport(p,k(p.endMiterDeg),k(p.endBevelDeg));
}
bool canFlipPlacementZ(CamProfileKind kind) {
    return !camIsAngleLike(kind) && !camIsChannelLike(kind) &&
           kind!=CamProfileKind::FlatSteel && kind!=CamProfileKind::TSteel;
}
bool validPlacementRotation(CamProfileKind kind,double deg) {
    if(!std::isfinite(deg))return false;
    const double period=kind==CamProfileKind::Square?90.:
        (!canFlipPlacementZ(kind))?360.:180.;
    return kind==CamProfileKind::Circle||std::abs(std::remainder(deg,period))<=tol::angleDeg;
}
std::pair<CamEndPlane,CamEndPlane> camPlacementEndPlanes(const CamProfile &p,double deg,bool flip) {
    const auto slope=[](double a){return std::tan(a*std::numbers::pi/180);};
    const double ly=slope(p.beginMiterDeg),lz=slope(p.beginBevelDeg),ry=slope(p.endMiterDeg),rz=slope(p.endBevelDeg);
    const double shift=camSectionSupport(p,-ly,-lz),a=deg*std::numbers::pi/180,c=std::cos(a),s=std::sin(a);
    if(!flip)return {{shift,ly*c-lz*s,ly*s+lz*c},{p.lengthMm+shift,ry*c-rz*s,ry*s+rz*c}};
    const double length=axialEnvelopeMaxMm(p);
    return {{length-p.lengthMm-shift,ry*c+rz*s,ry*s-rz*c},{length-shift,ly*c+lz*s,ly*s-lz*c}};
}
double deltaTouch(const CamProfile &a,const ResultPlacement &pa,const CamProfile &b,const ResultPlacement &pb) {
    const auto right=camPlacementEndPlanes(a,pa.rotationDeg,pa.flipZ).second;
    const auto left=camPlacementEndPlanes(b,pb.rotationDeg,pb.flipZ).first;
    return right.constantMm-left.constantMm+camSectionSupport(a,right.ky-left.ky,right.kz-left.kz);
}
namespace {
bool hasActiveSplicingOnEnd(const CamPart &p, CutoffEnd end, MaleFemaleSplicingIntent *outIntent = nullptr) {
    for (const auto &c : p.contours) {
        if (!c.enabled || c.kind != ContourKind::Cutoff || c.cutoffEnd != end) continue;
        const auto it = p.craft.contours.find(c.ref.localId);
        if (it != p.craft.contours.end() && it->second.splicing.has_value()) {
            if (outIntent) *outIntent = *it->second.splicing;
            return true;
        }
    }
    return false;
}
bool partHasSmartFeatures(const CamPart &part) {
    return std::any_of(part.source.smartFeatures.begin(), part.source.smartFeatures.end(), [](const auto &f) {
        return !f.hidden && (std::holds_alternative<SmartPlaneCut>(f.data) || std::holds_alternative<SmartArcEnd>(f.data));
    });
}
bool partHasImportedEnd3D(const CamPart &part) {
    return std::any_of(part.contours.begin(), part.contours.end(), [](const auto &c) {
        return c.enabled && c.kind == ContourKind::Cutoff && c.endBoundary3D.size() >= 3;
    });
}
bool partHas3DEndGeometry(const CamPart &part) {
    return partHasSmartFeatures(part) || partHasImportedEnd3D(part);
}
double interpPolylineXAtYZ(const std::vector<Vec3> &poly, double y, double z, double *outDistSq = nullptr) {
    if (poly.empty()) {
        if (outDistSq) *outDistSq = std::numeric_limits<double>::infinity();
        return 0.0;
    }
    double bestDistSq = std::numeric_limits<double>::infinity();
    double bestX = poly.front().x;
    for (std::size_t i = 0; i + 1 < poly.size(); ++i) {
        const double dy = poly[i + 1].y - poly[i].y;
        const double dz = poly[i + 1].z - poly[i].z;
        const double lenSq = dy * dy + dz * dz;
        const double t = lenSq > 1e-18
            ? std::clamp(((y - poly[i].y) * dy + (z - poly[i].z) * dz) / lenSq, 0.0, 1.0)
            : 0.0;
        const double qy = poly[i].y + t * dy;
        const double qz = poly[i].z + t * dz;
        const double dSq = (y - qy) * (y - qy) + (z - qz) * (z - qz);
        if (dSq < bestDistSq) {
            bestDistSq = dSq;
            bestX = poly[i].x + t * (poly[i + 1].x - poly[i].x);
        }
    }
    if (outDistSq) *outDistSq = bestDistSq;
    return bestX;
}
std::pair<double, double> inversePartCorrectionsYZ(const CamPart &part, double y, double z) {
    for (auto it = part.source.partCorrections.rbegin(); it != part.source.partCorrections.rend(); ++it) {
        if (it->kind == PartCorrectionOpKind::MirrorYoz) {
            if (camIsAngleLike(part.profile.kind)) std::swap(y, z);
            else z = -z;
        } else if (it->kind == PartCorrectionOpKind::RotateSection && std::abs(it->rotateAngleDeg) > 1e-9) {
            const double rad = -it->rotateAngleDeg * std::numbers::pi / 180.0;
            const double c = std::cos(rad), s = std::sin(rad);
            const double ny = y * c - z * s;
            const double nz = y * s + z * c;
            y = ny;
            z = nz;
        }
    }
    return {y, z};
}
std::pair<double, double> rawSmartEndBoundsAt(const CamPart &part, double yPost, double zPost) {
    const CamProfile &baseProf = partHasSmartFeatures(part) && part.source.preCorrectionProfile
        ? *part.source.preCorrectionProfile
        : part.profile;
    const auto [y, z] = partHasSmartFeatures(part)
        ? inversePartCorrectionsYZ(part, yPost, zPost)
        : std::pair<double, double>{yPost, zPost};
    const double rawBaseLen = part.source.authoredLengthMm > 0.0
        ? part.source.authoredLengthMm
        : baseProf.lengthMm;
    auto [xL, xR] = camEndBounds(baseProf, y, z);
    if (part.source.authoredLengthMm > 0.0 &&
        std::abs(baseProf.beginMiterDeg) <= tol::angleDeg &&
        std::abs(baseProf.endMiterDeg) <= tol::angleDeg &&
        std::abs(baseProf.beginBevelDeg) <= tol::angleDeg &&
        std::abs(baseProf.endBevelDeg) <= tol::angleDeg) {
        xL = 0.0;
        xR = rawBaseLen;
    }
    for (const auto &feat : part.source.smartFeatures) {
        if (feat.hidden) continue;
        if (const auto *pc = std::get_if<SmartPlaneCut>(&feat.data)) {
            Vec3 n = smartPlaneCutNormal(*pc);
            if (n.x < 0.0) n = {-n.x, -n.y, -n.z};
            const double len = n.length();
            if (len > 1e-9) {
                n = n * (1.0 / len);
                if (std::abs(n.x) >= 0.15) {
                    const double xp = pc->xMm - (n.y * (y - pc->yMm) + n.z * (z - pc->zMm)) / n.x;
                    if (pc->cutLeftSide) xL = std::max(xL, xp);
                    else xR = std::min(xR, xp);
                }
            }
        } else if (const auto *ae = std::get_if<SmartArcEnd>(&feat.data)) {
            const double rotRad = ae->rotateXDeg * std::numbers::pi / 180.0;
            const double cr = std::cos(rotRad), sr = std::sin(rotRad);
            const double yLoc = y * cr + z * sr;
            const double zLoc = -y * sr + z * cr;
            const double u = !ae->reverseAxis ? yLoc : zLoc;
            const double u0 = ae->centerOffsetMm;
            const double r = std::max(0.5, ae->radiusMm);
            const bool isRound = (baseProf.kind == CamProfileKind::Circle);
            const double maxDim = std::max({baseProf.widthMm, baseProf.heightMm, baseProf.diameterMm, 2.0});
            if (ae->endProfileKind == EndCutProfileKind::ConcaveRhombus) {
                const double d = std::max(0.5, ae->penetrationMm);
                const double hHalf = std::max(1.0, isRound ? baseProf.diameterMm * 0.5
                    : 0.5 * (!ae->reverseAxis ? baseProf.heightMm : baseProf.widthMm));
                const double slope = d / hHalf;
                if (ae->rightEnd) xR = std::min(xR, (rawBaseLen - d) + slope * std::abs(u - u0));
                else xL = std::max(xL, d - slope * std::abs(u - u0));
            } else if (ae->endProfileKind == EndCutProfileKind::ConvexRhombus) {
                const double d = std::max(0.5, ae->penetrationMm);
                const double hHalf = std::max(1.0, isRound ? baseProf.diameterMm * 0.5
                    : 0.5 * (!ae->reverseAxis ? baseProf.heightMm : baseProf.widthMm));
                const double slope = d / hHalf;
                if (ae->rightEnd) xR = std::min(xR, rawBaseLen - slope * std::abs(u - u0));
                else xL = std::max(xL, slope * std::abs(u - u0));
            } else if (ae->endProfileKind == EndCutProfileKind::ConvexArc) {
                const double rCrown = std::max(r, 0.5005 * maxDim);
                const double du = zLoc - u0;
                const double dx = std::abs(du) <= rCrown ? std::sqrt(std::max(0.0, rCrown * rCrown - du * du)) : 0.0;
                if (ae->rightEnd) xR = std::min(xR, (rawBaseLen - rCrown) + dx);
                else xL = std::max(xL, rCrown - dx);
            } else if (ae->crownCutMode) {
                const double L = std::max(0.5, ae->penetrationMm);
                const bool rearEnd = (ae->reverseAxis || ae->rightEnd);
                const double du = zLoc - u0;
                const double dx = std::abs(du) <= r ? std::sqrt(std::max(0.0, r * r - du * du)) : 0.0;
                if (rearEnd) xR = std::min(xR, (rawBaseLen - L) + dx);
                else xL = std::max(xL, L - dx);
            } else if (std::abs(ae->tiltDeg) > 1e-12) {
                const double xc = ae->rightEnd ? (rawBaseLen - ae->penetrationMm) : ae->penetrationMm;
                const double dz = zLoc - u0;
                if (std::abs(dz) <= r) {
                    const double rho = std::sqrt(std::max(0.0, r * r - dz * dz));
                    const double tiltRad = ae->tiltDeg * std::numbers::pi / 180.0;
                    const double ct = std::cos(tiltRad), st = std::sin(tiltRad);
                    const double safeCt = std::abs(ct) < 0.1 ? (ct < 0.0 ? -0.1 : 0.1) : ct;
                    if (ae->rightEnd) xR = std::min(xR, xc - yLoc * (st / safeCt) - rho / std::abs(safeCt));
                    else xL = std::max(xL, xc - yLoc * (st / safeCt) + rho / std::abs(safeCt));
                }
            } else {
                const double xc = ae->rightEnd ? (rawBaseLen - ae->penetrationMm) : ae->penetrationMm;
                const double du = u - u0;
                if (std::abs(du) <= r) {
                    const double dx = std::sqrt(std::max(0.0, r * r - du * du));
                    if (ae->rightEnd) xR = std::min(xR, xc - dx);
                    else xL = std::max(xL, xc + dx);
                }
            }
        }
    }
    return {xL, xR};
}
std::vector<SurfaceValue> samplePerimeterStations(const CamProfile &p) {
    std::vector<SurfaceValue> out;
    const auto perim = checkedPerimeter(p);
    if (perim.isErr()) return out;
    if (camIsOpenProfile(p)) {
        for (CamFace f : {CamFace::Bottom, CamFace::Right, CamFace::Top, CamFace::Left, CamFace::Web}) {
            const auto iv = camOpenFaceInterval(p, f);
            if (!iv) continue;
            constexpr int kSteps = 48;
            for (int i = 0; i <= kSteps; ++i) {
                const double s = iv->first + (iv->second - iv->first) * (static_cast<double>(i) / kSteps);
                const auto sv = evaluateCamStockSurface(p, {0.0, s}, f);
                if (sv.isOk()) out.push_back(sv.value());
            }
        }
        return out;
    }
    if (camHasSharpCorners(p)) {
        const double w = p.widthMm, h = p.heightMm;
        const std::array<std::pair<CamFace, std::pair<double, double>>, 4> faces{{
            {CamFace::Bottom, {0.0, w}},
            {CamFace::Right, {w, w + h}},
            {CamFace::Top, {w + h, 2.0 * w + h}},
            {CamFace::Left, {2.0 * w + h, 2.0 * (w + h)}}
        }};
        for (const auto &[face, iv] : faces) {
            constexpr int kSteps = 48;
            for (int i = 0; i <= kSteps; ++i) {
                const double s = iv.first + (iv.second - iv.first) * (static_cast<double>(i) / kSteps);
                const auto sv = evaluateCamStockSurface(p, {0.0, s}, face);
                if (sv.isOk()) out.push_back(sv.value());
            }
        }
        return out;
    }
    const double P = perim.value();
    constexpr int kUniform = 288;
    std::vector<double> sSamples;
    sSamples.reserve(kUniform + 16);
    for (int i = 0; i < kUniform; ++i) {
        sSamples.push_back(P * (static_cast<double>(i) / kUniform));
    }
    if (p.kind == CamProfileKind::Square || p.kind == CamProfileKind::Rectangle || p.kind == CamProfileKind::Stadium) {
        const double r = p.kind == CamProfileKind::Stadium ? p.heightMm * 0.5 : p.cornerRadiusMm;
        const double q = r * std::numbers::pi * 0.5;
        const std::array<double, 8> segs{p.widthMm - 2.0 * r, q, p.heightMm - 2.0 * r, q,
                                         p.widthMm - 2.0 * r, q, p.heightMm - 2.0 * r, q};
        double acc = 0.0;
        for (double len : segs) {
            double sm = std::fmod(acc, P);
            if (sm < 0.0) sm += P;
            sSamples.push_back(sm);
            acc += len;
        }
    }
    std::sort(sSamples.begin(), sSamples.end());
    out.reserve(sSamples.size() + 1);
    double prevS = -1.0;
    for (double s : sSamples) {
        if (prevS >= 0.0 && std::abs(s - prevS) <= 1e-6) continue;
        prevS = s;
        const auto sv = evaluateCamStockSurface(p, {0.0, s}, std::nullopt);
        if (sv.isOk()) out.push_back(sv.value());
    }
    if (!out.empty()) out.push_back(out.front()); // Close loop for perimeter integration
    return out;
}
double smartNormalizationShiftMm(const CamPart &part) {
    bool hasSmartEnd = false;
    for (const auto &f : part.source.smartFeatures) {
        if (!f.hidden && (std::holds_alternative<SmartPlaneCut>(f.data) || std::holds_alternative<SmartArcEnd>(f.data))) {
            hasSmartEnd = true;
            break;
        }
    }
    if (!hasSmartEnd) return 0.0;
    const auto stations = samplePerimeterStations(part.profile);
    if (stations.empty()) return 0.0;
    double minRawL = std::numeric_limits<double>::infinity();
    for (const auto &sv : stations) {
        const auto [xL, xR] = rawSmartEndBoundsAt(part, sv.position.y, sv.position.z);
        (void)xR;
        minRawL = std::min(minRawL, xL);
    }
    return std::isfinite(minRawL) ? minRawL : 0.0;
}
Vec3 inversePlacementTransverse(Vec3 stockYZ, double rotationDeg, bool flipZ) {
    const double rad = -rotationDeg * std::numbers::pi / 180.0;
    const double c = std::cos(rad), s = std::sin(rad);
    double y = stockYZ.y * c - stockYZ.z * s;
    double z = stockYZ.y * s + stockYZ.z * c;
    if (flipZ) y = -y;
    return {0.0, y, z};
}
std::pair<double, double> normalizedLocalEndBoundsAt(const CamPart &part, double locY, double locZ, double normShiftMm) {
    const double axMax = axialEnvelopeMaxMm(part.profile);
    auto [rawL, rawR] = rawSmartEndBoundsAt(part, locY, locZ);
    double xL = std::clamp(rawL - normShiftMm, 0.0, axMax);
    double xR = std::clamp(rawR - normShiftMm, 0.0, axMax);
    double bestStartDistSq = std::numeric_limits<double>::infinity();
    double bestEndDistSq = std::numeric_limits<double>::infinity();
    for (const auto &c : part.contours) {
        if (!c.enabled || c.kind != ContourKind::Cutoff || c.endBoundary3D.size() < 3) continue;
        double dSq = std::numeric_limits<double>::infinity();
        const double candX = std::clamp(interpPolylineXAtYZ(c.endBoundary3D, locY, locZ, &dSq), 0.0, axMax);
        if (c.cutoffEnd == CutoffEnd::Start && dSq < bestStartDistSq) {
            bestStartDistSq = dSq;
            xL = candX;
        } else if (c.cutoffEnd == CutoffEnd::End && dSq < bestEndDistSq) {
            bestEndDistSq = dSq;
            xR = candX;
        }
    }
    return {xL, xR};
}
double evalPlacementEndX(const CamPart &part, const ResultPlacement &pl, double stockY, double stockZ,
                         bool rightFacingOnStock, double normShiftMm) {
    const Vec3 loc = inversePlacementTransverse({0.0, stockY, stockZ}, pl.rotationDeg, pl.flipZ);
    const double axMax = axialEnvelopeMaxMm(part.profile);
    const auto [xL, xR] = normalizedLocalEndBoundsAt(part, loc.y, loc.z, normShiftMm);
    if (!pl.flipZ) {
        return rightFacingOnStock ? xR : xL;
    }
    return rightFacingOnStock ? (axMax - xL) : (axMax - xR);
}
double pointToSegmentDistSq3D(const Vec3 &p, const Vec3 &a, const Vec3 &b) {
    const Vec3 ab = b - a;
    const double lenSq = ab.dot(ab);
    if (lenSq <= 1e-18) return (p - a).dot(p - a);
    const double t = std::clamp((p - a).dot(ab) / lenSq, 0.0, 1.0);
    const Vec3 proj = a + ab * t;
    return (p - proj).dot(p - proj);
}
double minDistToPolyline3D(const Vec3 &p, const std::vector<Vec3> &poly) {
    if (poly.empty()) return std::numeric_limits<double>::infinity();
    if (poly.size() == 1) return (p - poly.front()).length();
    double bestSq = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i + 1 < poly.size(); ++i) {
        bestSq = std::min(bestSq, pointToSegmentDistSq3D(p, poly[i], poly[i + 1]));
    }
    return std::sqrt(bestSq);
}
bool sameOriginOrPart(const CamPart &a, const CamPart &b) {
    if (a.id == b.id) return true;
    const std::string oa = a.source.originPartId.empty() ? a.id : a.source.originPartId;
    const std::string ob = b.source.originPartId.empty() ? b.id : b.source.originPartId;
    return oa == ob;
}
} // namespace

bool camPartHas3DEndOrSplicing(const CamPart &part) {
    if (std::abs(part.profile.beginMiterDeg) > tol::angleDeg ||
        std::abs(part.profile.endMiterDeg) > tol::angleDeg ||
        std::abs(part.profile.beginBevelDeg) > tol::angleDeg ||
        std::abs(part.profile.endBevelDeg) > tol::angleDeg)
        return true;
    if (partHas3DEndGeometry(part)) return true;
    for (const auto &c : part.contours) {
        if (!c.enabled || c.kind != ContourKind::Cutoff) continue;
        if (!c.planar && (!camIsOpenProfile(part.profile) || partHas3DEndGeometry(part))) return true;
        const auto it = part.craft.contours.find(c.ref.localId);
        if (it != part.craft.contours.end() && it->second.splicing.has_value()) return true;
    }
    return false;
}

std::pair<double, double> camPartEndBounds3D(const CamPart &part, double y, double z) {
    const double shift = smartNormalizationShiftMm(part);
    return normalizedLocalEndBoundsAt(part, y, z, shift);
}

double deltaTouchPart(const CamPart &a, const ResultPlacement &pa, const CamPart &b, const ResultPlacement &pb) {
    const bool aHas3D = partHas3DEndGeometry(a);
    const bool bHas3D = partHas3DEndGeometry(b);
    const CutoffEnd aEnd = pa.flipZ ? CutoffEnd::Start : CutoffEnd::End;
    const CutoffEnd bStart = pb.flipZ ? CutoffEnd::End : CutoffEnd::Start;
    MaleFemaleSplicingIntent spA{}, spB{};
    const bool aSpliced = hasActiveSplicingOnEnd(a, aEnd, &spA);
    const bool bSpliced = hasActiveSplicingOnEnd(b, bStart, &spB);

    const double shiftA = smartNormalizationShiftMm(a);
    const double shiftB = smartNormalizationShiftMm(b);
    double baseStep = deltaTouch(a.profile, pa, b.profile, pb);
    if (aHas3D || bHas3D) {
        const auto stations = samplePerimeterStations(a.profile);
        if (!stations.empty()) {
            double maxDiff = -std::numeric_limits<double>::infinity();
            for (const auto &sv : stations) {
                const double xRightA = evalPlacementEndX(a, pa, sv.position.y, sv.position.z, true, shiftA);
                const double xLeftB = evalPlacementEndX(b, pb, sv.position.y, sv.position.z, false, shiftB);
                maxDiff = std::max(maxDiff, xRightA - xLeftB);
            }
            if (std::isfinite(maxDiff)) baseStep = maxDiff;
        }
    }
    if (aSpliced || bSpliced) {
        auto rightPlane = camPlacementEndPlanes(a.profile, pa.rotationDeg, pa.flipZ).second;
        auto leftPlane = camPlacementEndPlanes(b.profile, pb.rotationDeg, pb.flipZ).first;
        const double hy = std::max(1.0, (a.profile.kind == CamProfileKind::Circle ? a.profile.diameterMm : a.profile.heightMm) * 0.5);
        const double hz = std::max(1.0, (a.profile.kind == CamProfileKind::Circle ? a.profile.diameterMm : a.profile.widthMm) * 0.5);
        if (aHas3D && std::hypot(rightPlane.ky, rightPlane.kz) <= tol::parallel) {
            rightPlane.ky = (evalPlacementEndX(a, pa, +hy, 0.0, true, shiftA) - evalPlacementEndX(a, pa, -hy, 0.0, true, shiftA)) / (2.0 * hy);
            rightPlane.kz = (evalPlacementEndX(a, pa, 0.0, +hz, true, shiftA) - evalPlacementEndX(a, pa, 0.0, -hz, true, shiftA)) / (2.0 * hz);
        }
        if (bHas3D && std::hypot(leftPlane.ky, leftPlane.kz) <= tol::parallel) {
            leftPlane.ky = (evalPlacementEndX(b, pb, +hy, 0.0, false, shiftB) - evalPlacementEndX(b, pb, -hy, 0.0, false, shiftB)) / (2.0 * hy);
            leftPlane.kz = (evalPlacementEndX(b, pb, 0.0, +hz, false, shiftB) - evalPlacementEndX(b, pb, 0.0, -hz, false, shiftB)) / (2.0 * hz);
        }
        const double slopeA = std::hypot(rightPlane.ky, rightPlane.kz);
        const double slopeB = std::hypot(leftPlane.ky, leftPlane.kz);
        const double slopeMag = std::max({0.5, slopeA, slopeB});
        const double tenonStep = std::max(a.profile.wallMm, b.profile.wallMm) * slopeMag;
        const auto isMaleLike = [](SplicingKind k) {
            return k == SplicingKind::Male || k == SplicingKind::HalfWeldHalfMale;
        };
        const auto isFemaleLike = [](SplicingKind k) {
            return k == SplicingKind::Female || k == SplicingKind::HalfWeldHalfFemale;
        };
        const bool bothMitered = slopeA > tol::parallel && slopeB > tol::parallel;
        const bool slopesAligned = bothMitered &&
                                   std::abs(rightPlane.ky - leftPlane.ky) <= 0.05 &&
                                   std::abs(rightPlane.kz - leftPlane.kz) <= 0.05;
        const bool complementary = aSpliced && bSpliced && slopesAligned &&
            ((isMaleLike(spA.kind) && isFemaleLike(spB.kind)) ||
             (isFemaleLike(spA.kind) && isMaleLike(spB.kind)));
        if (slopesAligned && !complementary) {
            // Parallel miter cheeks meet face-to-face: non-complementary Male tenon step
            // protrudes on the 4-axis inner wall and requires positive axial clearance.
            const bool anyMale = (aSpliced && isMaleLike(spA.kind)) || (bSpliced && isMaleLike(spB.kind));
            if (anyMale) {
                const double clearExtra = std::max(aSpliced ? spA.offsetCutMm : 0.0, bSpliced ? spB.offsetCutMm : 0.0);
                baseStep = std::min(axialEnvelopeMaxMm(a.profile), baseStep + tenonStep + clearExtra);
            }
        }
    }
    return baseStep;
}

bool canCoEdgeJoin(const CamPart &a,const ResultPlacement &pa,const CamPart &b,const ResultPlacement &pb,
                   double identicalAccuracyMm) {
    if(!validPlacementRotation(a.profile.kind,pa.rotationDeg)||!validPlacementRotation(b.profile.kind,pb.rotationDeg)||
        (pa.flipZ&&!canFlipPlacementZ(a.profile.kind))||(pb.flipZ&&!canFlipPlacementZ(b.profile.kind)))return false;
    const double accScale = std::clamp(std::isfinite(identicalAccuracyMm) ? identicalAccuracyMm : 0.1, 1e-4, 50.0) / 0.1;
    const double maxSpan = std::max({10.0, a.profile.diameterMm, a.profile.widthMm, a.profile.heightMm});
    const double slopeTol = (accScale <= 1.0 + 1e-6)
                                ? (tol::parallel * accScale)
                                : std::max(tol::parallel, (identicalAccuracyMm - 0.1) / maxSpan);
    const auto right=camPlacementEndPlanes(a.profile,pa.rotationDeg,pa.flipZ).second;
    const auto left=camPlacementEndPlanes(b.profile,pb.rotationDeg,pb.flipZ).first;
    if(std::abs(right.ky-left.ky)>slopeTol||std::abs(right.kz-left.kz)>slopeTol)return false;
    if (camIsDisjointOpenProfile(a.profile.kind) || camIsDisjointOpenProfile(b.profile.kind)) {
        const double dimTol = tol::gapClose * accScale;
        if (std::abs(a.profile.wallMm - b.profile.wallMm) > dimTol ||
            std::abs(effectiveWebThicknessMm(a.profile) - effectiveWebThicknessMm(b.profile)) > dimTol) {
            return false;
        }
    }
    const CutoffEnd endA = pa.flipZ ? CutoffEnd::Start : CutoffEnd::End;
    const CutoffEnd startB = pb.flipZ ? CutoffEnd::End : CutoffEnd::Start;
    if (hasActiveSplicingOnEnd(a, endA) || hasActiveSplicingOnEnd(b, startB)) return false;
    const auto expectedEndCutoffs = [](CamProfileKind kind) -> std::size_t {
        if (kind == CamProfileKind::HBeam) return 3u;
        if (kind == CamProfileKind::TSteel) return 2u;
        return 1u;
    };
    const auto qualified=[&](const CamPart &p,const ResultPlacement &placement,CutoffEnd end){
        const bool openEnd = camIsOpenProfile(p.profile);
        const std::size_t count = static_cast<std::size_t>(std::count_if(p.contours.begin(),p.contours.end(),[&](const auto &c){
            const auto craft=p.craft.contours.find(c.ref.localId);
            return c.enabled&&c.kind==ContourKind::Cutoff&&c.cutoffEnd==end&&(c.planar||openEnd)&&
                (c.closed||camIsOpenProfile(p.profile))&&
                std::find(placement.contourIds.begin(),placement.contourIds.end(),c.ref.localId)!=placement.contourIds.end()&&
                (craft==p.craft.contours.end()||
                 (!craft->second.move&&
                  (!craft->second.compensation||craft->second.compensation->distance<=tol::coincident)&&
                  (!craft->second.start||craft->second.start->closureMode==ClosureMode::Seal)));
        }));
        const std::size_t expected = expectedEndCutoffs(p.profile.kind);
        return count == expected || (openEnd && p.source.appliedProcessLabels.has_value() && count >= expected);
    };
    if (!qualified(a, pa, endA) || !qualified(b, pb, startB)) return false;
    // Verify 3D smart/imported-end coincidence when either part carries 3D end features
    if (partHas3DEndGeometry(a) || partHas3DEndGeometry(b)) {
        const double gapTol = tol::gapClose * accScale;
        const auto stations = samplePerimeterStations(a.profile);
        if (!stations.empty()) {
            const double step = deltaTouchPart(a, pa, b, pb);
            const double shiftA = smartNormalizationShiftMm(a);
            const double shiftB = smartNormalizationShiftMm(b);
            for (const auto &sv : stations) {
                const double xA = evalPlacementEndX(a, pa, sv.position.y, sv.position.z, true, shiftA);
                const double xB = step + evalPlacementEndX(b, pb, sv.position.y, sv.position.z, false, shiftB);
                if (std::abs(xB - xA) > gapTol) return false;
            }
        }
    }
    return true;
}

bool canIslandCoEdgeJoin(const CamPart &a, const ResultPlacement &pa, const CamPart &b, const ResultPlacement &pb,
                         bool samePartsOnly, double islandAccuracyMm, double minCoEdgeMm, double identicalAccuracyMm) {
    if (samePartsOnly && !sameOriginOrPart(a, b)) return false;
    if (!validPlacementRotation(a.profile.kind, pa.rotationDeg) ||
        !validPlacementRotation(b.profile.kind, pb.rotationDeg) ||
        (pa.flipZ && !canFlipPlacementZ(a.profile.kind)) ||
        (pb.flipZ && !canFlipPlacementZ(b.profile.kind)))
        return false;
    if (canCoEdgeJoin(a, pa, b, pb, identicalAccuracyMm)) return false; // Pure identical join uses coEdgeWithPrev

    const CutoffEnd endA = pa.flipZ ? CutoffEnd::Start : CutoffEnd::End;
    const CutoffEnd startB = pb.flipZ ? CutoffEnd::End : CutoffEnd::Start;
    const auto expectedEndCutoffs = [](CamProfileKind kind) -> std::size_t {
        if (kind == CamProfileKind::HBeam) return 3u;
        if (kind == CamProfileKind::TSteel) return 2u;
        return 1u;
    };
    const auto hasQualifiedEnd = [&](const CamPart &p, const ResultPlacement &placement, CutoffEnd end) {
        const std::size_t count = static_cast<std::size_t>(std::count_if(p.contours.begin(), p.contours.end(), [&](const auto &c) {
            const auto craft = p.craft.contours.find(c.ref.localId);
            return c.enabled && c.kind == ContourKind::Cutoff && c.cutoffEnd == end &&
                   (c.closed || camIsOpenProfile(p.profile)) &&
                   std::find(placement.contourIds.begin(), placement.contourIds.end(), c.ref.localId) != placement.contourIds.end() &&
                   (craft == p.craft.contours.end() ||
                    (!craft->second.move && !craft->second.splicing.has_value() &&
                     (!craft->second.compensation || craft->second.compensation->distance <= tol::coincident)));
        }));
        const std::size_t expected = expectedEndCutoffs(p.profile.kind);
        return count == expected || (camIsOpenProfile(p.profile) && p.source.appliedProcessLabels.has_value() && count >= expected);
    };
    if (!hasQualifiedEnd(a, pa, endA) || !hasQualifiedEnd(b, pb, startB)) return false;

    const auto perimRes = camProfilePerimeter(a.profile);
    if (perimRes.isErr()) return false;
    const auto stations = samplePerimeterStations(a.profile);
    if (stations.size() < 4) return false;
    const double islScale = std::clamp(std::isfinite(islandAccuracyMm) ? islandAccuracyMm : 0.1, 1e-4, 50.0) / 0.1;
    const double touchTol = tol::gapClose * islScale;
    const double step = deltaTouchPart(a, pa, b, pb);
    const double shiftA = smartNormalizationShiftMm(a);
    const double shiftB = smartNormalizationShiftMm(b);
    double minGap = std::numeric_limits<double>::infinity();
    double maxGap = 0.0;
    double sharedPerimeterMm = 0.0;
    int touchZones = 0;
    bool inTouch = false;
    bool firstTouched = false;
    for (std::size_t i = 0; i < stations.size(); ++i) {
        const auto &sv = stations[i];
        const double xA = evalPlacementEndX(a, pa, sv.position.y, sv.position.z, true, shiftA);
        const double xB = step + evalPlacementEndX(b, pb, sv.position.y, sv.position.z, false, shiftB);
        const double gap = xB - xA;
        minGap = std::min(minGap, gap);
        maxGap = std::max(maxGap, gap);
        const bool touched = std::abs(gap) <= touchTol;
        if (i == 0) firstTouched = touched;
        if (touched && !inTouch) {
            ++touchZones;
            inTouch = true;
        } else if (!touched) {
            inTouch = false;
        }
        if (i + 1 < stations.size()) {
            const auto &svNext = stations[i + 1];
            const double segTransverse = std::hypot(svNext.position.y - sv.position.y,
                                                    svNext.position.z - sv.position.z);
            if (segTransverse > tol::coincident && segTransverse < 0.25 * perimRes.value()) {
                const double xANext = evalPlacementEndX(a, pa, svNext.position.y, svNext.position.z, true, shiftA);
                const double xBNext = step + evalPlacementEndX(b, pb, svNext.position.y, svNext.position.z, false, shiftB);
                if (touched && std::abs(xBNext - xANext) <= touchTol) {
                    sharedPerimeterMm += segTransverse;
                }
            }
        }
    }
    if (firstTouched && inTouch && touchZones > 1) {
        --touchZones; // Wrap-around closure of first and last stations belongs to one zone
    }
    const bool disjointThicknessDiff =
        (camIsDisjointOpenProfile(a.profile.kind) || camIsDisjointOpenProfile(b.profile.kind)) &&
        (std::abs(a.profile.wallMm - b.profile.wallMm) > touchTol ||
         std::abs(effectiveWebThicknessMm(a.profile) - effectiveWebThicknessMm(b.profile)) > touchTol);
    if (!(minGap <= touchTol && (maxGap > touchTol || disjointThicknessDiff))) return false;
    const double safeMinCoEdge = std::isfinite(minCoEdgeMm) && minCoEdgeMm > 0.0 ? minCoEdgeMm : 1.0;
    const double baseMinShared = std::max(2.5, 0.04 * perimRes.value());
    const double minRequiredSharedMm = (std::abs(safeMinCoEdge - 1.0) <= 1e-6)
                                           ? baseMinShared
                                           : std::max(safeMinCoEdge, baseMinShared * (safeMinCoEdge / 1.0));
    if (sharedPerimeterMm >= minRequiredSharedMm) return true;
    // Smooth round/elliptical sections have no flat walls; crossed Steinmetz saddle cuts
    // interlock axially and kiss at >= 2 discrete saddle vertices, forming lens islands (NS-02/NS-04).
    const bool isSmoothCurved = (a.profile.kind == CamProfileKind::Circle || a.profile.kind == CamProfileKind::Ellipse);
    if (isSmoothCurved && touchZones >= 2 && step < axialEnvelopeMaxMm(a.profile) - 0.5) {
        return true;
    }
    return false;
}

std::vector<IslandSubChain3D> decomposeIslandCutoff3D(
    const std::vector<std::vector<Vec3>> &prevEndPolysStock,
    const std::vector<Vec3> &currStartPtsStock,
    bool currClosed,
    IslandToolpathMode mode,
    double coincidenceTolMm) {
    std::vector<IslandSubChain3D> result;
    if (currStartPtsStock.size() < 2) return result;
    std::vector<const std::vector<Vec3> *> validPrevPolys;
    validPrevPolys.reserve(prevEndPolysStock.size());
    for (const auto &poly : prevEndPolysStock) {
        if (poly.size() >= 2) validPrevPolys.push_back(&poly);
    }
    if (validPrevPolys.empty()) {
        result.push_back({currStartPtsStock, currClosed, "_1"});
        return result;
    }

    struct FineSeg { Vec3 a, b; bool shared = false; };
    std::vector<FineSeg> fine;
    const std::size_t rawSegCount = currStartPtsStock.size() - 1;
    fine.reserve(rawSegCount * 4);
    for (std::size_t i = 0; i < rawSegCount; ++i) {
        const Vec3 p0 = currStartPtsStock[i];
        const Vec3 p1 = currStartPtsStock[i + 1];
        const double len = (p1 - p0).length();
        if (len <= tol::coincident) continue;
        const int divs = std::clamp(static_cast<int>(std::ceil(len / 1.0)), 1, 64);
        for (int k = 0; k < divs; ++k) {
            const double t0 = static_cast<double>(k) / divs;
            const double t1 = static_cast<double>(k + 1) / divs;
            const Vec3 a = p0 + (p1 - p0) * t0;
            const Vec3 b = p0 + (p1 - p0) * t1;
            const Vec3 mid = (a + b) * 0.5;
            bool isShared = false;
            for (const auto *poly : validPrevPolys) {
                if (minDistToPolyline3D(mid, *poly) <= coincidenceTolMm) {
                    isShared = true;
                    break;
                }
            }
            fine.push_back({a, b, isShared});
        }
    }
    if (fine.empty()) return result;

    // Collect contiguous non-shared runs (zero double-cutting on shared segments!)
    std::vector<std::vector<Vec3>> runs;
    for (const auto &s : fine) {
        if (s.shared) continue;
        if (runs.empty() || (runs.back().back() - s.a).length() > coincidenceTolMm * 2.0) {
            runs.push_back({s.a, s.b});
        } else {
            runs.back().push_back(s.b);
        }
    }
    // Merge wrap-around run on closed cutoff if first and last runs meet at closure seam
    if (currClosed && runs.size() >= 2 &&
        (runs.back().back() - runs.front().front()).length() <= coincidenceTolMm * 2.0) {
        auto merged = runs.back();
        merged.insert(merged.end(), runs.front().begin() + 1, runs.front().end());
        runs.front() = std::move(merged);
        runs.pop_back();
    }
    if (runs.empty()) return result;

    if (mode == IslandToolpathMode::TripleCut && runs.size() < 3) {
        // Split the longest island arc/run so enclosed scrap island is relieved in 3 sub-passes (_1, _2, _3)
        std::vector<std::vector<Vec3>> expanded = runs;
        while (expanded.size() < 3) {
            std::size_t longestIdx = 0;
            double longestLen = 0.0;
            for (std::size_t i = 0; i < expanded.size(); ++i) {
                double l = 0.0;
                for (std::size_t k = 0; k + 1 < expanded[i].size(); ++k)
                    l += (expanded[i][k + 1] - expanded[i][k]).length();
                if (l > longestLen) { longestLen = l; longestIdx = i; }
            }
            if (expanded[longestIdx].size() < 3 || longestLen < 2.0) break;
            const std::size_t midIdx = expanded[longestIdx].size() / 2;
            std::vector<Vec3> firstHalf(expanded[longestIdx].begin(), expanded[longestIdx].begin() + midIdx + 1);
            std::vector<Vec3> secondHalf(expanded[longestIdx].begin() + midIdx, expanded[longestIdx].end());
            expanded[longestIdx] = std::move(firstHalf);
            expanded.insert(expanded.begin() + longestIdx + 1, std::move(secondHalf));
        }
        runs = std::move(expanded);
    } else if (mode == IslandToolpathMode::ChainingCut && runs.size() >= 2) {
        // Nearest-neighbor chain ordering starting from end of prev cutoff
        std::vector<std::vector<Vec3>> ordered;
        std::vector<bool> used(runs.size(), false);
        Vec3 cursor = validPrevPolys.back()->back();
        for (std::size_t step = 0; step < runs.size(); ++step) {
            std::size_t bestIdx = 0;
            bool reverseRun = false;
            double bestDist = std::numeric_limits<double>::infinity();
            for (std::size_t i = 0; i < runs.size(); ++i) {
                if (used[i]) continue;
                const double dFront = (runs[i].front() - cursor).length();
                const double dBack = (runs[i].back() - cursor).length();
                if (dFront < bestDist) { bestDist = dFront; bestIdx = i; reverseRun = false; }
                if (dBack < bestDist) { bestDist = dBack; bestIdx = i; reverseRun = true; }
            }
            used[bestIdx] = true;
            auto chosen = runs[bestIdx];
            if (reverseRun) std::reverse(chosen.begin(), chosen.end());
            cursor = chosen.back();
            ordered.push_back(std::move(chosen));
        }
        runs = std::move(ordered);
    }

    for (std::size_t i = 0; i < runs.size(); ++i) {
        const bool isClosedLoop = runs[i].size() >= 4 &&
                                  (runs[i].front() - runs[i].back()).length() <= coincidenceTolMm;
        result.push_back({std::move(runs[i]), isClosedLoop, "_" + std::to_string(i + 1)});
    }
    return result;
}

std::vector<IslandSubChain3D> decomposeIslandCutoff3D(
    const std::vector<Vec3> &prevEndPtsStock,
    const std::vector<Vec3> &currStartPtsStock,
    bool currClosed,
    IslandToolpathMode mode,
    double coincidenceTolMm) {
    return decomposeIslandCutoff3D(
        std::vector<std::vector<Vec3>>{prevEndPtsStock},
        currStartPtsStock,
        currClosed,
        mode,
        coincidenceTolMm);
}
bool camPointInsideEndBounds(const CamProfile &p,const Vec3 &point) {
    if(checkedPerimeter(p).isErr() || !std::isfinite(point.x) || !std::isfinite(point.y) || !std::isfinite(point.z))return false;
    const auto bounds=camEndBounds(p,point.y,point.z);
    return point.x>=bounds.first-tol::roundTrip && point.x<=bounds.second+tol::roundTrip;
}
double camTransverseCurvatureMax(const CamProfile &p) {
    if(camIsOpenProfile(p))return 0;
    if(p.kind==CamProfileKind::Circle) return 2/p.diameterMm;
    if(p.kind==CamProfileKind::Ellipse) return 2*p.widthMm/(p.heightMm*p.heightMm);
    if(p.kind==CamProfileKind::Stadium) return 2/p.heightMm;
    return p.cornerRadiusMm>0?1/p.cornerRadiusMm:0;
}
double camSegmentTransverseCurvatureMax(const CamProfile &p, const ChartCurve &curve) {
    if (!camIsOpenProfile(p)) return camTransverseCurvatureMax(p);
    if (camOpenWebFilletRadiusMm(p) <= 0.0) return 0.0;
    return std::visit([&](const auto &c) -> double {
        if (c.start.face != CamFace::Web) return 0.0;
        double sLo = std::min(c.start.chart.sMm, c.end.chart.sMm);
        double sHi = std::max(c.start.chart.sMm, c.end.chart.sMm);
        if constexpr (requires { c.radiusMm; }) {
            sLo = std::min(sLo, c.center.sMm - c.radiusMm);
            sHi = std::max(sHi, c.center.sMm + c.radiusMm);
        }
        return std::max(camOpenWebFilletCurvatureAtS(p, sLo), camOpenWebFilletCurvatureAtS(p, sHi));
    }, curve);
}

Result<SurfaceValue, CamPathError> evaluateCamStockSurface(
    const CamProfile &p, ChartPoint point, std::optional<CamFace> face) {
    using Out = Result<SurfaceValue, CamPathError>;
    const auto perimeter = checkedPerimeter(p);
    if (perimeter.isErr()) return Out::err(perimeter.error());
    if (!std::isfinite(point.xMm) || !std::isfinite(point.sMm))
        return Out::err(error(CamPathIssue::InvalidGeometry, "/point", "Chart coordinates must be finite"));
    if(camIsOpenProfile(p)) {
        if(!face || !camOpenFaceInterval(p,*face))return Out::err(error(CamPathIssue::InvalidGeometry,"/point/face","Open profiles require an explicit matching face"));
        const auto [lo,hi]=camOpenFaceStockInterval(p,*face);
        if(point.sMm<lo-tol::roundTrip || point.sMm>hi+tol::roundTrip)
            return Out::err(error(CamPathIssue::InvalidGeometry,"/point/sMm","Open face is non-periodic; free-tip extension exceeded"));
        const double s=point.sMm,w=p.widthMm,h=p.heightMm;
        Vec3 pos{point.xMm,0,0},n{0,0,0};
        if(camIsAngleLike(p.kind)) {
            if(*face==CamFace::Left){pos.y=h/2-s;pos.z=-w/2;n.z=-1;}
            else {pos.y=-h/2;pos.z=-w/2+s-h;n.y=-1;}
        } else if(camIsChannelLike(p.kind)) {
            if(*face==CamFace::Left){pos.y=-h/2+s;pos.z=-w/2;n.z=-1;}
            else if(*face==CamFace::Top){pos.y=h/2;pos.z=-w/2+s-h;n.y=1;}
            else {pos.y=h/2-(s-h-w);pos.z=w/2;n.z=1;}
        } else if(p.kind==CamProfileKind::FlatSteel) {
            pos.y=h/2;pos.z=-w/2+s;n.y=1;
        } else if(p.kind==CamProfileKind::TSteel) {
            if(*face==CamFace::Top){pos.y=h/2;pos.z=-w/2+s;n.y=1;}
            else {pos.y=-h/2+(s-w);pos.z=camOpenWebFilletZ(p,pos.y);n.z=1;}
        } else {
            if(*face==CamFace::Top){pos.y=h/2;pos.z=-w/2+s;n.y=1;}
            else if(*face==CamFace::Bottom){pos.y=-h/2;pos.z=w/2-(s-w);n.y=-1;}
            else {pos.y=-(h-2*p.wallMm)/2+s-2*w;pos.z=camOpenWebFilletZ(p,pos.y);n.z=1;}
        }
        return Out::ok({pos,n,std::atan2(n.z,n.y)*180/std::numbers::pi});
    }
    const double aDeg = point.sMm / perimeter.value() * 360;
    if (!std::isfinite(aDeg))
        return Out::err(error(CamPathIssue::InvalidGeometry, "/point/sMm", "Unwrapped chart angle overflow"));
    if (camHasSharpCorners(p))
        return rectangleValue(p, point, perimeter.value(), aDeg, face);
    if(p.kind!=CamProfileKind::Circle) {
        if(face && (*face<CamFace::Bottom || *face>CamFace::Left))
            return Out::err(error(CamPathIssue::InvalidGeometry,"/point/face","Unknown face"));
        double u=std::fmod(point.sMm,perimeter.value()); if(u<0)u+=perimeter.value();
        if(p.kind==CamProfileKind::Ellipse) {
            if(face) return Out::err(error(CamPathIssue::InvalidGeometry,"/point/face","Ellipse has no planar face"));
            const double a=p.widthMm/2,b=p.heightMm/2;
            double lo=0,hi=2*std::numbers::pi,theta=u/perimeter.value()*hi;
            for(int i=0;i<48;++i) {
                const double delta=camEllipseArcLength(a,b,theta)-u;
                if(std::abs(delta)<1e-13)break;
                if(delta>0)hi=theta;else lo=theta;
                const double next=theta-delta/std::hypot(b*std::sin(theta),a*std::cos(theta));
                theta=next>lo&&next<hi?next:(lo+hi)/2;
            }
            const double c=std::cos(theta),s=std::sin(theta),mag=std::hypot(a*c,b*s);
            double angle=std::atan2(b*s,a*c)*180/std::numbers::pi;
            if(angle<0)angle+=360;
            angle+=std::floor(point.sMm/perimeter.value())*360;
            return Out::ok({{point.xMm,b*c,a*s},{0,a*c/mag,b*s/mag},angle});
        }
        const double r=p.kind==CamProfileKind::Stadium?p.heightMm/2:p.cornerRadiusMm;
        const double w=p.widthMm/2,h=p.heightMm/2,q=r*std::numbers::pi/2;
        const std::array<double,8> lengths{p.widthMm-2*r,q,p.heightMm-2*r,q,p.widthMm-2*r,q,p.heightMm-2*r,q};
        std::size_t i=0; for(;i<7;++i){if(u<lengths[i])break;u-=lengths[i];}
        Vec3 pos{point.xMm,0,0},n{0,0,0};
        const double alpha=r>0?u/r:0,c=std::cos(alpha),s=std::sin(alpha);
        switch(i) {
        case 0: pos.y=-h;pos.z=-w+r+u;n.y=-1;break;
        case 1: n.y=-c;n.z=s;pos.y=-h+r+r*n.y;pos.z=w-r+r*n.z;break;
        case 2: pos.y=-h+r+u;pos.z=w;n.z=1;break;
        case 3: n.y=s;n.z=c;pos.y=h-r+r*n.y;pos.z=w-r+r*n.z;break;
        case 4: pos.y=h;pos.z=w-r-u;n.y=1;break;
        case 5: n.y=c;n.z=-s;pos.y=h-r+r*n.y;pos.z=-w+r+r*n.z;break;
        case 6: pos.y=h-r-u;pos.z=-w;n.z=-1;break;
        default:n.y=-s;n.z=-c;pos.y=-h+r+r*n.y;pos.z=-w+r+r*n.z;break;
        }
        if(face) {
            const std::array<Vec3,4> normals{{{0,-1,0},{0,0,1},{0,1,0},{0,0,-1}}};
            if(1-n.dot(normals[static_cast<std::size_t>(*face)])>tol::parallel)
                return Out::err(error(CamPathIssue::InvalidGeometry,"/point/face","Face does not match smooth surface normal"));
        }
        return Out::ok({pos,n,aDeg});
    }
    if (face)
        return Out::err(error(CamPathIssue::InvalidGeometry, "/point/face", "Round surface cannot bind a rectangular face"));
    const double radius = p.diameterMm / 2;
    // Reduce only the trigonometric argument, never the stored chart winding.
    const double theta = std::remainder(point.sMm, perimeter.value()) / radius +
        p.seamAngleDeg / 180 * std::numbers::pi;
    const Vec3 normal{0, std::cos(theta), std::sin(theta)};
    return Out::ok({{point.xMm, radius * normal.y, radius * normal.z}, normal, aDeg});
}

Result<SurfaceValue,CamPathError> evaluateCamSurface(const CamProfile &p,ChartPoint point,std::optional<CamFace> face) {
    // ADV-01: crafted leads/kerf and bounded miter chords may enter scrap.
    // Material-domain checks are explicit through camPointInsideEndBounds.
    return evaluateCamStockSurface(p,point,face);
}

Vec3 evaluateOpenProfileVectorNormal(const CamProfile &profile,
                                     const ContourVectorProfile &prof,
                                     const Vec3 &localPos,
                                     const Vec3 &fallbackNormal) {
    auto normTrans = [](Vec3 n) -> Vec3 {
        n.x = 0.0;
        const double len = std::hypot(n.y, n.z);
        if (!std::isfinite(len) || len <= 1e-12) return {0.0, 1.0, 0.0};
        return {0.0, n.y / len, n.z / len};
    };
    const Vec3 fb = normTrans(fallbackNormal);
    if (!camIsOpenProfile(profile) || prof.nodes.empty()) return fb;
    const auto perimRes = camProfilePerimeter(profile);
    if (perimRes.isErr() || perimRes.value() <= 1e-6) return fb;
    const double perim = perimRes.value();
    const double w = profile.widthMm;
    const double h = profile.heightMm;
    const double t = profile.wallMm;
    const double twHalf = std::max(0.5, effectiveWebThicknessMm(profile) * 0.5);

    std::optional<CamFace> face;
    double sMm = 0.0;
    bool mirrorWebZ = false;

    if (camIsAngleLike(profile.kind)) {
        if (std::abs(fb.z) >= std::abs(fb.y)) {
            face = CamFace::Left;
            sMm = std::clamp(0.5 * h - localPos.y, 0.0, h);
        } else {
            face = CamFace::Bottom;
            sMm = h + std::clamp(localPos.z + 0.5 * w, 0.0, w);
        }
    } else if (camIsChannelLike(profile.kind)) {
        if (fb.y > 0.5) {
            face = CamFace::Top;
            sMm = h + std::clamp(localPos.z + 0.5 * w, 0.0, w);
        } else if (fb.z < 0.0 || (std::abs(fb.z) <= 0.1 && localPos.z < 0.0)) {
            face = CamFace::Left;
            sMm = std::clamp(localPos.y + 0.5 * h, 0.0, h);
        } else {
            face = CamFace::Right;
            sMm = h + w + std::clamp(0.5 * h - localPos.y, 0.0, h);
        }
    } else if (profile.kind == CamProfileKind::FlatSteel) {
        face = CamFace::Top;
        sMm = std::clamp(localPos.z + 0.5 * w, 0.0, w);
    } else if (profile.kind == CamProfileKind::TSteel) {
        if (std::abs(fb.y) >= std::abs(fb.z) && localPos.y >= 0.5 * h - 0.5 * t) {
            face = CamFace::Top;
            sMm = std::clamp(localPos.z + 0.5 * w, 0.0, w);
        } else {
            face = CamFace::Web;
            sMm = w + std::clamp(localPos.y + 0.5 * h, 0.0, std::max(0.0, h - t));
            mirrorWebZ = (fb.z < -0.1);
        }
    } else if (profile.kind == CamProfileKind::HBeam) {
        const double hInner = std::max(0.5, 0.5 * h - t);
        const double rFillet = camOpenWebFilletRadiusMm(profile);
        const bool onWeb = (std::abs(fb.z) > std::abs(fb.y)) ||
                           (std::abs(localPos.y) <= hInner + 0.25 &&
                            std::abs(localPos.z) <= twHalf + rFillet + 1.5);
        if (onWeb) {
            face = CamFace::Web;
            sMm = 2.0 * w + std::clamp(localPos.y + hInner, 0.0, 2.0 * hInner);
            mirrorWebZ = (fb.z < -0.1);
        } else if (localPos.y >= 0.0) {
            face = CamFace::Top;
            sMm = std::clamp(localPos.z + 0.5 * w, 0.0, w);
        } else {
            face = CamFace::Bottom;
            sMm = w + std::clamp(0.5 * w - localPos.z, 0.0, w);
        }
    }

    if (!face) return fb;
    const auto faceIv = camOpenFaceInterval(profile, *face);
    if (!faceIv || faceIv->second <= faceIv->first + 1e-6) return fb;

    const double rLo = faceIv->first / perim - 1e-4;
    const double rHi = faceIv->second / perim + 1e-4;
    std::vector<ContourVectorNode> faceNodes;
    faceNodes.reserve(prof.nodes.size());
    for (const auto &nd : prof.nodes) {
        if (nd.sRatio >= rLo && nd.sRatio <= rHi) {
            faceNodes.push_back(nd);
        }
    }
    if (faceNodes.empty()) return fb;
    std::sort(faceNodes.begin(), faceNodes.end(),
              [](const auto &a, const auto &b) { return a.sRatio < b.sRatio; });

    const double ratio = std::clamp(sMm / perim, 0.0, 1.0);
    double deg = faceNodes.front().angleDeg;
    if (faceNodes.size() >= 2) {
        if (ratio <= faceNodes.front().sRatio) {
            deg = faceNodes.front().angleDeg;
        } else if (ratio >= faceNodes.back().sRatio) {
            deg = faceNodes.back().angleDeg;
        } else {
            for (std::size_t i = 0; i + 1 < faceNodes.size(); ++i) {
                const auto &a = faceNodes[i];
                const auto &b = faceNodes[i + 1];
                if (ratio >= a.sRatio - 1e-9 && ratio <= b.sRatio + 1e-9) {
                    const double span = std::max(1e-9, b.sRatio - a.sRatio);
                    const double u = std::clamp((ratio - a.sRatio) / span, 0.0, 1.0);
                    const double diff = std::remainder(b.angleDeg - a.angleDeg, 360.0);
                    deg = a.angleDeg + u * diff;
                    break;
                }
            }
        }
    }
    const double rad = deg * std::numbers::pi / 180.0;
    const double ny = std::cos(rad);
    const double nz = mirrorWebZ ? -std::abs(std::sin(rad)) : std::sin(rad);
    return normTrans({0.0, ny, nz});
}

namespace {
struct ObstacleSeg2D {
    double y0, z0, y1, z1;
    const char *label = "wall";
};

double pointToObstacleSegDist2D(double py, double pz, const ObstacleSeg2D &s,
                                double *closestY = nullptr, double *closestZ = nullptr) {
    const double dy = s.y1 - s.y0;
    const double dz = s.z1 - s.z0;
    const double l2 = dy * dy + dz * dz;
    const double t = l2 > 1e-18 ? std::clamp(((py - s.y0) * dy + (pz - s.z0) * dz) / l2, 0.0, 1.0) : 0.0;
    const double qy = s.y0 + t * dy;
    const double qz = s.z0 + t * dz;
    if (closestY) *closestY = qy;
    if (closestZ) *closestZ = qz;
    return std::hypot(py - qy, pz - qz);
}

double segToObstacleSegDist2D(double ay, double az, double by, double bz,
                              const ObstacleSeg2D &s,
                              double *closestY = nullptr, double *closestZ = nullptr) {
    const double rdy = by - ay, rdz = bz - az;
    const double sdy = s.y1 - s.y0, sdz = s.z1 - s.z0;
    const double cross = rdy * sdz - rdz * sdy;
    if (std::abs(cross) > 1e-15) {
        const double qpy = s.y0 - ay, qpz = s.z0 - az;
        const double t = (qpy * sdz - qpz * sdy) / cross;
        const double u = (qpy * rdz - qpz * rdy) / cross;
        if (t >= 0.0 && t <= 1.0 && u >= 0.0 && u <= 1.0) {
            if (closestY) *closestY = s.y0 + u * sdy;
            if (closestZ) *closestZ = s.z0 + u * sdz;
            return 0.0;
        }
    }
    double qy1 = 0.0, qz1 = 0.0, qy2 = 0.0, qz2 = 0.0;
    double best = pointToObstacleSegDist2D(ay, az, s, &qy1, &qz1);
    double bestY = qy1, bestZ = qz1;
    const double d2 = pointToObstacleSegDist2D(by, bz, s, &qy2, &qz2);
    if (d2 < best) { best = d2; bestY = qy2; bestZ = qz2; }
    const ObstacleSeg2D diskSeg{ay, az, by, bz, "head"};
    const double d3 = pointToObstacleSegDist2D(s.y0, s.z0, diskSeg);
    if (d3 < best) { best = d3; bestY = s.y0; bestZ = s.z0; }
    const double d4 = pointToObstacleSegDist2D(s.y1, s.z1, diskSeg);
    if (d4 < best) { best = d4; bestY = s.y1; bestZ = s.z1; }
    if (closestY) *closestY = bestY;
    if (closestZ) *closestZ = bestZ;
    return best;
}

std::vector<double> buildObstacleHeadProbeHeightsMm(const CuttingHeadPreset &preset) {
    std::vector<double> tierProbes;
    double cumH = 0.0;
    for (std::size_t rev = 0; rev < preset.tiers.size(); ++rev) {
        const auto &tier = preset.tiers[preset.tiers.size() - 1 - rev];
        const double h = std::max(1e-6, tier.heightMm);
        const double lo = cumH + std::min(0.25, 0.2 * h);
        const double mid = cumH + 0.5 * h;
        const double hi = cumH + h - std::min(0.25, 0.2 * h);
        for (double cand : {cumH, lo, mid, hi, cumH + h}) {
            if (cand >= 2.0) tierProbes.push_back(cand);
        }
        cumH += h;
    }
    std::sort(tierProbes.begin(), tierProbes.end());
    std::vector<double> dedup;
    dedup.reserve(tierProbes.size() + 16);
    for (double u : tierProbes) {
        if (dedup.empty() || u - dedup.back() > 1e-4) dedup.push_back(u);
    }
    const double totalH = cuttingHeadTotalHeightMm(preset);
    for (double gridU : {4.0, 8.0, 14.0, 20.0, 28.0, 36.0, 45.0, 56.0, 68.0, 82.0, 96.0, 112.0, 128.0, 145.0, 165.0, 185.0, 210.0, 235.0}) {
        if (gridU > 145.0 && gridU > totalH + 1e-4) continue;
        const bool nearExisting = std::any_of(dedup.begin(), dedup.end(),
                                              [gridU](double ex) { return std::abs(ex - gridU) <= 0.35; });
        if (!nearExisting) dedup.push_back(gridU);
    }
    std::sort(dedup.begin(), dedup.end());
    return dedup;
}

std::vector<ObstacleSeg2D> buildObstacleSegments2D(const CamProfile &p) {
    std::vector<ObstacleSeg2D> segs;
    const double h = p.heightMm * 0.5;
    const double w = p.widthMm * 0.5;
    const double t = std::max(0.5, p.wallMm);
    const double tw = std::max(0.5, effectiveWebThicknessMm(p));
    const double rFillet = camOpenWebFilletRadiusMm(p);
    const double zInnerStart = std::min(w, tw * 0.5 + rFillet);

    switch (p.kind) {
    case CamProfileKind::HBeam:
        segs.push_back({h, -w, h, w, "top flange"});
        if (zInnerStart < w - 1e-4) {
            segs.push_back({h - t, -w, h - t, -zInnerStart, "top flange inner"});
            segs.push_back({h - t, zInnerStart, h - t, w, "top flange inner"});
        }
        segs.push_back({h - t, -w, h, -w, "top flange tip"});
        segs.push_back({h - t, w, h, w, "top flange tip"});
        segs.push_back({-h, -w, -h, w, "bottom flange"});
        if (zInnerStart < w - 1e-4) {
            segs.push_back({-h + t, -w, -h + t, -zInnerStart, "bottom flange inner"});
            segs.push_back({-h + t, zInnerStart, -h + t, w, "bottom flange inner"});
        }
        segs.push_back({-h, -w, -h + t, -w, "bottom flange tip"});
        segs.push_back({-h, w, -h + t, w, "bottom flange tip"});
        segs.push_back({-h + t, tw * 0.5, h - t, tw * 0.5, "web"});
        segs.push_back({-h + t, -tw * 0.5, h - t, -tw * 0.5, "web"});
        break;
    case CamProfileKind::Channel:
    case CamProfileKind::HotRolledChannel:
    case CamProfileKind::CSteel:
        segs.push_back({h, -w, h, w, "channel web"});
        segs.push_back({h - tw, -w + t, h - tw, w - t, "channel inner web"});
        segs.push_back({-h, -w, h, -w, "left flange"});
        segs.push_back({-h, -w + t, h - tw, -w + t, "left flange inner"});
        segs.push_back({-h, -w, -h, -w + t, "left flange tip"});
        segs.push_back({-h, w, h, w, "right flange"});
        segs.push_back({-h, w - t, h - tw, w - t, "right flange inner"});
        segs.push_back({-h, w - t, -h, w, "right flange tip"});
        if (p.kind == CamProfileKind::CSteel && p.flangeLengthMm > 0.0) {
            const double lip = std::min(w - t, p.flangeLengthMm);
            segs.push_back({-h, -w, -h, -w + lip, "left C-lip"});
            segs.push_back({-h + t, -w + t, -h + t, -w + lip, "left C-lip inner"});
            segs.push_back({-h, -w + lip, -h + t, -w + lip, "left C-lip tip"});
            segs.push_back({-h, w - lip, -h, w, "right C-lip"});
            segs.push_back({-h + t, w - lip, -h + t, w - t, "right C-lip inner"});
            segs.push_back({-h, w - lip, -h + t, w - lip, "right C-lip tip"});
        }
        break;
    case CamProfileKind::Angle:
    case CamProfileKind::HotRolledAngle:
        segs.push_back({-h, -w, h, -w, "vertical leg"});
        segs.push_back({-h + t, -w + t, h, -w + t, "vertical leg inner"});
        segs.push_back({-h, -w, -h, w, "horizontal leg"});
        segs.push_back({-h + t, -w + t, -h + t, w, "horizontal leg inner"});
        break;
    case CamProfileKind::TSteel:
        segs.push_back({h, -w, h, w, "T-flange"});
        if (zInnerStart < w - 1e-4) {
            segs.push_back({h - t, -w, h - t, -zInnerStart, "T-flange underside"});
            segs.push_back({h - t, zInnerStart, h - t, w, "T-flange underside"});
        }
        segs.push_back({-h, -tw * 0.5, h - t, -tw * 0.5, "T-stem"});
        segs.push_back({-h, tw * 0.5, h - t, tw * 0.5, "T-stem"});
        break;
    case CamProfileKind::Square:
    case CamProfileKind::Rectangle:
    case CamProfileKind::FlatSteel:
        segs.push_back({h, -w, h, w, "top wall"});
        segs.push_back({-h, -w, -h, w, "bottom wall"});
        segs.push_back({-h, -w, h, -w, "left wall"});
        segs.push_back({-h, w, h, w, "right wall"});
        break;
    default:
        break;
    }
    return segs;
}

Vec3 estimateClosedOutwardNormal2D(const CamProfile &profile, const Vec3 &localPt) {
    const double h = std::max(1.0, profile.heightMm * 0.5);
    const double w = std::max(1.0, profile.widthMm * 0.5);
    const double r = (profile.kind == CamProfileKind::Stadium)
                         ? h
                         : std::clamp(profile.cornerRadiusMm, 0.0, std::min(h, w));
    if (r > 1e-4) {
        const double hy = std::max(0.0, h - r);
        const double hz = std::max(0.0, w - r);
        const double cy = std::clamp(localPt.y, -hy, hy);
        const double cz = std::clamp(localPt.z, -hz, hz);
        const double dy = localPt.y - cy;
        const double dz = localPt.z - cz;
        const double dl = std::hypot(dy, dz);
        if (dl > 1e-4 && (std::abs(localPt.y) > hy + 1e-4 && (hz <= 1e-4 || std::abs(localPt.z) > hz + 1e-4))) {
            return {0.0, dy / dl, dz / dl};
        }
        if (profile.kind == CamProfileKind::Stadium && std::abs(localPt.z) > hz + 1e-4 && dl > 1e-4) {
            return {0.0, dy / dl, dz / dl};
        }
    }
    const double ny = localPt.y / h;
    const double nz = localPt.z / w;
    if (std::abs(ny) >= std::abs(nz)) return {0.0, ny >= 0.0 ? 1.0 : -1.0, 0.0};
    return {0.0, 0.0, nz >= 0.0 ? 1.0 : -1.0};
}
} // namespace

bool checkCuttingHeadObstacleCollision(const CamProfile &profile,
                                       const CuttingHeadPreset &headPreset,
                                       const Vec3 &surfacePos,
                                       const Vec3 &localNormal,
                                       double followHeightMm,
                                       double liftMm,
                                       double allowanceMm,
                                       std::string *detail) {
    const double nLen = std::hypot(localNormal.y, localNormal.z);
    const Vec3 n = (!std::isfinite(nLen) || nLen <= 1e-12)
                       ? Vec3{0.0, 1.0, 0.0}
                       : Vec3{0.0, localNormal.y / nLen, localNormal.z / nLen};
    if (profile.kind == CamProfileKind::Circle || profile.kind == CamProfileKind::Ellipse) {
        const double rLen = std::hypot(surfacePos.y, surfacePos.z);
        const Vec3 radial = rLen > 1e-12 ? Vec3{0.0, surfacePos.y / rLen, surfacePos.z / rLen} : Vec3{0.0, 1.0, 0.0};
        if (n.dot(radial) < -0.1) {
            if (detail) *detail = "Head vector points into tube wall";
            return true;
        }
        return false;
    }

    const auto obstacles = buildObstacleSegments2D(profile);
    if (obstacles.empty()) return false;

    if (!camIsOpenProfile(profile)) {
        const Vec3 outEst = estimateClosedOutwardNormal2D(profile, surfacePos);
        if (n.dot(outEst) < -0.25) {
            if (detail) *detail = "Head vector points into closed section interior";
            return true;
        }
        return false;
    }

    const std::string labelName = headPreset.name.empty() ? std::string("BC.BM03E.1002") : headPreset.name;
    const auto probeHeights = buildObstacleHeadProbeHeightsMm(headPreset);
    const double ty = -n.z;
    const double tz = n.y;
    for (double u : probeHeights) {
        const double d = followHeightMm + liftMm + u;
        const double cy = surfacePos.y + n.y * d;
        const double cz = surfacePos.z + n.z * d;
        const double effAllow = (u < 14.0) ? std::min(std::max(0.0, allowanceMm), 0.12 * u) : std::max(0.0, allowanceMm);
        const double rHead = cuttingHeadRadiusAtHeightMm(headPreset, u);
        const double ay = cy - ty * rHead;
        const double az = cz - tz * rHead;
        const double by = cy + ty * rHead;
        const double bz = cz + tz * rHead;
        for (const auto &seg : obstacles) {
            double qy = 0.0, qz = 0.0;
            const double dist = segToObstacleSegDist2D(ay, az, by, bz, seg, &qy, &qz);
            if (dist >= effAllow - 1e-6) continue;
            const double dySurf = qy - surfacePos.y;
            const double dzSurf = qz - surfacePos.z;
            if (std::hypot(dySurf, dzSurf) <= 2.5 && (dySurf * n.y + dzSurf * n.z) <= 1.5) continue;
            if (detail) *detail = labelName + " interference with " + seg.label;
            return true;
        }
    }
    return false;
}

int camSurfaceExteriorChirality(const CamProfile &profile, std::optional<CamFace> face) {
    switch (profile.kind) {
    case CamProfileKind::Circle:
    case CamProfileKind::Ellipse:
    case CamProfileKind::Channel:
    case CamProfileKind::HotRolledChannel:
    case CamProfileKind::CSteel:
    case CamProfileKind::FlatSteel:
        return -1;
    case CamProfileKind::Square:
    case CamProfileKind::Rectangle:
    case CamProfileKind::Stadium:
    case CamProfileKind::Angle:
    case CamProfileKind::HotRolledAngle:
        return 1;
    case CamProfileKind::TSteel:
        return (!face.has_value() || *face == CamFace::Top) ? -1 : 1;
    case CamProfileKind::HBeam:
        return (!face.has_value() || *face == CamFace::Top || *face == CamFace::Bottom) ? -1 : 1;
    }
    return 1;
}

int camSurfaceExteriorChiralityAtS(const CamProfile &profile, double sMm) {
    if (profile.kind == CamProfileKind::TSteel) {
        const CamFace f = (sMm <= profile.widthMm) ? CamFace::Top : CamFace::Web;
        return camSurfaceExteriorChirality(profile, f);
    }
    if (profile.kind == CamProfileKind::HBeam) {
        const CamFace f = (sMm <= profile.widthMm)
            ? CamFace::Top
            : (sMm <= 2.0 * profile.widthMm ? CamFace::Bottom : CamFace::Web);
        return camSurfaceExteriorChirality(profile, f);
    }
    return camSurfaceExteriorChirality(profile, std::nullopt);
}
} // namespace ltc
