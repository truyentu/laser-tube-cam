#include "CamCraftGeometry.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace ltc::craftdetail {
namespace {
bool positive(double x,bool zero=false) {return std::isfinite(x)&&(zero?x>=0:x>0);}
bool angle(double x) {return std::isfinite(x)&&x>=0&&x<=360;}
bool valid(const StartIntent &s) {
    if(s.manualPositionRatio&&(!std::isfinite(*s.manualPositionRatio)||*s.manualPositionRatio<0||*s.manualPositionRatio>=1))return false;
    if(s.closureMode<ClosureMode::Seal||s.closureMode>ClosureMode::Gap||!positive(s.closureLengthMm,s.closureMode==ClosureMode::Seal))return false;
    if(!positive(s.accuracy)||!angle(s.angle)||(s.method!=StartMethod::Angle&&s.method!=StartMethod::Priority))return false;
    std::set<StartPriority> seen;
    for(auto p:s.priority)if(p<StartPriority::Near||p>StartPriority::MaxZ||!seen.insert(p).second)return false;
    return s.method==StartMethod::Angle||std::any_of(s.enabled.begin(),s.enabled.end(),[](bool b){return b;});
}
bool valid(const LeadIntent &s) {
    if(!positive(s.outsidePlateInMm,true)||!positive(s.outsidePlateOutMm,true))return false;
    for(const auto *v:{&s.in,&s.out}) {
        if(v->type<LeadType::None||v->type>LeadType::Arc)return false;
        if(v->type!=LeadType::None&&(!angle(v->angle)||!positive(v->length,true)||
           (v->type==LeadType::Arc&&!positive(v->radius))))return false;
    }
    return (!s.sectionPosition||angle(s.sectionAngle))&&(!s.holePosition||(s.holeSide>=0&&s.holeSide<=3));
}
bool valid(const CompensationIntent &s) {return positive(s.distance,true)&&s.side>=CompensationSide::Automatic&&s.side<=CompensationSide::Outward&&s.corner>=CompensationCorner::Sharp90&&s.corner<=CompensationCorner::Round&&s.extendedMode>=ExtendedCompensationMode::MaxCutting&&s.extendedMode<=ExtendedCompensationMode::MinCutting;}
bool valid(const MicrojointIntent &s) {
    for(const auto &j:s.manualJoints)if(!std::isfinite(j.positionRatio)||j.positionRatio<0||j.positionRatio>=1||!positive(j.widthMm))return false;
    if(!positive(s.width)||s.range<PathRange::Any||s.range>PathRange::Between)return false;
    if(s.range!=PathRange::Any&&(!positive(s.minimum,true)||!positive(s.maximum,true)||s.maximum<s.minimum))return false;
    if(s.method==JointMethod::Count)return positive(s.count)&&s.count==std::floor(s.count);
    return s.method==JointMethod::Interval&&positive(s.interval);
}
bool valid(const IntersectHoleIntent &s) {
    return s.mode>=IntersectHoleMode::Common&&s.mode<=IntersectHoleMode::Horizontal;
}
bool valid(const InnerContourIntent &s) {
    return s.enabled;
}
bool valid(const WeldseamCompensationIntent &s) {
    return s.mode>=WeldseamMode::SectionAntiInterference&&s.mode<=WeldseamMode::SeamAvoidance&&
           std::isfinite(s.seamAngleDeg)&&std::abs(s.seamAngleDeg)<=360&&
           positive(s.seamWidthMm,true)&&positive(s.offsetDepthMm,true);
}
bool valid(const MaleFemaleSplicingIntent &s) {
    return s.kind>=SplicingKind::Male&&s.kind<=SplicingKind::HalfWeldHalfFemale&&positive(s.offsetCutMm,true);
}
bool valid(const CutoffChopIntent &s) {
    if(s.mode<CutoffChopMode::Grid||s.mode>CutoffChopMode::Manual||!positive(s.startOffsetMm,true)||
       s.gridCountX<0||s.gridCountY<0||(s.mode==CutoffChopMode::Grid&&s.gridCountX==0&&s.gridCountY==0)||
       !std::isfinite(s.cornerDistanceMm))
        return false;
    for(const auto &ln:s.manualLines)
        if(!std::isfinite(ln.start.x)||!std::isfinite(ln.start.y)||!std::isfinite(ln.end.x)||!std::isfinite(ln.end.y))
            return false;
    return true;
}
bool valid(const FlycutContourIntent &s) {
    return (s.kind==FlycutKind::Arc||s.kind==FlycutKind::SquareHole)&&!s.groupId.empty()&&
           s.groupSize>=2&&s.sequenceIndex>=0&&s.sequenceIndex<s.groupSize&&
           positive(s.segmentLengthMm,true)&&positive(s.fittingAccuracyMm)&&
           std::isfinite(s.maxIntervalMm)&&positive(s.allowableDeviationMm)&&std::isfinite(s.entryAngleDeg);
}
bool valid(const BridgeContourIntent &s) {
    if(s.links.empty())return false;
    for(const auto &l:s.links)
        if(l.bridgeId.empty()||l.partnerLocalId.empty()||!std::isfinite(l.pickStart.x)||!std::isfinite(l.pickStart.y)||
           !std::isfinite(l.pickEnd.x)||!std::isfinite(l.pickEnd.y)||!positive(l.maxDistanceMm)||!positive(l.widthMm,true))
            return false;
    return true;
}
}
Check validateIntent(const ContourCraftIntent &i) {
    if((i.start&&!valid(*i.start))||(i.lead&&!valid(*i.lead))||
       (i.compensation&&!valid(*i.compensation))||(i.microjoint&&!valid(*i.microjoint))||
       (i.intersectHole&&!valid(*i.intersectHole))||(i.innerContour&&!valid(*i.innerContour))||
       (i.weldseam&&!valid(*i.weldseam))||(i.splicing&&!valid(*i.splicing))||
       (i.cutoff&&!valid(*i.cutoff))||(i.flycut&&!valid(*i.flycut))||(i.bridge&&!valid(*i.bridge)))
        return Check::err(error(CamPathIssue::InvalidGeometry,"Invalid Craft intent field"));
    return Check::ok(true);
}
} // namespace ltc::craftdetail
