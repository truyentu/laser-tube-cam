#include "cam_job_consumer.h"
#include "cam_job_assembly.h"
#include "cam_job_checks.h"
#include "cam_path_sampling.h"
#include <core/tolerances.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <numbers>
namespace ltc {
namespace {
using Out=Result<std::vector<CamEvaluatedPoint>,CamPathError>;
using Counts=Result<std::size_t,CamPathError>;
struct Index {
    std::map<PartId,const CamSourcePaths *> sources;
    std::map<PartId,const JobSourceProvenance *> provenances;
    std::map<ContourRef,const CamContourPath *> paths;
};
Index indexJob(const CamJob &job) {
    Index index;
    for(const auto &src:job.sources)index.provenances.emplace(src.captured.partId,&src.captured);
    for(const auto &s:job.paths) {
        index.sources.emplace(s.partId,&s);
        for(const auto &p:s.paths)index.paths.emplace(p.contour,&p);
    }
    return index;
}
Counts expansion(const CamJob &job,const Index &index,std::size_t limit) {
    std::size_t total=0;
    for(const auto &r:job.results) {
        std::size_t perRepeat=0;
        for(const auto &entry:r.order) {
            const auto &p=*index.paths.at(entry.contour);
            const auto &profile=index.sources.at(entry.contour.partId)->profile;
            for(const auto &s:p.segments) {
                if(perRepeat >= limit)return Counts::err({CamPathIssue::LimitExceeded,"/job/results","Consumer sample expansion budget exceeded"});
                const auto n=countCamSegmentSamples(profile,s,p.intent,limit-perRepeat);
                if(n.isErr())return Counts::err(n.error());
                perRepeat+=n.value();
            }
        }
        const auto repeats=static_cast<std::size_t>(r.stock->repeats);
        if(perRepeat>(limit-total)/repeats)
            return Counts::err({CamPathIssue::LimitExceeded,"/job/results","Consumer sample expansion budget exceeded"});
        total+=perRepeat*repeats;
    }
    return Counts::ok(total);
}
Vec3 rotateX(Vec3 v,double deg) {
    const double a=deg*std::numbers::pi/180,c=std::cos(a),s=std::sin(a);
    return {v.x,v.y*c-v.z*s,v.y*s+v.z*c};
}
double interpolateVectorAngleDeg(const ContourVectorProfile &prof,bool closed,double ratio) {
    if(prof.nodes.empty())return 0.0;
    if(prof.nodes.size()==1)return prof.nodes.front().angleDeg;
    const double t=std::clamp(ratio,0.0,1.0);
    for(std::size_t i=0;i+1<prof.nodes.size();++i) {
        const auto &a=prof.nodes[i],&b=prof.nodes[i+1];
        if(t>=a.sRatio-1e-9&&t<=b.sRatio+1e-9) {
            const double span=std::max(1e-9,b.sRatio-a.sRatio);
            const double u=std::clamp((t-a.sRatio)/span,0.0,1.0);
            const double diff=std::remainder(b.angleDeg-a.angleDeg,360.0);
            return a.angleDeg+u*diff;
        }
    }
    if(closed) {
        const auto &last=prof.nodes.back(),&first=prof.nodes.front();
        const double span=std::max(1e-9,(1.0-last.sRatio)+first.sRatio);
        const double u=(t>=last.sRatio)?(t-last.sRatio)/span:(1.0-last.sRatio+t)/span;
        const double diff=std::remainder(first.angleDeg-last.angleDeg,360.0);
        return last.angleDeg+std::clamp(u,0.0,1.0)*diff;
    }
    return t<prof.nodes.front().sRatio?prof.nodes.front().angleDeg:prof.nodes.back().angleDeg;
}
Result<bool,CamPathError> appendContour(std::vector<CamEvaluatedPoint> &out,const CamResult &result,
    int repeat,const ResultPlacement &placement,const CamContourPath &path,const CamProfile &profile,
    const ContourVectorProfile *vecProf,bool omitLeads=false) {
    std::vector<ContourVectorNode> sortedVecNodes;
    if(vecProf&&!vecProf->nodes.empty()) {
        sortedVecNodes=vecProf->nodes;
        std::sort(sortedVecNodes.begin(),sortedVecNodes.end(),[](const auto &a,const auto &b){return a.sRatio<b.sRatio;});
    }
    for(const auto &s:path.segments) {
        if(omitLeads&&(s.role==CamPathRole::LeadIn||s.role==CamPathRole::LeadOut))continue;
        const auto sampled=sampleCamSegment(profile,s,path.intent,jobdetail::expansionLimit);
        if(sampled.isErr())return Result<bool,CamPathError>::err(sampled.error());
        const bool isCutRole=(s.role==CamPathRole::Cut||s.role==CamPathRole::Engrave);
        std::optional<Vec3> segFixedNormal;
        if(isCutRole) {
            if(s.sourceKey.find(":pcinorm_v+")!=std::string::npos) segFixedNormal=Vec3{0.0,1.0,0.0};
            else if(s.sourceKey.find(":pcinorm_v-")!=std::string::npos) segFixedNormal=Vec3{0.0,-1.0,0.0};
            else if(s.sourceKey.find(":pcinorm_h+")!=std::string::npos) segFixedNormal=Vec3{0.0,0.0,1.0};
            else if(s.sourceKey.find(":pcinorm_h-")!=std::string::npos) segFixedNormal=Vec3{0.0,0.0,-1.0};
            else if(const auto apos=s.sourceKey.find(":pcinorm_a="); apos!=std::string::npos) {
                const std::size_t vs=apos+11;
                const std::size_t ve=s.sourceKey.find(':',vs);
                const std::string sub=s.sourceKey.substr(vs,ve==std::string::npos?std::string::npos:(ve-vs));
                try {
                    const double rad=(std::stod(sub)*1e-3)*std::numbers::pi/180.0;
                    segFixedNormal=Vec3{0.0,std::cos(rad),std::sin(rad)};
                } catch(...) {}
            }
        }
        for(const auto &local:sampled.value().nodes) {
            auto localPosition=local.position,localNormal=local.normal;
            double localADeg=local.aDeg;
            if(segFixedNormal) {
                localNormal=*segFixedNormal;
                localADeg=std::atan2(localNormal.z,localNormal.y)*180.0/std::numbers::pi;
            } else if(!sortedVecNodes.empty()&&isCutRole) {
                ContourVectorProfile sortedProf=*vecProf;
                sortedProf.nodes=sortedVecNodes;
                if(camIsOpenProfile(profile)) {
                    localNormal=evaluateOpenProfileVectorNormal(profile,sortedProf,localPosition,localNormal);
                    localADeg=std::atan2(localNormal.z,localNormal.y)*180.0/std::numbers::pi;
                } else {
                    double ratio=std::fmod(local.aDeg/360.0,1.0);
                    if(ratio<0.0)ratio+=1.0;
                    const double deg=interpolateVectorAngleDeg(sortedProf,true,ratio);
                    const double rad=deg*std::numbers::pi/180.0;
                    localNormal={0.0,std::cos(rad),std::sin(rad)};
                    localADeg=std::atan2(localNormal.z,localNormal.y)*180.0/std::numbers::pi;
                }
            }
            if(placement.flipZ) {localPosition={placement.lengthMm-localPosition.x,-localPosition.y,localPosition.z};localNormal={-localNormal.x,-localNormal.y,localNormal.z};}
            auto position=rotateX(localPosition,placement.rotationDeg);
            position.x+=placement.offsetMm;
            const auto normal=rotateX(localNormal,placement.rotationDeg);
            // Rectangle chart traverses its perimeter opposite to physical
            // R_X; symmetry rotations preserve that chart's winding law.
            const auto shift=(profile.kind==CamProfileKind::Circle || profile.kind==CamProfileKind::Ellipse || camIsOpenProfile(profile))?placement.rotationDeg:-placement.rotationDeg;
            const double angle=placement.flipZ?180-localADeg:localADeg;
            out.push_back({result.id,repeat,placement.id,path.contour,s.role,position,normal,angle+shift});
        }
    }
    return Result<bool,CamPathError>::ok(true);
}
double pointSegDistSq(const Vec3 &p,const Vec3 &a,const Vec3 &b) {
    const Vec3 ab=b-a;
    const double l2=ab.dot(ab);
    if(l2<=1e-18)return (p-a).dot(p-a);
    const double t=std::clamp((p-a).dot(ab)/l2,0.0,1.0);
    const Vec3 q=a+ab*t;
    return (p-q).dot(p-q);
}
double distToPolyline(const Vec3 &p,const std::vector<Vec3> &poly) {
    if(poly.empty())return std::numeric_limits<double>::infinity();
    if(poly.size()==1)return (p-poly.front()).length();
    double best=std::numeric_limits<double>::infinity();
    for(std::size_t i=0;i+1<poly.size();++i)best=std::min(best,pointSegDistSq(p,poly[i],poly[i+1]));
    return std::sqrt(best);
}
std::vector<std::string> facingCutoffLocalIds(const JobSourceProvenance *prov,const ResultPlacement &pl,bool rightFacingOnStock) {
    std::vector<std::string> out;
    if(!prov)return out;
    const CutoffEnd wanted=rightFacingOnStock?(pl.flipZ?CutoffEnd::Start:CutoffEnd::End):(pl.flipZ?CutoffEnd::End:CutoffEnd::Start);
    for(const auto &c:prov->contours) {
        if(c.enabled&&c.kind==ContourKind::Cutoff&&c.cutoffEnd==wanted&&
           std::find(pl.contourIds.begin(),pl.contourIds.end(),c.ref.localId)!=pl.contourIds.end())
            out.push_back(c.ref.localId);
    }
    return out;
}
}
Result<std::size_t,CamPathError> countCamJobSamples(const CamJob &job,std::size_t maxSamples) {
    const auto valid=validateCamJob(job); if(valid.isErr())return Counts::err(valid.error());
    const auto raw=expansion(job,indexJob(job),std::min(maxSamples,jobdetail::expansionLimit));
    if(raw.isErr())return raw;
    const bool anyCoEdge=std::any_of(job.results.begin(),job.results.end(),[](const auto &r){
        return std::any_of(r.placementItems.begin(),r.placementItems.end(),[](const auto &p){return p.coEdgeWithPrev||p.islandCoEdgeWithPrev;});
    });
    if(!anyCoEdge)return raw;
    const auto eval=evaluateCamJob(job,maxSamples);
    if(eval.isErr())return Counts::err(eval.error());
    return Counts::ok(eval.value().size());
}
Result<std::vector<CamEvaluatedPoint>,CamPathError> evaluateCamJob(const CamJob &job,std::size_t maxSamples) {
    const auto valid=validateCamJob(job); if(valid.isErr())return Out::err(valid.error());
    const auto index=indexJob(job);
    const auto count=expansion(job,index,std::min(maxSamples,jobdetail::expansionLimit));
    if(count.isErr())return Out::err(count.error());
    std::vector<CamEvaluatedPoint> points; points.reserve(count.value());
    for(const auto &r:job.results) {
        std::map<std::string,std::size_t> placementIdx;
        for(std::size_t j=0;j<r.placementItems.size();++j)placementIdx.emplace(r.placementItems[j].id,j);
        for(int repeat=0;repeat<r.stock->repeats;++repeat)for(const auto &entry:r.order) {
            const std::size_t pIdx=placementIdx.at(entry.placementId);
            const auto &pl=r.placementItems[pIdx];
            const JobSourceProvenance *currProv=index.provenances.contains(entry.contour.partId)?index.provenances.at(entry.contour.partId):nullptr;
            if(pIdx>0&&(pl.coEdgeWithPrev||pl.islandCoEdgeWithPrev)) {
                const auto currStartIds=facingCutoffLocalIds(currProv,pl,false);
                if(std::find(currStartIds.begin(),currStartIds.end(),entry.contour.localId)!=currStartIds.end()) {
                    if(pl.coEdgeWithPrev) {
                        // Identical shared cutoff is cut once by prev's facing end cutoff(s).
                        continue;
                    }
                    // Island co-edge: emit only non-overlapping residual island samples (zero double-cut!)
                    const auto &prevPl=r.placementItems[pIdx-1];
                    const JobSourceProvenance *prevProv=index.provenances.contains(prevPl.partId)?index.provenances.at(prevPl.partId):nullptr;
                    const auto prevEndIds=facingCutoffLocalIds(prevProv,prevPl,true);
                    const auto &currPath=*index.paths.at(entry.contour);
                    std::vector<CamEvaluatedPoint> currEval;
                    const ContourVectorProfile *currVec=(currProv&&currProv->contourVectors)?&*currProv->contourVectors:nullptr;
                    const auto okCurr=appendContour(currEval,r,repeat,pl,currPath,index.sources.at(entry.contour.partId)->profile,currVec);
                    if(okCurr.isErr())return Out::err(okCurr.error());
                    std::vector<std::vector<Vec3>> prevPolys;
                    if(!prevEndIds.empty()&&prevProv) {
                        const ContourVectorProfile *prevVec=prevProv->contourVectors?&*prevProv->contourVectors:nullptr;
                        for(const auto &prevEndId : prevEndIds) {
                            const ContourRef prevRef{prevPl.partId,prevProv->topologyEpoch,prevEndId};
                            if(!index.paths.contains(prevRef))continue;
                            std::vector<CamEvaluatedPoint> prevEval;
                            const auto okPrev=appendContour(prevEval,r,repeat,prevPl,*index.paths.at(prevRef),index.sources.at(prevPl.partId)->profile,prevVec);
                            if(okPrev.isErr())return Out::err(okPrev.error());
                            std::vector<Vec3> poly;
                            poly.reserve(prevEval.size());
                            for(const auto &pt:prevEval)if(pt.role==CamPathRole::Cut||pt.role==CamPathRole::Engrave)poly.push_back(pt.position);
                            if(poly.size()>=2)prevPolys.push_back(std::move(poly));
                        }
                    }
                    if(!prevPolys.empty()) {
                        const auto minDistToAnyPrev=[&](const Vec3 &pos){
                            double best=std::numeric_limits<double>::infinity();
                            for(const auto &poly:prevPolys)best=std::min(best,distToPolyline(pos,poly));
                            return best;
                        };
                        const double islandTol = std::max(0.08, r.stock ? r.stock->coEdgeAccuracy.islandCoEdgeAccuracyMm : 0.08);
                        std::vector<std::vector<CamEvaluatedPoint>> runs;
                        for(const auto &pt:currEval) {
                            if(pt.role!=CamPathRole::Cut&&pt.role!=CamPathRole::Engrave&&pt.role!=CamPathRole::MicrojointGap)continue; // leads on shared cutoff omitted cleanly
                            if(minDistToAnyPrev(pt.position)<=islandTol) {
                                if(!runs.empty()&&!runs.back().empty())runs.emplace_back();
                                continue;
                            }
                            if(runs.empty())runs.emplace_back();
                            runs.back().push_back(pt);
                        }
                        for(auto &run:runs) {
                            while(!run.empty()&&run.front().role==CamPathRole::MicrojointGap)run.erase(run.begin());
                            while(!run.empty()&&run.back().role==CamPathRole::MicrojointGap)run.pop_back();
                        }
                        std::erase_if(runs,[](const auto &v){return v.empty();});
                        if(currPath.closed&&runs.size()>=2&&(runs.back().back().position-runs.front().front().position).length()<=0.25) {
                            auto merged=runs.back();
                            merged.insert(merged.end(),runs.front().begin()+1,runs.front().end());
                            runs.front()=std::move(merged);
                            runs.pop_back();
                        }
                        if(pl.islandToolpath==IslandToolpathMode::TripleCut&&!runs.empty()) {
                            while(runs.size()<3) {
                                std::size_t longestIdx=0;double longestLen=0.0;
                                for(std::size_t k=0;k<runs.size();++k) {
                                    double l=0.0;
                                    for(std::size_t m=0;m+1<runs[k].size();++m)
                                        l+=(runs[k][m+1].position-runs[k][m].position).length();
                                    if(l>longestLen){longestLen=l;longestIdx=k;}
                                }
                                if(runs[longestIdx].size()<3||longestLen<2.0)break;
                                std::size_t mid=runs[longestIdx].size()/2;
                                while(mid+1<runs[longestIdx].size()&&runs[longestIdx][mid].role==CamPathRole::MicrojointGap)++mid;
                                if(runs[longestIdx][mid].role==CamPathRole::MicrojointGap) {
                                    mid=runs[longestIdx].size()/2;
                                    while(mid>1&&runs[longestIdx][mid].role==CamPathRole::MicrojointGap)--mid;
                                }
                                if(mid==0||mid+1>=runs[longestIdx].size()||runs[longestIdx][mid].role==CamPathRole::MicrojointGap)break;
                                std::vector<CamEvaluatedPoint> firstHalf(runs[longestIdx].begin(),runs[longestIdx].begin()+mid+1);
                                std::vector<CamEvaluatedPoint> secondHalf(runs[longestIdx].begin()+mid,runs[longestIdx].end());
                                // Relieve enclosed scrap tab from opposite ends toward center on second half
                                std::reverse(secondHalf.begin(),secondHalf.end());
                                runs[longestIdx]=std::move(firstHalf);
                                runs.insert(runs.begin()+longestIdx+1,std::move(secondHalf));
                            }
                            for(const auto &run:runs)points.insert(points.end(),run.begin(),run.end());
                        } else if(pl.islandToolpath==IslandToolpathMode::ChainingCut&&runs.size()>=2) {
                            Vec3 cursor=prevPolys.back().back();
                            std::vector<bool> used(runs.size(),false);
                            for(std::size_t s=0;s<runs.size();++s) {
                                std::size_t best=0;bool rev=false;double bestD=std::numeric_limits<double>::infinity();
                                for(std::size_t k=0;k<runs.size();++k) {
                                    if(used[k])continue;
                                    const double df=(runs[k].front().position-cursor).length();
                                    const double db=(runs[k].back().position-cursor).length();
                                    if(df<bestD){bestD=df;best=k;rev=false;}
                                    if(db<bestD){bestD=db;best=k;rev=true;}
                                }
                                used[best]=true;
                                auto chosen=runs[best];
                                if(rev)std::reverse(chosen.begin(),chosen.end());
                                cursor=chosen.back().position;
                                points.insert(points.end(),chosen.begin(),chosen.end());
                            }
                        } else {
                            for(const auto &run:runs)points.insert(points.end(),run.begin(),run.end());
                        }
                    } else {
                        points.insert(points.end(),currEval.begin(),currEval.end());
                    }
                    continue;
                }
            }
            const auto &path=*index.paths.at(entry.contour);
            const auto &profile=index.sources.at(entry.contour.partId)->profile;
            const ContourVectorProfile *vecProf=(currProv&&currProv->contourVectors)?&*currProv->contourVectors:nullptr;
            bool omitSharedRightLeads=false;
            if(pIdx+1<r.placementItems.size()&&(r.placementItems[pIdx+1].coEdgeWithPrev||r.placementItems[pIdx+1].islandCoEdgeWithPrev)) {
                const auto currRightIds=facingCutoffLocalIds(currProv,pl,true);
                omitSharedRightLeads=(std::find(currRightIds.begin(),currRightIds.end(),entry.contour.localId)!=currRightIds.end());
            }
            const auto appended=appendContour(points,r,repeat,pl,path,profile,vecProf,omitSharedRightLeads);
            if(appended.isErr())return Out::err(appended.error());
        }
    }
    return Out::ok(std::move(points));
}
}
