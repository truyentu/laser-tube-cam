#include "cam_job_assembly.h"
#include <algorithm>
#include <set>
#include <core/cam_surface.h>
namespace ltc {
Result<CamJob,CamPathError> assembleCamJob(const CamProject &project,JobPreviewScope scope,
    const ResultId &current,const std::vector<ResultId> &checked,const std::vector<CamSourcePaths> &paths,
    bool allowMergedGroups) {
    using Out=Result<CamJob,CamPathError>;
    for(std::size_t i=0;i<project.results.size();++i) {
        const auto &r=project.results[i];
        if(scope==JobPreviewScope::Current&&r.id!=current)continue;
        if(scope==JobPreviewScope::Checked&&std::find(checked.begin(),checked.end(),r.id)==checked.end())continue;
        for(std::size_t j=0;j<r.placementItems.size();++j) {
            const auto &p=r.placementItems[j];
            const auto source=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &s){return s.id==p.partId;});
            if(p.flipZ&&source!=project.parts.end()&&!canFlipPlacementZ(source->profile.kind))
                return Out::err({CamPathIssue::UnsupportedProducer,"/job/results/"+std::to_string(i)+"/placements/"+std::to_string(j)+"/flipZ","Flip is not a supported section symmetry"});
        }
    }
    JobPreview selected;
    try { selected=buildJobPreview(project,scope,current,checked,allowMergedGroups); }
    catch(const JobPreviewError &e) {
        return Out::err({e.issue==JobPreviewIssue::StaleResults?CamPathIssue::StaleInput:CamPathIssue::InvalidIdentity,
                         "/job/results",e.what()});
    }
    CamJob job; job.scope=scope; job.projectId=project.id; job.layerRevision=project.layerRevision;
    job.producerSignature="g4-job-assembly-v1"; job.results=std::move(selected.results);
    std::set<LayerId> usedLayers;
    for(const auto &r:job.results) {
        for(const auto &mg:r.mergeGroups) {
            if(mg.changeCutoffLayer&&!mg.cutoffLayerId.empty())usedLayers.insert(mg.cutoffLayerId);
        }
    }
    for(auto &source:selected.sources) {
        const auto part=std::find_if(project.parts.begin(),project.parts.end(),[&](const auto &p){return p.id==source.partId;});
        const CamSourcePaths *found=nullptr;
        for(const auto &p:paths)if(p.partId==source.partId) {
            if(found)return Out::err({CamPathIssue::InvalidIdentity,"/job/paths","Duplicate source path snapshot"});
            found=&p;
        }
        if(!found)return Out::err({CamPathIssue::MissingPath,"/job/paths/"+source.partId,"Selected source paths are missing"});
        // The current source, not the path DTO, owns demand and section identity.
        for(const auto &r:job.results)for(const auto &stamp:r.inputStamps)
            if(stamp.partId==source.partId&&stamp!=found->stamp)
                return Out::err({CamPathIssue::StaleInput,"/job/paths/"+source.partId+"/stamp","Path input stamp differs from selected result"});
        for(const auto &p:found->paths)usedLayers.insert(p.layerId);
        job.sources.push_back({std::move(source),part->source.kind,found->sourceDigest});
        job.paths.push_back(*found);
    }
    for(const auto &layer:project.layers)if(usedLayers.contains(layer.id))job.layers.push_back(layer);
    const auto valid=validateCamJob(job);
    if(valid.isErr())return Out::err(valid.error());
    return Out::ok(std::move(job));
}
}
