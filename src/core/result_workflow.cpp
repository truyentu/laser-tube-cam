#include "result_workflow.h"
#include "nest_solver_highs.h"
#include <algorithm>
#include <limits>
#include <cmath>
#include "tolerances.h"
#include <unordered_set>
#include <map>
#include <numbers>
#include <tuple>
#include "cam_surface.h"

namespace ltc {
std::string partStockSection(const LayerPart &part) {
  return part.sectionKey.empty()?"source/"+part.id:"profile/"+part.sectionKey;
}
bool sameStockSection(const LayerProject &project,const std::string &a,const std::string &b) {
  const auto find=[&](const std::string &id){return std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==id;});};
  const auto first=find(a),second=find(b);
  return first!=project.parts.end() && second!=project.parts.end() && partStockSection(*first)==partStockSection(*second);
}
namespace {
bool validPlacementIdentity(const LayerProject &,const LayerResult &,std::string *);
bool rebuildManualPlacementAccounting(LayerResult &,std::string *,const std::map<std::string,CamProfile> & = {},const std::map<std::string,CamPart> & = {});
std::string unusedResultId(const LayerProject &project, const std::string &prefix) {
  std::size_t serial=1;
  while (std::any_of(project.results.begin(),project.results.end(),[&](const auto &r){return r.id==prefix+std::to_string(serial);})) ++serial;
  return prefix+std::to_string(serial);
}
CamPart sourceForPlacement(const LayerProject &project,const std::string &id,const std::map<std::string,CamProfile> &profiles,const std::map<std::string,CamPart> &sources) {
  if(sources.contains(id))return sources.at(id);
  CamPart out;out.id=id;
  if(profiles.contains(id))out.profile=profiles.at(id);
  const auto part=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==id;});
  if(part!=project.parts.end())for(const auto &c:part->contours)out.contours.push_back({{id,part->epoch,c.localId},c.kind,c.layerId,true,c.closed,c.planar,c.cutoffEnd,c.openCut,c.groupTag});
  return out;
}
std::vector<std::pair<double,bool>> nestOrientations(const NestRequest &request,const CamProfile &profile,const CamProfile *previous,const ResultPlacement *placement,
                                                     const CamPart *prevPart = nullptr,const CamPart *currPart = nullptr,std::optional<bool> fixedFlipZ = std::nullopt) {
  std::vector<double> angles{0};
  if(!request.disableYRotation) {
    if(profile.kind==CamProfileKind::Circle||profile.kind==CamProfileKind::Square)angles={0,90,180,270};
    else if(canFlipPlacementZ(profile.kind))angles={0,180};
  }
  const auto pushUniqueAngle = [](std::vector<double> &vec, double rawDeg) {
    double a = std::fmod(rawDeg, 360.0);
    if (a < 0.0) a += 360.0;
    if (std::abs(a - 360.0) <= 1e-6) a = 0.0;
    if (std::none_of(vec.begin(), vec.end(), [&](double ex) { return std::abs(std::remainder(ex - a, 360.0)) <= 1e-3; })) {
      vec.push_back(a);
    }
  };
  std::vector<std::pair<double,bool>> out;
  for(bool flip:{false,true}) {
    if(fixedFlipZ.has_value()&&flip!=*fixedFlipZ)continue;
    if(flip&&(request.disableZRotation||!canFlipPlacementZ(profile.kind)))continue;
    auto candidates=angles;
    if(previous&&placement&&profile.kind==CamProfileKind::Circle&&request.freeCircleRotation&&!request.disableYRotation) {
      const auto right=camPlacementEndPlanes(*previous,placement->rotationDeg,placement->flipZ).second;
      const auto left=camPlacementEndPlanes(profile,0,flip).first;
      if(std::hypot(right.ky,right.kz)>tol::parallel&&std::hypot(left.ky,left.kz)>tol::parallel) {
        const double angle=(std::atan2(right.kz,right.ky)-std::atan2(left.kz,left.ky))*180/std::numbers::pi;
        pushUniqueAngle(candidates,angle);
      }
      if((prevPart&&camPartHas3DEndOrSplicing(*prevPart))||(currPart&&camPartHas3DEndOrSplicing(*currPart))) {
        std::vector<double> prevPhases{placement->rotationDeg};
        std::vector<double> currPhases{0.0};
        const auto collectPhases = [](const CamPart *pt, double extraRot, bool fl, std::vector<double> &phases) {
          if (!pt) return;
          double corrRot = 0.0;
          bool corrMir = false;
          for (const auto &st : pt->source.partCorrections) {
            if (st.kind == PartCorrectionOpKind::MirrorYoz) corrMir = !corrMir;
            else if (st.kind == PartCorrectionOpKind::RotateSection) corrRot += st.rotateAngleDeg;
          }
          for (const auto &sf : pt->source.smartFeatures) {
            if (sf.hidden) continue;
            if (const auto *ae = std::get_if<SmartArcEnd>(&sf.data)) {
              double ph = ae->rotateXDeg;
              if (corrMir) ph = -ph;
              ph += corrRot;
              if (fl) ph = 180.0 - ph;
              phases.push_back(ph + extraRot);
            } else if (const auto *pc = std::get_if<SmartPlaneCut>(&sf.data)) {
              const Vec3 n = smartPlaneCutNormal(*pc);
              if (std::hypot(n.y, n.z) > 1e-6) {
                double ph = std::atan2(n.z, n.y) * 180.0 / std::numbers::pi;
                if (corrMir) ph = -ph;
                ph += corrRot;
                if (fl) ph = 180.0 - ph;
                phases.push_back(ph + extraRot);
              }
            }
          }
        };
        collectPhases(prevPart, placement->rotationDeg, placement->flipZ, prevPhases);
        collectPhases(currPart, 0.0, flip, currPhases);
        for (double pA : prevPhases) {
          for (double pB : currPhases) {
            for (double off : {0.0, 90.0, 180.0, 270.0}) {
              pushUniqueAngle(candidates, (pA - pB) + off);
            }
          }
        }
        for (int deg = 0; deg < 360; deg += 15) {
          pushUniqueAngle(candidates, static_cast<double>(deg));
        }
      }
    }
    for(double angle:candidates)out.emplace_back(angle,flip);
  }
  return out;
}
bool buildAdvancedNest(LayerProject &project,const NestRequest &request,std::string *error) {
  const auto fail=[&](const std::string &message){if(error)*error=message;return false;};
  if(request.scope!=NestScope::All&&request.scope!=NestScope::Checked)return fail("Invalid Nest scope");
  if(!std::isfinite(request.stockLengthMm)||request.stockLengthMm<0||!std::isfinite(request.gapMm)||request.gapMm<0||
      !std::isfinite(request.reservedTailMm)||request.reservedTailMm<0)return fail("Stock dimensions must be finite and non-negative");
  if(request.tailPolicy.enabled) {
    if(!std::isfinite(request.tailPolicy.minLengthMm)||request.tailPolicy.minLengthMm<0||
       !std::isfinite(request.tailPolicy.maxLengthMm)||request.tailPolicy.maxLengthMm<0||
       !std::isfinite(request.tailPolicy.tailIntervalMm)||request.tailPolicy.tailIntervalMm<0)
      return fail("Tail placement bounds and interval must be finite and non-negative");
    if(request.tailPolicy.minLengthMm>0&&request.tailPolicy.maxLengthMm>0&&
       request.tailPolicy.minLengthMm>=request.tailPolicy.maxLengthMm-tol::coincident)
      return fail("Tail placement minimum length must be smaller than maximum length");
  }
  if(project.contentRevision==std::numeric_limits<std::uint64_t>::max())return fail("Project revision capacity reached");
  LayerProject candidate=project;std::erase_if(candidate.results,[](const auto &r){return !r.locked;});
  for(const auto &r:candidate.results)if(!r.stale.empty()||!r.stock||!validResultStock(*r.stock)||!validPlacementIdentity(project,r,error))return fail("Retained locked result is stale or invalid");
  struct Work {std::string key,rawKey;std::vector<NestPartInput> parts;std::vector<int> remaining;std::vector<NestStockRow> rows;};
  std::vector<Work> sections;std::set<std::string> ids;
  for(const auto &part:request.parts) {
    if(part.id.empty()||!ids.insert(part.id).second)return fail("Invalid or duplicate source part");
    if(request.scope==NestScope::Checked&&!part.checked)continue;
    if(!std::isfinite(part.lengthMm)||part.lengthMm<=0||part.demand<0||part.demand>9999||!std::isfinite(part.stockLengthMm)||part.stockLengthMm<0||part.stockAvailable<0||part.stockAvailable>9999)return fail("Part demand, length or availability is invalid");
    const auto source=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==part.id;});
    if(source==project.parts.end()||(part.demand>0&&source->contours.empty()))return fail("Part is not available or has no contours");
    if(request.profilesByPart.contains(part.id)) {
      const auto &profile=request.profilesByPart.at(part.id);
      if(camProfilePerimeter(profile).isErr()||std::abs(axialEnvelopeMaxMm(profile)-part.lengthMm)>tol::coincident)return fail("Part length does not match source axial envelope");
    }
    const auto key=partStockSection(*source);auto section=std::find_if(sections.begin(),sections.end(),[&](const auto &s){return s.key==key;});
    if(section==sections.end()) {
      sections.push_back({key,source->sectionKey,{},{},{}});section=std::prev(sections.end());
      for(const auto &row:request.stockRows)if(row.sectionKey==key||row.sectionKey==source->sectionKey)section->rows.push_back(row);
      if(request.stockRows.empty())section->rows.push_back({key,part.stockLengthMm>0?part.stockLengthMm:request.stockLengthMm,part.stockAvailable});
      if(section->rows.empty())return fail("No stock rows for selected section");
      for(const auto &row:section->rows)if(!std::isfinite(row.lengthMm)||row.lengthMm<=request.reservedTailMm||row.available<0||row.available>9999)return fail("Stock row dimensions or availability are invalid");
    } else if(request.stockRows.empty()&&(std::abs(section->rows[0].lengthMm-(part.stockLengthMm>0?part.stockLengthMm:request.stockLengthMm))>tol::coincident||section->rows[0].available!=part.stockAvailable))return fail("Conflicting stock policy for one section. No results changed.");
    std::int64_t retained=0;
    for(const auto &r:candidate.results) {
      int count=static_cast<int>(std::count(r.partIds.begin(),r.partIds.end(),part.id));
      if(r.placementItems.empty()&&r.partIds.size()==1&&r.partIds[0]==part.id)count=r.placements;
      retained+=static_cast<std::int64_t>(count)*r.stock->repeats;
    }
    if(retained>part.demand)return fail("Locked placements exceed requested demand");
    section->parts.push_back(part);section->remaining.push_back(part.demand-static_cast<int>(retained));
  }
  if(sections.empty())return fail("Select at least one part for Nest");

  const auto qualifiesForTail=[&](double lenMm)->bool {
    if(!request.tailPolicy.enabled)return false;
    const bool okMin=(request.tailPolicy.minLengthMm<=0.0)||(lenMm>request.tailPolicy.minLengthMm+tol::coincident);
    const bool okMax=(request.tailPolicy.maxLengthMm<=0.0)||(lenMm<request.tailPolicy.maxLengthMm-tol::coincident);
    return okMin&&okMax;
  };

  for(auto &section:sections) {
    for(const auto &r:candidate.results) {
      const auto anchor=r.sectionPartId.empty()?(r.partIds.empty()?std::string():r.partIds.front()):r.sectionPartId;
      const auto part=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==anchor;});
      if(part==project.parts.end())return fail("Locked stock section is unavailable");
      if(partStockSection(*part)!=section.key)continue;
      int count=r.stock->repeats;
      for(auto &row:section.rows)if(std::abs(row.lengthMm-r.stock->lengthMm)<=tol::coincident){const int used=std::min(count,row.available);row.available-=used;count-=used;}
      if(count>0)return fail("Insufficient stock availability including retained locked repeats. No results changed.");
    }
    std::vector<std::size_t> defaultSequence,bodySequence,tailSequence;
    for(std::size_t i=0;i<section.parts.size();++i) {
      defaultSequence.push_back(i);
      if(qualifiesForTail(section.parts[i].lengthMm))tailSequence.push_back(i);
      else bodySequence.push_back(i);
    }
    std::stable_sort(defaultSequence.begin(),defaultSequence.end(),[&](auto a,auto b){return section.parts[a].lengthMm>section.parts[b].lengthMm;});
    std::stable_sort(bodySequence.begin(),bodySequence.end(),[&](auto a,auto b){return section.parts[a].lengthMm>section.parts[b].lengthMm;});
    std::stable_sort(tailSequence.begin(),tailSequence.end(),[&](auto a,auto b){
      return request.tailPolicy.preference==TailPartPreference::ShortPart
          ? (section.parts[a].lengthMm<section.parts[b].lengthMm)
          : (section.parts[a].lengthMm>section.parts[b].lengthMm);
    });

    const auto tryOrientAndPlace=[&](const NestPartInput &part,
                                     const std::vector<ResultPlacement> &existing,
                                     double currentUsed,
                                     double maxUsableSpan,
                                     bool markTail,
                                     std::optional<ResultPlacement> &outPlacement,
                                     double &outUsed,
                                     std::optional<bool> firstFlipOverride = std::nullopt)->bool {
      ResultPlacement item;item.partId=part.id;item.lengthMm=part.lengthMm;item.placedInTail=markTail;
      const auto binding=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==part.id;});
      for(const auto &c:binding->contours) {
        if(request.sourcePartsByPart.contains(part.id)) {
          const auto &contours=request.sourcePartsByPart.at(part.id).contours;
          if(std::none_of(contours.begin(),contours.end(),[&](const auto &v){return v.ref.localId==c.localId&&v.enabled;}))continue;
        }
        item.contourIds.push_back(c.localId);
      }
      if(item.contourIds.empty())return false;
      const CamProfile *profile=request.profilesByPart.contains(part.id)?&request.profilesByPart.at(part.id):nullptr;
      const ResultPlacement *prev=existing.empty()?nullptr:&existing.back();
      const CamProfile *previous=prev&&request.profilesByPart.contains(prev->partId)?&request.profilesByPart.at(prev->partId):nullptr;
      const CamPart srcCurr=sourceForPlacement(project,part.id,request.profilesByPart,request.sourcePartsByPart);
      const std::optional<CamPart> srcPrevOpt=prev?std::optional<CamPart>{sourceForPlacement(project,prev->partId,request.profilesByPart,request.sourcePartsByPart)}:std::nullopt;
      const auto orientations=profile
          ? nestOrientations(request,*profile,previous,prev,srcPrevOpt?&*srcPrevOpt:nullptr,&srcCurr,existing.empty()?firstFlipOverride:std::nullopt)
          : std::vector<std::pair<double,bool>>{{0,false}};
      int bestCoEdgeRank=-1;
      for(const auto [angle,flip]:orientations) {
        auto oriented=item;oriented.rotationDeg=angle;oriented.flipZ=flip;
        int coEdgeRank=0;
        if(prev) {
          const CamPart &srcPrev=*srcPrevOpt;
          if(profile&&previous&&request.identicalCommonLine&&
             canCoEdgeJoin(srcPrev,*prev,srcCurr,oriented,request.accuracy.identicalCoEdgeAccuracyMm)) {
            oriented.coEdgeWithPrev=true;
            coEdgeRank=2;
          } else if(profile&&previous&&request.islandCommonLine&&
                    canIslandCoEdgeJoin(srcPrev,*prev,srcCurr,oriented,request.islandSamePartsOnly,
                                        request.accuracy.islandCoEdgeAccuracyMm,
                                        request.accuracy.minCoEdgeAccuracyMm,
                                        request.accuracy.identicalCoEdgeAccuracyMm)) {
            oriented.islandCoEdgeWithPrev=true;
            oriented.islandToolpath=request.islandToolpath;
            coEdgeRank=1;
          }
          const bool shared=oriented.coEdgeWithPrev||oriented.islandCoEdgeWithPrev;
          const double effGap=shared?0.0:((oriented.placedInTail&&request.tailPolicy.enabled&&request.tailPolicy.tailIntervalMm>0.0)?request.tailPolicy.tailIntervalMm:request.gapMm);
          const double touch=(profile&&previous)?deltaTouchPart(srcPrev,*prev,srcCurr,oriented):prev->lengthMm;
          const double step=touch+effGap;
          if(step < -tol::coincident)continue;
          oriented.offsetMm=prev->offsetMm+std::max(0.,step);
        }
        const double used=std::max(currentUsed,oriented.offsetMm+oriented.lengthMm);
        if(used>maxUsableSpan+tol::coincident)continue;
        const bool better=!outPlacement||
            (used<outUsed-tol::angleDeg)||
            (std::abs(used-outUsed)<=tol::angleDeg&&coEdgeRank>bestCoEdgeRank);
        if(better){outPlacement=std::move(oriented);outUsed=used;bestCoEdgeRank=coEdgeRank;}
      }
      return true;
    };

    const std::vector<int> initialDemands = section.remaining;
    const std::vector<NestStockRow> initialRows = section.rows;
    std::vector<HighsNestSectionPart> solverParts;
    solverParts.reserve(section.parts.size());
    for (const auto &part : section.parts) {
      const auto binding = std::find_if(project.parts.begin(), project.parts.end(),
                                        [&](const auto &p) { return p.id == part.id; });
      std::vector<std::string> enabledContours;
      for (const auto &c : binding->contours) {
        if (request.sourcePartsByPart.contains(part.id)) {
          const auto &contours = request.sourcePartsByPart.at(part.id).contours;
          if (std::none_of(contours.begin(), contours.end(),
                           [&](const auto &v) { return v.ref.localId == c.localId && v.enabled; })) {
            continue;
          }
        }
        enabledContours.push_back(c.localId);
      }
      if (std::any_of(section.remaining.begin(), section.remaining.end(), [](int n) { return n > 0; }) &&
          enabledContours.empty()) {
        return fail("Part has no enabled contours to Nest");
      }
      HighsNestSectionPart sp;
      sp.input = part;
      sp.contourIds = std::move(enabledContours);
      sp.sourcePart = sourceForPlacement(project, part.id, request.profilesByPart, request.sourcePartsByPart);
      sp.hasProfile = request.profilesByPart.contains(part.id) || request.sourcePartsByPart.contains(part.id);
      sp.qualifiesForTail = qualifiesForTail(part.lengthMm);
      solverParts.push_back(std::move(sp));
    }

    std::vector<HighsNestBarSolution> ffdBars;
    bool ffdExhaustedStock = false;
    while(std::any_of(section.remaining.begin(),section.remaining.end(),[](int n){return n>0;})) {
      struct Trial {std::size_t row=0;std::vector<ResultPlacement> placements;std::vector<int> counts;double used=0;};
      std::optional<Trial> best;
      for(std::size_t rowIndex=0;rowIndex<section.rows.size();++rowIndex) {
        const auto &row=section.rows[rowIndex];if(row.available==0)continue;
        const double usableBar=row.lengthMm-request.reservedTailMm;
        Trial trial;trial.row=rowIndex;trial.counts.resize(section.parts.size());

        const bool useTailCondition = request.tailPolicy.enabled &&
            request.tailPolicy.strategyPrefer == TailStrategyPrefer::Condition &&
            !tailSequence.empty();
        const bool hasTailDemand = std::any_of(tailSequence.begin(),tailSequence.end(),[&](auto idx){return section.remaining[idx]>0;});
        const bool hasBodyDemand = std::any_of(bodySequence.begin(),bodySequence.end(),[&](auto idx){return section.remaining[idx]>0;});

        if(useTailCondition && hasTailDemand) {
          // Reserve room at tail for at least one qualifying tail part when body parts also exist
          double reserveForTail=0.0;
          if(hasBodyDemand) {
            for(auto tIdx:tailSequence) {
              if(section.remaining[tIdx]<=0)continue;
              const double effTailGap=request.tailPolicy.tailIntervalMm>0.0?request.tailPolicy.tailIntervalMm:request.gapMm;
              const double need=section.parts[tIdx].lengthMm+effTailGap;
              if(need<usableBar-tol::coincident){reserveForTail=need;break;}
            }
          }
          // Phase 1: Pack non-tail body parts leaving reserved room for tail candidate(s)
          for(;;) {
            std::optional<ResultPlacement> chosen;std::size_t chosenPart=0;double chosenUsed=0;
            for(const auto index:bodySequence) {
              if(trial.counts[index]>=section.remaining[index])continue;
              std::optional<ResultPlacement> cand;double candUsed=0;
              tryOrientAndPlace(section.parts[index],trial.placements,trial.used,usableBar-reserveForTail,false,cand,candUsed);
              if(cand){chosen=std::move(cand);chosenPart=index;chosenUsed=candUsed;break;}
            }
            if(!chosen)break;
            trial.placements.push_back(std::move(*chosen));trial.used=chosenUsed;++trial.counts[chosenPart];
            if(trial.placements.size()>100000)return fail("Nest placement budget exceeded");
          }
          // Phase 2: Fill tail end with qualifying tail parts (marked placedInTail = true)
          for(;;) {
            std::optional<ResultPlacement> chosen;std::size_t chosenPart=0;double chosenUsed=0;
            for(const auto index:tailSequence) {
              if(trial.counts[index]>=section.remaining[index])continue;
              std::optional<ResultPlacement> cand;double candUsed=0;
              tryOrientAndPlace(section.parts[index],trial.placements,trial.used,usableBar,true,cand,candUsed);
              if(cand){chosen=std::move(cand);chosenPart=index;chosenUsed=candUsed;break;}
            }
            if(!chosen)break;
            trial.placements.push_back(std::move(*chosen));trial.used=chosenUsed;++trial.counts[chosenPart];
            if(trial.placements.size()>100000)return fail("Nest placement budget exceeded");
          }
          // Fallback if reserve prevented a body part that only fits alone on this bar
          if(trial.placements.empty()&&hasBodyDemand) {
            for(const auto index:bodySequence) {
              if(trial.counts[index]>=section.remaining[index])continue;
              std::optional<ResultPlacement> cand;double candUsed=0;
              tryOrientAndPlace(section.parts[index],trial.placements,trial.used,usableBar,false,cand,candUsed);
              if(cand){trial.placements.push_back(std::move(*cand));trial.used=candUsed;++trial.counts[index];break;}
            }
          }
        } else {
          // Standard FFD or MaterialSave packing (also probe flipZ=true on bar-start 3D part when it fits more parts or shorter span, e.g. NS-02)
          const auto packStandardWithFirstFlip = [&](std::optional<bool> firstFlip, Trial &outTrial) -> bool {
            outTrial = Trial{};
            outTrial.row = rowIndex;
            outTrial.counts.resize(section.parts.size(), 0);
            for(;;) {
              std::optional<ResultPlacement> chosen;std::size_t chosenPart=0;double chosenUsed=0;
              const std::optional<bool> fOverride = outTrial.placements.empty() ? firstFlip : std::nullopt;
              for(const auto index:defaultSequence) {
                if(outTrial.counts[index]>=section.remaining[index])continue;
                std::optional<ResultPlacement> cand;double candUsed=0;
                tryOrientAndPlace(section.parts[index],outTrial.placements,outTrial.used,usableBar,false,cand,candUsed,fOverride);
                if(cand){chosen=std::move(cand);chosenPart=index;chosenUsed=candUsed;break;}
              }
              if(!chosen)break;
              outTrial.placements.push_back(std::move(*chosen));outTrial.used=chosenUsed;++outTrial.counts[chosenPart];
              if(outTrial.placements.size()>100000)return false;
            }
            return true;
          };
          if (!packStandardWithFirstFlip(std::nullopt, trial)) return fail("Nest placement budget exceeded");
          if (!request.disableZRotation && !trial.placements.empty()) {
            const CamPart firstSrc = sourceForPlacement(project, trial.placements.front().partId, request.profilesByPart, request.sourcePartsByPart);
            if (canFlipPlacementZ(firstSrc.profile.kind) && camPartHas3DEndOrSplicing(firstSrc)) {
              Trial flippedTrial;
              if (!packStandardWithFirstFlip(true, flippedTrial)) return fail("Nest placement budget exceeded");
              if (flippedTrial.placements.size() > trial.placements.size() ||
                  (flippedTrial.placements.size() == trial.placements.size() && flippedTrial.used < trial.used - tol::gapClose)) {
                trial = std::move(flippedTrial);
              }
            }
          }
          // MaterialSave tail ordering: move qualifying tail parts on this bar to the tail end while preserving counts
          if(request.tailPolicy.enabled && !tailSequence.empty() && !trial.placements.empty()) {
            std::vector<std::size_t> orderedPartIndices;
            orderedPartIndices.reserve(trial.placements.size());
            std::vector<std::size_t> tailPartIndices;
            for(const auto &pl:trial.placements) {
              const auto pIt=std::find_if(section.parts.begin(),section.parts.end(),[&](const auto &sp){return sp.id==pl.partId;});
              const std::size_t idx=static_cast<std::size_t>(std::distance(section.parts.begin(),pIt));
              if(qualifiesForTail(pl.lengthMm))tailPartIndices.push_back(idx);
              else orderedPartIndices.push_back(idx);
            }
            if(!tailPartIndices.empty()) {
              std::stable_sort(tailPartIndices.begin(),tailPartIndices.end(),[&](auto a,auto b){
                return request.tailPolicy.preference==TailPartPreference::ShortPart
                    ? (section.parts[a].lengthMm<section.parts[b].lengthMm)
                    : (section.parts[a].lengthMm>section.parts[b].lengthMm);
              });
              const std::size_t tailStart=orderedPartIndices.size();
              orderedPartIndices.insert(orderedPartIndices.end(),tailPartIndices.begin(),tailPartIndices.end());
              std::vector<ResultPlacement> reordered;
              double reorderedUsed=0.0;
              bool okReorder=true;
              for(std::size_t k=0;k<orderedPartIndices.size();++k) {
                std::optional<ResultPlacement> cand;double candUsed=0;
                const bool isTailSlot=(k>=tailStart);
                tryOrientAndPlace(section.parts[orderedPartIndices[k]],reordered,reorderedUsed,usableBar,isTailSlot,cand,candUsed);
                if(!cand){okReorder=false;break;}
                reordered.push_back(std::move(*cand));reorderedUsed=candUsed;
              }
              if(okReorder) {
                trial.placements=std::move(reordered);
                trial.used=reorderedUsed;
              }
            }
          }
        }
        if(trial.placements.empty())continue;
        bool better=!best;
        if(best&&(request.prioritizeUtilization||
                  (request.tailPolicy.enabled&&request.tailPolicy.strategyPrefer==TailStrategyPrefer::MaterialSave)||
                  section.rows.size()>1)) {
          const auto &oldRow=section.rows[best->row];const double utilization=trial.used/row.lengthMm,oldUtilization=best->used/oldRow.lengthMm;
          better=utilization>oldUtilization+tol::angleDeg||
              (std::abs(utilization-oldUtilization)<=tol::angleDeg&&std::tuple{row.lengthMm-trial.used,-static_cast<int>(trial.placements.size())}<std::tuple{oldRow.lengthMm-best->used,-static_cast<int>(best->placements.size())});
        }
        if(better)best=std::move(trial);
      }
      if(!best) {
        ffdExhaustedStock = true;
        ffdBars.clear();
        break;
      }
      auto &row=section.rows[best->row];int repeats=row.available;
      for(std::size_t i=0;i<best->counts.size();++i)if(best->counts[i]>0)repeats=std::min(repeats,section.remaining[i]/best->counts[i]);
      HighsNestBarSolution barSol;
      barSol.stockRowIdx = best->row;
      barSol.repeats = repeats;
      barSol.usedSpanMm = best->used;
      barSol.placements = std::move(best->placements);
      barSol.counts = best->counts;
      ffdBars.push_back(std::move(barSol));
      for(std::size_t i=0;i<best->counts.size();++i)section.remaining[i]-=best->counts[i]*repeats;
      row.available-=repeats;
    }

    std::vector<HighsNestBarSolution> chosenBars = ffdBars;
    if (std::any_of(initialDemands.begin(), initialDemands.end(), [](int n) { return n > 0; })) {
      chosenBars = solveSectionNestWithHighs(request, solverParts, initialDemands, initialRows, ffdBars);
      if (chosenBars.empty() && ffdExhaustedStock) {
        return fail("Insufficient stock availability. No results changed.");
      }
    }

    for (auto &bar : chosenBars) {
      const auto &row = initialRows[bar.stockRowIdx];
      LayerResult result;
      const std::string anchorId = !bar.placements.empty() ? bar.placements.front().partId : section.parts[defaultSequence.front()].id;
      const auto anchorPartIt = std::find_if(section.parts.begin(),section.parts.end(),[&](const auto &sp){return sp.id==anchorId;});
      const auto &first = anchorPartIt != section.parts.end() ? *anchorPartIt : section.parts[defaultSequence.front()];
      result.id=unusedResultId(candidate,"nest-"+anchorId+"-");result.sectionPartId=anchorId;
      ResultStock stock{first.name.empty()?result.id:first.name,bar.repeats,row.lengthMm,request.gapMm,request.reservedTailMm,bar.usedSpanMm};
      stock.allowIdenticalCoEdge=request.identicalCommonLine;
      stock.allowIslandCoEdge=request.islandCommonLine;
      stock.islandSamePartsOnly=request.islandSamePartsOnly;
      stock.islandToolpath=request.islandToolpath;
      stock.tailPolicy=request.tailPolicy;
      stock.coEdgeAccuracy=request.accuracy;
      result.stock=std::move(stock);
      result.placementItems=std::move(bar.placements);result.placements=static_cast<int>(result.placementItems.size());
      for(std::size_t i=0;i<result.placementItems.size();++i) {
        auto &p=result.placementItems[i];p.id=result.id+"-placement-"+std::to_string(i+1);result.partIds.push_back(p.partId);
        for(const auto &c:p.contourIds)result.order.push_back(p.id+"/"+c);
      }
      candidate.results.push_back(std::move(result));
    }
  }
  if(candidate.results==project.results)return true;
  ++candidate.contentRevision;project=std::move(candidate);return true;
}
}
bool buildAutoNest(LayerProject &project, const NestRequest &request, std::string *error) {
  // Keep the established length-only placement order for ordinary profiles;
  // switch to the analytic/3D path when profile/source metadata carries miter,
  // 3D smart end/splicing geometry, or an explicitly advanced strategy requires it.
  const bool hasMiter=std::any_of(request.profilesByPart.begin(),request.profilesByPart.end(),
      [](const auto &entry){return std::abs(entry.second.beginMiterDeg)>tol::angleDeg||
                                   std::abs(entry.second.endMiterDeg)>tol::angleDeg;});
  const bool has3DEnd=std::any_of(request.sourcePartsByPart.begin(),request.sourcePartsByPart.end(),
      [](const auto &entry){return camPartHas3DEndOrSplicing(entry.second);});
  if(hasMiter||has3DEnd||!request.stockRows.empty()||request.identicalCommonLine||request.islandCommonLine||
     request.tailPolicy.enabled||request.prioritizeUtilization||request.freeCircleRotation)
    return buildAdvancedNest(project,request,error);
  const auto fail=[&](const std::string &message){if(error)*error=message;return false;};
  if(request.scope!=NestScope::All && request.scope!=NestScope::Checked)return fail("Invalid Nest scope");
  if(!std::isfinite(request.stockLengthMm)||request.stockLengthMm<0)return fail("Stock length must be non-negative");
  if(!std::isfinite(request.gapMm)||request.gapMm<0)return fail("Stock gap must be non-negative");
  if(!std::isfinite(request.reservedTailMm)||request.reservedTailMm<0)return fail("Reserved tail must be non-negative");
  if(project.contentRevision==std::numeric_limits<std::uint64_t>::max())return fail("Project revision capacity reached");
  std::vector<NestPartInput> selected; std::set<std::string> inputIds;
  for(const auto &part:request.parts) {
    if(part.id.empty()||!inputIds.insert(part.id).second)return fail("Invalid or duplicate source part");
    if(request.scope==NestScope::Checked && !part.checked)continue;
    if(!std::isfinite(part.lengthMm)||part.lengthMm<=0||part.demand<0||part.demand>9999)return fail("Part demand and length are invalid");
    if(!std::isfinite(part.stockLengthMm)||part.stockLengthMm<0)return fail("Section stock length is invalid");
    const double length=part.stockLengthMm>0?part.stockLengthMm:request.stockLengthMm;
    if(!std::isfinite(length)||length<=0)return fail("Stock length must be positive");
    if(request.reservedTailMm>=length)return fail("Reserved tail must be smaller than each stock length");
    if(part.stockAvailable<0||part.stockAvailable>9999)return fail("Stock availability must be 0 to 9999");
    if(part.demand>0 && part.lengthMm>length-request.reservedTailMm+tol::coincident)return fail("Part does not fit usable stock");
    if(std::none_of(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==part.id;}))return fail("Part is not available");
    selected.push_back(part);
  }
  if(selected.empty())return fail("Select at least one part for Nest");
  LayerProject candidate=project;
  candidate.results.erase(std::remove_if(candidate.results.begin(),candidate.results.end(),[](const auto &r){return !r.locked;}),candidate.results.end());
  for(const auto &result:candidate.results) {
    if(!result.stale.empty())return fail("Retained locked result is stale; unlock and rebuild explicitly");
    if(!result.stock || !validResultStock(*result.stock))return fail("Locked result stock accounting is unavailable or invalid");
    if(!validPlacementIdentity(project,result,error))return false;
    if(result.placementItems.empty() && result.partIds.size()!=static_cast<std::size_t>(result.placements) && result.partIds.size()!=1)
      return fail("Locked placement demand is unavailable");
  }
  struct SectionWork {
    std::string key;
    double length = 0;
    int available = 0;
    std::vector<NestPartInput> parts;
    std::vector<int> remaining;
  };
  std::vector<SectionWork> sections;
  for (const auto &part:selected) {
    const auto source=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==part.id;});
    const auto key=partStockSection(*source);
    const double length=part.stockLengthMm>0?part.stockLengthMm:request.stockLengthMm;
    auto section=std::find_if(sections.begin(),sections.end(),[&](const auto &s){return s.key==key;});
    if(section==sections.end()) {
      sections.push_back({key,length,part.stockAvailable,{},{}});section=std::prev(sections.end());
    } else if(std::abs(section->length-length)>tol::coincident || section->available!=part.stockAvailable)
      return fail("Conflicting stock policy for one section. No results changed.");
    std::int64_t retained=0;
    for(const auto &result:candidate.results) {
      int perStock=static_cast<int>(std::count(result.partIds.begin(),result.partIds.end(),part.id));
      if(result.placementItems.empty() && result.partIds.size()==1 && result.partIds.front()==part.id)perStock=result.placements;
      retained+=static_cast<std::int64_t>(perStock)*result.stock->repeats;
    }
    if(retained>part.demand)return fail("Locked placements exceed requested demand");
    if(part.demand>retained && source->contours.empty())return fail("Part has no contours to Nest");
    section->parts.push_back(part);section->remaining.push_back(part.demand-static_cast<int>(retained));
  }
  for(auto &section:sections) {
    std::int64_t usedStocks=0;
    for(const auto &result:candidate.results) {
      const auto anchor=!result.sectionPartId.empty()?result.sectionPartId:
          (result.partIds.empty()?std::string():result.partIds.front());
      const auto source=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==anchor;});
      if(source==project.parts.end())return fail("Locked stock section is unavailable");
      if(partStockSection(*source)!=section.key)continue;
      for(const auto &id:result.partIds)if(!sameStockSection(project,anchor,id))return fail("Locked result mixes incompatible sections");
      if(std::abs(result.stock->lengthMm-section.length)>tol::coincident)
        return fail("Multiple stock lengths in one retained section are unsupported. No results changed.");
      usedStocks+=result.stock->repeats;
    }
    if(usedStocks>section.available)return fail("Insufficient stock availability including retained locked repeats. No results changed.");
    const std::vector<int> initialDemands = section.remaining;
    const int availAfterLocked = std::max(0, section.available - static_cast<int>(usedStocks));
    std::vector<HighsNestSectionPart> solverParts;
    solverParts.reserve(section.parts.size());
    for (const auto &part : section.parts) {
      const auto source = std::find_if(project.parts.begin(), project.parts.end(),
                                       [&](const auto &p) { return p.id == part.id; });
      HighsNestSectionPart sp;
      sp.input = part;
      for (const auto &binding : source->contours) sp.contourIds.push_back(binding.localId);
      sp.sourcePart = sourceForPlacement(project, part.id, request.profilesByPart, request.sourcePartsByPart);
      solverParts.push_back(std::move(sp));
    }

    std::vector<HighsNestBarSolution> ffdBars;
    bool ffdExhaustedStock = false;
    while(std::any_of(section.remaining.begin(),section.remaining.end(),[](int n){return n>0;})) {
      std::vector<int> counts(section.parts.size(),0);
      double used=0;int total=0;
      for(size_t i=0;i<section.parts.size();++i) {
        const auto &part=section.parts[i];
        const double free=section.length-request.reservedTailMm-used-(total>0?request.gapMm:0);
        const double capacity=std::floor((free+request.gapMm+tol::coincident)/(part.lengthMm+request.gapMm));
        counts[i]=static_cast<int>(std::max(0.0,std::min<double>(section.remaining[i],capacity)));
        if(counts[i]>0) {
          used+=(total>0?request.gapMm:0)+counts[i]*part.lengthMm+(counts[i]-1)*request.gapMm;
          total+=counts[i];
        }
      }
      if(total==0)return fail("Part does not fit usable stock");
      int repeats=9999;
      for(size_t i=0;i<counts.size();++i)if(counts[i]>0)repeats=std::min(repeats,section.remaining[i]/counts[i]);
      usedStocks+=repeats;
      if(usedStocks>section.available) {
        ffdExhaustedStock = true;
        ffdBars.clear();
        break;
      }
      HighsNestBarSolution barSol;
      barSol.stockRowIdx = 0;
      barSol.repeats = repeats;
      barSol.usedSpanMm = used;
      barSol.counts = counts;
      double offset=0;
      for(size_t i=0;i<counts.size();++i) {
        const auto &part=section.parts[i];
        for(int n=0;n<counts[i];++n) {
          if(!barSol.placements.empty())offset+=request.gapMm;
          barSol.placements.push_back({"",part.id,solverParts[i].contourIds,part.lengthMm,offset,0});
          offset+=part.lengthMm;
        }
        section.remaining[i]-=counts[i]*repeats;
      }
      ffdBars.push_back(std::move(barSol));
    }

    std::vector<HighsNestBarSolution> chosenBars = ffdBars;
    if (std::any_of(initialDemands.begin(), initialDemands.end(), [](int n) { return n > 0; })) {
      const std::vector<NestStockRow> singleRow{{section.key, section.length, availAfterLocked}};
      chosenBars = solveSectionNestWithHighs(request, solverParts, initialDemands, singleRow, ffdBars);
      if (chosenBars.empty() && ffdExhaustedStock) {
        return fail("Insufficient stock availability. No results changed.");
      }
    }

    for (auto &bar : chosenBars) {
      std::size_t anchorIdx = 0;
      if (!bar.placements.empty()) {
        const auto pIt = std::find_if(section.parts.begin(), section.parts.end(),
                                      [&](const auto &sp) { return sp.id == bar.placements.front().partId; });
        if (pIt != section.parts.end()) anchorIdx = static_cast<std::size_t>(std::distance(section.parts.begin(), pIt));
      }
      LayerResult result;
      const auto &first = section.parts[anchorIdx];
      result.id = unusedResultId(candidate, "nest-" + first.id + "-");
      result.sectionPartId = first.id;
      result.placements = static_cast<int>(bar.placements.size());
      ResultStock stock{first.name.empty() ? result.id : first.name, bar.repeats, section.length,
                        request.gapMm, request.reservedTailMm, bar.usedSpanMm};
      stock.coEdgeAccuracy = request.accuracy;
      result.stock = std::move(stock);
      result.placementItems = std::move(bar.placements);
      for (std::size_t i = 0; i < result.placementItems.size(); ++i) {
        auto &p = result.placementItems[i];
        p.id = result.id + "-placement-" + std::to_string(i + 1);
        result.partIds.push_back(p.partId);
        for (const auto &contour : p.contourIds) result.order.push_back(p.id + "/" + contour);
      }
      candidate.results.push_back(std::move(result));
    }
  }
  if(candidate.results==project.results)return true;
  ++candidate.contentRevision;project=std::move(candidate);return true;
}
bool createManualStock(LayerProject &project, const std::string &partId,
                       const std::string &name, double stockLengthMm,
                       double gapMm, double reservedTailMm,
                       std::string *error,int repeats,
                       bool allowIdenticalCoEdge,
                       bool allowIslandCoEdge,
                       bool islandSamePartsOnly,
                       IslandToolpathMode islandToolpath,
                       AlgorithmAccuracyConfig coEdgeAccuracy) {
  const auto fail = [&](const std::string &message) { if (error) *error = message; return false; };
  if (std::none_of(project.parts.begin(), project.parts.end(), [&](const auto &part) { return part.id == partId; }))
    return fail("Part is not available");
  if (!std::isfinite(stockLengthMm) || stockLengthMm <= 0) return fail("Stock length must be positive");
  if(repeats<1||repeats>9999)return fail("Stock repeats must be 1 to 9999");
  if (!std::isfinite(gapMm) || gapMm < 0) return fail("Stock gap must be non-negative");
  if (!std::isfinite(reservedTailMm) || reservedTailMm < 0 || reservedTailMm >= stockLengthMm)
    return fail("Reserved tail must be non-negative and smaller than stock length");
  if (project.contentRevision == std::numeric_limits<std::uint64_t>::max()) return fail("Project revision capacity reached");
  LayerResult result;
  result.id = unusedResultId(project, "manual-" + partId + "-");
  result.sectionPartId = partId;
  // Empty stock has no placement yet; the source part is attached on Place.
  ResultStock stock{name.empty() ? result.id : name, repeats, stockLengthMm, gapMm, reservedTailMm, 0};
  stock.allowIdenticalCoEdge = allowIdenticalCoEdge;
  stock.allowIslandCoEdge = allowIslandCoEdge;
  stock.islandSamePartsOnly = islandSamePartsOnly;
  stock.islandToolpath = islandToolpath;
  stock.coEdgeAccuracy = coEdgeAccuracy;
  result.stock = std::move(stock);
  project.results.push_back(std::move(result)); ++project.contentRevision; return true;
}
bool placeManualResult(LayerProject &project, const std::string &resultId,
                       const std::string &partId, double partLengthMm,
                       const std::vector<std::string> &contourIds,
                       std::string *error,const std::map<std::string,CamProfile> &profiles,const std::map<std::string,CamPart> &sources) {
  const auto fail = [&](const std::string &message) { if (error) *error = message; return false; };
  auto result = std::find_if(project.results.begin(), project.results.end(), [&](const auto &item) { return item.id == resultId; });
  if (result == project.results.end()) return fail("Result is not available");
  const auto state=checkResultAction(project,resultId,ResultAction::ManualEdit);
  if(!state.allowed)return fail(state.reason);
  if (!result->stale.empty()) return fail("Result is stale");
  if (!result->stock || !validResultStock(*result->stock)) return fail("Result stock accounting is invalid");
  const auto anchor=!result->sectionPartId.empty()?result->sectionPartId:
      (result->partIds.empty()?std::string():result->partIds.front());
  if (!sameStockSection(project,anchor,partId)) return fail("Part and stock section must match");
  if (!std::isfinite(partLengthMm) || partLengthMm <= 0 || contourIds.empty()) return fail("Part placement data is invalid");
  const auto source=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==partId;});
  if(source==project.parts.end())return fail("Part is not available");
  for(const auto &contour:contourIds)if(std::none_of(source->contours.begin(),source->contours.end(),[&](const auto &c){return c.localId==contour;}))return fail("Contour is not available");
  const auto &stock = *result->stock;
  const double used = stock.usedSpanMm + (result->placements > 0 ? stock.gapMm : 0) + partLengthMm;
  if (profiles.empty()&&used > stock.lengthMm - stock.reservedTailMm + tol::coincident) return fail("Insufficient usable stock capacity");
  if (project.contentRevision == std::numeric_limits<std::uint64_t>::max()) return fail("Project revision capacity reached");
  const double offset = stock.usedSpanMm + (result->placements > 0 ? stock.gapMm : 0);
  if (!result->placementItems.empty() && result->placementItems.size()!=static_cast<std::size_t>(result->placements))
    return fail("Placement identity is incomplete");
  if (result->placementItems.empty() && result->placements>0) return fail("Placement identity is unavailable");
  std::uint64_t serial=project.contentRevision+1;
  while(std::any_of(result->placementItems.begin(),result->placementItems.end(),[&](const auto &p){return p.id==resultId+"-placement-"+std::to_string(serial);}))++serial;
  auto candidate=project;
  auto &edited=*std::find_if(candidate.results.begin(),candidate.results.end(),[&](const auto &r){return r.id==resultId;});
  edited.placementItems.push_back(ResultPlacement{
      resultId + "-placement-" + std::to_string(serial),
      partId, contourIds, partLengthMm, offset, 0});
  edited.partIds.push_back(partId); edited.placements += 1;
  for(const auto &contour:contourIds)edited.order.push_back(edited.placementItems.back().id+"/"+contour);
  if(!rebuildManualPlacementAccounting(edited,error,profiles,sources))return false;
  ++candidate.contentRevision;project=std::move(candidate);return true;
}
bool validResultStock(const ResultStock &stock) {
  for(const double value:{stock.lengthMm,stock.gapMm,stock.reservedTailMm,stock.usedSpanMm})
    if(!std::isfinite(value))return false;
  if(stock.coEdgeAccuracy.nonLineSegmentPoints < 4 ||
     !std::isfinite(stock.coEdgeAccuracy.curvePointAngleDeg) || stock.coEdgeAccuracy.curvePointAngleDeg <= 0.0 ||
     !std::isfinite(stock.coEdgeAccuracy.identicalCoEdgeAccuracyMm) || stock.coEdgeAccuracy.identicalCoEdgeAccuracyMm <= 0.0 ||
     !std::isfinite(stock.coEdgeAccuracy.islandCoEdgeAccuracyMm) || stock.coEdgeAccuracy.islandCoEdgeAccuracyMm <= 0.0 ||
     !std::isfinite(stock.coEdgeAccuracy.minCoEdgeAccuracyMm) || stock.coEdgeAccuracy.minCoEdgeAccuracyMm <= 0.0)
    return false;
  return stock.repeats>0 && stock.lengthMm>0 && stock.gapMm>=0 &&
    stock.reservedTailMm>=0 && stock.reservedTailMm<stock.lengthMm && stock.usedSpanMm>=0 &&
    stock.usedSpanMm<=stock.lengthMm-stock.reservedTailMm+tol::coincident;
}
namespace {
bool rebuildManualPlacementAccounting(LayerResult &result, std::string *error,const std::map<std::string,CamProfile> &profiles,const std::map<std::string,CamPart> &sources) {
  const auto fail = [&](const std::string &message) {
    if (error) *error = message;
    return false;
  };
  if (!result.stock || !validResultStock(*result.stock))
    return fail("Result stock accounting is invalid");
  auto &stock = *result.stock;
  double used = 0;
  std::vector<std::string> order;
  std::vector<std::string> partIds;
  std::set<std::string> placementIds;
  for (std::size_t i = 0; i < result.placementItems.size(); ++i) {
    auto &placement = result.placementItems[i];
    if (placement.id.empty() || !placementIds.insert(placement.id).second || placement.partId.empty() || placement.contourIds.empty() ||
        !std::isfinite(placement.lengthMm) || placement.lengthMm <= 0 ||
        !std::isfinite(placement.rotationDeg))
      return fail("Placement identity or dimensions are invalid");
    if(!profiles.empty()&&!profiles.contains(placement.partId))return fail("Placement source profile is unavailable");
    if(profiles.contains(placement.partId)&&(!validPlacementRotation(profiles.at(placement.partId).kind,placement.rotationDeg)||(placement.flipZ&&!canFlipPlacementZ(profiles.at(placement.partId).kind))))return fail("Placement orientation is not a section symmetry");
    if(i==0){placement.offsetMm=0;placement.coEdgeWithPrev=false;placement.islandCoEdgeWithPrev=false;}
    else {
      const auto &prev=result.placementItems[i-1];
      const bool hasSrc=sources.contains(prev.partId)&&sources.contains(placement.partId);
      const bool wantIdentical=placement.coEdgeWithPrev||stock.allowIdenticalCoEdge;
      const bool wantIsland=placement.islandCoEdgeWithPrev||stock.allowIslandCoEdge;
      placement.coEdgeWithPrev=wantIdentical&&hasSrc&&
          canCoEdgeJoin(sources.at(prev.partId),prev,sources.at(placement.partId),placement,
                        stock.coEdgeAccuracy.identicalCoEdgeAccuracyMm);
      placement.islandCoEdgeWithPrev=!placement.coEdgeWithPrev&&wantIsland&&hasSrc&&
          canIslandCoEdgeJoin(sources.at(prev.partId),prev,sources.at(placement.partId),placement,
                              stock.islandSamePartsOnly,
                              stock.coEdgeAccuracy.islandCoEdgeAccuracyMm,
                              stock.coEdgeAccuracy.minCoEdgeAccuracyMm,
                              stock.coEdgeAccuracy.identicalCoEdgeAccuracyMm);
      if(placement.islandCoEdgeWithPrev&&stock.allowIslandCoEdge)placement.islandToolpath=stock.islandToolpath;
      const bool shared=placement.coEdgeWithPrev||placement.islandCoEdgeWithPrev;
      const double effGap=shared?0.0:((placement.placedInTail&&stock.tailPolicy.enabled&&stock.tailPolicy.tailIntervalMm>0.0)?stock.tailPolicy.tailIntervalMm:stock.gapMm);
      const double touch=hasSrc?deltaTouchPart(sources.at(prev.partId),prev,sources.at(placement.partId),placement)
          :(profiles.empty()?prev.lengthMm:deltaTouch(profiles.at(prev.partId),prev,profiles.at(placement.partId),placement));
      const double step=touch+effGap;
      if(step < -tol::coincident)return fail("Placement ordering would reverse stock axial direction");
      placement.offsetMm=prev.offsetMm+std::max(0.,step);
    }
    used=std::max(used,placement.offsetMm+placement.lengthMm);
    if (used > stock.lengthMm - stock.reservedTailMm + tol::coincident)
      return fail("Insufficient usable stock capacity");
    partIds.push_back(placement.partId);
    for(const auto &contour:placement.contourIds)order.push_back(placement.id+"/"+contour);
  }
  stock.usedSpanMm = used;
  result.placements = static_cast<int>(result.placementItems.size());
  result.partIds = std::move(partIds);
  result.order = std::move(order);
  return true;
}
bool validPlacementIdentity(const LayerProject &project,const LayerResult &result,std::string *error) {
  const auto fail=[&](const std::string &message){if(error)*error=message;return false;};
  if(!result.sectionPartId.empty()) {
    if(!sameStockSection(project,result.sectionPartId,result.sectionPartId))return fail("Stock section anchor is unavailable");
    for(const auto &id:result.partIds)if(!sameStockSection(project,result.sectionPartId,id))return fail("Result mixes incompatible stock sections");
  }
  if(result.placementItems.empty())return true; // legacy read-only records remain explicit
  // Older modern records may lack an explicit anchor. Still validate their
  // actual members against the first source; absence must not bypass compatibility.
  const auto anchor=result.sectionPartId.empty()?result.placementItems.front().partId:result.sectionPartId;
  for(const auto &placement:result.placementItems)
    if(!sameStockSection(project,anchor,placement.partId))return fail("Result mixes incompatible stock sections");
  if(!result.stock || !validResultStock(*result.stock))return fail("Placement stock accounting is invalid");
  if(result.placementItems.size()!=static_cast<size_t>(result.placements) || result.partIds.size()!=result.placementItems.size())return fail("Placement identity is incomplete");
  std::set<std::string> ids;std::vector<std::string> rawOrder,qualifiedOrder;double offset=0;
  for(size_t i=0;i<result.placementItems.size();++i) {
    const auto &p=result.placementItems[i];
    if(p.id.empty()||!ids.insert(p.id).second||p.partId!=result.partIds[i]||p.contourIds.empty()||
       !std::isfinite(p.lengthMm)||p.lengthMm<=0||!std::isfinite(p.offsetMm)||
       !std::isfinite(p.rotationDeg)||p.rotationDeg<0||p.rotationDeg>=360)return fail("Placement identity or dimensions are invalid");
    if(i==0) {
      if(p.coEdgeWithPrev||p.islandCoEdgeWithPrev||std::abs(p.offsetMm)>tol::coincident)return fail("First placement must start at zero without common-line");
    } else {
      if(p.coEdgeWithPrev&&p.islandCoEdgeWithPrev)return fail("Placement cannot be both identical and island common-line");
      const auto &prev=result.placementItems[i-1];
      const bool shared=p.coEdgeWithPrev||p.islandCoEdgeWithPrev;
      const double gap=shared?0.0:((p.placedInTail&&result.stock->tailPolicy.enabled&&result.stock->tailPolicy.tailIntervalMm>0.0)?result.stock->tailPolicy.tailIntervalMm:result.stock->gapMm);
      const double step=p.offsetMm-prev.offsetMm-gap;
      if(step < -tol::coincident || step>prev.lengthMm+tol::coincident)return fail("Placement offset is inconsistent with spacing");
    }
    offset=std::max(offset,p.offsetMm+p.lengthMm);
    const auto part=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &part){return part.id==p.partId;});
    if(part==project.parts.end())return fail("Placement references a missing part");
    for(const auto &contour:p.contourIds) {
      if(std::none_of(part->contours.begin(),part->contours.end(),[&](const auto &c){return c.localId==contour;}))return fail("Placement references a missing contour");
      rawOrder.push_back(contour);qualifiedOrder.push_back(p.id+"/"+contour);
    }
  }
  if(std::abs(offset-result.stock->usedSpanMm)>tol::coincident)return fail("Placement span does not match stock accounting");
  auto order=result.order;std::sort(order.begin(),order.end());std::sort(rawOrder.begin(),rawOrder.end());std::sort(qualifiedOrder.begin(),qualifiedOrder.end());
  if(order!=rawOrder && order!=qualifiedOrder)return fail("Placement contour order is incomplete");
  return true;
}
bool editableManualResult(LayerProject &project, const std::string &resultId,
                          LayerResult **out, std::string *error) {
  const auto fail = [&](const std::string &message) {
    if (error) *error = message;
    return false;
  };
  auto result = std::find_if(project.results.begin(), project.results.end(),
      [&](const auto &item) { return item.id == resultId; });
  if (result == project.results.end()) return fail("Result is not available");
  if (!result->stale.empty()) return fail("Result is stale");
  if (result->placementItems.empty()) return fail("Placement geometry identity is not available");
  if (!result->mergeGroups.empty()) return fail("Undo Merge before editing individual placements");
  if(!validPlacementIdentity(project,*result,error))return false;
  if (project.contentRevision == std::numeric_limits<std::uint64_t>::max())
    return fail("Project revision capacity reached");
  *out = &*result;
  return true;
}
}
bool moveManualPlacement(LayerProject &project, const std::string &resultId,
                         const std::string &placementId, int delta,
                         std::string *error,const std::map<std::string,CamProfile> &profiles,const std::map<std::string,CamPart> &sources) {
  if (delta == 0 || delta < -1 || delta > 1) {
    if (error) *error = "Placement move must be one step";
    return false;
  }
  LayerProject candidate = project;
  LayerResult *result = nullptr;
  if (!editableManualResult(candidate, resultId, &result, error)) return false;
  auto it = std::find_if(result->placementItems.begin(), result->placementItems.end(),
      [&](const auto &item) { return item.id == placementId; });
  if (it == result->placementItems.end()) {
    if (error) *error = "Placement is not available";
    return false;
  }
  const auto index = static_cast<std::ptrdiff_t>(std::distance(result->placementItems.begin(), it));
  const auto target = index + delta;
  if (target < 0 || target >= static_cast<std::ptrdiff_t>(result->placementItems.size())) {
    if (error) *error = "Placement is already at the requested boundary";
    return false;
  }
  std::iter_swap(result->placementItems.begin() + index, result->placementItems.begin() + target);
  if (!rebuildManualPlacementAccounting(*result, error,profiles,sources)) return false;
  ++candidate.contentRevision;
  project = std::move(candidate);
  return true;
}
bool removeManualPlacement(LayerProject &project, const std::string &resultId,
                           const std::string &placementId, std::string *error,const std::map<std::string,CamProfile> &profiles,const std::map<std::string,CamPart> &sources) {
  LayerProject candidate = project;
  LayerResult *result = nullptr;
  if (!editableManualResult(candidate, resultId, &result, error)) return false;
  const auto it = std::find_if(result->placementItems.begin(), result->placementItems.end(),
      [&](const auto &item) { return item.id == placementId; });
  if (it == result->placementItems.end()) {
    if (error) *error = "Placement is not available";
    return false;
  }
  result->placementItems.erase(it);
  if (!rebuildManualPlacementAccounting(*result, error,profiles,sources)) return false;
  ++candidate.contentRevision;
  project = std::move(candidate);
  return true;
}
bool rotateManualPlacement(LayerProject &project, const std::string &resultId,
                           const std::string &placementId, double deltaDeg,
                           std::string *error,const std::map<std::string,CamProfile> &profiles,const std::map<std::string,CamPart> &sources) {
  if (!std::isfinite(deltaDeg)) {
    if (error) *error = "Rotation must be finite";
    return false;
  }
  LayerProject candidate = project;
  LayerResult *result = nullptr;
  if (!editableManualResult(candidate, resultId, &result, error)) return false;
  auto it = std::find_if(result->placementItems.begin(), result->placementItems.end(),
      [&](const auto &item) { return item.id == placementId; });
  if (it == result->placementItems.end()) {
    if (error) *error = "Placement is not available";
    return false;
  }
  const double before=it->rotationDeg;
  const auto part=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==it->partId;});
  if(part==project.parts.end()){if(error)*error="Placement source is unavailable";return false;}
  const auto &key=part->sectionKey;
  const auto kind=profiles.contains(it->partId)?profiles.at(it->partId).kind:
    key.starts_with("angle/")?CamProfileKind::Angle:key.starts_with("hr-angle/")?CamProfileKind::HotRolledAngle:
    key.starts_with("channel/")?CamProfileKind::Channel:key.starts_with("hr-channel/")?CamProfileKind::HotRolledChannel:
    key.starts_with("csteel/")?CamProfileKind::CSteel:key.starts_with("flat/")?CamProfileKind::FlatSteel:
    key.starts_with("tsteel/")?CamProfileKind::TSteel:
    key.starts_with("square/")?CamProfileKind::Square:key.starts_with("rect/")?CamProfileKind::Rectangle:
    key.starts_with("hbeam/")?CamProfileKind::HBeam:key.starts_with("ellipse/")?CamProfileKind::Ellipse:key.starts_with("stadium/")?CamProfileKind::Stadium:CamProfileKind::Circle;
  if(manualRotationStepDeg(kind)==0){if(error)*error="Axial rotation is unsupported for asymmetric open steel section";return false;}
  it->rotationDeg = std::fmod(it->rotationDeg + std::fmod(deltaDeg,360.0), 360.0);
  if (it->rotationDeg < 0) it->rotationDeg += 360.0;
  if(!validPlacementRotation(kind,it->rotationDeg)){if(error)*error="Rotation is not a supported section symmetry";return false;}
  if(std::abs(it->rotationDeg-before)<=tol::parallel)return true;
  const auto order=result->order;
  if(!rebuildManualPlacementAccounting(*result,error,profiles,sources))return false;
  result->order=order;
  ++candidate.contentRevision;
  project = std::move(candidate);
  return true;
}

