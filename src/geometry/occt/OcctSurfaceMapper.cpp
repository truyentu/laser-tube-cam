#include "OcctSurfaceMapper.h"
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>

namespace ltc {
namespace {
double wrapped(double s,double perimeter) {
    double u=std::fmod(s,perimeter);return u<0?u+perimeter:u;
}
CamProfile surfaceProfile(const TubeProfile &profile,double seam) {
    auto p=camProfileFor(profile,seam*180/std::numbers::pi);
    // Mapping also serves detached cross-sections without thickness metadata;
    // this placeholder is used only to evaluate a surface, never recognition.
    if(p.wallMm<=0)p.wallMm=(profile.isRound()?2*profile.outerRadius:std::min(profile.width,profile.height))/4;
    if(p.lengthMm<=0)p.lengthMm=1;
    return p;
}
struct OpenProjection {double s=0,distance=std::numeric_limits<double>::infinity();CamFace face=CamFace::Left;};
OpenProjection projectOpen(const CamProfile &p,const Vec3 &point) {
    OpenProjection best;
    for(auto face:{CamFace::Left,CamFace::Right,CamFace::Top,CamFace::Bottom,CamFace::Web}) {
        const auto interval=camOpenFaceInterval(p,face);if(!interval)continue;
        const double w=p.widthMm,h=p.heightMm;
        double s=0;
        if(camIsAngleLike(p.kind))s=face==CamFace::Left?h/2-point.y:h+point.z+w/2;
        else if(camIsChannelLike(p.kind))s=face==CamFace::Left?point.y+h/2:
            face==CamFace::Top?h+point.z+w/2:h+w+h/2-point.y;
        else if(p.kind==CamProfileKind::FlatSteel)s=point.z+w/2;
        else if(p.kind==CamProfileKind::TSteel)s=face==CamFace::Top?point.z+w/2:w+point.y+h/2;
        else s=face==CamFace::Top?point.z+w/2:face==CamFace::Bottom?w+w/2-point.z:
            2*w+point.y+(h-2*p.wallMm)/2;
        s=std::clamp(s,interval->first,interval->second);
        const auto value=evaluateCamStockSurface(p,{point.x,s},face);
        if(value.isErr())continue;
        const double distance=(value.value().position-point).lengthSq();
        if(distance<best.distance)best={s,distance,face};
    }
    return best;
}
}
void OcctSurfaceMapper::setTubeProfile(const TubeProfile &profile) {profile_=profile;}
void OcctSurfaceMapper::setSeamAngle(double angleDeg) {seamAngleRad_=angleDeg*std::numbers::pi/180;}
Vec2 OcctSurfaceMapper::to2D(const Vec3 &point) const {
    if(profile_.isOpenProfile()) {
        const auto p=surfaceProfile(profile_,seamAngleRad_);auto best=projectOpen(p,point);
        if(!std::isfinite(best.distance))throw std::invalid_argument("No matching open steel face");
        // Preserve the incident side of disjoint chart endpoints in the legacy
        // scalar API. Explicit-face evaluation below is exact at the endpoint.
        if(p.kind==CamProfileKind::HBeam && ((best.face==CamFace::Bottom && best.s==p.widthMm) ||
            (best.face==CamFace::Web && best.s==2*p.widthMm)))best.s=std::nextafter(best.s,INFINITY);
        if(p.kind==CamProfileKind::TSteel && best.face==CamFace::Web && best.s==p.widthMm)
            best.s=std::nextafter(best.s,INFINITY);
        return {point.x,best.s};
    }
    if(profile_.isRound())return {point.x,wrapped(std::atan2(point.z,point.y)-seamAngleRad_,2*std::numbers::pi)*profile_.outerRadius};
    const double w=profile_.width/2,h=profile_.height/2,perimeter=profile_.perimeter();
    if(profile_.type==ProfileType::Ellipse) {
        const double theta=wrapped(std::atan2(point.z/w,point.y/h),2*std::numbers::pi);
        return {point.x,camEllipseArcLength(w,h,theta)};
    }
    const double r=profile_.type==ProfileType::Stadium?h:profile_.cornerRadius;
    const double fw=2*(w-r),fh=2*(h-r),q=r*std::numbers::pi/2;
    std::array<double,8> candidates{};
    candidates[0]=std::clamp(point.z+w-r,0.,fw);
    candidates[2]=fw+q+std::clamp(point.y+h-r,0.,fh);
    candidates[4]=fw+fh+2*q+std::clamp(w-r-point.z,0.,fw);
    candidates[6]=2*fw+fh+3*q+std::clamp(h-r-point.y,0.,fh);
    const auto arc=[&](double v,double u){return r*std::clamp(std::atan2(v,u),0.,std::numbers::pi/2);};
    candidates[1]=fw+arc(point.z-(w-r),-h+r-point.y);
    candidates[3]=fw+fh+q+arc(point.y-(h-r),point.z-(w-r));
    candidates[5]=2*fw+fh+2*q+arc(-(point.z+w-r),point.y-(h-r));
    candidates[7]=2*fw+2*fh+3*q+arc(-(point.y+h-r),-(point.z+w-r));
    double best=std::numeric_limits<double>::infinity(),s=0;
    for(std::size_t i=0;i<candidates.size();++i) {
        if(r==0 && i%2)continue;
        const auto xyz=to3D({point.x,candidates[i]});const double distance=(xyz-point).lengthSq();
        if(distance<best){best=distance;s=candidates[i];}
    }
    return {point.x,wrapped(s,perimeter)};
}
Vec3 OcctSurfaceMapper::to3D(const Vec2 &point) const {
    const auto p=surfaceProfile(profile_,seamAngleRad_);std::optional<CamFace> face;
    if(camIsOpenProfile(p)) {
        if(camIsAngleLike(p.kind))face=point.y<=p.heightMm?CamFace::Left:CamFace::Bottom;
        else if(camIsChannelLike(p.kind))face=point.y<=p.heightMm?CamFace::Left:
            point.y<=p.heightMm+p.widthMm?CamFace::Top:CamFace::Right;
        else if(p.kind==CamProfileKind::FlatSteel)face=CamFace::Top;
        else if(p.kind==CamProfileKind::TSteel)face=point.y<=p.widthMm?CamFace::Top:CamFace::Web;
        else face=point.y<=p.widthMm?CamFace::Top:point.y<=2*p.widthMm?CamFace::Bottom:CamFace::Web;
    } else if(camHasSharpCorners(p)) {
        const double u=wrapped(point.y,profile_.perimeter());
        face=u<p.widthMm?CamFace::Bottom:u<p.widthMm+p.heightMm?CamFace::Right:
            u<2*p.widthMm+p.heightMm?CamFace::Top:CamFace::Left;
    }
    const auto out=evaluateCamStockSurface(p,{point.x,point.y},face);
    if(out.isErr())throw std::invalid_argument(out.error().message);
    return out.value().position;
}
Vec3 OcctSurfaceMapper::to3D(const Vec2 &point,CamFace face) const {
    const auto out=evaluateCamStockSurface(surfaceProfile(profile_,seamAngleRad_),{point.x,point.y},face);
    if(out.isErr())throw std::invalid_argument(out.error().message);
    return out.value().position;
}
Vec3 OcctSurfaceMapper::surfaceNormal(const Vec3 &point) const {
    if(profile_.isOpenProfile()) {
        const auto p=surfaceProfile(profile_,seamAngleRad_);const auto projection=projectOpen(p,point);
        const auto value=evaluateCamStockSurface(p,{point.x,projection.s},projection.face);
        if(value.isErr())throw std::invalid_argument(value.error().message);
        return value.value().normal;
    }
    if(profile_.isRound()) {const double len=std::hypot(point.y,point.z);return len>0?Vec3{0,point.y/len,point.z/len}:Vec3{0,1,0};}
    if(profile_.type==ProfileType::Ellipse) {
        Vec3 n{0,point.y/(profile_.height*profile_.height),point.z/(profile_.width*profile_.width)};
        return n/n.length();
    }
    const double h=profile_.height/2,w=profile_.width/2;
    const double r=profile_.type==ProfileType::Stadium?h:profile_.cornerRadius;
    if(r>0) {
        Vec3 n{0,point.y-std::clamp(point.y,-h+r,h-r),point.z-std::clamp(point.z,-w+r,w-r)};
        if(n.length()>0)return n/n.length();
    }
    const std::array<double,4> distances{std::abs(point.y+h),std::abs(point.z-w),std::abs(point.y-h),std::abs(point.z+w)};
    const std::array<Vec3,4> normals{{{0,-1,0},{0,0,1},{0,1,0},{0,0,-1}}};
    return normals[std::distance(distances.begin(),std::min_element(distances.begin(),distances.end()))];
}
std::vector<Vec2> OcctSurfaceMapper::batchTo2D(const std::vector<Vec3> &points) const {
    std::vector<Vec2> out;out.reserve(points.size());for(const auto &p:points)out.push_back(to2D(p));return out;
}
std::vector<Vec3> OcctSurfaceMapper::batchTo3D(const std::vector<Vec2> &points) const {
    std::vector<Vec3> out;out.reserve(points.size());for(const auto &p:points)out.push_back(to3D(p));return out;
}
double OcctSurfaceMapper::perimeter() const {return profile_.perimeter();}
double OcctSurfaceMapper::tubeLength() const {return profile_.length;}
}
