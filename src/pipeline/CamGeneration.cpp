#include "CamGeneration.h"
#include <toolpath/CamPathProducer.h>
#include <compensation/CamCraftProducer.h>

namespace ltc {
namespace {
CamPart rawIdentity(CamPart p) {
    p.demand=1;p.craftRevision=0;p.craft={};p.name.clear();return p;
}
bool stampsMatch(const CamPathCache &cache) {
    if(!cache.raw||!cache.crafted)return false;
    const auto &p=cache.part;const auto &raw=*cache.raw;const auto &crafted=*cache.crafted;
    CamInputStamp expected{p.id,p.topologyEpoch,p.geometryRevision,p.craftRevision,p.demand,{}};
    for(const auto &c:p.contours)expected.contourIds.push_back(c.ref.localId);
    auto rawStamp=raw.stamp;rawStamp.craftRevision=p.craftRevision;rawStamp.demand=p.demand;
    const auto digest=cache.curves.empty()?std::optional<std::string>{}:cache.curves.front().sourceDigest;
    return rawStamp==expected&&crafted.stamp==expected&&raw.partId==p.id&&crafted.partId==p.id&&
        raw.layerRevision==cache.layerRevision&&crafted.layerRevision==cache.layerRevision&&
        raw.profile==p.profile&&crafted.profile==p.profile&&raw.sourceDigest==digest&&crafted.sourceDigest==digest&&
        raw.producerSignature=="g4-raw-chart-v1/bounded-xyz-v1"&&
        (crafted.producerSignature==raw.producerSignature||crafted.producerSignature=="g4-craft-chart-v1");
}
}
bool matchesCamInputs(const CamPathCache &cache,const CamGenerationRequest &r,bool rawOnly) {
    if(!stampsMatch(cache)||cache.layerRevision!=r.layerRevision||
       cache.layers!=r.layers||cache.curves!=r.curves)return false;
    return rawOnly?rawIdentity(cache.part)==rawIdentity(r.part):cache.part==r.part;
}
CamGenerationResult generateCam(const CamGenerationRequest &r) {
    if(!r.operationId||!r.token.generation)
        return CamGenerationResult::err({CamPathIssue::InvalidIdentity,"/operation","Missing operation identity"});
    if(r.part.demand<=0)
        return CamGenerationResult::err({CamPathIssue::InvalidIdentity,"/parts/"+r.part.id+"/demand","CAM source demand must be positive"});
    auto cache=std::make_shared<CamPathCache>();
    cache->part=r.part;cache->layers=r.layers;cache->curves=r.curves;cache->layerRevision=r.layerRevision;
    if(r.cached&&matchesCamInputs(*r.cached,r,true))cache->raw=r.cached->raw;
    else {
        auto raw=produceCamPaths(r.part,r.layers,r.curves,r.layerRevision);
        if(raw.isErr())return CamGenerationResult::err(raw.error());
        cache->raw=std::make_shared<const CamSourcePaths>(raw.takeValue());
    }
    auto crafted=applyCamCraft(r.part,*cache->raw);
    if(crafted.isErr())return CamGenerationResult::err(crafted.error());
    auto paths=crafted.takeValue();
    // Raw geometry can be reused across demand/Craft changes. The detached
    // consumer record must still identify the exact current authoring input.
    paths.stamp.demand=r.part.demand;paths.stamp.craftRevision=r.part.craftRevision;
    cache->crafted=std::make_shared<const CamSourcePaths>(std::move(paths));
    return CamGenerationResult::ok({r.token,r.operationId,std::move(cache)});
}
} // namespace ltc