double manualRotationStepDeg(CamProfileKind kind) {
  if(!canFlipPlacementZ(kind))return 0;
  return kind==CamProfileKind::Circle||kind==CamProfileKind::Square?90:180;
}
bool flipManualPlacement(LayerProject &project,const std::string &id,const std::string &pid,const std::map<std::string,CamProfile> &profiles,std::string *error,const std::map<std::string,CamPart> &sources) {
  auto candidate=project;LayerResult *result=nullptr;
  if(!editableManualResult(candidate,id,&result,error))return false;
  const auto p=std::find_if(result->placementItems.begin(),result->placementItems.end(),[&](const auto &v){return v.id==pid;});
  if(p==result->placementItems.end()||!profiles.contains(p->partId)){if(error)*error="Placement source profile is unavailable";return false;}
  if(!canFlipPlacementZ(profiles.at(p->partId).kind)){if(error)*error="End-for-end Z flip is unsupported for asymmetric open steel section";return false;}
  const auto order=result->order;p->flipZ=!p->flipZ;
  if(!rebuildManualPlacementAccounting(*result,error,profiles,sources))return false;
  result->order=order;++candidate.contentRevision;project=std::move(candidate);return true;
}

namespace {
const LayerPart *mergePart(const LayerProject &project, const std::string &id) {
  const auto it = std::find_if(project.parts.begin(), project.parts.end(),
                               [&](const auto &part) { return part.id == id; });
  return it == project.parts.end() ? nullptr : &*it;
}
const LayerBinding *mergeBinding(const LayerPart &part, const std::string &localId) {
  const auto it = std::find_if(part.contours.begin(), part.contours.end(),
                               [&](const auto &binding) { return binding.localId == localId; });
  return it == part.contours.end() ? nullptr : &*it;
}
const ResultPlacement *mergePlacement(const LayerResult &result, const std::string &id,
                                      std::size_t *index = nullptr) {
  const auto it = std::find_if(result.placementItems.begin(), result.placementItems.end(),
                               [&](const auto &placement) { return placement.id == id; });
  if (it == result.placementItems.end()) return nullptr;
  if (index) *index = static_cast<std::size_t>(std::distance(result.placementItems.begin(), it));
  return &*it;
}
std::string mergeId(const LayerResult &result) {
  for (std::size_t serial = 1;; ++serial) {
    const auto id = result.id + "-merge-" + std::to_string(serial);
    if (std::none_of(result.mergeGroups.begin(), result.mergeGroups.end(),
                     [&](const auto &group) { return group.id == id; })) return id;
  }
}
bool groupHasPlacement(const LayerResult &result, const std::string &placementId) {
  return std::any_of(result.mergeGroups.begin(), result.mergeGroups.end(), [&](const auto &group) {
    return std::find(group.placementIds.begin(), group.placementIds.end(), placementId) != group.placementIds.end();
  });
}
}

