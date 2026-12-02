#pragma once
#include <core/cam_project.h>

namespace ltc::test {
inline CamProject authoringProject() {
  CamProject project;
  CamPart part;
  part.id = "part-a";
  part.name = "Circle A";
  part.profile.diameterMm = 60;
  part.profile.lengthMm = 300;
  part.profile.wallMm = 2;
  part.source.kind = CamSourceKind::Parametric;
  part.contours = {{{part.id, 1, "cut-1"}, ContourKind::Cutoff, layerId(1)},
                   {{part.id, 1, "hole-1"}, ContourKind::Hole, layerId(2)}};
  part.craft.contours["hole-1"].lead = LeadIntent{};
  part.craft.contours["cut-1"].start = StartIntent{};
  part.craft.lastApplied[CraftOperation::Lead] = {true, true, true, false, LeadIntent{}};
  part.sectionKey = "circle-60-2";
  project.parts.push_back(part);
  CamResult result;
  result.id = "result-a";
  result.partIds = {part.id};
  result.stock = ResultStock{"Stock A", 3, 6000, 2, 100, 300};
  result.placementItems = {{"placement-1", part.id, {"cut-1", "hole-1"}, 300, 0, 90}};
  result.order = {{"placement-1", {part.id, 1, "hole-1"}},
                  {"placement-1", {part.id, 1, "cut-1"}}};
  result.inputStamps = {{part.id, 1, 0, 0, part.demand, {"cut-1", "hole-1"}}};
  result.sectionPartId = part.id;
  result.sectionKey = part.sectionKey;
  result.engineSignature = "bounded-v1";
  project.results.push_back(result);
  return project;
}
}
