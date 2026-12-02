#pragma once

#include "project_layers.h"
#include <optional>
#include <string>
#include <vector>

namespace ltc {

// This is a capability boundary, not a machine recipe.  The existing legacy
// pipeline has no verified assigned-layer adapter, so its defaults must never
// be used as a silent fallback for Settings/Layers suggestions.
struct LayerPreviewCapabilities {
  bool cut = false;
  bool engrave = false;
};

struct LayerPreviewResolution {
  bool available = false;
  std::string layerId;
  LayerIntent intent = LayerIntent::Cut;
  std::optional<double> feedMmMin, powerW, pierceMs;
  std::string reason;
};

LayerPreviewResolution resolveAssignedLayerPreview(
    const LayerProject &, const LayerPart &, const std::vector<std::string> &localIds,
    const LayerPreviewCapabilities & = {});

} // namespace ltc