bool validateMergeGroups(const LayerProject &project, const LayerResult &result,
                         std::string *error, bool allowHistoricalStale) {
  const auto fail = [&](const std::string &message) {
    if (error) *error = message;
    return false;
  };
  if (result.mergeGroups.empty()) return true;
  const bool historical = allowHistoricalStale && !result.stale.empty();
  if (!result.stale.empty() && !historical)
    return fail("Result is stale; Merge metadata is not selectable");
  std::string placementError;
  if (!historical && !validPlacementIdentity(project, result, &placementError)) return fail(placementError);
  std::set<std::string> claimed;
  std::set<std::string> groupIds;
  for (const auto &group : result.mergeGroups) {
    if (group.id.empty() || !groupIds.insert(group.id).second) return fail("Merge group ID is missing or duplicate");
    if (group.placementIds.size() < 2) return fail("Merge group requires at least two placements");
    if (!std::all_of(group.placementIds.begin(), group.placementIds.end(),
                    [&](const auto &id) { return claimed.insert(id).second; }))
      return fail("Merge placement membership is duplicate");
    std::vector<std::size_t> indices;
    indices.reserve(group.placementIds.size());
    for (const auto &id : group.placementIds) {
      std::size_t index = 0;
      const auto *placement = mergePlacement(result, id, &index);
      if (!placement) return fail("Merge group references a missing placement");
      indices.push_back(index);
      const auto* part = mergePart(project, placement->partId);
      if (!part) return fail("Merge placement source is missing");
      if (!historical) {
        int starts = 0, ends = 0;
        for (const auto& contour : placement->contourIds) {
          const auto* binding = mergeBinding(*part, contour);
          if (!binding || binding->kind != ContourKind::Cutoff) continue;
          if (!binding->closed || !binding->planar) return fail("Merge cutoff must be closed and axial planar");
          if (binding->cutoffEnd == CutoffEnd::Start) ++starts;
          else if (binding->cutoffEnd == CutoffEnd::End) ++ends;
          else return fail("Merge cutoff has no unambiguous axial end");
        }
        if (starts != 1 || ends != 1) return fail("Merge requires exactly one start and one end cutoff per member");
      }
    }
    if (!std::is_sorted(indices.begin(), indices.end())) return fail("Merge members must follow stock order");
    for (std::size_t i = 1; i < indices.size(); ++i)
      if (indices[i] != indices[i - 1] + 1) return fail("Merge members must be contiguous");
    if (group.internalCutoffs.size() != 2 * (group.placementIds.size() - 1))
      return fail("Merge internal cutoff inventory is incomplete");
    std::map<std::string, ResultMergeSourceStamp> stamps;
    for (const auto &stamp : group.sourceStamps) {
      if (stamp.partId.empty() || !stamps.emplace(stamp.partId, stamp).second)
        return fail("Merge source stamp is duplicate or empty");
      const auto *part = mergePart(project, stamp.partId);
      if (!part || (!historical && (part->epoch != stamp.topologyEpoch || part->craftRevision != stamp.craftRevision)))
        return fail("Merge source stamp is stale");
    }
    std::set<std::string> expectedSources;
    for (const auto &id : group.placementIds) {
      const auto *placement = mergePlacement(result, id);
      expectedSources.insert(placement->partId);
    }
    if (stamps.size() != expectedSources.size()) return fail("Merge source stamp inventory is incomplete");
    for (const auto &id : expectedSources) if (!stamps.contains(id)) return fail("Merge source stamp owner is missing");
    std::set<std::string> refs;
    for (std::size_t i = 0; i + 1 < group.placementIds.size(); ++i) {
      const auto *left = mergePlacement(result, group.placementIds[i]);
      const auto *right = mergePlacement(result, group.placementIds[i + 1]);
      if (!left || !right) return fail("Merge member placement is missing");
      if (historical) {
        for (std::size_t side = 0; side < 2; ++side) {
          const auto* member = side == 0 ? left : right;
          const auto& ref = group.internalCutoffs[2*i+side];
          if (ref.placementId != member->id || ref.contour.partId != member->partId ||
              ref.contour.epoch != stamps.at(member->partId).topologyEpoch ||
              std::find(member->contourIds.begin(),member->contourIds.end(),ref.contour.localId) == member->contourIds.end() ||
              !refs.insert(ref.placementId+"/"+ref.contour.localId).second)
            return fail("Historical Merge boundary reference is unresolved or duplicate");
        }
        continue;
      }
      const auto *leftPart = mergePart(project, left->partId);
      const auto *rightPart = mergePart(project, right->partId);
      std::string leftEnd, rightStart;
      for (const auto &id : left->contourIds) {
        const auto *binding = mergeBinding(*leftPart, id);
        if (binding && binding->kind == ContourKind::Cutoff && binding->cutoffEnd == (left->flipZ ? CutoffEnd::Start : CutoffEnd::End)) {
          if (!binding->closed || !binding->planar || !leftEnd.empty()) return fail("Merge end cutoff is ambiguous or not closed");
          leftEnd = id;
        }
      }
      for (const auto &id : right->contourIds) {
        const auto *binding = mergeBinding(*rightPart, id);
        if (binding && binding->kind == ContourKind::Cutoff && binding->cutoffEnd == (right->flipZ ? CutoffEnd::End : CutoffEnd::Start)) {
          if (!binding->closed || !binding->planar || !rightStart.empty()) return fail("Merge start cutoff is ambiguous or not closed");
          rightStart = id;
        }
      }
      if (leftEnd.empty() || rightStart.empty()) return fail("Merge internal cutoff boundary is missing");
      const auto expectedLeft = ResultMergeBoundaryRef{left->id, {left->partId, leftPart->epoch, leftEnd}};
      const auto expectedRight = ResultMergeBoundaryRef{right->id, {right->partId, rightPart->epoch, rightStart}};
      const auto offset = 2 * i;
      if (group.internalCutoffs[offset] != expectedLeft || group.internalCutoffs[offset + 1] != expectedRight)
        return fail("Merge internal cutoff reference is unresolved or out of order");
      const auto leftKey = expectedLeft.placementId + "/" + expectedLeft.contour.partId + "/" + expectedLeft.contour.localId;
      const auto rightKey = expectedRight.placementId + "/" + expectedRight.contour.partId + "/" + expectedRight.contour.localId;
      if (!refs.insert(leftKey).second || !refs.insert(rightKey).second)
        return fail("Merge internal cutoff reference is duplicate");
    }
  }
  return true;
}

