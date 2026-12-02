#include "CamCraftCheckLead.h"
#include <algorithm>
#include <cmath>
namespace ltc {
namespace {
// Evaluate a single staged end without allowing another invalid end to hide it.
bool safeEnd(const CamPart &part,const CamSourcePaths &raw,const std::string &id,bool in,double length) {
    auto candidate=part;
    const auto original=part.craft.contours.at(id).lead.value();
    for(auto &[key,i]:candidate.craft.contours)i.lead.reset();
    auto lead=original;
    (in?lead.in:lead.out).length=length;
    (in?lead.out:lead.in).type=LeadType::None;
    if(in)lead.outsidePlateOutMm=0;else lead.outsidePlateInMm=0;
    candidate.craft.contours[id].lead=lead;
    return applyCamCraft(candidate,raw).isOk();
}
}
std::vector<LeadCheckItem> checkPartLeads(const CamPart &part,const CamSourcePaths &raw) {
    std::vector<LeadCheckItem> issues;
    for(const auto &c:part.contours) {
        const auto it=part.craft.contours.find(c.ref.localId);
        if(!c.enabled||it==part.craft.contours.end()||!it->second.lead)continue;
        const auto &lead=*it->second.lead;LeadCheckItem item;item.contour=c.ref;
        for(bool in:{true,false}) {
            const auto &end=in?lead.in:lead.out;
            const double outside=in?lead.outsidePlateInMm:lead.outsidePlateOutMm;
            if(outside>0) {
                if(!safeEnd(part,raw,c.ref.localId,in,end.length)) {
                    (in?item.invalidIn:item.invalidOut)=true;item.reason="Invalid free flange extension";
                }
                continue;
            }
            if(end.type==LeadType::None||end.length<=0)continue;
            // The 0.5mm probe checks proximity as well as an actual crossing.
            if(safeEnd(part,raw,c.ref.localId,in,end.length+.5))continue;
            (in?item.invalidIn:item.invalidOut)=true;item.reason="Lead intersects or has less than 0.5mm clearance to contour walls";
            double low=0,high=end.length+.5;
            for(int k=0;k<40;++k) {
                const double mid=(low+high)/2;
                if(safeEnd(part,raw,c.ref.localId,in,mid))low=mid;else high=mid;
            }
            (in?item.suggestedInLengthMm:item.suggestedOutLengthMm)=std::max(.5,.6*low);
        }
        if(item.invalidIn||item.invalidOut)issues.push_back(std::move(item));
    }
    return issues;
}
Result<CamPart,CamPathError> autoAdjustPartLeads(const CamPart &part,const CamSourcePaths &raw) {
    auto candidate=part;
    for(const auto &item:checkPartLeads(part,raw)) {
        auto &lead=*candidate.craft.contours.at(item.contour.localId).lead;
        if(item.invalidIn)lead.in.length=item.suggestedInLengthMm;
        if(item.invalidOut)lead.out.length=item.suggestedOutLengthMm;
    }
    const auto valid=applyCamCraft(candidate,raw);
    if(valid.isErr())return Result<CamPart,CamPathError>::err(valid.error());
    return Result<CamPart,CamPathError>::ok(std::move(candidate));
}
}
