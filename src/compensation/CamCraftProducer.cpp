#include "CamCraftProducer.h"
#include "CamCraftGeometry.h"
#include <core/cam_path_validation.h>
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
namespace ltc {
namespace {
using namespace craftdetail;
using Output=Result<CamSourcePaths,CamPathError>;
bool hasIntent(const ContourCraftIntent &i) {return hasAnyCraftIntent(i);}
Check inventory(const CamPart &part,const CamSourcePaths &raw) {
    if(raw.partId!=part.id||raw.stamp.partId!=part.id||raw.stamp.topologyEpoch!=part.topologyEpoch||
       raw.stamp.geometryRevision!=part.geometryRevision||raw.profile!=part.profile||part.craft.epoch!=part.topologyEpoch)
        return Check::err(error(CamPathIssue::StaleInput,"Raw geometry identity/revision/profile is stale"));
    if(raw.producerSignature!="g4-raw-chart-v1/bounded-xyz-v1")
        return Check::err(error(CamPathIssue::UnsupportedProducer,"Expected raw producer input; do not apply Craft twice"));
    std::set<std::string> enabled,seen,all;
    for(const auto &c:part.contours) {
        if(c.ref.partId!=part.id||c.ref.epoch!=part.topologyEpoch||c.ref.localId.empty()||!all.insert(c.ref.localId).second)
            return Check::err(error(CamPathIssue::InvalidIdentity,"Invalid source contour identity"));
        if(c.enabled)enabled.insert(c.ref.localId);
    }
    if(std::set<std::string>(raw.stamp.contourIds.begin(),raw.stamp.contourIds.end())!=all||raw.stamp.contourIds.size()!=all.size())
        return Check::err(error(CamPathIssue::InvalidIdentity,"Raw stamp contour inventory mismatch"));
    for(const auto &path:raw.paths)if(path.contour.partId!=part.id||path.contour.epoch!=part.topologyEpoch||
        !enabled.contains(path.contour.localId)||!seen.insert(path.contour.localId).second)
        return Check::err(error(CamPathIssue::InvalidIdentity,"Invalid or duplicate raw contour identity"));
    if(seen!=enabled)return Check::err(error(CamPathIssue::MissingPath,"Raw enabled contour coverage is incomplete"));
    for(const auto &[id,i]:part.craft.contours)if(!all.contains(id))return Check::err(error(CamPathIssue::InvalidIdentity,"Dangling Craft contour intent"));
    return Check::ok(true);
}
Check validatePath(const CamProfile &profile,const CamContourPath &path,bool raw,bool allowOpenCut=false) {
    if(path.segments.empty()||path.segments.size()>budget)return Check::err(error(CamPathIssue::MissingPath,"Empty or excessive contour path"));
    if(path.intent!=LayerIntent::Cut&&path.intent!=LayerIntent::Engrave)return Check::err(error(CamPathIssue::InvalidIdentity,"Invalid assigned process intent"));
    if(raw) {
        const auto delta=closureDelta(path);
        const bool closed=std::hypot(delta.x,camIsOpenProfile(profile)?delta.y:std::remainder(delta.y,camdetail::perimeter(profile)))<=tol::roundTrip;
        if(closed!=path.closed||(path.intent==LayerIntent::Cut&&!closed&&!camIsOpenProfile(profile)&&!allowOpenCut))return Check::err(error(CamPathIssue::InvalidGeometry,"Raw closed flag does not match geometry"));
    }
    for(std::size_t i=0;i<path.segments.size();++i) {
        const auto &s=path.segments[i];const auto valid=validateChartCurve(profile,s.curve);if(valid.isErr())return valid;
        if(s.sourceKey.empty()||(s.approximationBoundMm&&(!std::isfinite(*s.approximationBoundMm)||*s.approximationBoundMm<0)))
            return Check::err(error(CamPathIssue::InvalidIdentity,"Missing source provenance or invalid error bound"));
        if(raw&&s.role!=(path.intent==LayerIntent::Cut?CamPathRole::Cut:CamPathRole::Engrave))
            return Check::err(error(CamPathIssue::InvalidGeometry,"Raw path contains crafted roles"));
        if(i&&(point(path.segments[i-1].curve,1)-point(s.curve,0)).length()>tol::roundTrip)
            return Check::err(error(CamPathIssue::InvalidGeometry,"Discontinuous Craft path"));
    }
    return Check::ok(true);
}
Check composeShape(const CamPart &part,CamContourPath &path,ContourKind kind,bool allowOpenCut,const ContourCraftIntent &i) {
    const auto fields=validateIntent(i);if(fields.isErr())return fields;
    if(!path.closed&&!allowOpenCut&&(!camIsOpenProfile(part.profile)||kind!=ContourKind::Cutoff))return Check::err(error(CamPathIssue::UnsupportedProducer,"Unsupported open Craft contour"));
    if(i.start&&(kind==ContourKind::Hole||i.start->method==StartMethod::Priority)&&
       std::none_of(i.start->enabled.begin(),i.start->enabled.end(),[](bool b){return b;}))
        return Check::err(error(CamPathIssue::InvalidGeometry,"Enable a start priority"));
    if(path.intent!=LayerIntent::Cut&&(i.lead||i.compensation||i.microjoint||
       (i.start&&i.start->closureMode!=ClosureMode::Seal)||
       i.intersectHole||i.innerContour||i.weldseam||i.splicing||i.cutoff||i.flycut||i.bridge))
        return Check::err(error(CamPathIssue::UnsupportedProducer,"Engrave does not support pierce/lead/kerf/joints"));
    if(i.move){const auto r=move(part,path,kind,*i.move);if(r.isErr())return r;}
    if(i.innerContour){const auto r=innerContour(part,path,kind,*i.innerContour);if(r.isErr())return r;}
    if(i.intersectHole){const auto r=intersectHole(part,path,kind,*i.intersectHole);if(r.isErr())return r;}
    if(i.weldseam){const auto r=weldseam(part,path,kind,*i.weldseam);if(r.isErr())return r;}
    if(i.splicing){const auto r=splicing(part,path,kind,*i.splicing);if(r.isErr())return r;}
    if(i.compensation){const auto r=offset(part,path,kind,*i.compensation);if(r.isErr())return r;}
    return Check::ok(true);
}
Check composeProcess(const CamPart &part,CamContourPath &path,ContourKind kind,const ContourCraftIntent &i,
                     double rawLength,const CamContourPath &shapedBoundary) {
    if(!i.bridge&&!i.flycut) {
        if(i.reverse){const auto r=reverse(part.profile,path,kind,*i.reverse);if(r.isErr())return r;}
        const auto start=selectStart(part,path,kind,i);if(start.isErr())return start;
        const auto closedReference=path;
        if(i.start){const auto r=closure(part.profile,path,*i.start);if(r.isErr())return r;}
        if(i.microjoint){const auto r=joints(part.profile,path,*i.microjoint,rawLength,i.start);if(r.isErr())return r;}
        if(i.lead){const auto r=leads(part,path,kind,*i.lead,&closedReference);if(r.isErr())return r;}
    }
    if(i.cutoff){const auto r=cutoffChop(part,path,kind,*i.cutoff,shapedBoundary);if(r.isErr())return r;}
    return validatePath(part.profile,path,false);
}
}
Result<CamSourcePaths,CamPathError> applyCamCraft(const CamPart &part,const CamSourcePaths &raw) {
    const auto ids=inventory(part,raw);if(ids.isErr())return Output::err(ids.error());
    auto out=raw;bool crafted=false,anyBridge=false,anyFlycut=false;
    std::map<std::string,double> rawLengths;
    std::map<std::string,CamContourPath> shapedBoundaries;
    for(auto &path:out.paths) {
        const auto source=std::find_if(part.contours.begin(),part.contours.end(),[&](const auto &c){return c.ref==path.contour;});
        Check valid=source->layerId==path.layerId?validatePath(part.profile,path,true,source->openCut):Check::err(error(CamPathIssue::InvalidIdentity,"Assigned layer mismatch"));
        rawLengths[path.contour.localId]=length(path);
        const auto i=part.craft.contours.find(path.contour.localId);
        if(valid.isOk()&&i!=part.craft.contours.end()&&hasIntent(i->second)) {
            crafted=true;
            if(i->second.bridge)anyBridge=true;
            if(i->second.flycut&&!i->second.bridge)anyFlycut=true;
            valid=composeShape(part,path,source->kind,source->openCut,i->second);
        }
        if(valid.isErr()){auto e=valid.error();e.path="/parts/"+part.id+"/contours/"+path.contour.localId+e.path;return Output::err(std::move(e));}
        shapedBoundaries[path.contour.localId]=path;
    }
    if(anyBridge) {
        const auto b=applyBridges(part,out);
        if(b.isErr()){auto e=b.error();e.path="/parts/"+part.id+e.path;return Output::err(std::move(e));}
    }
    if(anyFlycut) {
        const auto f=applyFlycutGroups(part,out);
        if(f.isErr()){auto e=f.error();e.path="/parts/"+part.id+e.path;return Output::err(std::move(e));}
    }
    std::size_t count=0;
    for(auto &path:out.paths) {
        const auto source=std::find_if(part.contours.begin(),part.contours.end(),[&](const auto &c){return c.ref==path.contour;});
        const auto i=part.craft.contours.find(path.contour.localId);
        if(i!=part.craft.contours.end()&&hasIntent(i->second)) {
            const auto valid=composeProcess(part,path,source->kind,i->second,
                rawLengths.at(path.contour.localId),shapedBoundaries.at(path.contour.localId));
            if(valid.isErr()){auto e=valid.error();e.path="/parts/"+part.id+"/contours/"+path.contour.localId+e.path;return Output::err(std::move(e));}
        }
        if(path.segments.size()>budget-count)return Output::err(error(CamPathIssue::LimitExceeded,"Craft output budget exceeded"));
        count+=path.segments.size();
    }
    if(crafted){out.producerSignature="g4-craft-chart-v1";out.stamp.craftRevision=part.craftRevision;}
    return Output::ok(std::move(out));
}
} // namespace ltc