std::optional<MergeDraft> prepareManualMerge(const LayerProject &project,
                                             const std::string &resultId,
                                             const std::vector<std::string> &placementIds,
                                             std::string *error) {
  const auto fail = [&](const std::string &message) -> std::optional<MergeDraft> {
    if (error) *error = message;
    return std::nullopt;
  };
  const auto resultIt = std::find_if(project.results.begin(), project.results.end(),
                                     [&](const auto &result) { return result.id == resultId; });
  if (resultIt == project.results.end()) return fail("Result is not available");
  const auto &result = *resultIt;
  if (result.locked) return fail("Locked result cannot be merged");
  if (!result.stale.empty()) return fail("Result is stale; rebuild Nest first");
  if (placementIds.size() < 2) return fail("Select at least two contiguous placements");
  if (!result.stock || !validResultStock(*result.stock)) return fail("Result stock accounting is invalid");
  std::string placementError;
  if (!validPlacementIdentity(project, result, &placementError)) return fail(placementError);
  std::set<std::string> unique(placementIds.begin(), placementIds.end());
  if (unique.size() != placementIds.size()) return fail("Merge placement selection is duplicate");
  std::vector<std::size_t> indices;
  for (const auto &id : placementIds) {
    std::size_t index = 0;
    if (!mergePlacement(result, id, &index)) return fail("Merge placement is not available");
    indices.push_back(index);
    if (groupHasPlacement(result, id)) return fail("Placement is already part of a Merge group");
  }
  if (!std::is_sorted(indices.begin(), indices.end())) return fail("Merge members must follow stock order");
  for (std::size_t i = 1; i < indices.size(); ++i)
    if (indices[i] != indices[i - 1] + 1) return fail("Merge members must be contiguous");
  ResultMergeGroup group; group.id = mergeId(result); group.placementIds = placementIds; group.layerRevision = project.contentRevision;
  std::set<std::string> stamped;
  for (const auto &id : placementIds) {
    const auto *placement = mergePlacement(result, id);
    const auto *part = mergePart(project, placement->partId);
    if (!part) return fail("Merge source part is missing");
    if (!stamped.insert(part->id).second) continue;
    group.sourceStamps.push_back({part->id, part->epoch, part->craftRevision});
  }
  for (std::size_t i = 0; i + 1 < placementIds.size(); ++i) {
    const auto *left = mergePlacement(result, placementIds[i]);
    const auto *right = mergePlacement(result, placementIds[i + 1]);
    const auto *leftPart = mergePart(project, left->partId);
    const auto *rightPart = mergePart(project, right->partId);
    std::string leftEnd, rightStart;
    for (const auto &id : left->contourIds) {
      const auto *binding = mergeBinding(*leftPart, id);
      if (binding && binding->kind == ContourKind::Cutoff && binding->cutoffEnd == (left->flipZ ? CutoffEnd::Start : CutoffEnd::End)) {
        if (!binding->closed || !binding->planar || !leftEnd.empty()) return fail("Merge end cutoff is ambiguous or not closed");
        leftEnd = id;
      }
    }
    for (const auto &id : right->contourIds) {
      const auto *binding = mergeBinding(*rightPart, id);
      if (binding && binding->kind == ContourKind::Cutoff && binding->cutoffEnd == (right->flipZ ? CutoffEnd::End : CutoffEnd::Start)) {
        if (!binding->closed || !binding->planar || !rightStart.empty()) return fail("Merge start cutoff is ambiguous or not closed");
        rightStart = id;
      }
    }
    if (leftEnd.empty() || rightStart.empty()) return fail("Merge requires one closed start and end cutoff at each join");
    group.internalCutoffs.push_back({left->id, {left->partId, leftPart->epoch, leftEnd}});
    group.internalCutoffs.push_back({right->id, {right->partId, rightPart->epoch, rightStart}});
  }
  auto candidate = result;
  candidate.mergeGroups.push_back(group);
  std::string validation;
  if (!validateMergeGroups(project, candidate, &validation)) return fail(validation);
  return MergeDraft{{project.generation, project.contentRevision, resultId}, std::move(group)};
}

