#pragma once
#include "cam_part.h"
#include "cam_result.h"
#include "process_labels.h"
#include "system_config.h"
#include <stdexcept>
#include <utility>

namespace ltc {
struct CamLayer {
  LayerId id;
  std::string name;
  LayerIntent intent = LayerIntent::Cut;
  std::string color;
  LayerSuggestions suggested;

  bool operator==(const CamLayer &) const = default;
};

inline std::vector<CamLayer> defaultCamLayers() {
  std::vector<CamLayer> layers;
  layers.reserve(8);
  for (const auto &layer : defaultLayers()) {
    layers.push_back({layer.id, layer.name, layer.intent, layer.color, layer.suggested});
  }
  return layers;
}

// Value-only persisted authoring state. Runtime TubeDocument worksets, Qt
// objects, selections, camera state, machine paths and G-code do not belong in
// this record.
struct CamProject {
  ProjectId id = "project-1";
  std::string name = "Tube job";
  std::string notes;
  std::string createdDate, modifiedDate;
  std::vector<CamLayer> layers = defaultCamLayers();
  std::vector<CamPart> parts;
  std::vector<CamResult> results;
  std::uint64_t nextStableId = 1, layerRevision = 0;
  ProcessLabelsConfig processLabels;
  SystemConfig systemConfig;
  ReportQuotationConfig reportQuotation;
  std::vector<ReportUserTemplate> reportUserTemplates;

  bool operator==(const CamProject &) const = default;
};

enum class CamProjectIssue { InvalidValue, DuplicateId, DanglingReference };
struct CamProjectError : std::runtime_error {
  std::string path;
  CamProjectIssue issue;
  explicit CamProjectError(std::string message, std::string path = "/project",
                           CamProjectIssue issue = CamProjectIssue::InvalidValue)
      : std::runtime_error(std::move(message)), path(std::move(path)), issue(issue) {}
};

StableId allocateCamId(CamProject &, const std::string &prefix);
void validateCamProject(const CamProject &);

} // namespace ltc
