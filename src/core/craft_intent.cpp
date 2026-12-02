#include "craft_intent.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <type_traits>
namespace ltc {
namespace {
bool near(double a,double b) { return std::abs(a-b)<=1e-10*std::max({1.,std::abs(a),std::abs(b)}); }
void positive(double v,const char *field,bool zero=false) {
  if(!std::isfinite(v)||v<0||(!zero&&v<=0))throw LayerError(std::string(field)+(zero?" must be finite and non-negative":" must be finite and greater than zero"));
}
void angle(double v) { if(!std::isfinite(v)||v<0||v>360)throw LayerError("Angle must be finite, 0-360 degrees"); }
CraftRequest normalized(CraftRequest request) {
  std::visit([&](auto &s) {
    using T=std::decay_t<decltype(s)>;
    if constexpr(std::is_same_v<T,StartIntent>) {
      positive(s.accuracy,"Accuracy");
      if(s.method!=StartMethod::Angle&&s.method!=StartMethod::Priority)throw LayerError("Invalid start method");
      if(s.method==StartMethod::Angle)angle(s.angle);else s.angle=0;
      std::set<StartPriority> priorities;
      for(auto value:s.priority) {
        if(value<StartPriority::Near||value>StartPriority::MaxZ||!priorities.insert(value).second)
          throw LayerError("Invalid starting-point priority order");
      }
      if((request.hole||s.method==StartMethod::Priority)&&std::none_of(s.enabled.begin(),s.enabled.end(),[](bool b){return b;}))
        throw LayerError("Enable at least one starting-point priority");
      if(s.manualPositionRatio && (!std::isfinite(*s.manualPositionRatio)||*s.manualPositionRatio<0||*s.manualPositionRatio>=1))
        throw LayerError("Manual starting-point ratio must be finite and in [0,1)");
      if(s.closureMode<ClosureMode::Seal||s.closureMode>ClosureMode::Gap)
        throw LayerError("Invalid closure mode");
      if(s.closureMode==ClosureMode::Seal) {
        if(!std::isfinite(s.closureLengthMm)||s.closureLengthMm<0)
          throw LayerError("Seal closure length must be finite and non-negative");
      } else if(!std::isfinite(s.closureLengthMm)||s.closureLengthMm<=0) {
        throw LayerError("Overcut/Gap closure length must be finite and greater than zero");
      }
    } else if constexpr(std::is_same_v<T,LeadIntent>) {
      for(auto *end:{&s.in,&s.out}) {
        if(end->type<LeadType::None||end->type>LeadType::Arc)throw LayerError("Invalid lead type");
        if(end->type==LeadType::None) { end->angle=90;end->length=3;end->radius=3;continue; }
        angle(end->angle);positive(end->length,"Lead length",true);
        if(end->type==LeadType::Arc)positive(end->radius,"Arc radius");else end->radius=3;
      }
      if(s.sectionPosition)angle(s.sectionAngle);else s.sectionAngle=0;
      if(s.holePosition) {if(s.holeSide<0||s.holeSide>3)throw LayerError("Invalid hole position");} else s.holeSide=0;
      positive(s.outsidePlateInMm,"Outside plate in length",true);
      positive(s.outsidePlateOutMm,"Outside plate out length",true);
    } else if constexpr(std::is_same_v<T,CompensationIntent>) {
      positive(s.distance,"Compensation",true);
      if(s.side<CompensationSide::Automatic||s.side>CompensationSide::Outward)throw LayerError("Invalid compensation direction");
      if(s.corner<CompensationCorner::Sharp90||s.corner>CompensationCorner::Round)throw LayerError("Invalid compensation corner");
      if(s.extendedMode<ExtendedCompensationMode::MaxCutting||s.extendedMode>ExtendedCompensationMode::MinCutting)
        throw LayerError("Invalid extended compensation mode");
    } else {
      positive(s.width,"Uncut width");
      if(s.method==JointMethod::Count) {
        positive(s.count,"Joint count");if(s.count!=std::floor(s.count))throw LayerError("Joint count must be a positive integer");s.interval=10;
      } else if(s.method==JointMethod::Interval) {positive(s.interval,"Joint interval");s.count=5;}
      else throw LayerError("Invalid microjoint method");
      if((s.range) < PathRange::Any || (s.range) > PathRange::Between)throw LayerError("Invalid path-length filter");
      if(s.range==PathRange::Any) {s.minimum=0;s.maximum=999;}
      else {positive(s.minimum,"Minimum path length",true);positive(s.maximum,"Maximum path length",true);
        if(s.maximum<s.minimum)throw LayerError("Path-length limits must be ordered");}
      for(const auto &joint:s.manualJoints) {
        if(!std::isfinite(joint.positionRatio)||joint.positionRatio<0||joint.positionRatio>=1)
          throw LayerError("Manual microjoint position ratio must be finite and in [0,1)");
        positive(joint.widthMm,"Manual microjoint width");
      }
    }
  },request.settings);
  if(!std::holds_alternative<MicrojointIntent>(request.settings))request.pseudo=false;
  return request;
}
bool equivalent(const StartIntent &a,const StartIntent &b) {
  const bool ratio = (!a.manualPositionRatio && !b.manualPositionRatio) ||
      (a.manualPositionRatio && b.manualPositionRatio && near(*a.manualPositionRatio,*b.manualPositionRatio));
  return near(a.accuracy,b.accuracy)&&near(a.angle,b.angle)&&a.method==b.method&&a.priority==b.priority&&a.enabled==b.enabled&&a.avoidCorner==b.avoidCorner&&a.avoidVertex==b.avoidVertex&&ratio&&a.closureMode==b.closureMode&&near(a.closureLengthMm,b.closureLengthMm);
}
bool equivalent(const LeadEndIntent &a,const LeadEndIntent &b) {return a.type==b.type&&near(a.angle,b.angle)&&near(a.length,b.length)&&near(a.radius,b.radius);}
bool equivalent(const LeadIntent &a,const LeadIntent &b) {return equivalent(a.in,b.in)&&equivalent(a.out,b.out)&&a.sectionPosition==b.sectionPosition&&a.holePosition==b.holePosition&&near(a.sectionAngle,b.sectionAngle)&&a.holeSide==b.holeSide&&a.outerInnerFlip==b.outerInnerFlip&&near(a.outsidePlateInMm,b.outsidePlateInMm)&&near(a.outsidePlateOutMm,b.outsidePlateOutMm);}
bool equivalent(const CompensationIntent &a,const CompensationIntent &b) {return near(a.distance,b.distance)&&a.side==b.side&&a.corner==b.corner&&a.allowExtended==b.allowExtended&&a.extendedMode==b.extendedMode;}
bool equivalent(const MicrojointIntent &a,const MicrojointIntent &b) {
  if(a.method!=b.method||!near(a.count,b.count)||!near(a.interval,b.interval)||!near(a.width,b.width)||
     a.moveStart!=b.moveStart||a.range!=b.range||!near(a.minimum,b.minimum)||!near(a.maximum,b.maximum)||
     a.batchEnabled!=b.batchEnabled||a.manualJoints.size()!=b.manualJoints.size()) return false;
  return std::equal(a.manualJoints.begin(),a.manualJoints.end(),b.manualJoints.begin(),[](const auto &x,const auto &y){
    return near(x.positionRatio,y.positionRatio)&&near(x.widthMm,y.widthMm)&&x.moveStart==y.moveStart;
  });
}
template<class T> bool assign(std::optional<T> &dest,const T &value) {
  if(dest&&equivalent(*dest,value))return false;
  dest=value;return true;
}
CraftOperation operation(const CraftSettings &s) {return static_cast<CraftOperation>(s.index());}
struct Candidate {CraftState state;LayerImpact impact;};
Candidate prepare(const LayerProject &p,const LayerWorkspace &w,const CraftState &state,const CraftDraft &d,const std::vector<CraftContour> &contours) {
  if(w.busy)throw LayerError("Workspace is busy - wait until stopped");
  if(layerToken(p,w)!=d.token)throw LayerError("Context changed - reopen this dialog");
  const auto part=std::find_if(p.parts.begin(),p.parts.end(),[&](const auto &item){return item.id==w.partId;});
  if(w.resultContext||part==p.parts.end()||part->contours.empty())throw LayerError("Choose a source part with contours");
  validateCraftState(state,*part);
  const auto req=normalized(d.request);
  if(!req.all&&w.selected.empty())throw LayerError("Select at least one contour, or use All current-part graphics");
  std::map<std::string,const CraftContour *> source;
  for(const auto &c:contours) {
    const auto binding=std::find_if(part->contours.begin(),part->contours.end(),[&](const auto &b){return b.localId==c.localId&&b.kind==c.kind;});
    if(binding==part->contours.end()||!source.emplace(c.localId,&c).second)throw LayerError("Source contour identity changed");
  }
  if(source.size()!=part->contours.size())throw LayerError("Source contour data unavailable");
  for(const auto &ref:w.selected)
    if(ref.partId!=part->id||ref.epoch!=part->epoch||!source.contains(ref.localId))throw LayerError("Selected contour identity changed");
  Candidate next{state,{}};
  for(const auto &[id,c]:source) {
    if(!req.all&&!d.token.selected.contains({part->id,part->epoch,id}))continue;
    if(!((c->kind==ContourKind::Cutoff&&req.cutoff)||(c->kind==ContourKind::Hole&&req.hole)))continue;
    if(const auto *micro=std::get_if<MicrojointIntent>(&req.settings);micro&&micro->range!=PathRange::Any) {
      if(!c->pathLengthMm||!std::isfinite(*c->pathLengthMm)||*c->pathLengthMm<=0)
        throw LayerError("Contour path length unavailable - range filter cannot be applied");
      const auto length=*c->pathLengthMm;
      if(micro->range==PathRange::Below&&length>=micro->minimum)continue;
      if(micro->range==PathRange::Above&&length<=micro->maximum)continue;
      if(micro->range==PathRange::Between&&(length<micro->minimum||length>micro->maximum))continue;
    }
    ++next.impact.matched;
    auto &dest=next.state.contours[id];
    const bool changed=std::visit([&](const auto &value) {
      using T=std::decay_t<decltype(value)>;
      if constexpr(std::is_same_v<T,StartIntent>)return assign(dest.start,value);
      else if constexpr(std::is_same_v<T,LeadIntent>)return assign(dest.lead,value);
      else if constexpr(std::is_same_v<T,CompensationIntent>) {
        auto resolved=value;if(resolved.side==CompensationSide::Automatic)resolved.side=c->kind==ContourKind::Hole?CompensationSide::Inward:CompensationSide::Outward;
        return assign(dest.compensation,resolved);
      } else {auto stored=value;stored.range=PathRange::Any;stored.minimum=0;stored.maximum=999;return assign(dest.microjoint,stored);}
    },req.settings);
    if(changed)++next.impact.changed;
  }
  if(!next.impact.matched)throw LayerError("No contours match scope / type / path-length filters. No changes applied");
  if(next.impact.changed) {
    if(p.contentRevision==std::numeric_limits<std::uint64_t>::max()||part->craftRevision==std::numeric_limits<std::uint64_t>::max())throw LayerError("Craft revision exhausted");
    next.state.lastApplied[operation(req.settings)]=req;
    next.impact.parts=1;next.impact.affectedParts.insert(part->id);
    for(const auto &r:p.results)if(std::find(r.partIds.begin(),r.partIds.end(),part->id)!=r.partIds.end()) {
      ++next.impact.results;if(r.locked)++next.impact.locked;
    }
  }
  return next;
}
}
CraftDraft editCraft(const LayerProject &p,const LayerWorkspace &w,const CraftState &state,CraftOperation op) {
  CraftDraft d; d.token=layerToken(p,w);
  switch(op) {
  case CraftOperation::Start:d.request.settings=StartIntent{};break;
  case CraftOperation::Lead:d.request.settings=LeadIntent{};d.request.all=true;break;
  case CraftOperation::Compensation:d.request.settings=CompensationIntent{};d.request.all=true;break;
  case CraftOperation::Microjoint:d.request.settings=MicrojointIntent{};break;
  default:throw LayerError("Invalid Craft operation");
  }
  if(const auto it=state.lastApplied.find(op);it!=state.lastApplied.end())d.request=it->second;
  return d;
}
LayerImpact previewCraft(const LayerProject &p,const LayerWorkspace &w,const CraftState &state,const CraftDraft &d,const std::vector<CraftContour> &contours) {
  return prepare(p,w,state,d,contours).impact;
}
LayerImpact applyCraft(LayerProject &p,const LayerWorkspace &w,CraftState &state,const CraftDraft &d,const std::vector<CraftContour> &contours) {
  auto next=prepare(p,w,state,d,contours);if(!next.impact.changed)return next.impact;
  auto project=p;
  ++project.contentRevision;
  for(auto &part:project.parts)if(next.impact.affectedParts.contains(part.id))++part.craftRevision;
  for(auto &r:project.results)if(std::any_of(r.partIds.begin(),r.partIds.end(),[&](const auto &id){return next.impact.affectedParts.contains(id);}))r.stale.insert("CraftChanged");
  state=std::move(next.state);p=std::move(project);return next.impact;
}
void validateCraftState(const CraftState &state,const LayerPart &part) {
  if(state.epoch!=part.epoch)throw LayerError("Craft source epoch changed");
  for(const auto &[id,c]:state.contours) {
    const auto ref=std::find_if(part.contours.begin(),part.contours.end(),[&](const auto &b){return b.localId==id;});
    if(ref==part.contours.end()||ref->kind==ContourKind::Mark)throw LayerError("Craft contour identity is invalid");
    auto validate=[&](const auto &value){if(value){CraftRequest req;req.hole=ref->kind==ContourKind::Hole;req.settings=*value;normalized(req);}};
    validate(c.start);validate(c.lead);validate(c.compensation);validate(c.microjoint);
    if(c.reverse && c.reverse->explicitWinding &&
       (*c.reverse->explicitWinding < WindingTarget::Toggle || *c.reverse->explicitWinding > WindingTarget::CounterClockwise))
      throw LayerError("Invalid winding target");
    if(c.move && (!std::isfinite(c.move->dxMm)||!std::isfinite(c.move->dyMm)))
      throw LayerError("Move values must be finite");
    if(c.intersectHole && (c.intersectHole->mode < IntersectHoleMode::Common || c.intersectHole->mode > IntersectHoleMode::Horizontal))
      throw LayerError("Invalid intersect hole mode");
    if(c.innerContour && !c.innerContour->enabled)
      throw LayerError("Disabled inner contour intent should be omitted");
    if(c.weldseam) {
      if(c.weldseam->mode < WeldseamMode::SectionAntiInterference || c.weldseam->mode > WeldseamMode::SeamAvoidance ||
         !std::isfinite(c.weldseam->seamAngleDeg) || !std::isfinite(c.weldseam->seamWidthMm) || c.weldseam->seamWidthMm < 0.0 ||
         !std::isfinite(c.weldseam->offsetDepthMm) || c.weldseam->offsetDepthMm < 0.0)
        throw LayerError("Invalid weldseam compensation parameters");
    }
    if(c.splicing) {
      if(c.splicing->kind < SplicingKind::Male || c.splicing->kind > SplicingKind::HalfWeldHalfFemale ||
         !std::isfinite(c.splicing->offsetCutMm) || c.splicing->offsetCutMm < 0.0)
        throw LayerError("Invalid male and female splicing parameters");
    }
    if(c.cutoff) {
      if(c.cutoff->mode < CutoffChopMode::Grid || c.cutoff->mode > CutoffChopMode::Manual ||
         !std::isfinite(c.cutoff->startOffsetMm) || c.cutoff->startOffsetMm < 0.0 ||
         c.cutoff->gridCountX < 0 || c.cutoff->gridCountY < 0 ||
         (c.cutoff->mode == CutoffChopMode::Grid && c.cutoff->gridCountX == 0 && c.cutoff->gridCountY == 0) ||
         !std::isfinite(c.cutoff->cornerDistanceMm))
        throw LayerError("Invalid cutoff chop parameters");
      for(const auto &ln : c.cutoff->manualLines) {
        if(!std::isfinite(ln.start.x)||!std::isfinite(ln.start.y)||!std::isfinite(ln.end.x)||!std::isfinite(ln.end.y))
          throw LayerError("Manual cutoff chord must be finite");
      }
    }
    if(c.flycut) {
      if((c.flycut->kind != FlycutKind::Arc && c.flycut->kind != FlycutKind::SquareHole) ||
         c.flycut->groupId.empty() || c.flycut->sequenceIndex < 0 || c.flycut->groupSize < 2 ||
         c.flycut->sequenceIndex >= c.flycut->groupSize ||
         !std::isfinite(c.flycut->segmentLengthMm) || c.flycut->segmentLengthMm < 0.0 ||
         !std::isfinite(c.flycut->fittingAccuracyMm) || c.flycut->fittingAccuracyMm <= 0.0 ||
         !std::isfinite(c.flycut->maxIntervalMm) || !std::isfinite(c.flycut->allowableDeviationMm) ||
         c.flycut->allowableDeviationMm <= 0.0 || !std::isfinite(c.flycut->entryAngleDeg))
        throw LayerError("Invalid flycut contour parameters");
    }
    if(c.bridge) {
      if(c.bridge->links.empty())
        throw LayerError("Empty bridge intent should be omitted");
      for(const auto &lnk : c.bridge->links) {
        const auto partner=std::find_if(part.contours.begin(),part.contours.end(),[&](const auto &b){return b.localId==lnk.partnerLocalId;});
        if(lnk.bridgeId.empty() || partner==part.contours.end() || partner->kind==ContourKind::Mark ||
           !std::isfinite(lnk.pickStart.x) || !std::isfinite(lnk.pickStart.y) ||
           !std::isfinite(lnk.pickEnd.x) || !std::isfinite(lnk.pickEnd.y) ||
           !std::isfinite(lnk.maxDistanceMm) || lnk.maxDistanceMm <= 0.0 ||
           !std::isfinite(lnk.widthMm) || lnk.widthMm < 0.0)
          throw LayerError("Invalid bridge link parameters");
      }
    }
  }
  for(const auto &[op,request]:state.lastApplied) {
    if(op!=operation(request.settings))throw LayerError("Invalid retained Craft operation");
    normalized(request);
  }
}

bool applyCraftClear(ContourCraftIntent &intent, CraftClearKind kind) {
  if (kind == CraftClearKind::All) {
    if (intent == ContourCraftIntent{}) return false;
    intent = {};
    return true;
  }
  const auto eraseNeutralLead = [&]() {
    if (!intent.lead) return;
    const auto &lead = *intent.lead;
    if (lead.in.type == LeadType::None && lead.out.type == LeadType::None &&
        near(lead.outsidePlateInMm, 0.0) && near(lead.outsidePlateOutMm, 0.0))
      intent.lead.reset();
  };
  switch (kind) {
  case CraftClearKind::StartClosure:
    if (!intent.start) return false;
    intent.start.reset(); return true;
  case CraftClearKind::LeadIn:
    if (!intent.lead) return false;
    if (intent.lead->in.type == LeadType::None && near(intent.lead->outsidePlateInMm, 0.0)) return false;
    intent.lead->in = {}; intent.lead->in.type = LeadType::None;
    intent.lead->outsidePlateInMm = 0;
    eraseNeutralLead();
    return true;
  case CraftClearKind::LeadOut:
    if (!intent.lead) return false;
    if (intent.lead->out.type == LeadType::None && near(intent.lead->outsidePlateOutMm, 0.0)) return false;
    intent.lead->out = {}; intent.lead->out.type = LeadType::None;
    intent.lead->outsidePlateOutMm = 0;
    eraseNeutralLead();
    return true;
  case CraftClearKind::Compensation:
    if (!intent.compensation) return false;
    intent.compensation.reset(); return true;
  case CraftClearKind::Microjoint:
    if (!intent.microjoint) return false;
    intent.microjoint.reset(); return true;
  case CraftClearKind::Reverse:
    if (!intent.reverse) return false;
    intent.reverse.reset(); return true;
  case CraftClearKind::Move:
    if (!intent.move) return false;
    intent.move.reset(); return true;
  case CraftClearKind::IntersectHole:
    if (!intent.intersectHole) return false;
    intent.intersectHole.reset(); return true;
  case CraftClearKind::InnerContour:
    if (!intent.innerContour) return false;
    intent.innerContour.reset(); return true;
  case CraftClearKind::WeldseamCompensation:
    if (!intent.weldseam && !intent.splicing) return false;
    intent.weldseam.reset(); intent.splicing.reset(); return true;
  case CraftClearKind::Cutoff:
    if (!intent.cutoff) return false;
    intent.cutoff.reset(); return true;
  case CraftClearKind::ArcFlycut:
    if (!intent.flycut || intent.flycut->kind != FlycutKind::Arc) return false;
    intent.flycut.reset(); return true;
  case CraftClearKind::SquareHoleFlycut:
    if (!intent.flycut || intent.flycut->kind != FlycutKind::SquareHole) return false;
    intent.flycut.reset(); return true;
  case CraftClearKind::Bridge:
    if (!intent.bridge) return false;
    intent.bridge.reset(); return true;
  case CraftClearKind::All: break;
  }
  return false;
}

bool applyCraftMove(ContourCraftIntent &intent, const MoveIntent &delta) {
  if (!std::isfinite(delta.dxMm) || !std::isfinite(delta.dyMm))
    throw LayerError("Move values must be finite");
  MoveIntent next = intent.move.value_or(MoveIntent{});
  next.dxMm += delta.dxMm;
  next.dyMm += delta.dyMm;
  if (!std::isfinite(next.dxMm) || !std::isfinite(next.dyMm))
    throw LayerError("Move accumulation is not finite");
  if (std::abs(next.dxMm) <= 1e-12 && std::abs(next.dyMm) <= 1e-12) {
    if (!intent.move) return false;
    intent.move.reset(); return true;
  }
  if (intent.move && *intent.move == next) return false;
  intent.move = next;
  return true;
}

bool applyCraftReverse(ContourCraftIntent &intent, const ReverseIntent &value) {
  if (value.explicitWinding &&
      (*value.explicitWinding < WindingTarget::Toggle || *value.explicitWinding > WindingTarget::CounterClockwise))
    throw LayerError("Invalid winding target");
  const bool toggle = !value.explicitWinding || *value.explicitWinding == WindingTarget::Toggle;
  if (toggle) {
    const bool next = !(intent.reverse && intent.reverse->reversed);
    if (!next) { if (!intent.reverse) return false; intent.reverse.reset(); return true; }
    if (intent.reverse && intent.reverse->reversed && !intent.reverse->explicitWinding) return false;
    intent.reverse = ReverseIntent{true, std::nullopt};
    return true;
  }
  if (intent.reverse && intent.reverse->explicitWinding == value.explicitWinding && intent.reverse->reversed == value.reversed) return false;
  intent.reverse = value;
  return true;
}

bool applyCraftClosure(ContourCraftIntent &intent, ClosureMode mode, double lengthMm) {
  if (mode == ClosureMode::Seal) {
    if (!std::isfinite(lengthMm) || lengthMm < 0) throw LayerError("Seal closure length must be non-negative");
  } else if (!std::isfinite(lengthMm) || lengthMm <= 0) {
    throw LayerError("Gap/Overcut closure length must be greater than zero");
  }
  if (!intent.start) intent.start = StartIntent{};
  if (intent.start->closureMode == mode && near(intent.start->closureLengthMm, lengthMm)) return false;
  intent.start->closureMode = mode;
  intent.start->closureLengthMm = lengthMm;
  return true;
}

bool applyManualStart(ContourCraftIntent &intent, double positionRatio,
                      ClosureMode mode, double lengthMm) {
  if (!std::isfinite(positionRatio) || positionRatio < 0 || positionRatio >= 1)
    throw LayerError("Manual starting-point ratio must be finite and in [0,1)");
  if (mode == ClosureMode::Seal) {
    if (!std::isfinite(lengthMm) || lengthMm < 0) throw LayerError("Seal closure length must be non-negative");
  } else if (!std::isfinite(lengthMm) || lengthMm <= 0) {
    throw LayerError("Gap/Overcut closure length must be greater than zero");
  }
  if (!intent.start) intent.start = StartIntent{};
  if (intent.start->manualPositionRatio &&
      near(*intent.start->manualPositionRatio, positionRatio) &&
      intent.start->closureMode == mode && near(intent.start->closureLengthMm, lengthMm)) return false;
  intent.start->manualPositionRatio = positionRatio;
  intent.start->closureMode = mode;
  intent.start->closureLengthMm = lengthMm;
  return true;
}

bool applyManualMicrojoint(ContourCraftIntent &intent, const ManualMicrojoint &joint) {
  if (!std::isfinite(joint.positionRatio) || joint.positionRatio < 0 || joint.positionRatio >= 1)
    throw LayerError("Manual microjoint position ratio must be finite and in [0,1)");
  if (!std::isfinite(joint.widthMm) || joint.widthMm <= 0)
    throw LayerError("Manual microjoint width must be finite and greater than zero");
  if (!intent.microjoint) {intent.microjoint = MicrojointIntent{};intent.microjoint->batchEnabled = false;}
  if (std::find(intent.microjoint->manualJoints.begin(), intent.microjoint->manualJoints.end(), joint) !=
      intent.microjoint->manualJoints.end()) return false;
  intent.microjoint->manualJoints.push_back(joint);
  return true;
}

bool applyOuterInnerFlip(ContourCraftIntent &intent, bool enabled) {
  if (!intent.lead) {
    if (!enabled) return false;
    intent.lead = LeadIntent{};
  }
  if (intent.lead->outerInnerFlip == enabled) return false;
  intent.lead->outerInnerFlip = enabled;
  return true;
}
}