bool commitManualMerge(LayerProject &project, const MergeDraft &draft, std::string *error) {
  const auto fail = [&](const std::string &message) { if (error) *error = message; return false; };
  if (draft.token.generation != project.generation || draft.token.revision != project.contentRevision)
    return fail("Context changed - Merge draft is stale");
  auto candidate = project;
  const auto resultIt = std::find_if(candidate.results.begin(), candidate.results.end(),
                                     [&](const auto &result) { return result.id == draft.token.resultId; });
  if (resultIt == candidate.results.end()) return fail("Result is not available");
  if (resultIt->locked || !resultIt->stale.empty()) return fail("Result is locked or stale");
  if (groupHasPlacement(*resultIt, draft.group.placementIds.empty() ? std::string() : draft.group.placementIds.front()))
    return fail("Placement is already part of a Merge group");
  resultIt->mergeGroups.push_back(draft.group);
  std::string validation;
  if (!validateMergeGroups(candidate, *resultIt, &validation)) return fail(validation);
  if (candidate.contentRevision == std::numeric_limits<std::uint64_t>::max()) return fail("Project revision capacity reached");
  ++candidate.contentRevision;
  project = std::move(candidate);
  return true;
}

bool applyAutoMerge(LayerProject &project,const std::string &currentResultId,
                    const AutoMergeRequest &request,std::string *error,
                    const std::map<std::string,CamPart> &sources) {
  const auto fail=[&](const std::string &message){if(error)*error=message;return false;};
  if(request.scope!=AutoMergeScope::CurrentResult&&request.scope!=AutoMergeScope::AllResults)
    return fail("Invalid Auto merge scope");
  if((request.mergeInTail&&(!std::isfinite(request.tailThresholdMm)||request.tailThresholdMm<=0))||
     (request.mergeShortParts&&(!std::isfinite(request.minPartLengthMm)||request.minPartLengthMm<=0)))
    return fail("Auto merge thresholds must be positive finite numbers");
  if(request.changeCutoffLayer) {
    if(request.cutoffLayerId.empty()||
       std::none_of(project.layers.begin(),project.layers.end(),[&](const auto &l){return l.id==request.cutoffLayerId;}))
      return fail("Auto merge target cutoff layer is invalid");
  }
  if(request.autoMicrojoint) {
    if(!std::isfinite(request.microjointSizeMm)||request.microjointSizeMm<=0||request.microjointSizeMm>50.0)
      return fail("Auto merge microjoint size must be positive and at most 50 mm");
    if(request.microjointByInterval) {
      if(!std::isfinite(request.microjointIntervalMm)||request.microjointIntervalMm<=0)
        return fail("Auto merge microjoint interval must be positive");
    } else if(request.microjointCount<1||request.microjointCount>64) {
      return fail("Auto merge microjoint count must be 1 to 64");
    }
  }
  if(project.contentRevision==std::numeric_limits<std::uint64_t>::max())return fail("Project revision capacity reached");
  auto candidate=project;bool changed=false,existingTail=false,foundCurrent=false;
  for(auto &result:candidate.results) {
    if(request.scope==AutoMergeScope::CurrentResult&&result.id!=currentResultId)continue;
    foundCurrent=true;
    const auto state=checkResultAction(candidate,result.id,ResultAction::Sort);
    if(!state.allowed||result.placementItems.size()<2) {
      if(request.scope==AutoMergeScope::CurrentResult)return fail(state.allowed?"At least two placements are required":state.reason);
      continue;
    }
    const auto supported=[&](const ResultPlacement &p) {
      const auto *part=mergePart(candidate,p.partId);if(!part)return false;
      const CamPart *source=nullptr;
      if(!sources.empty()) {
        const auto found=sources.find(p.partId);if(found==sources.end())return false;source=&found->second;
        const auto &profile=source->profile;
        if(camIsOpenProfile(profile)||!validPlacementRotation(profile.kind,p.rotationDeg)||(p.flipZ&&!canFlipPlacementZ(profile.kind)))return false;
        for(double angle:{profile.beginMiterDeg,profile.endMiterDeg,profile.beginBevelDeg,profile.endBevelDeg})
          if(!std::isfinite(angle)||std::abs(angle)>tol::angleDeg)return false;
      }
      int starts=0,ends=0;
      for(const auto &id:p.contourIds) {
        const auto *binding=mergeBinding(*part,id);if(!binding||binding->kind!=ContourKind::Cutoff)continue;
        if(!binding->closed||!binding->planar)return false;
        if(binding->cutoffEnd==CutoffEnd::Start)++starts;else if(binding->cutoffEnd==CutoffEnd::End)++ends;else return false;
        if(source) {
          const auto contour=std::find_if(source->contours.begin(),source->contours.end(),[&](const auto &c){return c.ref.localId==id;});
          if(contour==source->contours.end()||!contour->enabled)return false;
          const auto craft=source->craft.contours.find(id);
          if(craft!=source->craft.contours.end()&&craft->second.move)return false;
        }
      }
      return starts==1&&ends==1;
    };
    std::vector<std::string> run;
    const auto flush=[&]() {
      if(run.size()>=2) {
        auto draft=prepareManualMerge(candidate,result.id,run,error);if(!draft)return false;
        draft->group.changeCutoffLayer=request.changeCutoffLayer;
        draft->group.cutoffLayerId=request.changeCutoffLayer?request.cutoffLayerId:std::string{};
        draft->group.autoMicrojoint=request.autoMicrojoint;
        draft->group.microjointByInterval=request.microjointByInterval;
        draft->group.microjointCount=request.microjointCount;
        draft->group.microjointIntervalMm=request.microjointIntervalMm;
        draft->group.microjointSizeMm=request.microjointSizeMm;
        result.mergeGroups.push_back(std::move(draft->group));changed=true;
      }
      run.clear();return true;
    };
    for(const auto &p:result.placementItems) {
      const bool tail=request.mergeInTail&&p.offsetMm+p.lengthMm>=result.stock->usedSpanMm-request.tailThresholdMm-tol::coincident;
      const bool qualifies=tail||(request.mergeShortParts&&p.lengthMm<request.minPartLengthMm);
      const bool grouped=groupHasPlacement(result,p.id);existingTail|=tail&&grouped;
      if(qualifies&&!grouped&&supported(p))run.push_back(p.id);
      else if(!flush())return false;
    }
    if(!flush())return false;
  }
  if(!foundCurrent&&request.scope==AutoMergeScope::CurrentResult)return fail("Result is not available");
  if(!changed)return fail(existingTail?"Tail merge failed: exist merged parts in tail":"No eligible contiguous placements matched Auto merge thresholds");
  ++candidate.contentRevision;project=std::move(candidate);return true;
}

