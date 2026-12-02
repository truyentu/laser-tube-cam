#include "layer_preview.h"
#include <algorithm>

namespace ltc {
namespace {
LayerPreviewResolution unavailable(const std::string &reason) {
  LayerPreviewResolution result;
  result.reason = reason;
  return result;
}
}

LayerPreviewResolution resolveAssignedLayerPreview(
    const LayerProject &project, const LayerPart &part,
    const std::vector<std::string> &localIds,
    const LayerPreviewCapabilities &capabilities) {
  if (part.id.empty() || part.epoch == 0)
    return unavailable("Source part identity is invalid");
  if (localIds.empty())
    return unavailable("Select at least one source contour");

  const auto layerFor = [&](const std::string &localId) -> const ProjectLayer * {
    const auto binding = std::find_if(part.contours.begin(), part.contours.end(),
        [&](const auto &item) { return item.localId == localId; });
    if (binding == part.contours.end()) return nullptr;
    const auto layer = std::find_if(project.layers.begin(), project.layers.end(),
        [&](const auto &item) { return item.id == binding->layerId; });
    return layer == project.layers.end() ? nullptr : &*layer;
  };
  const auto *layer = layerFor(localIds.front());
  if (!layer) return unavailable("Contour binding or target layer is invalid");
  for (size_t i = 1; i < localIds.size(); ++i) {
    const auto *other = layerFor(localIds[i]);
    if (!other) return unavailable("Contour binding or target layer is invalid");
    if (other->id != layer->id)
      return unavailable("Selection spans multiple assigned layers");
  }

  LayerPreviewResolution result;
  result.layerId = layer->id;
  result.intent = layer->intent;
  result.feedMmMin = layer->suggested.feedMmMin;
  result.powerW = layer->suggested.powerW;
  result.pierceMs = layer->suggested.pierceMs;
  if (!result.feedMmMin || !result.powerW)
    return result.reason = "Preview unavailable - Not set: Feedrate, Power", result;
  if (layer->intent == LayerIntent::Cut && !result.pierceMs)
    return result.reason = "Preview unavailable - Not set: Pierce time", result;
  if (layer->intent == LayerIntent::Engrave && result.pierceMs)
    return result.reason = "Engrave preview cannot use Pierce time", result;
  const bool supported = layer->intent == LayerIntent::Cut ? capabilities.cut : capabilities.engrave;
  if (!supported) {
    result.reason = "Preview unavailable - assigned-layer engine capability not verified";
    return result;
  }
  result.available = true;
  result.reason = "Assigned-layer preview ready";
  return result;
}
} // namespace ltc
