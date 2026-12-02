#include "CamJobCodec.h"
#include <core/cam_job_assembly.h>
#include <core/cam_job_consumer.h>
#include <core/cam_path_validation.h>
#include <core/cam_ids.h>
#include <algorithm>
#include <map>
#include <set>

namespace ltc::io {
namespace {
[[noreturn]] void fail(LtcpErrorCode code,const std::string &path,const char *message) {
    throw LtcpError(code,path,message);
}
template<class T> void unique(std::set<T> &seen,const T &value,const std::string &path) {
    if(!seen.insert(value).second)fail(LtcpErrorCode::DuplicateId,path,"Duplicate identity");
}
void charge(std::size_t &count,std::size_t added,std::size_t limit,const std::string &path) {
    if(added>limit-std::min(count,limit))fail(LtcpErrorCode::LimitExceeded,path,"Collection budget exceeded");
    count+=added;
}
std::string corePointer(const CamJob &job,const std::string &path) {
    if(path=="/job/project/id")return "/job/projectId";
    if(path.starts_with("/job/parts/")) {
        const auto tail=path.substr(11); const auto end=tail.find('/');
        const auto suffix=end==std::string::npos?"":tail.substr(end);
        if(suffix=="/source/kind")return "/job/sources/"+tail.substr(0,end)+"/kind";
        if(suffix=="/demand") {
            const auto &partId=job.sources.at(std::stoull(tail.substr(0,end))).captured.partId;
            for(std::size_t i=0;i<job.paths.size();++i)if(job.paths[i].partId==partId)
                return "/job/paths/"+std::to_string(i)+"/stamp/demand";
        }
        return "/job/sources/"+tail.substr(0,end)+"/captured"+(suffix=="/id"?"/partId":suffix);
    }
    return path;
}
void coreError(const CamJob &job,const CamPathError &error) {
    auto code=LtcpErrorCode::InvalidValue;
    if(error.code==CamPathIssue::LimitExceeded)code=LtcpErrorCode::LimitExceeded;
    if(error.code==CamPathIssue::StaleInput)code=LtcpErrorCode::StaleResults;
    if(error.code==CamPathIssue::MissingPath)code=LtcpErrorCode::MissingField;
    if(error.code==CamPathIssue::UnsupportedProducer)code=LtcpErrorCode::UnsupportedCapability;
    throw LtcpError(code,corePointer(job,error.path),error.message);
}
void identities(const CamJob &job) {
    std::set<PartId> sources,pathIds; std::set<LayerId> layers; std::set<ResultId> results;
    for(std::size_t i=0;i<job.sources.size();++i) {
        const auto &source=job.sources[i].captured;
        const auto path="/job/sources/"+std::to_string(i)+"/captured";
        unique(sources,source.partId,path+"/partId");
        std::set<ContourRef> contours;
        for(std::size_t n=0;n<source.contours.size();++n)
            unique(contours,source.contours[n].ref,path+"/contours/"+std::to_string(n));
    }
    for(std::size_t i=0;i<job.layers.size();++i)unique(layers,job.layers[i].id,"/job/layers/"+std::to_string(i)+"/id");
    for(std::size_t i=0;i<job.paths.size();++i) {
        const auto path="/job/paths/"+std::to_string(i);
        unique(pathIds,job.paths[i].partId,path+"/partId");
        if(!sources.contains(job.paths[i].partId))fail(LtcpErrorCode::DanglingReference,path+"/partId","Missing source");
        std::set<ContourRef> contours;
        for(std::size_t n=0;n<job.paths[i].paths.size();++n)
            unique(contours,job.paths[i].paths[n].contour,path+"/paths/"+std::to_string(n)+"/contour");
    }
    for(std::size_t i=0;i<job.results.size();++i)unique(results,job.results[i].id,"/job/results/"+std::to_string(i)+"/id");
}
void orderReferences(const CamJob &job) {
    std::map<PartId,const JobSourceProvenance *> sources;
    for(const auto &s:job.sources)sources.emplace(s.captured.partId,&s.captured);
    for(std::size_t i=0;i<job.results.size();++i) {
        const auto &r=job.results[i]; const auto path="/job/results/"+std::to_string(i);
        std::set<CamOrderEntry> expected,seen; std::set<std::string> placements;
        if(!r.staleReasons.empty())fail(LtcpErrorCode::StaleResults,path+"/staleReasons","Selected result is stale");
        for(std::size_t n=0;n<r.placementItems.size();++n) {
            const auto &p=r.placementItems[n]; const auto field=path+"/placements/"+std::to_string(n);
            unique(placements,p.id,field+"/id");
            if(!sources.contains(p.partId))fail(LtcpErrorCode::DanglingReference,field+"/partId","Missing placement source");
            for(const auto &id:p.contourIds)expected.insert({p.id,{p.partId,sources.at(p.partId)->topologyEpoch,id}});
        }
        for(std::size_t n=0;n<r.order.size();++n) {
            const auto field=path+"/order/"+std::to_string(n);
            if(!expected.contains(r.order[n]))fail(LtcpErrorCode::DanglingReference,field,"Order is not a qualified placement reference");
            unique(seen,r.order[n],field);
        }
        if(seen!=expected)fail(LtcpErrorCode::InvalidValue,path+"/order","Order is not a complete permutation");
    }
}
void curveChecks(const CamJob &job,const LtcpLimits &limits) {
    std::size_t segments=0,nodes=0;
    for(std::size_t i=0;i<job.paths.size();++i) {
        const auto &source=job.paths[i]; const auto path="/job/paths/"+std::to_string(i);
        for(std::size_t n=0;n<source.paths.size();++n) {
            const auto &contour=source.paths[n]; const auto field=path+"/paths/"+std::to_string(n)+"/segments";
            charge(segments,contour.segments.size(),limits.maxPathPoints,field);
            for(std::size_t s=0;s<contour.segments.size();++s) {
                const auto &curve=contour.segments[s].curve;
                const auto pointer=field+"/"+std::to_string(s);
                charge(nodes,std::holds_alternative<ChartArc>(curve)?3:2,limits.maxPathPoints,pointer+"/curve");
                const auto valid=validateChartCurve(source.profile,curve);
                if(valid.isErr()) {
                    auto error=valid.error();
                    auto suffix=error.path=="/curve/face"?"/curve/start/face":error.path;
                    if(suffix=="/curve/start/sMm"||suffix=="/curve/end/sMm")
                        suffix.insert(suffix.rfind('/'),"/chart");
                    error.path=suffix.starts_with("/profile")?path+suffix:pointer+suffix;
                    coreError(job,error);
                }
            }
        }
    }
}
}
void validateCamJob(const CamJob &job,const LtcpLimits &limits) {
    if(job.sources.size()>limits.maxParts)fail(LtcpErrorCode::LimitExceeded,"/job/sources","Source limit exceeded");
    std::size_t placements=0;
    for(std::size_t i=0;i<job.results.size();++i)
        charge(placements,job.results[i].placementItems.size(),limits.maxPlacements,"/job/results/"+std::to_string(i)+"/placements");
    identities(job); orderReferences(job); curveChecks(job,limits);
    const auto valid=::ltc::validateCamJob(job); if(valid.isErr())coreError(job,valid.error());
    const auto samples=countCamJobSamples(job,limits.maxPathPoints);
    if(samples.isErr())coreError(job,samples.error());
}
} // namespace ltc::io