ResultActionState checkResultAction(const LayerProject &project,
                                    const std::string &resultId,
                                    ResultAction action) {
  const auto result = std::find_if(project.results.begin(), project.results.end(),
      [&](const auto &item) { return item.id == resultId; });
  if (result == project.results.end()) return {false, "Result is not available"};
  std::string placementError;
  if(!validPlacementIdentity(project,*result,&placementError))return {false,placementError};
  if(result->stock && !validResultStock(*result->stock))
    return {false,"Result stock accounting is invalid"};
  for (const auto &partId : result->partIds)
    if (std::none_of(project.parts.begin(), project.parts.end(),
                     [&](const auto &part) { return part.id == partId; }))
      return {false, "Result references a missing source part"};
  if (!result->stale.empty())
    return {false, "Result is stale; rebuild Nest first"};
  if ((action == ResultAction::Nest || action == ResultAction::Sort) && result->locked)
    return {false, "Locked result cannot be replaced or reordered"};
  if ((action == ResultAction::Sort || action == ResultAction::Export || action == ResultAction::Playback) &&
      (result->placements <= 0 || result->order.empty()))
    return {false, "Result has no non-empty placement order"};
  return {true, "Ready"};
}

std::optional<ResultExportSummary> buildResultExportSummary(
    const LayerProject &project, ResultScope scope,
    const std::string &currentResultId,
    const std::vector<std::string> &selectedResultIds,
    std::string *error) {
  const auto fail = [&](const std::string &message)
      -> std::optional<ResultExportSummary> {
    if (error) *error = message;
    return std::nullopt;
  };

  std::vector<std::string> ids;
  switch (scope) {
  case ResultScope::Current:
    if (currentResultId.empty()) return fail("No current result selected");
    ids.push_back(currentResultId);
    break;
  case ResultScope::Selected:
    ids = selectedResultIds;
    if (ids.empty()) return fail("No results selected for export");
    break;
  case ResultScope::All:
    for (const auto &result : project.results) ids.push_back(result.id);
    if (ids.empty()) return fail("No nesting results available");
    break;
  }

  std::set<std::string> unique;
  ResultExportSummary summary;
  summary.scope = scope;
  for (const auto &id : ids) {
    if (!unique.insert(id).second)
      return fail("Export scope contains a duplicate result");
    const auto state = checkResultAction(project, id, ResultAction::Export);
    if (!state.allowed) return fail(state.reason);
    const auto result = std::find_if(project.results.begin(), project.results.end(),
        [&](const auto &item) { return item.id == id; });
    // checkResultAction found the result, so this is a defensive invariant.
    if (result == project.results.end()) return fail("Result is not available");
    if (!result->mergeGroups.empty())
      return fail("Grouped Result export is unsupported until a machine-neutral Merge capability is approved");
    summary.resultIds.push_back(id);
    summary.placements += result->placements;
    summary.order.insert(summary.order.end(), result->order.begin(), result->order.end());
  }
  return summary;
}

