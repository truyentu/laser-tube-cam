#include "LtcpAuthoring.h"
#include "LtcpFormat.h"
#include "LtcpJsonPointer.h"
#include <core/part_draw_spec.h>
#include <cmath>
#include <limits>
#include <type_traits>
#include <span>
#include <string_view>

namespace ltc::io {
namespace {
using json = nlohmann::json;
[[noreturn]] void fail(LtcpErrorCode code, const std::string &path, const char *message) {
  throw LtcpError(code, path, message);
}
template<class T> struct Vector : std::false_type {};
template<class T, class A> struct Vector<std::vector<T,A>> : std::true_type {};
template<class T> struct Optional : std::false_type {};
template<class T> struct Optional<std::optional<T>> : std::true_type {};
template<class T> struct Array : std::false_type {};
template<class T, size_t N> struct Array<std::array<T,N>> : std::true_type {};
template<class T> struct Map : std::false_type {};
template<class K, class V, class C, class A> struct Map<std::map<K,V,C,A>> : std::true_type {};

template<class T> auto names();
#define ENUM(Type, ...) template<> auto names<Type>() { static const std::vector<std::pair<Type,const char*>> values{__VA_ARGS__}; return std::span(values); }
ENUM(CamProfileKind, {CamProfileKind::Circle,"circle"}, {CamProfileKind::Square,"square"}, {CamProfileKind::Rectangle,"rectangle"}, {CamProfileKind::Ellipse,"ellipse"}, {CamProfileKind::Stadium,"stadium"}, {CamProfileKind::Angle,"angle"}, {CamProfileKind::Channel,"channel"}, {CamProfileKind::HBeam,"h-beam"}, {CamProfileKind::HotRolledAngle,"hot-rolled-angle"}, {CamProfileKind::HotRolledChannel,"hot-rolled-channel"}, {CamProfileKind::FlatSteel,"flat-steel"}, {CamProfileKind::CSteel,"c-steel"}, {CamProfileKind::TSteel,"t-steel"})
ENUM(CamSourceKind, {CamSourceKind::Parametric,"parametric"}, {CamSourceKind::Step,"step"}, {CamSourceKind::Dxf,"dxf"})
ENUM(LayerIntent, {LayerIntent::Cut,"cut"}, {LayerIntent::Engrave,"engrave"})
ENUM(ContourKind, {ContourKind::Cutoff,"cutoff"}, {ContourKind::Hole,"hole"}, {ContourKind::Mark,"mark"})
ENUM(CutoffEnd, {CutoffEnd::Unknown,"unknown"}, {CutoffEnd::Start,"start"}, {CutoffEnd::End,"end"})
ENUM(ImportOptions::ExtensionDirection, {ImportOptions::ExtensionDirection::Auto,"auto"}, {ImportOptions::ExtensionDirection::X,"x"}, {ImportOptions::ExtensionDirection::Y,"y"}, {ImportOptions::ExtensionDirection::Z,"z"}, {ImportOptions::ExtensionDirection::Manual,"manual"})
ENUM(StartMethod, {StartMethod::Angle,"angle"}, {StartMethod::Priority,"priority"})
ENUM(StartPriority, {StartPriority::Near,"near"}, {StartPriority::Far,"far"}, {StartPriority::LongSide,"long-side"}, {StartPriority::MaxZ,"max-z"})
ENUM(ClosureMode, {ClosureMode::Seal,"seal"}, {ClosureMode::Overcut,"overcut"}, {ClosureMode::Gap,"gap"})
ENUM(LeadType, {LeadType::None,"none"}, {LeadType::Straight,"straight"}, {LeadType::Arc,"arc"})
ENUM(CompensationSide, {CompensationSide::Automatic,"automatic"}, {CompensationSide::Inward,"inward"}, {CompensationSide::Outward,"outward"})
ENUM(CompensationCorner, {CompensationCorner::Sharp90,"sharp-90"}, {CompensationCorner::Round,"round"})
ENUM(ExtendedCompensationMode, {ExtendedCompensationMode::MaxCutting,"max-cutting"}, {ExtendedCompensationMode::MinCutting,"min-cutting"})
ENUM(JointMethod, {JointMethod::Count,"count"}, {JointMethod::Interval,"interval"})
ENUM(PathRange, {PathRange::Any,"any"}, {PathRange::Below,"below"}, {PathRange::Above,"above"}, {PathRange::Between,"between"})
ENUM(WindingTarget, {WindingTarget::Toggle,"toggle"}, {WindingTarget::Clockwise,"clockwise"}, {WindingTarget::CounterClockwise,"counter-clockwise"})
ENUM(CraftOperation, {CraftOperation::Start,"start"}, {CraftOperation::Lead,"lead"}, {CraftOperation::Compensation,"compensation"}, {CraftOperation::Microjoint,"microjoint"})
ENUM(JobPreviewScope, {JobPreviewScope::Current,"Current"}, {JobPreviewScope::Checked,"Checked"}, {JobPreviewScope::All,"All"})
ENUM(CamFace, {CamFace::Bottom,"bottom"}, {CamFace::Right,"right"}, {CamFace::Top,"top"}, {CamFace::Left,"left"}, {CamFace::Web,"web"})
ENUM(CamPathRole, {CamPathRole::Cut,"Cut"}, {CamPathRole::Engrave,"Engrave"}, {CamPathRole::LeadIn,"LeadIn"}, {CamPathRole::LeadOut,"LeadOut"}, {CamPathRole::MicrojointGap,"MicrojointGap"})
ENUM(SmartFeatureKind, {SmartFeatureKind::BranchHole,"branch-hole"}, {SmartFeatureKind::SharpVGroove,"sharp-v-groove"}, {SmartFeatureKind::PlaneCut,"plane-cut"}, {SmartFeatureKind::ArcEnd,"arc-end"})
ENUM(BranchShapeKind, {BranchShapeKind::Circle,"circle"}, {BranchShapeKind::Rectangle,"rectangle"}, {BranchShapeKind::Waist,"waist"}, {BranchShapeKind::Ellipse,"ellipse"}, {BranchShapeKind::NestedHole,"nested-hole"}, {BranchShapeKind::RegularPolygon,"regular-polygon"})
ENUM(NestedHoleShapeKind, {NestedHoleShapeKind::Circular,"circular"}, {NestedHoleShapeKind::Square,"square"}, {NestedHoleShapeKind::Elliptical,"elliptical"}, {NestedHoleShapeKind::Stadium,"stadium"})
ENUM(VGrooveKind, {VGrooveKind::Sharp,"sharp"}, {VGrooveKind::Round,"round"}, {VGrooveKind::Left90,"left-90"}, {VGrooveKind::Right90,"right-90"}, {VGrooveKind::CutBottom,"cut-bottom"}, {VGrooveKind::BottomReleaseHole,"bottom-release-hole"})
ENUM(EndCutProfileKind, {EndCutProfileKind::Arc,"arc"}, {EndCutProfileKind::ConcaveRhombus,"concave-rhombus"}, {EndCutProfileKind::ConvexRhombus,"convex-rhombus"}, {EndCutProfileKind::ConvexArc,"convex-arc"})
ENUM(IntersectHoleMode, {IntersectHoleMode::Common,"common"}, {IntersectHoleMode::Vertical,"vertical"}, {IntersectHoleMode::Horizontal,"horizontal"})
ENUM(WeldseamMode, {WeldseamMode::SectionAntiInterference,"section-anti-interference"}, {WeldseamMode::SeamAvoidance,"seam-avoidance"})
ENUM(SplicingKind, {SplicingKind::Male,"male"}, {SplicingKind::Female,"female"}, {SplicingKind::HalfWeldHalfMale,"half-weld-half-male"}, {SplicingKind::HalfWeldHalfFemale,"half-weld-half-female"})
ENUM(CutoffChopMode, {CutoffChopMode::Grid,"grid"}, {CutoffChopMode::Corner,"corner"}, {CutoffChopMode::Manual,"manual"})
ENUM(FlycutKind, {FlycutKind::Arc,"arc"}, {FlycutKind::SquareHole,"square-hole"})
ENUM(PartCorrectionOpKind, {PartCorrectionOpKind::RCornerAdjust,"r-corner-adjust"}, {PartCorrectionOpKind::MirrorYoz,"mirror-yoz"}, {PartCorrectionOpKind::RotateSection,"rotate-section"}, {PartCorrectionOpKind::DrawText,"draw-text"}, {PartCorrectionOpKind::WrappingLine,"wrapping-line"}, {PartCorrectionOpKind::CurveSegment,"curve-segment"}, {PartCorrectionOpKind::MergeConnectingLine,"merge-connecting-line"}, {PartCorrectionOpKind::BreakCurve,"break-curve"}, {PartCorrectionOpKind::SplitLongHole,"split-long-hole"}, {PartCorrectionOpKind::ReplaceAsLine,"replace-as-line"}, {PartCorrectionOpKind::QuickSpecialToolpath,"quick-special-toolpath"}, {PartCorrectionOpKind::AutoAntiCollision,"auto-anti-collision"}, {PartCorrectionOpKind::ManualContourVector,"manual-contour-vector"})
ENUM(IslandToolpathMode, {IslandToolpathMode::ChainingCut,"chaining-cut"}, {IslandToolpathMode::TripleCut,"triple-cut"}, {IslandToolpathMode::SinglePartCut,"single-part-cut"})
ENUM(TailPartPreference, {TailPartPreference::ShortPart,"short-part"}, {TailPartPreference::LongPart,"long-part"})
ENUM(TailStrategyPrefer, {TailStrategyPrefer::Condition,"condition"}, {TailStrategyPrefer::MaterialSave,"material-save"})
ENUM(CircleExpressionMode, {CircleExpressionMode::Diameter,"diameter"}, {CircleExpressionMode::Radius,"radius"})
ENUM(SystemUnitMode, {SystemUnitMode::Metric,"metric"}, {SystemUnitMode::Imperial,"imperial"})
#undef ENUM

// These field lists are shared by the writer and strict reader. Adding an
// authoring value cannot accidentally update just one half of the codec.
#define F(member) a(#member, v.member)
#define OPT(member, defVal) do { \
  if constexpr (std::is_const_v<std::remove_reference_t<V>>) { if (!(v.member == (defVal))) a(#member, v.member); } \
  else { a.optional(#member, v.member); } \
} while (0)
#define FIELDS(Type, ...) template<class A, class V> requires std::is_same_v<std::remove_cvref_t<V>,Type> void fields(V &v, A &a) { __VA_ARGS__; }
FIELDS(CamProfile, F(kind); F(diameterMm); F(widthMm); F(heightMm); F(cornerRadiusMm); F(lengthMm); F(wallMm); F(seamAngleDeg); F(beginMiterDeg); F(beginBevelDeg); F(endMiterDeg); F(endBevelDeg); F(webThicknessMm); OPT(tipRadiusMm, 0.0); OPT(flangeSlope, 0.0); OPT(flangeLengthMm, 0.0))
FIELDS(ProcessLabelsConfig, F(hBeamCustom); F(hBeamCoeffN); F(hBeamExtraXMm); F(hotRolledUBoundaryMm); F(hotRolledUWingMm); F(uBoundaryMm); F(uWingMm); F(angleBoundaryMm))
FIELDS(AlgorithmAccuracyConfig, F(nonLineSegmentPoints); F(curvePointAngleDeg); F(identicalCoEdgeAccuracyMm); F(islandCoEdgeAccuracyMm); F(minCoEdgeAccuracyMm))
FIELDS(CuttingHeadTier, F(bottomDiaMm); F(topDiaMm); F(heightMm))
FIELDS(CuttingHeadPreset, F(id); F(name); OPT(builtIn, false); F(tiers); OPT(associated3DFile, std::string{}))
FIELDS(SystemConfig, F(partThicknessDifferentiation); F(circleExpression); F(systemUnit); F(accuracy); F(simulateHeadInterference); F(activeCuttingHeadName); OPT(customHeadPresets, std::vector<CuttingHeadPreset>{}); OPT(builtinAssociated3DFiles, (std::map<std::string, std::string>{})))
FIELDS(ReportQuotationConfig, F(priceUnit); OPT(customCurrencies, std::vector<std::string>{}); OPT(partUnitPrices, (std::map<std::string, double>{})))
FIELDS(ReportUserTemplate, F(id); F(name); F(titleText); F(remarkText); F(showPartInfo); F(showTubeInfo); F(showNestSummary); F(showNestList); F(showSectionNumber); F(showSectionThumbnail); F(showSectionName); F(showPartType); F(showTotalPartCount); F(colNumber); F(colPartName); F(colCount); F(colPartLength); F(colContourCount); F(colCuttingLength); F(colPrice); F(colThumbnail))
FIELDS(ImportOptions, F(extensionDirection); F(manualAxisIndex); F(isProfileSteel); F(leadInLength); F(leadOutLength); F(nestedHoleRecognition); F(onlyOuterWall); F(identifyMarkingLayer); F(previewEnabled); OPT(preserveRoll, false))
FIELDS(CamHoleRecipe, F(rectangular); F(through); F(xMm); F(angleDeg); F(diameterMm); F(widthMm); F(heightMm))
FIELDS(SmartNestedHoleItem, F(kind); F(centerXMm); F(centerYMm); F(diameterMm); F(widthMm); F(heightMm); F(cornerRadiusMm); F(rotationDeg); OPT(isMark, false); OPT(parentIndex, -1))
FIELDS(SmartBranchHole, F(shape); F(diameterMm); F(widthMm); F(heightMm); F(cornerRadiusMm); F(throughAll); F(extrusionLengthMm); F(reverseDirection); OPT(reverseCut, false); F(isMark); F(xMm); F(yMm); F(zMm); F(rxDeg); F(ryDeg); F(rzDeg); F(arrayEnabled); F(axialCount); F(axialPitchMm); F(rotaryCount); F(rotaryStepDeg); OPT(arrangeByXY, false); OPT(arrayOffsetXMm, 30.0); OPT(arrayCountX, 1); OPT(arrayOffsetYMm, 30.0); OPT(arrayCountY, 1); OPT(nestedHoles, std::vector<SmartNestedHoleItem>{}); OPT(extrudeFromCenter, false); OPT(globalXYArray, false); OPT(polygonSides, 6); OPT(polygonRotationDeg, 0.0))
FIELDS(SmartSharpVGroove, OPT(grooveKind, VGrooveKind::Sharp); F(xMm); F(vAngleDeg); F(bottomClearanceMm); F(faceRotationDeg); F(isMark); F(arrayEnabled); F(axialCount); F(axialPitchMm); OPT(bendRadiusMm, 1.0); OPT(bendKFactor, 0.62); OPT(useDefaultKFactor, false); OPT(offsetCut, false); OPT(fmJoint, false); OPT(bottomCut, false); OPT(leftAngleDeg, 45.0); OPT(rightAngleDeg, 45.0); OPT(bottomInnerWidthXMm, 0.1); OPT(bottomInnerLengthYMm, 0.1); OPT(bottomSideWidthWMm, 0.1); OPT(bottomSideDepthDMm, 0.1); OPT(arcReleaseHole, false); OPT(releaseWidthWMm, 1.0); OPT(releaseHeightHMm, 1.0); OPT(chamferRMm, 0.5))
FIELDS(SmartPlaneCut, F(xMm); F(yMm); F(zMm); F(rxDeg); F(ryDeg); F(rzDeg); F(cutLeftSide))
FIELDS(SmartArcEnd, F(rightEnd); F(radiusMm); F(centerOffsetMm); F(penetrationMm); F(rotateXDeg); F(reverseAxis); OPT(crownCutMode, false); OPT(tiltDeg, 0.0); OPT(endProfileKind, EndCutProfileKind::Arc))
FIELDS(CamTwoDPrimitive, F(isArc); F(start); F(end); OPT(center, (Vec2{0.0, 0.0})); OPT(radiusMm, 0.0); OPT(sweepDeg, 0.0))
FIELDS(CamTwoDContour, F(layerId); F(isMark); F(closed); F(primitives))
FIELDS(ContourVectorNode, F(sRatio); F(angleDeg); OPT(axialTiltDeg, 0.0))
FIELDS(ContourVectorProfile, F(headName); F(followHeightMm); F(allowanceMm); OPT(deviationDistanceMm, 20.0); OPT(smoothMaxAngleDeg, 30.0); F(nodes); OPT(hasInterference, false))
FIELDS(PartCorrectionStep, F(kind); OPT(targetCornerRadiusMm, 0.0); OPT(nominalCornerRadiusMm, 0.0); OPT(rotateAngleDeg, 0.0); OPT(fontFamily, std::string{}); OPT(text, std::string{}); OPT(textHeightMm, 20.0); OPT(layerId, std::string{"layer-1"}); OPT(rotate90, false); OPT(disruptText, false); OPT(placementChart, (Vec2{0.0, 0.0})); OPT(groupId, std::string{}); OPT(glyphContours, std::vector<CamTwoDContour>{}); OPT(startChart, (Vec2{0.0, 0.0})); OPT(endChart, (Vec2{0.0, 0.0})); OPT(shiftAlternateRoute, false); OPT(targetLocalId, std::string{}); OPT(splitChart, (Vec2{0.0, 0.0})); OPT(splitRatio, 0.5); OPT(ctrlReverse, false); OPT(targetLocalIds, std::vector<std::string>{}); OPT(maxDistanceMm, 0.1); OPT(applyAll, false); OPT(onlyMergePath, true); OPT(fragmentLayers, (std::map<std::string, std::string>{})); OPT(fragmentIntersectTags, (std::map<std::string, std::string>{})); OPT(equalParts, true); OPT(segmentLengthMm, 20.0); OPT(toleranceMm, 0.1); OPT(maxWidthMm, 0.1); OPT(overrunMm, 0.8); OPT(vectorProfile, ContourVectorProfile{}))
FIELDS(CamSourceRecipe, F(kind); F(assetId); F(importOptions); F(holes); F(wrapXOffsetMm); F(wrapYOffsetMm); F(wrapRotationDeg); F(wrapScale); F(tilingEnabled); F(repeatSpacingMm); F(repeatCount); F(appliedProcessLabels); F(processBaseLayers); F(authoredInSmartDraw); F(smartFeatures); F(authoredLengthMm); F(hasEndCutoffs); OPT(twoDEdits, std::vector<CamTwoDContour>{}); OPT(preCorrectionProfile, std::optional<CamProfile>{}); OPT(nominalCornerRadiusMm, std::optional<double>{}); OPT(lastRotateStepDeg, 0.0); OPT(partCorrections, std::vector<PartCorrectionStep>{}); OPT(contourVectors, std::optional<ContourVectorProfile>{}); OPT(nestIsolatedClone, false); OPT(originPartId, std::string{}); OPT(authoringAccuracy, AlgorithmAccuracyConfig{}))
FIELDS(StartIntent, F(accuracy); F(angle); F(method); F(priority); F(enabled); F(avoidCorner); F(avoidVertex); F(manualPositionRatio); F(closureMode); F(closureLengthMm))
FIELDS(LeadEndIntent, F(type); F(angle); F(length); F(radius))
FIELDS(LeadIntent, F(in); F(out); F(sectionPosition); F(holePosition); F(sectionAngle); F(holeSide); F(outerInnerFlip); F(outsidePlateInMm); F(outsidePlateOutMm))
FIELDS(CompensationIntent, F(distance); F(side); F(corner); F(allowExtended); F(extendedMode))
FIELDS(ManualMicrojoint, F(positionRatio); F(widthMm); F(moveStart))
FIELDS(MicrojointIntent, F(method); F(count); F(interval); F(width); F(moveStart); F(range); F(minimum); F(maximum); F(batchEnabled); F(manualJoints))
FIELDS(ReverseIntent, F(reversed); F(explicitWinding))
FIELDS(MoveIntent, F(dxMm); F(dyMm))
FIELDS(IntersectHoleIntent, F(mode))
FIELDS(InnerContourIntent, F(enabled))
FIELDS(WeldseamCompensationIntent, F(mode); OPT(seamAngleDeg, 0.0); OPT(seamWidthMm, 2.0); OPT(offsetDepthMm, 1.0))
FIELDS(MaleFemaleSplicingIntent, F(kind); F(offsetCutMm))
FIELDS(ManualChopChord, F(start); F(end))
FIELDS(CutoffChopIntent, F(mode); OPT(offsetStart, false); OPT(startOffsetMm, 0.0); OPT(gridCountX, 1); OPT(gridCountY, 1); OPT(cornerDouble, false); OPT(cornerDistanceMm, 0.0); OPT(manualLines, std::vector<ManualChopChord>{}))
FIELDS(FlycutContourIntent, F(kind); F(groupId); F(sequenceIndex); F(groupSize); OPT(sortAlongY, false); OPT(bySegment, false); OPT(segmentLengthMm, 200.0); OPT(bySurface, false); OPT(fittingAccuracyMm, 0.001); OPT(maxIntervalMm, 50.0); OPT(allowableDeviationMm, 1.0); OPT(entryAngleDeg, 0.0))
FIELDS(BridgeLinkSpec, F(bridgeId); F(partnerLocalId); OPT(isPrimary, true); F(pickStart); F(pickEnd); F(maxDistanceMm); F(widthMm))
FIELDS(BridgeContourIntent, F(links))
FIELDS(ContourCraftIntent, F(start); F(lead); F(compensation); F(microjoint); F(reverse); F(move); OPT(intersectHole, std::optional<IntersectHoleIntent>{}); OPT(innerContour, std::optional<InnerContourIntent>{}); OPT(weldseam, std::optional<WeldseamCompensationIntent>{}); OPT(splicing, std::optional<MaleFemaleSplicingIntent>{}); OPT(cutoff, std::optional<CutoffChopIntent>{}); OPT(flycut, std::optional<FlycutContourIntent>{}); OPT(bridge, std::optional<BridgeContourIntent>{}))
FIELDS(CraftRequest, F(all); F(cutoff); F(hole); F(pseudo); F(settings))
FIELDS(CraftState, F(epoch); F(contours); F(lastApplied))
FIELDS(LayerSuggestions, F(feedMmMin); F(powerW); F(pierceMs))
FIELDS(CamContour, a("partId",v.ref.partId); a("epoch",v.ref.epoch); a("localId",v.ref.localId); F(kind); F(layerId); F(enabled); F(closed); F(planar); F(cutoffEnd); OPT(openCut, false); OPT(groupTag, std::string{}); OPT(endBoundary3D, std::vector<Vec3>{}))
FIELDS(TailPlacementPolicy, F(enabled); F(preference); F(minLengthMm); F(maxLengthMm); F(strategyPrefer); F(tailIntervalMm))
FIELDS(ResultMergeSourceStamp, F(partId); F(topologyEpoch); F(craftRevision))
FIELDS(ResultMergeBoundaryRef, F(placementId); F(contour))
FIELDS(ResultMergeGroup, F(id); F(placementIds); F(internalCutoffs); F(sourceStamps); F(layerRevision); OPT(changeCutoffLayer, false); OPT(cutoffLayerId, std::string{}); OPT(autoMicrojoint, false); OPT(microjointByInterval, false); OPT(microjointCount, 4); OPT(microjointIntervalMm, 50.0); OPT(microjointSizeMm, 1.0))
FIELDS(CamPart, F(id); F(name); F(profile); F(demand); F(topologyEpoch); F(geometryRevision); F(craftRevision); F(contours); F(source); F(craft); F(sectionKey))
FIELDS(CamLayer, F(id); F(name); F(intent); F(color); F(suggested))
FIELDS(ResultStock, F(name); F(repeats); F(lengthMm); F(gapMm); F(reservedTailMm); F(usedSpanMm); OPT(allowIdenticalCoEdge, false); OPT(allowIslandCoEdge, false); OPT(islandSamePartsOnly, false); OPT(islandToolpath, IslandToolpathMode::ChainingCut); OPT(tailPolicy, TailPlacementPolicy{}); OPT(coEdgeAccuracy, AlgorithmAccuracyConfig{}))
FIELDS(ResultPlacement, F(id); F(partId); F(contourIds); F(lengthMm); F(offsetMm); F(rotationDeg); F(flipZ); F(coEdgeWithPrev); OPT(islandCoEdgeWithPrev, false); OPT(islandToolpath, IslandToolpathMode::ChainingCut); OPT(placedInTail, false))
FIELDS(CamInputStamp, F(partId); F(topologyEpoch); F(geometryRevision); F(craftRevision); F(demand); F(contourIds))
FIELDS(CamOrderEntry, F(placementId); a("partId",v.contour.partId); a("epoch",v.contour.epoch); a("localId",v.contour.localId))
FIELDS(CamResult, F(id); F(partIds); F(order); F(locked); F(staleReasons); F(stock); a("placements",v.placementItems); F(mergeGroups); F(inputStamps); F(sectionPartId); F(sectionKey); F(engineSignature); F(layerRevision))
FIELDS(ContourRef, F(partId); F(epoch); F(localId))
FIELDS(ChartPoint, F(xMm); F(sMm))
FIELDS(Vec3, F(x); F(y); F(z))
FIELDS(Vec2, F(x); F(y))
FIELDS(SurfaceNode, F(chart); F(normalLocal); F(face))
FIELDS(ChartLine, F(start); F(end))
FIELDS(ChartArc, F(start); F(end); F(center); F(radiusMm); F(sweepDeg))
FIELDS(CamPathSegment, F(curve); F(role); F(sourceKey); F(approximationBoundMm))
FIELDS(CamContourPath, F(contour); F(layerId); F(intent); F(closed); F(segments); F(innerWallProjection))
FIELDS(CamSourcePaths, F(partId); F(stamp); F(layerRevision); F(producerSignature); F(profile); F(paths); F(sourceDigest))
FIELDS(JobSourceProvenance, F(partId); F(topologyEpoch); F(geometryRevision); F(craftRevision); F(profile); F(craft); F(contours); OPT(contourVectors, std::optional<ContourVectorProfile>{}); OPT(smartFeatures, std::vector<SmartDrawFeature>{}); OPT(authoredLengthMm, 0.0); OPT(originPartId, std::string{}); OPT(preCorrectionProfile, std::optional<CamProfile>{}); OPT(partCorrections, std::vector<PartCorrectionStep>{}); OPT(hasAppliedProcessLabels, false))
FIELDS(CamJobSource, F(captured); F(kind); F(sourceDigest))
FIELDS(CamJob, F(scope); F(projectId); F(layerRevision); F(producerSignature); F(layers); F(sources); F(paths); F(results))
#undef FIELDS
#undef OPT
#undef F

template<class T> json write(const T &value);
template<class T> void read(const json &, T &, const std::string &);
struct Writer {
  json value = json::object();
  template<class T> void operator()(const char *name, const T &field) {
    if constexpr(std::is_same_v<T,bool>)if((std::string_view(name)=="flipZ"||std::string_view(name)=="coEdgeWithPrev"||std::string_view(name)=="authoredInSmartDraw"||std::string_view(name)=="hasEndCutoffs"||std::string_view(name)=="hasAppliedProcessLabels")&&!field)return;
    if constexpr(std::is_same_v<T,double>)if(std::string_view(name)=="authoredLengthMm"&&field<=0.0)return;
    if constexpr(std::is_same_v<T,std::optional<ProcessLabelsConfig>>)if(!field)return;
    if constexpr(std::is_same_v<T,std::vector<std::string>>)if(std::string_view(name)=="processBaseLayers"&&field.empty())return;
    if constexpr(std::is_same_v<T,std::vector<SmartDrawFeature>>)if(std::string_view(name)=="smartFeatures"&&field.empty())return;
    if constexpr(std::is_same_v<T,std::vector<Vec2>>)if(std::string_view(name)=="innerWallProjection"&&field.empty())return;
    value[name] = write(field);
  }
};
struct Reader {
  const json &value;
  std::string path;
  std::set<std::string> used;
  Reader(const json &value, std::string path) : value(value), path(std::move(path)) {
    if (!value.is_object()) fail(LtcpErrorCode::TypeMismatch, this->path, "Expected object");
  }
  template<class T> void optional(const char *name, T &field) {
    used.insert(name);
    if (!value.contains(name)) return;
    read(value.at(name), field, path + "/" + name);
  }
  template<class T> void operator()(const char *name, T &field) {
    used.insert(name);
    if (!value.contains(name)) {
      // These fields were added for the bounded Merge/Pseudo producer.  Old
      // supported projects remain readable with their neutral defaults; a
      // present field is still decoded strictly below.
      if (std::string_view(name)=="flipZ" || std::string_view(name)=="coEdgeWithPrev" || std::string_view(name) == "mergeGroups" || std::string_view(name) == "closed" ||
          std::string_view(name) == "planar" || std::string_view(name) == "cutoffEnd" ||
          std::string_view(name) == "manualAxisIndex" || std::string_view(name)=="webThicknessMm" ||
          std::string_view(name)=="processLabels" || std::string_view(name)=="appliedProcessLabels" ||
          std::string_view(name)=="processBaseLayers" ||
          std::string_view(name)=="authoredInSmartDraw" || std::string_view(name)=="smartFeatures" ||
          std::string_view(name)=="authoredLengthMm" || std::string_view(name)=="hasEndCutoffs" ||
          std::string_view(name)=="manualPositionRatio" || std::string_view(name)=="closureMode" ||
          std::string_view(name)=="closureLengthMm" || std::string_view(name)=="corner" ||
          std::string_view(name)=="allowExtended" || std::string_view(name)=="extendedMode" ||
          std::string_view(name)=="batchEnabled" || std::string_view(name)=="manualJoints" ||
          std::string_view(name)=="outerInnerFlip" || std::string_view(name)=="outsidePlateInMm" ||
          std::string_view(name)=="outsidePlateOutMm" || std::string_view(name)=="reverse" ||
          std::string_view(name)=="move" || std::string_view(name)=="explicitWinding" ||
          std::string_view(name)=="innerWallProjection") return;
      fail(LtcpErrorCode::MissingField, path + "/" + name, "Required field is missing");
    }
    read(value.at(name), field, path + "/" + name);
  }
  void finish() const {
    for (const auto &[key, item] : value.items())
      if (!used.contains(key)) fail(LtcpErrorCode::InvalidValue, path + "/" + jsonPointerToken(key), "Unknown authoring field; use extensions for optional data");
  }
};

template<class T> json write(const T &value) {
  if constexpr (std::is_enum_v<T>) {
    for (const auto &[code, name] : names<T>()) if (code == value) return name;
    fail(LtcpErrorCode::InvalidValue, "/", "Invalid enum value");
  } else if constexpr (Optional<T>::value) return value ? write(*value) : json(nullptr);
  else if constexpr (Vector<T>::value || Array<T>::value) {
    auto result = json::array(); for (const auto &item : value) result.push_back(write(item)); return result;
  } else if constexpr (Map<T>::value) {
    auto result = json::object();
    for (const auto &[key, item] : value) {
      const auto name = [&] { if constexpr (std::is_enum_v<typename T::key_type>) return write(key).template get<std::string>(); else return key; }();
      result[name] = write(item);
    }
    return result;
  } else if constexpr (std::is_same_v<T, ChartCurve>) {
    auto result=std::visit([](const auto &v){return write(v);},value);
    result["type"]=std::holds_alternative<ChartArc>(value)?"arc-chart":"line-chart";
    return result;
  } else if constexpr (std::is_same_v<T, CraftSettings>) {
    return {{"type", write(static_cast<CraftOperation>(value.index()))},
            {"value", std::visit([](const auto &v){ return write(v); }, value)}};
  } else if constexpr (std::is_same_v<T, SmartDrawFeature>) {
    return {{"id", write(value.id)},
            {"name", write(value.name)},
            {"hidden", write(value.hidden)},
            {"type", write(value.kind())},
            {"value", std::visit([](const auto &v){ return write(v); }, value.data)}};
  } else if constexpr (std::is_arithmetic_v<T> || std::is_same_v<T,std::string>) return value;
  else { Writer writer; fields(value, writer); return writer.value; }
}

template<class T> void readInteger(const json &value,T &dest,const std::string &path) {
  if (!value.is_number_integer()) fail(LtcpErrorCode::TypeMismatch, path, "Expected integer");
  if (value.is_number_unsigned()) {
    const auto n = value.get<std::uint64_t>();
    if (n > static_cast<std::uint64_t>((std::numeric_limits<T>::max)())) fail(LtcpErrorCode::InvalidValue, path, "Integer out of range");
    dest = static_cast<T>(n);
  } else {
    const auto n = value.get<std::int64_t>();
    if constexpr (std::is_unsigned_v<T>) { if (n < 0) fail(LtcpErrorCode::InvalidValue, path, "Negative unsigned value"); }
    else if (n < (std::numeric_limits<T>::min)() || n > (std::numeric_limits<T>::max)()) fail(LtcpErrorCode::InvalidValue, path, "Integer out of range");
    dest = static_cast<T>(n);
  }
}
void readCurve(const json &value,ChartCurve &dest,const std::string &path) {
  Reader reader(value,path); std::string type; reader("type",type);
  if(type=="line-chart")dest=ChartLine{};
  else if(type=="arc-chart")dest=ChartArc{};
  else fail(LtcpErrorCode::InvalidValue,path+"/type","Unknown chart primitive tag");
  std::visit([&](auto &v){fields(v,reader);},dest); reader.finish();
}
void readSettings(const json &value,CraftSettings &dest,const std::string &path) {
  Reader reader(value,path); CraftOperation op; reader("type",op);
  switch(op) {
  case CraftOperation::Start: dest=StartIntent{}; break;
  case CraftOperation::Lead: dest=LeadIntent{}; break;
  case CraftOperation::Compensation: dest=CompensationIntent{}; break;
  case CraftOperation::Microjoint: dest=MicrojointIntent{}; break;
  }
  std::visit([&](auto &v){reader("value",v);},dest); reader.finish();
}
void readSmartFeature(const json &value,SmartDrawFeature &dest,const std::string &path) {
  Reader reader(value,path);
  reader("id",dest.id);
  reader("name",dest.name);
  reader("hidden",dest.hidden);
  SmartFeatureKind kind{};
  reader("type",kind);
  switch(kind) {
  case SmartFeatureKind::BranchHole: dest.data=SmartBranchHole{}; break;
  case SmartFeatureKind::SharpVGroove: dest.data=SmartSharpVGroove{}; break;
  case SmartFeatureKind::PlaneCut: dest.data=SmartPlaneCut{}; break;
  case SmartFeatureKind::ArcEnd: dest.data=SmartArcEnd{}; break;
  }
  std::visit([&](auto &v){reader("value",v);},dest.data);
  reader.finish();
}
template<class T> void read(const json &value, T &dest, const std::string &path) {
  if constexpr (std::is_enum_v<T>) {
    if (!value.is_string()) fail(LtcpErrorCode::TypeMismatch, path, "Expected enum string");
    for (const auto &[code, name] : names<T>()) if (value == name) { dest = code; return; }
    fail(LtcpErrorCode::InvalidValue, path, "Unknown enum value");
  } else if constexpr (std::is_same_v<T,std::string>) {
    if (!value.is_string()) fail(LtcpErrorCode::TypeMismatch, path, "Expected string");
    dest = value.get<std::string>();
  } else if constexpr (std::is_same_v<T,bool>) {
    if (!value.is_boolean()) fail(LtcpErrorCode::TypeMismatch, path, "Expected boolean");
    dest = value.get<bool>();
  } else if constexpr (std::is_integral_v<T>) {
    readInteger(value,dest,path);
  } else if constexpr (std::is_floating_point_v<T>) {
    if (!value.is_number()) fail(LtcpErrorCode::TypeMismatch, path, "Expected number");
    dest = value.get<T>();
    if (!std::isfinite(dest)) fail(LtcpErrorCode::InvalidValue, path, "Number must be finite");
  } else if constexpr (Optional<T>::value) {
    if (value.is_null()) dest.reset();
    else { typename T::value_type item; read(value,item,path); dest=std::move(item); }
  } else if constexpr (Vector<T>::value || Array<T>::value) {
    if (!value.is_array()) fail(LtcpErrorCode::TypeMismatch, path, "Expected array");
    if constexpr (Vector<T>::value) { dest.clear(); dest.resize(value.size()); }
    else if (value.size() != dest.size()) fail(LtcpErrorCode::InvalidValue, path, "Incorrect fixed-array length");
    for (size_t i=0;i<value.size();++i) read(value[i], dest[i], path+"/"+std::to_string(i));
  } else if constexpr (Map<T>::value) {
    if (!value.is_object()) fail(LtcpErrorCode::TypeMismatch, path, "Expected map object");
    dest.clear();
    for (const auto &[key,item] : value.items()) {
      typename T::key_type decodedKey;
      if constexpr (std::is_enum_v<typename T::key_type>) read(json(key),decodedKey,path+"/"+jsonPointerToken(key));
      else decodedKey=key;
      read(item,dest[decodedKey],path+"/"+jsonPointerToken(key));
    }
  } else if constexpr (std::is_same_v<T,ChartCurve>) {
    readCurve(value,dest,path);
  } else if constexpr (std::is_same_v<T,CraftSettings>) {
    readSettings(value,dest,path);
  } else if constexpr (std::is_same_v<T,SmartDrawFeature>) {
    readSmartFeature(value,dest,path);
  } else { Reader reader(value,path); fields(dest,reader); reader.finish(); }
}
template<class V,class A> void metadata(V &v,A &a) {
  a("id",v.id); a("name",v.name); a("notes",v.notes); a("nextStableId",v.nextStableId); a("layerRevision",v.layerRevision);
  a("createdDate",v.createdDate); a("modifiedDate",v.modifiedDate);
  if(v.processLabels!=ProcessLabelsConfig{})a("processLabels",v.processLabels);
  if(v.systemConfig!=SystemConfig{})a("systemConfig",v.systemConfig);
  if(v.reportQuotation!=ReportQuotationConfig{})a("reportQuotation",v.reportQuotation);
  if(!v.reportUserTemplates.empty())a("reportUserTemplates",v.reportUserTemplates);
}
}

nlohmann::json writeAuthoring(const CamProject &project) {
  Writer meta; metadata(project,meta);
  return {{"project",meta.value},{"parts",write(project.parts)}, {"layers",write(project.layers)}, {"results",write(project.results)}};
}
CamProject readAuthoring(const nlohmann::json &root) {
  CamProject project;
  if (!root.contains("project")) fail(LtcpErrorCode::MissingField,"/project","Required project object is missing");
  Reader meta(root.at("project"),"/project");
  meta("id",project.id); meta("name",project.name); meta("notes",project.notes);
  // G0's explicitly valid minimal empty envelope omits these metadata values.
  // Canonical Save always writes them; absent fields have neutral defaults.
  if (meta.value.contains("nextStableId")) meta("nextStableId",project.nextStableId);
  if (meta.value.contains("layerRevision")) meta("layerRevision",project.layerRevision);
  if (meta.value.contains("createdDate")) meta("createdDate",project.createdDate);
  if (meta.value.contains("modifiedDate")) meta("modifiedDate",project.modifiedDate);
  meta("processLabels",project.processLabels);
  meta.optional("systemConfig",project.systemConfig);
  meta.optional("reportQuotation",project.reportQuotation);
  meta.optional("reportUserTemplates",project.reportUserTemplates);
  meta.finish();
  for (const auto name : {"parts","layers","results"})
    if (!root.contains(name)) fail(LtcpErrorCode::MissingField,std::string("/")+name,"Required collection is missing");
  read(root.at("parts"), project.parts, "/parts");
  if (!(root.at("layers").is_array() && root.at("layers").empty() &&
        root.at("parts").is_array() && root.at("parts").empty() &&
        root.at("results").is_array() && root.at("results").empty()))
    read(root.at("layers"), project.layers, "/layers");
  read(root.at("results"), project.results, "/results");
  return project;
}
nlohmann::json writeCamJobRecords(const CamJob &job) { return write(job); }
CamJob readCamJobRecords(const nlohmann::json &value) {
  CamJob job; read(value,job,"/job"); return job;
}
std::string writeSmartDrawEedf(const PartDrawSpec &spec) {
  json root = json::object();
  root["format"] = "tubekit-smart-draw-eedf";
  root["version"] = 1;
  root["profile"] = write(spec.camProfile());
  root["smartFeatures"] = write(spec.smartFeatures);
  return root.dump(2);
}
bool readSmartDrawEedf(const std::string &bytes, PartDrawSpec *outSpec, std::string *error) {
  if (error) error->clear();
  try {
    const auto root = json::parse(bytes);
    if (!root.is_object() || root.value("format", std::string()) != "tubekit-smart-draw-eedf" ||
        root.value("version", 0) != 1 || !root.contains("profile") || !root.contains("smartFeatures")) {
      if (error) *error = "Invalid or unsupported .eedf Smart Draw file";
      return false;
    }
    CamProfile cp;
    read(root.at("profile"), cp, "/profile");
    std::vector<SmartDrawFeature> features;
    read(root.at("smartFeatures"), features, "/smartFeatures");
    PartDrawSpec candidate;
    candidate.profile = tubeProfileFromCam(cp);
    candidate.beginMiterDeg = cp.beginMiterDeg;
    candidate.beginBevelDeg = cp.beginBevelDeg;
    candidate.endMiterDeg = cp.endMiterDeg;
    candidate.endBevelDeg = cp.endBevelDeg;
    candidate.authoredInSmartDraw = true;
    candidate.smartFeatures = std::move(features);
    if (!candidate.isValid()) {
      if (error) *error = "Smart Draw .eedf parameters failed validation";
      return false;
    }
    if (outSpec) *outSpec = std::move(candidate);
    return true;
  } catch (const std::exception &ex) {
    if (error) *error = ex.what();
    return false;
  }
}

std::string writeCuttingHeadConfigJson(
    const std::vector<CuttingHeadPreset> &presets,
    const std::string &activeName,
    const std::map<std::string, std::string> &builtinAssociated3DFiles) {
  json root = json::object();
  root["format"] = "tubekit-cutting-head-config";
  root["version"] = 1;
  root["activeHead"] = activeName;
  root["presets"] = write(presets);
  if (!builtinAssociated3DFiles.empty()) {
    root["builtinAssociated3DFiles"] = write(builtinAssociated3DFiles);
  }
  return root.dump(2);
}

bool readCuttingHeadConfigJson(
    const std::string &bytes,
    std::vector<CuttingHeadPreset> *outPresets,
    std::string *outActiveName,
    std::string *error,
    std::map<std::string, std::string> *outBuiltinAssociated3DFiles) {
  if (error) error->clear();
  try {
    const auto root = json::parse(bytes);
    if (!root.is_object() || root.value("format", std::string()) != "tubekit-cutting-head-config" ||
        root.value("version", 0) != 1 || !root.contains("presets")) {
      if (error) *error = "Invalid or unsupported cutting head config file.";
      return false;
    }
    std::vector<CuttingHeadPreset> decoded;
    read(root.at("presets"), decoded, "/presets");
    for (const auto &p : decoded) {
      std::string err;
      if (!validateCuttingHeadPreset(p, &err)) {
        if (error) *error = err;
        return false;
      }
    }
    std::map<std::string, std::string> decodedBuiltinAssoc;
    if (root.contains("builtinAssociated3DFiles")) {
      read(root.at("builtinAssociated3DFiles"), decodedBuiltinAssoc, "/builtinAssociated3DFiles");
    }
    if (outPresets) *outPresets = std::move(decoded);
    if (outActiveName) *outActiveName = root.value("activeHead", std::string("BC.BM03E.1002"));
    if (outBuiltinAssociated3DFiles) *outBuiltinAssociated3DFiles = std::move(decodedBuiltinAssoc);
    return true;
  } catch (const std::exception &ex) {
    if (error) *error = ex.what();
    return false;
  }
}

std::string writeReportTemplateJson(const ReportUserTemplate &tmpl) {
  json root = json::object();
  root["format"] = "tubekit-report-template";
  root["version"] = 1;
  root["template"] = write(tmpl);
  return root.dump(2);
}

bool readReportTemplateJson(const std::string &bytes,
                            ReportUserTemplate *outTmpl,
                            std::string *error) {
  if (error) error->clear();
  try {
    const auto root = json::parse(bytes);
    if (!root.is_object() || root.value("format", std::string()) != "tubekit-report-template" ||
        root.value("version", 0) != 1 || !root.contains("template")) {
      if (error) *error = "Invalid or unsupported report template file.";
      return false;
    }
    ReportUserTemplate decoded;
    read(root.at("template"), decoded, "/template");
    if (decoded.name.empty()) {
      if (error) *error = "Report template name cannot be empty.";
      return false;
    }
    if (outTmpl) *outTmpl = std::move(decoded);
    return true;
  } catch (const std::exception &ex) {
    if (error) *error = ex.what();
    return false;
  }
}

std::string writeWorkspacePreferencesJson(const SystemConfig &sys,
                                          const ReportQuotationConfig &quote,
                                          const std::vector<ReportUserTemplate> &templates) {
  json root = json::object();
  root["format"] = "tubekit-workspace-preferences";
  root["version"] = 1;
  root["systemConfig"] = write(sys);
  root["reportQuotation"] = write(quote);
  root["reportUserTemplates"] = write(templates);
  return root.dump(2);
}

bool readWorkspacePreferencesJson(const std::string &bytes,
                                  SystemConfig *sys,
                                  ReportQuotationConfig *quote,
                                  std::vector<ReportUserTemplate> *templates,
                                  std::string *error) {
  if (error) error->clear();
  try {
    const auto root = json::parse(bytes);
    if (!root.is_object() || root.value("format", std::string()) != "tubekit-workspace-preferences" ||
        root.value("version", 0) != 1) {
      if (error) *error = "Invalid workspace preferences payload.";
      return false;
    }
    if (sys && root.contains("systemConfig")) read(root.at("systemConfig"), *sys, "/systemConfig");
    if (quote && root.contains("reportQuotation")) read(root.at("reportQuotation"), *quote, "/reportQuotation");
    if (templates && root.contains("reportUserTemplates"))
      read(root.at("reportUserTemplates"), *templates, "/reportUserTemplates");
    return true;
  } catch (const std::exception &ex) {
    if (error) *error = ex.what();
    return false;
  }
}
} // namespace ltc::io
