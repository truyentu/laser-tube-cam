#pragma once
#include "project_layers.h"
#include <map>
namespace ltc {
struct ImportContourEvidence {
  std::set<std::string> sourceKeys;
  bool supportedKey = false;
  bool verifiedMarking = false;
};
struct LayerImportOptions {
  bool recognize = false;
  bool acknowledgeFallback = false;
  std::map<std::string,std::string> targets;
};
std::vector<std::string> resolveImportLayers(const LayerProject &,
    const std::vector<ImportContourEvidence> &,const LayerImportOptions &);
}
