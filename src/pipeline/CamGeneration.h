#pragma once
#include <core/cam_path_cache.h>
#include <core/document_state.h>
#include <core/result.h>

namespace ltc {
struct CamGenerationRequest {
    DocumentToken token;
    std::uint64_t operationId = 0;
    CamPart part;
    std::vector<CamLayer> layers;
    std::uint64_t layerRevision = 0;
    std::vector<SourceCurveChain> curves;
    std::shared_ptr<const CamPathCache> cached;
};
struct CamGenerationCandidate {
    DocumentToken token;
    std::uint64_t operationId = 0;
    std::shared_ptr<const CamPathCache> cache;
};
using CamGenerationResult = Result<CamGenerationCandidate,CamPathError>;
bool matchesCamInputs(const CamPathCache &,const CamGenerationRequest &,bool rawOnly=false);
CamGenerationResult generateCam(const CamGenerationRequest &);
} // namespace ltc
