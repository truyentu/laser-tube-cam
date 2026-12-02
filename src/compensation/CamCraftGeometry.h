#pragma once
#include "CamCraftProducer.h"
#include <toolpath/CamPathBuilder.h>
#include <core/tolerances.h>

namespace ltc::craftdetail {
using Check=Result<bool,CamPathError>;
using Segments=camdetail::Segments;
inline constexpr std::size_t budget=camdetail::segmentBudget;
inline Vec2 xy(ChartPoint p) {return {p.xMm,p.sMm};}
inline ChartPoint chart(Vec2 p) {return {p.x,p.y};}
inline Vec2 left(Vec2 v) {return {-v.y,v.x};}
inline double cross(Vec2 a,Vec2 b) {return a.x*b.y-a.y*b.x;}
CamPathError error(CamPathIssue,const char *);
double length(const ChartCurve &);
double length(const CamContourPath &);
Vec2 point(const ChartCurve &,double);
Vec2 tangent(const ChartCurve &,double);
Vec2 rotate(Vec2,double radians);
double area(const CamContourPath &);
Vec2 closureDelta(const CamContourPath &);
double cutoffScrapSign(const CamPart &,const CamContourPath &);
CamPathSegment slice(const CamProfile &,const CamPathSegment &,double,double);
Segments rebuild(const CamProfile &,const CamPathSegment &,const SourceCurve &);
Check rotateStart(const CamProfile &,CamContourPath &,double arclength);
Check move(const CamPart &,CamContourPath &,ContourKind,const MoveIntent &);
Check offset(const CamPart &,CamContourPath &,ContourKind,const CompensationIntent &);
Check extended(const CamPart &,CamContourPath &,ContourKind,const CompensationIntent &);
void reversePath(const CamProfile &,CamContourPath &);
Check reverse(const CamProfile &,CamContourPath &,ContourKind,const ReverseIntent &);
Check closure(const CamProfile &,CamContourPath &,const StartIntent &);
Check selectStart(const CamPart &,CamContourPath &,ContourKind,const ContourCraftIntent &);
Check joints(const CamProfile &,CamContourPath &,const MicrojointIntent &,double rawLength,const std::optional<StartIntent> &);
bool allowedStart(const CamContourPath &,double,const StartIntent &);
Check leads(const CamPart &,CamContourPath &,ContourKind,const LeadIntent &,const CamContourPath *closedReference=nullptr);
Check validateLeads(const CamProfile &,const CamContourPath &,ContourKind,const std::vector<CamPathSegment> &,bool,bool flipped=false,const CamContourPath *closedReference=nullptr);
Check validateSimple(const CamContourPath &);
std::vector<Vec2> intersections(const ChartCurve &,const ChartCurve &);
bool contains(const ChartCurve &,Vec2);
Check validateIntent(const ContourCraftIntent &);
Check innerContour(const CamPart &,CamContourPath &,ContourKind,const InnerContourIntent &);
Check intersectHole(const CamPart &,CamContourPath &,ContourKind,const IntersectHoleIntent &);
Check weldseam(const CamPart &,CamContourPath &,ContourKind,const WeldseamCompensationIntent &);
Check splicing(const CamPart &,CamContourPath &,ContourKind,const MaleFemaleSplicingIntent &);
Check cutoffChop(const CamPart &,CamContourPath &,ContourKind,const CutoffChopIntent &,const CamContourPath &holeBoundary);
Check applyBridges(const CamPart &,CamSourcePaths &);
Check applyFlycutGroups(const CamPart &,CamSourcePaths &);
} // namespace ltc::craftdetail
