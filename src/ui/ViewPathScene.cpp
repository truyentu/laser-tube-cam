#include "ViewPathScene.h"
#include "DocumentController.h"
#include <core/result_scene.h>
#include <algorithm>
#include <cmath>
#include <map>
namespace ltc {
ViewPathScene inspectViewPaths(const DocumentController& controller,const ViewInventory& inventory,std::size_t maxNodes) {
    ViewPathScene out;out.token=inventory.token;
    try {
        if(!inventory.available()||inventory.token!=layerToken(controller.layerProject(),controller.layerWorkspace()))
            throw LayerError("Current contour context is unavailable or changed");
        maxNodes=std::min(maxNodes,std::size_t(1000000));
        std::map<std::string,std::shared_ptr<const CamPathScene>> sources;
        const auto source=[&](const std::string& id)->std::shared_ptr<const CamPathScene> {
            if(sources.contains(id))return sources.at(id);
            const auto paths=controller.camPaths(id);const auto cached=controller.doc().camCache.find(id);
            if(!paths||cached==controller.doc().camCache.end()||!cached->second||
               !cached->second->raw||cached->second->crafted!=paths)
                throw LayerError("Current CAM geometry is unavailable for "+id+"; apply supported Craft first");
            const auto& cache=*cached->second;
            auto scene=buildCamPathScene(cache.part,cache.layers,*cache.raw,*cache.crafted,maxNodes,&controller.doc().processLabels);
            if(scene.isErr())throw LayerError(scene.error().path+": "+scene.error().message);
            if(!out.layers.empty()&&out.layers!=scene.value().layers)throw LayerError("CAM layer context changed");
            out.layers=scene.value().layers;out.provenance.push_back(cached->second);
            auto value=std::make_shared<const CamPathScene>(scene.takeValue());sources.emplace(id,value);return value;
        };
        std::map<std::string,const ViewContour*> contours;
        for(const auto& c:inventory.contours)if(!contours.emplace(c.key,&c).second)throw LayerError("Ambiguous contour key");
        std::vector<std::string> order;
        std::map<std::string,ResultScenePlacement> placements;
        std::map<std::string,std::string> placementFor;
        if(inventory.token.resultContext) {
            std::string error;const auto scene=buildResultScene(controller.doc(),inventory.token.resultId,&error);
            if(!scene)throw LayerError(error);
            for(const auto& placement:scene->placements) {
                if(!placements.emplace(placement.id,placement).second)throw LayerError("Ambiguous placement");
                for(const auto& c:placement.contours)if(!placementFor.emplace(c.id,placement.id).second)throw LayerError("Ambiguous placed contour");
            }
            const auto result=std::find_if(controller.layerProject().results.begin(),controller.layerProject().results.end(),
                [&](const auto& r){return r.id==inventory.token.resultId;});
            if(result==controller.layerProject().results.end())throw LayerError("Result order unavailable");
            order=result->order;
        } else {
            const auto scene=source(inventory.token.partId);std::set<std::string> found;
            for(const auto& segment:scene->segments)if(!segment.rawReference&&found.insert(segment.contour.localId).second)
                order.push_back(segment.contour.localId);
        }
        if(order.size()!=contours.size())throw LayerError("CAM path coverage differs from displayed contours");
        std::set<std::string> seen;std::size_t count=0;
        for(const auto& key:order) {
            if(!seen.insert(key).second||!contours.contains(key))throw LayerError("Invalid contour order identity");
            const auto& contour=*contours.at(key);const auto scene=source(contour.source.partId);
            ViewPathContour path;path.key=key;path.source=contour.source;path.ordinal=static_cast<int>(out.paths.size())+1;
            const ResultScenePlacement* placement=nullptr;
            if(inventory.token.resultContext) {
                if(!placementFor.contains(key))throw LayerError("Placement path identity missing");
                path.placementId=placementFor.at(key);placement=&placements.at(path.placementId);
                if(placement->partId!=path.source.partId)throw LayerError("Placement source differs from contour");
            }
            for(const auto& segment:scene->segments)if(segment.contour==path.source) {
                if(segment.rawReference&&!scene->compensationReferences.contains(segment.contour))continue;
                if(segment.nodes.size()>maxNodes-count)throw LayerError("Placed CAM sample budget exceeded");
                count+=segment.nodes.size();auto placed=segment;
                if(placement) {
                    const double a=placement->rotationDeg*M_PI/180,c=std::cos(a),s=std::sin(a);
                    const auto rotate=[&](Vec3 v){return Vec3{v.x,c*v.y-s*v.z,s*v.y+c*v.z};};
                    if(placed.displayNormalOverride) {
                        if(placement->flipZ) *placed.displayNormalOverride = {-placed.displayNormalOverride->x, -placed.displayNormalOverride->y, placed.displayNormalOverride->z};
                        *placed.displayNormalOverride = rotate(*placed.displayNormalOverride);
                    }
                    for(auto& dn:placed.perNodeDisplayNormals) {
                        if(placement->flipZ) dn = {-dn.x, -dn.y, dn.z};
                        dn = rotate(dn);
                    }
                    for(auto& node:placed.nodes) {
                        if(placement->flipZ) {node.position={placement->profile.length-node.position.x,-node.position.y,node.position.z};node.normal={-node.normal.x,-node.normal.y,node.normal.z};node.aDeg=180-node.aDeg;}
                        node.position=rotate(node.position);node.position.x+=placement->offsetMm;
                        node.normal=rotate(node.normal);
                        node.aDeg+=(placement->profile.isRound()||placement->profile.type==ProfileType::Ellipse||placement->profile.isOpenProfile())?placement->rotationDeg:-placement->rotationDeg;
                        if(!std::isfinite(node.position.x)||!std::isfinite(node.position.y)||!std::isfinite(node.position.z)||
                           !std::isfinite(node.normal.x)||!std::isfinite(node.normal.y)||!std::isfinite(node.normal.z)||!std::isfinite(node.aDeg))
                            throw LayerError("Placed CAM transform is nonfinite");
                    }
                }
                path.segments.push_back(std::move(placed));
            }
            if(path.segments.empty())throw LayerError("Missing current contour path");
            out.paths.push_back(std::move(path));
        }
        const auto endpoint=[](const ViewPathContour& path,bool last) {
            std::vector<const CamPathSceneSegment*> live;
            for(const auto& s:path.segments)if(!s.rawReference)live.push_back(&s);
            if(live.empty())throw LayerError("Missing committed path entry");
            return last?live.back()->nodes.back().position:live.front()->nodes.front().position;
        };
        for(std::size_t i=1;i<out.paths.size();++i) {
            const auto start=endpoint(out.paths[i-1],true),end=endpoint(out.paths[i],false);
            if(std::hypot(end.x-start.x,end.y-start.y,end.z-start.z)>1e-7)
                out.travel.push_back({out.paths[i-1].key,out.paths[i].key,start,end});
        }
    }catch(const std::exception& error) {
        out.paths.clear();out.travel.clear();out.layers.clear();out.provenance.clear();out.unavailable=QString::fromUtf8(error.what());
    }
    return out;
}
}
