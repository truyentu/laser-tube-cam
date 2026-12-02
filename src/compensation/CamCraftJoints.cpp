#include "CamCraftGeometry.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace ltc::craftdetail {
namespace {
bool matches(const MicrojointIntent &m,double size) {
    switch(m.range) {
    case PathRange::Any:return true;
    case PathRange::Below:return size<m.minimum;
    case PathRange::Above:return size>m.maximum;
    case PathRange::Between:return size>=m.minimum&&size<=m.maximum;
    }
    return false;
}
bool mergePartitionLines(CamPathSegment &a,const CamPathSegment &b) {
    auto *line=std::get_if<ChartLine>(&a.curve);const auto *next=std::get_if<ChartLine>(&b.curve);
    if(!line||!next||a.role!=b.role||a.sourceKey!=b.sourceKey||line->start.face!=next->end.face||
       line->end.face!=next->start.face)return false;
    const auto start=xy(line->start.chart),join=xy(line->end.chart),end=xy(next->end.chart),d=end-start;
    if(d.length()<=tol::coincident || (join-start).dot(end-join)<0)return false;
    const double deviation=std::abs(cross(join-start,d))/d.length();
    const double bound=std::max(a.approximationBoundMm.value_or(0),b.approximationBoundMm.value_or(0))+deviation;
    if(bound>tol::chordCut)return false;
    line->end=next->end;
    if(a.approximationBoundMm||b.approximationBoundMm||deviation>0)a.approximationBoundMm=bound;
    return true;
}
Check partition(const CamProfile &profile,CamContourPath &path,std::vector<double> cuts) {
    // Snap arithmetic roundoff only; geometric tolerances must not erase motion.
    const double roundoff=std::numeric_limits<double>::epsilon()*std::max(1.,length(path))*static_cast<double>(path.segments.size())*4;
    double boundary=0;
    for(const auto &s:path.segments) {
        boundary+=length(s.curve);const auto i=std::lower_bound(cuts.begin(),cuts.end(),boundary);
        if(i!=cuts.end()&&std::abs(*i-boundary)<=roundoff)*i=boundary;
        if(i!=cuts.begin()&&std::abs(*(i-1)-boundary)<=roundoff)*(i-1)=boundary;
    }
    std::vector<CamPathSegment> out;double base=0;std::size_t next=0;
    for(const auto &s:path.segments) {
        const double n=length(s.curve),end=base+n;double pos=base;
        while(next<cuts.size()&&cuts[next]<=base)++next;
        while(pos<end) {
            const double stop=next<cuts.size()?std::min(end,cuts[next]):end;
            if(stop<=pos)return Check::err(error(CamPathIssue::InvalidGeometry,"Joint partition made no progress"));
            auto piece=slice(profile,s,(pos-base)/n,(stop-base)/n);
            const auto count=static_cast<std::size_t>(std::upper_bound(cuts.begin(),cuts.end(),(pos+stop)/2)-cuts.begin());
            piece.role=count%2?CamPathRole::MicrojointGap:CamPathRole::Cut;out.push_back(std::move(piece));
            if(out.size()>budget)return Check::err(error(CamPathIssue::LimitExceeded,"Joint partition exceeds path budget"));
            pos=stop;if(next<cuts.size()&&cuts[next]<=pos)++next;
        }
        base=end;
    }
    // A joint boundary can fall microns from a CAD sampling vertex. Preserve
    // the exact joint endpoints and join only same-role, same-source lines,
    // carrying the measured chord deviation into the explicit error budget.
    // No geometric snapping or widening of the requested joint is performed.
    for(std::size_t i=0;i<out.size();) {
        if(length(out[i].curve)>tol::coincident){++i;continue;}
        if(i && mergePartitionLines(out[i-1],out[i])) {out.erase(out.begin()+i);--i;continue;}
        if(i+1<out.size() && mergePartitionLines(out[i],out[i+1])) {out.erase(out.begin()+i+1);continue;}
        return Check::err(error(CamPathIssue::InvalidGeometry,"Joint boundary creates an unrepresentable tiny span"));
    }
    path.segments=std::move(out);return Check::ok(true);
}
}
Check joints(const CamProfile &profile,CamContourPath &path,const MicrojointIntent &m,double rawLength,const std::optional<StartIntent> &start) {
    const double total=length(path),count=m.batchEnabled&&matches(m,rawLength)?(m.method==JointMethod::Count?m.count:std::floor(total/m.interval)):0;
    if(!std::isfinite(count)||count<0||count>static_cast<double>(budget/2)||path.segments.size()>budget-static_cast<std::size_t>(count)*2)
        return Check::err(error(CamPathIssue::LimitExceeded,"Invalid or excessive joint count"));
    const double pitch=count>0?total/count:total;
    if(count>0&&(m.width>=pitch-tol::coincident||m.width<=tol::coincident))
        return Check::err(error(CamPathIssue::InvalidGeometry,"Joint gaps overlap or are degenerate"));
    std::vector<std::pair<double,double>> intervals;
    auto add=[&](double center,double width)->bool {
        if(!std::isfinite(center)||!std::isfinite(width)||width<=tol::coincident||width>=total-tol::coincident)return false;
        double a=center-width/2,b=center+width/2;
        if(!path.closed&&(a<0||b>total))return false;
        if(a<0){intervals.emplace_back(0,b);intervals.emplace_back(total+a,total);}
        else if(b>total){intervals.emplace_back(a,total);intervals.emplace_back(0,b-total);}
        else intervals.emplace_back(a,b);
        return true;
    };
    for(std::size_t i=0;i<static_cast<std::size_t>(count);++i) {
        if(!add((static_cast<double>(i)+.5)*pitch,m.width))return Check::err(error(CamPathIssue::InvalidGeometry,"Invalid batch joint interval"));
    }
    for(const auto &j:m.manualJoints)if(j.positionRatio<0||j.positionRatio>=1||!add(j.positionRatio*total,j.widthMm))
        return Check::err(error(CamPathIssue::InvalidGeometry,"Invalid picked joint interval"));
    if(intervals.empty())return Check::ok(true);
    std::sort(intervals.begin(),intervals.end());
    std::vector<double> cuts;
    for(std::size_t i=0;i<intervals.size();++i) {
        if(i&&intervals[i].first<intervals[i-1].second+tol::coincident)return Check::err(error(CamPathIssue::InvalidGeometry,"Joint gaps overlap"));
        cuts.push_back(intervals[i].first);cuts.push_back(intervals[i].second);
    }
    const bool moveStart=(count>0&&m.moveStart)||std::any_of(m.manualJoints.begin(),m.manualJoints.end(),[](const auto &j){return j.moveStart;});
    if(moveStart&&start&&start->closureMode!=ClosureMode::Seal)return Check::err(error(CamPathIssue::InvalidGeometry,"Moving joint start conflicts with closure"));
    double move=0;
    if(moveStart&&path.closed) {
        bool found=false;
        for(std::size_t i=1;i<cuts.size();i+=2)if(!start||allowedStart(path,cuts[i],*start)){move=cuts[i];found=true;break;}
        if(!found)return Check::err(error(CamPathIssue::InvalidGeometry,"No joint boundary satisfies start avoidance"));
    }
    const auto divided=partition(profile,path,cuts);if(divided.isErr())return divided;
    if(moveStart&&path.closed)return rotateStart(profile,path,move);
    return Check::ok(true);
}
} // namespace ltc::craftdetail
