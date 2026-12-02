#include "CamCraftGeometry.h"
#include <core/cam_surface.h>
#include <cmath>
#include <numbers>

namespace ltc::craftdetail {
namespace {
Result<Vec2,CamPathError> waste(const CamPart &part,const CamContourPath &path,ContourKind kind,Vec2 t) {
    using Out=Result<Vec2,CamPathError>;
    if(kind==ContourKind::Cutoff&&closureDelta(path).length()>tol::roundTrip) {
        const double scrap=cutoffScrapSign(part,path);const auto n=left(t).normalized();
        if(std::abs(n.x)<=tol::parallel) {
            if(!path.closed&&n.length()>tol::parallel)return Out::ok(n);
            return Out::err(error(CamPathIssue::UnsupportedProducer,"Cutoff tangent has no axial scrap side"));
        }
        return Out::ok(n*(n.x*scrap>0?1:-1));
    }
    const double signedArea=area(path);
    if(std::abs(signedArea)<=tol::coincident*tol::coincident) {
        if(!path.closed) {
            const auto n=left(t).normalized();
            if(n.length()>tol::parallel)return Out::ok(n);
        }
        return Out::err(error(CamPathIssue::InvalidGeometry,"Lead needs unambiguous waste side"));
    }
    return Out::ok(left(t)*(signedArea>0?1:-1)*(kind==ContourKind::Hole?1:-1));
}
Check append(const CamProfile &profile,std::vector<CamPathSegment> &out,const CamPathSegment &adjacent,SourceCurve source,CamPathRole role) {
    auto basis=adjacent;basis.role=role;basis.approximationBoundMm.reset();source.sourceKey=adjacent.sourceKey;
    auto built=rebuild(profile,basis,source);if(built.isErr())return Check::err(built.error());
    if(built.value().size()>budget-out.size())return Check::err(error(CamPathIssue::LimitExceeded,"Lead exceeds segment budget"));
    for(auto &s:built.takeValue())out.push_back(std::move(s));return Check::ok(true);
}
Segments construct(const CamProfile &profile,const CamPathSegment &adjacent,Vec2 t,Vec2 n,const LeadEndIntent &intent,bool in) {
    std::vector<CamPathSegment> out;
    if(intent.type==LeadType::None||intent.length<=0)return Segments::ok(out);
    const Vec2 p=point(adjacent.curve,in?0:1);const auto role=in?CamPathRole::LeadIn:CamPathRole::LeadOut;
    const double a=intent.angle*std::numbers::pi/180;SourceCurve source;
    if(intent.type==LeadType::Straight) {
        if(std::sin(a)<-tol::parallel)return Segments::err(error(CamPathIssue::InvalidGeometry,"Lead angle points into retained material"));
        const Vec2 tip=p+(t*(in?-std::cos(a):std::cos(a))+n*std::sin(a))*intent.length;
        source.geometry=in?SourceLine2D{tip,p}:SourceLine2D{p,tip};
        const auto ok=append(profile,out,adjacent,source,role);if(ok.isErr())return Segments::err(ok.error());
    } else {
        const double sign=cross(t,n)>0?1:-1,sweep=sign*intent.angle;
        const auto center=p+n*intent.radius,q=center+rotate(p-center,(in?-1:1)*sign*a);
        const auto direction=rotate(t,(in?-1:1)*sign*a),tip=q+direction*(in?-intent.length:intent.length);
        const SourceLine2D line=in?SourceLine2D{tip,q}:SourceLine2D{q,tip};
        const SourceArc2D arc=in?SourceArc2D{q,p,center,intent.radius,sweep}:SourceArc2D{p,q,center,intent.radius,sweep};
        if(in){source.geometry=line;const auto ok=append(profile,out,adjacent,source,role);if(ok.isErr())return Segments::err(ok.error());}
        if(intent.angle>tol::angleDeg){source.geometry=arc;const auto ok=append(profile,out,adjacent,source,role);if(ok.isErr())return Segments::err(ok.error());}
        if(!in){source.geometry=line;const auto ok=append(profile,out,adjacent,source,role);if(ok.isErr())return Segments::err(ok.error());}
    }
    return Segments::ok(std::move(out));
}
Segments outside(const CamProfile &profile,const CamPathSegment &adjacent,double distance,bool in) {
    std::vector<CamPathSegment> out;
    const auto node=in?camdetail::first(adjacent.curve):camdetail::last(adjacent.curve);
    const auto bounds=node.face?camOpenFaceInterval(profile,*node.face):std::nullopt;
    if(!bounds||!std::isfinite(distance)||distance>kOpenTipExtensionLimitMm)
        return Segments::err(error(CamPathIssue::InvalidGeometry,"Outside plate lead exceeds the free-edge continuation"));
    const double s=node.chart.sMm;
    const auto stock=camOpenFaceStockInterval(profile,*node.face);
    double sign=0;
    if(std::abs(s-bounds->first)<=tol::roundTrip&&stock.first<bounds->first)sign=-1;
    if(std::abs(s-bounds->second)<=tol::roundTrip&&stock.second>bounds->second)sign=1;
    if(sign==0)return Segments::err(error(CamPathIssue::InvalidGeometry,"Outside plate lead requires a free flange endpoint"));
    const auto attach=xy(node.chart),tip=attach+Vec2{0,sign*distance};
    SourceCurve source;source.geometry=in?SourceLine2D{tip,attach}:SourceLine2D{attach,tip};
    const auto ok=append(profile,out,adjacent,source,in?CamPathRole::LeadIn:CamPathRole::LeadOut);
    if(ok.isErr())return Segments::err(ok.error());
    return Segments::ok(std::move(out));
}
}
Check leads(const CamPart &part,CamContourPath &path,ContourKind kind,const LeadIntent &intent,const CamContourPath *closedReference) {
    const auto &reference=closedReference?*closedReference:path;
    const auto &first=path.segments.front(),&last=path.segments.back();
    const auto tIn=tangent(first.curve,0),tOut=tangent(last.curve,1);
    const auto nIn=waste(part,reference,kind,tIn),nOut=waste(part,reference,kind,tOut);
    if(nIn.isErr())return Check::err(nIn.error());if(nOut.isErr())return Check::err(nOut.error());
    auto inIntent=intent.in,outIntent=intent.out;
    Vec2 ni=nIn.value(),no=nOut.value();
    if(!path.closed&&camdetail::first(first.curve).face==CamFace::Web) {
        ni=no={cutoffScrapSign(part,path),0};
        if(inIntent.type!=LeadType::None){inIntent.type=LeadType::Straight;inIntent.angle=90;}
        if(outIntent.type!=LeadType::None){outIntent.type=LeadType::Straight;outIntent.angle=90;}
    }
    if(intent.outerInnerFlip){ni=ni*-1;no=no*-1;}
    const bool outsideIn=intent.outsidePlateInMm>0,outsideOut=intent.outsidePlateOutMm>0;
    if((outsideIn||outsideOut)&&(!camIsOpenProfile(part.profile)||reference.closed))
        return Check::err(error(CamPathIssue::InvalidGeometry,"Outside plate lead requires open profile steel"));
    auto before=outsideIn?outside(part.profile,first,intent.outsidePlateInMm,true):construct(part.profile,first,tIn,ni,inIntent,true);
    auto after=outsideOut?outside(part.profile,last,intent.outsidePlateOutMm,false):construct(part.profile,last,tOut,no,outIntent,false);
    if(before.isErr())return Check::err(before.error());if(after.isErr())return Check::err(after.error());
    const auto inValid=validateLeads(part.profile,path,kind,before.value(),true,intent.outerInnerFlip,&reference),outValid=validateLeads(part.profile,path,kind,after.value(),false,intent.outerInnerFlip,&reference);
    if(inValid.isErr())return inValid;if(outValid.isErr())return outValid;
    if(before.value().size()+after.value().size()>budget-path.segments.size())return Check::err(error(CamPathIssue::LimitExceeded,"Leads exceed path budget"));
    auto segments=before.takeValue();for(auto &s:path.segments)segments.push_back(std::move(s));
    for(auto &s:after.takeValue())segments.push_back(std::move(s));path.segments=std::move(segments);
    return Check::ok(true);
}
} // namespace ltc::craftdetail
