#include "ResultOrderOptimizer.h"
#include <core/result_workflow.h>
#include <core/cam_surface.h>
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
#include <set>
#include <tuple>

namespace ltc {
namespace {
struct Entry {
    std::string key;
    int featureId=-1,parentId=-1,tier=0,face=0,cutoff=0;
    double x=0,clockwise=0;
    std::string groupKey;
    std::string groupAnchorKey;
    int groupSeq=0;
};
Vec3 outward(const CamProfile &p,Vec3 v,int &face) {
    const double h=p.heightMm/2,w=p.widthMm/2;
    Vec3 normal;
    if(p.kind==CamProfileKind::Circle)normal={0,v.y,v.z};
    else if(p.kind==CamProfileKind::Ellipse)normal={0,v.y/(h*h),v.z/(w*w)};
    else if(camIsDisjointOpenProfile(p.kind)&&std::abs(v.z)<=effectiveWebThicknessMm(p)/2+tol::coincident&&v.y<h-p.wallMm-tol::coincident) {
        face=1;return {0,0,v.z<0?-1.:1.};
    } else {
        const double r=p.kind==CamProfileKind::Stadium?h:p.cornerRadiusMm;
        if(r>0&&!camIsOpenProfile(p))normal={0,v.y-std::clamp(v.y,-h+r,h-r),v.z-std::clamp(v.z,-w+r,w-r)};
        if(normal.length()<=tol::angleDeg) {
            if(std::abs(std::abs(v.y)-h)<=std::abs(std::abs(v.z)-w))normal={0,v.y<0?-1.:1.,0};
            else normal={0,0,v.z<0?-1.:1.};
        }
    }
    if(normal.length()<=tol::angleDeg)normal={0,1,0};
    return normal/normal.length();
}
int faceRank(CamProfileKind kind,Vec3 n,int originalFace) {
    if(camIsDisjointOpenProfile(kind))return originalFace==1?1:(n.y>=0?0:2);
    if(camIsAngleLike(kind))return std::abs(n.z)>std::abs(n.y)?0:1;
    if(camIsChannelLike(kind))return std::abs(n.z)>std::abs(n.y)?(n.z<0?0:2):1;
    if(kind==CamProfileKind::FlatSteel)return 0;
    return std::abs(n.y)>=std::abs(n.z)?(n.y>=0?0:2):(n.z>=0?1:3);
}
std::optional<ResultOrderPlan> optimize(const TubeDocument &doc,const std::string &id,std::optional<double> segment,std::string *error) {
    const auto fail=[&](const std::string &message)->std::optional<ResultOrderPlan>{if(error)*error=message;return {};};
    const auto guard=checkResultAction(doc.layerProject,id,ResultAction::Sort);
    if(!guard.allowed)return fail(guard.reason);
    if(segment&&(!std::isfinite(*segment)||*segment<=0))return fail("Segment length must be a positive finite number.");
    const auto &result=*std::find_if(doc.layerProject.results.begin(),doc.layerProject.results.end(),[&](const auto &r){return r.id==id;});
    if(result.placementItems.empty())return fail("Geometric sort requires placement geometry identity");
    ResultOrderPlan plan;
    for(const auto &placement:result.placementItems) {
        const auto source=std::find_if(doc.library.begin(),doc.library.end(),[&](const auto &s){return s.id==placement.partId;});
        const auto binding=std::find_if(doc.layerProject.parts.begin(),doc.layerProject.parts.end(),[&](const auto &p){return p.id==placement.partId;});
        if(source==doc.library.end()||binding==doc.layerProject.parts.end())return fail("Sort source geometry is unavailable");
        const auto profile=camProfileFor(source->profile,source->seamAngle);
        if(!validPlacementRotation(profile.kind,placement.rotationDeg)||(placement.flipZ&&!canFlipPlacementZ(profile.kind)))return fail("Placement orientation is not a section symmetry");
        const double a=placement.rotationDeg*std::numbers::pi/180,c=std::cos(a),s=std::sin(a);
        std::vector<Entry> entries;
        for(const auto &local:placement.contourIds) {
            const auto contour=std::find_if(binding->contours.begin(),binding->contours.end(),[&](const auto &v){return v.localId==local;});
            const auto feature=std::find_if(source->features.features.begin(),source->features.features.end(),[&](const auto &v){return std::to_string(v.id)==local;});
            if(contour==binding->contours.end()||feature==source->features.features.end()||feature->boundary3D.points.empty())return fail("Sort contour geometry is unavailable");
            Vec3 center;
            for(const auto &p:feature->boundary3D.points) {
                if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))return fail("Sort contour geometry is nonfinite");
                center=center+p;
            }
            center=center/static_cast<double>(feature->boundary3D.points.size());
            int face=-1;auto n=outward(profile,center,face);
            if(placement.flipZ){center={placement.lengthMm-center.x,-center.y,center.z};n={-n.x,-n.y,n.z};}
            const Vec3 normal{0,c*n.y-s*n.z,s*n.y+c*n.z};
            double angle=std::atan2(normal.y,normal.z)*180/std::numbers::pi;
            if(angle<0)angle+=360;
            const auto layerIt=std::find_if(doc.layerProject.layers.begin(),doc.layerProject.layers.end(),
                                            [&](const auto &l){return l.id==contour->layerId;});
            const bool isEngraveLayer=(layerIt!=doc.layerProject.layers.end()&&layerIt->intent==LayerIntent::Engrave);
            Entry e;e.key=placement.id+"/"+local;e.featureId=feature->id;e.parentId=feature->parentId;
            e.tier=(contour->kind==ContourKind::Mark||isEngraveLayer)?0:contour->kind==ContourKind::Cutoff?3:feature->parentId>=0?1:2;
            e.face=faceRank(profile.kind,normal,face);e.x=center.x+placement.offsetMm;e.clockwise=angle;
            if(const auto fit=source->craft.contours.find(local);fit!=source->craft.contours.end()) {
                if(fit->second.flycut && !fit->second.bridge) {
                    e.groupKey="fly:"+fit->second.flycut->groupId;
                    e.groupSeq=fit->second.flycut->sequenceIndex;
                } else if(fit->second.bridge && fit->second.bridge->links.size()==1) {
                    const auto &lnk=fit->second.bridge->links.front();
                    e.groupKey="bridge:"+lnk.bridgeId;
                    e.groupSeq=lnk.isPrimary?0:1;
                }
            }
            if(e.groupKey.empty() && !contour->groupTag.empty()) {
                e.groupKey="pctag:"+contour->groupTag;
                e.groupSeq=feature->id;
            }
            e.groupAnchorKey=e.key;
            const auto end=contour->cutoffEnd;
            e.cutoff=end==CutoffEnd::Unknown?0:((end==CutoffEnd::End)!=placement.flipZ?1:0);
            entries.push_back(std::move(e));
        }
        struct GroupAnchor {
            int minSeq=std::numeric_limits<int>::max();
            int minTier=3;
            int outerParentId=-1;
            int face=0;
            double x=0,clockwise=0;
            std::string anchorKey;
            std::set<int> memberFeatures;
            std::size_t count=0;
        };
        std::map<std::string,GroupAnchor> groupAnchors;
        for(const auto &e:entries) {
            if(e.groupKey.empty())continue;
            auto &ga=groupAnchors[e.groupKey];
            ++ga.count;
            ga.minTier=std::min(ga.minTier,e.tier);
            ga.memberFeatures.insert(e.featureId);
            if(e.groupSeq<ga.minSeq) {
                ga.minSeq=e.groupSeq;
                ga.face=e.face;
                ga.x=e.x;
                ga.clockwise=e.clockwise;
                ga.anchorKey=e.key;
            }
        }
        for(const auto &e:entries) {
            if(e.groupKey.empty())continue;
            auto &ga=groupAnchors.at(e.groupKey);
            if(e.parentId>=0 && !ga.memberFeatures.contains(e.parentId))
                ga.outerParentId=e.parentId;
        }
        for(auto &e:entries) {
            if(e.groupKey.empty())continue;
            const auto &ga=groupAnchors.at(e.groupKey);
            if(ga.count<2) {
                e.groupKey.clear();
                e.groupSeq=0;
                continue;
            }
            e.tier=ga.minTier;
            e.face=ga.face;
            e.x=ga.x;
            e.clockwise=ga.clockwise;
            e.groupAnchorKey=ga.anchorKey;
            if(ga.memberFeatures.contains(e.parentId))
                e.parentId=ga.outerParentId;
        }
        std::map<std::pair<int,double>,std::set<int>> activeFaces;
        if(segment)for(const auto &e:entries)if(e.tier<3)activeFaces[{e.tier,std::floor(e.x/ *segment)}].insert(e.face);
        std::stable_sort(entries.begin(),entries.end(),[&](const Entry &a,const Entry &b){
            if(a.tier!=b.tier)return a.tier<b.tier;
            if(a.tier==3)return std::tie(a.cutoff,a.x,a.groupAnchorKey,a.groupSeq,a.key)<std::tie(b.cutoff,b.x,b.groupAnchorKey,b.groupSeq,b.key);
            if(segment) {
                // Ratios remain floating point to avoid overflow for tiny positive segments.
                const double ba=std::floor(a.x/ *segment),bb=std::floor(b.x/ *segment);
                if(ba!=bb)return ba<bb;
                if(!std::isfinite(ba)&&a.x!=b.x)return a.x<b.x;
                if(a.face!=b.face)return a.face<b.face;
                const auto &faces=activeFaces.at({a.tier,ba});
                const auto activeIndex=std::distance(faces.begin(),faces.find(a.face));
                if(a.x!=b.x)return activeIndex%2?a.x>b.x:a.x<b.x;
            }
            return std::tie(a.x,a.clockwise,a.groupAnchorKey,a.groupSeq,a.key)<std::tie(b.x,b.clockwise,b.groupAnchorKey,b.groupSeq,b.key);
        });
        // Stable topological extraction keeps arbitrarily deep children before
        // their parent and detects cycles instead of silently detaching material.
        while(!entries.empty()) {
            const auto next=std::find_if(entries.begin(),entries.end(),[&](const auto &candidate){
                return std::none_of(entries.begin(),entries.end(),[&](const auto &other){return other.parentId==candidate.featureId;});
            });
            if(next==entries.end())return fail("Sort contour hierarchy contains a cycle");
            plan.order.push_back(next->key);entries.erase(next);
        }
    }
    auto actual=plan.order,expected=result.order;std::sort(actual.begin(),actual.end());std::sort(expected.begin(),expected.end());
    if(actual!=expected)return fail("Sort order is not a complete placement contour permutation");
    plan.changed=plan.order!=result.order;return plan;
}
}
std::optional<ResultOrderPlan> sortResultAlongY(const TubeDocument &d,const std::string &id,std::string *e){return optimize(d,id,{},e);}
std::optional<ResultOrderPlan> sortResultByFace(const TubeDocument &d,const std::string &id,double length,std::string *e){return optimize(d,id,length,e);}
ResultOrderPlan stepResultContourOrder(const std::vector<std::string> &order,const std::string &key,StaticOrderStep step) {
    ResultOrderPlan out{order,false};const auto found=std::find(out.order.begin(),out.order.end(),key);
    if(key.empty()||found==out.order.end())return out;
    const auto index=static_cast<std::size_t>(found-out.order.begin());auto target=index;
    switch(step) {
    case StaticOrderStep::MoveFirst:target=0;break;
    case StaticOrderStep::MoveEarlier:if(index>0)target=index-1;break;
    case StaticOrderStep::MoveLater:if(index+1<order.size())target=index+1;break;
    case StaticOrderStep::MoveLast:target=order.size()-1;break;
    }
    if(target==index)return out;
    const auto selected=*found;out.order.erase(found);out.order.insert(out.order.begin()+target,selected);out.changed=true;return out;
}
}
