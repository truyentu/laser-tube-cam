#include "layer_import.h"
#include <algorithm>
namespace ltc {
std::vector<std::string> resolveImportLayers(const LayerProject &project,
    const std::vector<ImportContourEvidence> &contours,const LayerImportOptions &options) {
  // Structural guards always precede switches/acknowledgment.
  for (const auto &[key,target]:options.targets) {
    if (std::none_of(project.layers.begin(),project.layers.end(),
                    [&](const auto &layer){return layer.id==target;}))
      throw LayerError("Unknown target LayerId: "+target);
    if (std::none_of(contours.begin(),contours.end(),[&](const auto &c){return c.sourceKeys.contains(key);}))
      throw LayerError("Unknown source mapping key: "+key);
  }
  std::vector<std::string> targets;
  for (const auto &contour:contours) {
    if (contour.sourceKeys.size()>1)
      throw LayerError("MixedSegmentMappingUnsupported — import cannot commit");
    std::string target=layerId(1);
    if (options.recognize) {
      if (!contour.supportedKey && !contour.sourceKeys.empty() && !options.acknowledgeFallback)
        throw LayerError("Acknowledge default mapping for unsupported source keys before Import");
      if (contour.verifiedMarking) target=layerId(8);
      if (contour.supportedKey && !contour.sourceKeys.empty()) {
        const auto explicitTarget=options.targets.find(*contour.sourceKeys.begin());
        if (explicitTarget!=options.targets.end()) target=explicitTarget->second;
      }
    }
    targets.push_back(target);
  }
  return targets;
}
}
