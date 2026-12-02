#include "SourceGeometry.h"
#include <algorithm>
#include <io/LtcpFormat.h>
#include <set>
#include <cmath>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <utility>

namespace ltc {
Result<std::vector<SourceCurveChain>, CamPathError> sourceCurveSnapshot(
    const LibraryPart &source, const LayerPart &binding) {
    using Out = Result<std::vector<SourceCurveChain>, CamPathError>;
    const auto fail = [](CamPathIssue issue, const char *message) {
        return Out::err({issue, "/source/curves", message});
    };
    if (source.id.empty() || source.id != binding.id || !binding.epoch ||
        source.features.features.size() != binding.contours.size())
        return fail(CamPathIssue::InvalidIdentity, "Source and contour registry do not match");
    const bool imported = source.geometry.isDXF() || source.geometry.isSTEP();
    if (imported && (!source.acceptedAsset || source.acceptedAsset->bytes.empty()))
        return fail(CamPathIssue::InvalidIdentity, "Accepted imported source bytes are missing");
    if (!imported && source.acceptedAsset)
        return fail(CamPathIssue::InvalidIdentity, "Parametric geometry cannot claim a CAD asset digest");
    const std::optional<std::string> digest = imported ?
        std::optional<std::string>{io::sha256Hex(source.acceptedAsset->bytes)} : std::nullopt;
    std::vector<SourceCurveChain> out;
    std::set<std::string> unique;
    for (const auto &f : source.features.features) {
        const auto localId = std::to_string(f.id);
        const auto &chain = f.sourceCurves;
        if (chain.contour != ContourRef{source.id,binding.epoch,localId} || !unique.insert(localId).second ||
            std::none_of(binding.contours.begin(),binding.contours.end(),[&](const auto &c){return c.localId==localId;}))
            return fail(CamPathIssue::InvalidIdentity, "Mixed, stale or duplicate qualified contour identity");
        if (chain.curves.empty()) return fail(CamPathIssue::MissingPath, "Actual source curve chain is unavailable");
        if (std::any_of(chain.curves.begin(),chain.curves.end(),[](const auto &c){return c.sourceKey.empty();}))
            return fail(CamPathIssue::InvalidIdentity, "Source entity or edge key is missing");
        if (digest != chain.sourceDigest)
            return fail(CamPathIssue::InvalidIdentity, "Curve chain SHA256 differs from accepted source bytes");
        auto detached=chain;
        if(!f.innerWallBoundary3D.empty()) {
            auto mapper=GeometryFactory::createSurfaceMapper();mapper->setTubeProfile(source.profile);
            mapper->setSeamAngle(source.seamAngle);
            for(const auto &v:f.innerWallBoundary3D)detached.innerWallProjection.push_back(mapper->to2D(v));
            // Unwrap onto the same periodic chart branch as the outer loop.
            if(!source.profile.isOpenProfile()&&!f.boundary2D.points.empty()) {
                const double per=source.profile.perimeter(),reference=f.boundary2D.points.front().y;
                for(auto &v:detached.innerWallProjection)v.y+=std::round((reference-v.y)/per)*per;
            }
        }
        out.push_back(std::move(detached));
    }
    return Out::ok(std::move(out));
}

void qualifySourceCurves(LibraryPart &source, const LayerPart &binding,
                         const std::optional<std::string> &digest) {
    for (auto &f : source.features.features) {
        f.sourceCurves.contour = {source.id,binding.epoch,std::to_string(f.id)};
        f.sourceCurves.sourceDigest = digest;
    }
}
} // namespace ltc