std::optional<ResultPlaybackPlan> buildResultPlaybackPlan(
    const LayerProject &project, const std::string &resultId,
    std::string *error) {
  const auto state = checkResultAction(project, resultId, ResultAction::Playback);
  if (!state.allowed) {
    if (error) *error = state.reason;
    return std::nullopt;
  }
  const auto result = std::find_if(project.results.begin(), project.results.end(),
      [&](const auto &item) { return item.id == resultId; });
  if (result == project.results.end()) {
    if (error) *error = "Result is not available";
    return std::nullopt;
  }
  return ResultPlaybackPlan{resultId, result->order};
}

bool applyManualSort(LayerProject &project, const std::string &resultId,
                     const std::vector<std::string> &order, std::string *error) {
  const auto fail = [&](const std::string &message) {
    if (error) *error = message;
    return false;
  };
  const auto state = checkResultAction(project, resultId, ResultAction::Sort);
  if (!state.allowed) return fail(state.reason);
  auto result = std::find_if(project.results.begin(), project.results.end(),
      [&](const auto &item) { return item.id == resultId; });
  auto sortedCanonical = result->order, sortedOrder = order;
  std::sort(sortedCanonical.begin(), sortedCanonical.end());
  std::sort(sortedOrder.begin(), sortedOrder.end());
  if (order.size() != result->order.size() || sortedOrder != sortedCanonical)
    return fail("Sort order must be a permutation of the current result order");
  if (order == result->order) return true;
  if (project.contentRevision == std::numeric_limits<std::uint64_t>::max())
    return fail("Project revision capacity reached");
  result->order = order;
  ++project.contentRevision;
  return true;
}
} // namespace ltc
