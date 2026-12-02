#include "cam_job_assembly.h"
#include "cam_job_checks.h"
#include <algorithm>
#include <map>
#include <set>

namespace ltc {
namespace {
using jobdetail::Check;
Check fail(CamPathIssue code,const std::string &field,const char *message) {
    return Check::err({code,"/job"+field,message});
}
bool validDigest(const std::optional<std::string> &d) {
    return d&&d->size()==64&&std::all_of(d->begin(),d->end(),[](char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');});
}
Check restoreSources(const CamJob &job,CamProject &project) {
    std::set<PartId> ids;
    for(std::size_t i=0;i<job.sources.size();++i) {
        const auto &s=job.sources[i]; const auto field="/sources/"+std::to_string(i);
        const auto &c=s.captured;
        if(!ids.insert(c.partId).second)return fail(CamPathIssue::InvalidIdentity,"/sources","Duplicate source");
        const auto paths=std::find_if(job.paths.begin(),job.paths.end(),[&](const auto &p){return p.partId==c.partId;});
        if(paths==job.paths.end())return fail(CamPathIssue::MissingPath,"/paths","Missing source paths");
        CamPart part; part.id=c.partId; part.profile=c.profile; part.contours=c.contours; part.craft=c.craft;
        part.topologyEpoch=c.topologyEpoch; part.geometryRevision=c.geometryRevision; part.craftRevision=c.craftRevision;
        part.demand=paths->stamp.demand; part.source.kind=s.kind;
        part.source.contourVectors=c.contourVectors;
        part.source.smartFeatures=c.smartFeatures;
        part.source.authoredLengthMm=c.authoredLengthMm;
        part.source.originPartId=c.originPartId;
        part.source.preCorrectionProfile=c.preCorrectionProfile;
        part.source.partCorrections=c.partCorrections;
        if(s.kind!=CamSourceKind::Parametric) {
            if(!validDigest(s.sourceDigest))return fail(CamPathIssue::InvalidIdentity,field+"/sourceDigest","Imported source requires SHA256 digest");
            part.source.assetId="validation-only-asset";
        } else if(s.sourceDigest)return fail(CamPathIssue::InvalidIdentity,field+"/sourceDigest","Parametric source has imported digest");
        for(std::size_t n=0;n<job.results.size();++n)if(const auto &r=job.results[n];std::find(r.partIds.begin(),r.partIds.end(),part.id)!=r.partIds.end()) {
            if(!part.sectionKey.empty()&&part.sectionKey!=r.sectionKey)
                return fail(CamPathIssue::InvalidIdentity,"/results/"+std::to_string(n)+"/sectionKey","Source belongs to inconsistent sections");
            part.sectionKey=r.sectionKey;
        }
        project.parts.push_back(std::move(part));
    }
    return Check::ok(true);
}
Check restoreLayers(const CamJob &job,CamProject &project) {
    std::set<LayerId> ids,used;
    for(const auto &source:job.paths)for(const auto &path:source.paths)used.insert(path.layerId);
    for(const auto &r:job.results)for(const auto &mg:r.mergeGroups)
        if(mg.changeCutoffLayer&&!mg.cutoffLayerId.empty())used.insert(mg.cutoffLayerId);
    for(const auto &l:job.layers) {
        const auto row=std::find_if(project.layers.begin(),project.layers.end(),[&](const auto &v){return v.id==l.id;});
        if(row==project.layers.end()||!ids.insert(l.id).second)
            return fail(CamPathIssue::InvalidIdentity,"/layers","Unknown or duplicate assigned layer");
        *row=l;
    }
    if(used!=ids)return fail(CamPathIssue::InvalidIdentity,"/layers","Job must contain exactly the referenced layers");
    return Check::ok(true);
}
Check checkReferences(const CamJob &job) {
    std::set<PartId> used,provided;
    std::size_t placements=0;
    for(const auto &r:job.results) {
        if(!r.staleReasons.empty())return fail(CamPathIssue::StaleInput,"/results","Selected result is stale");
        if(r.order.empty()||r.placementItems.empty()||r.engineSignature.empty())
            return fail(CamPathIssue::MissingPath,"/results","Empty result or missing engine provenance");
        if(r.placementItems.size()>100000-placements)return fail(CamPathIssue::LimitExceeded,"/results","Placement budget exceeded");
        placements+=r.placementItems.size(); used.insert(r.partIds.begin(),r.partIds.end());
    }
    for(const auto &s:job.sources)provided.insert(s.captured.partId);
    if(used!=provided)return fail(CamPathIssue::InvalidIdentity,"/sources","Job must contain exactly the referenced sources");
    return Check::ok(true);
}
}
Result<bool,CamPathError> validateCamJob(const CamJob &job) {
    if(job.scope!=JobPreviewScope::Current&&job.scope!=JobPreviewScope::Checked&&job.scope!=JobPreviewScope::All)
        return fail(CamPathIssue::InvalidIdentity,"/scope","Unknown job scope");
    if(job.producerSignature!="g4-job-assembly-v1")
        return fail(CamPathIssue::UnsupportedProducer,"/producerSignature","Unsupported job producer");
    if(job.sources.empty()||job.results.empty()||job.sources.size()>4096||job.paths.size()!=job.sources.size())
        return fail(CamPathIssue::InvalidIdentity,"/sources","Empty, excessive or incomplete job inventory");
    const auto refs=checkReferences(job); if(refs.isErr())return refs;
    CamProject project; project.id=job.projectId; project.layerRevision=job.layerRevision; project.results=job.results;
    const auto layers=restoreLayers(job,project); if(layers.isErr())return layers;
    const auto sources=restoreSources(job,project); if(sources.isErr())return sources;
    // Reuse existing result/input/stock/order invariants on a private validation
    // projection. No editable recipe/assets enter the job or live document.
    try { validateCamProject(project); }
    catch(const CamProjectError &e){return Check::err({e.path.ends_with("/flipZ")?CamPathIssue::UnsupportedProducer:CamPathIssue::InvalidIdentity,"/job"+e.path,e.what()});}
    const auto paths=jobdetail::checkSourcePaths(job); if(paths.isErr())return paths;
    return jobdetail::checkResultPaths(job);
}
} // namespace ltc
