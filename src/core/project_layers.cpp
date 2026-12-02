#include "project_layers.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <limits>
#include <map>
#include <regex>
#include <sstream>

namespace ltc {
namespace {
std::string trim(const std::string &s) {
  auto b = s.find_first_not_of(" \t\r\n");
  return b == std::string::npos
             ? ""
             : s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}
std::string numberText(std::optional<double> n) {
  if (!n)
    return {};
  std::ostringstream s;
  s.imbue(std::locale::classic());
  s << std::setprecision(17) << *n;
  return s.str();
}
std::optional<double> number(const std::string &raw, bool zero, int row,
                             const char *field) {
  const auto text = trim(raw);
  if (text.empty())
    return {};
  static const std::regex syntax(
      R"(^[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?$)");
  if (!std::regex_match(text, syntax))
    throw LayerError("Enter a complete en-US number", row, field);
  std::istringstream stream(text);
  stream.imbue(std::locale::classic());
  double v = 0;
  stream >> v;
  if (stream.fail() || !std::isfinite(v) || v < 0 || (!zero && v == 0))
    throw LayerError(zero ? "Pierce time must be at least 0 ms"
                          : "Value must be greater than 0",
                     row, field);
  return v;
}
bool validName(const std::string &s, bool limitLength = true) {
  size_t count = 0;
  for (size_t i = 0; i < s.size();) {
    const unsigned char c = s[i++];
    unsigned code = c;
    int extra = 0;
    unsigned minimum = 0;
    if (c >= 0xf0 && c <= 0xf4) {
      code = c & 7;
      extra = 3;
      minimum = 0x10000;
    } else if (c >= 0xe0) {
      if (c > 0xef) return false;
      code = c & 15;
      extra = 2;
      minimum = 0x800;
    } else if (c >= 0xc2) {
      code = c & 31;
      extra = 1;
      minimum = 0x80;
    } else if (c >= 0x80)
      return false;
    if (i + extra > s.size())
      return false;
    for (int n = 0; n < extra; ++n) {
      unsigned char tail = s[i++];
      if ((tail & 0xc0) != 0x80)
        return false;
      code = (code << 6) | (tail & 63);
    }
    if (code < minimum || code < 32 || (code >= 127 && code <= 159) || code > 0x10ffff ||
        (code >= 0xd800 && code <= 0xdfff))
      return false;
    ++count;
  }
  return !limitLength || (count >= 1 && count <= 40);
}
const LayerPart *currentPart(const LayerProject &p, const LayerWorkspace &w) {
  auto it = std::find_if(p.parts.begin(), p.parts.end(),
                         [&](const auto &part) { return part.id == w.partId; });
  return it == p.parts.end() ? nullptr : &*it;
}
void check(const LayerProject &p, const LayerWorkspace &w,
           const LayerToken &token) {
  if (w.busy)
    throw LayerError("Workspace is busy - wait until stopped");
  if (layerToken(p, w) != token)
    throw LayerError("Context changed - reopen this dialog");
}
std::array<ProjectLayer, 8> normalized(const LayersDraft &d) {
  std::array<ProjectLayer, 8> out;
  static const std::regex color(R"(^#[a-fA-F0-9]{6}$)");
  for (size_t i = 0; i < 8; ++i) {
    const auto &row = d.layers[i];
    if (row.id != layerId(static_cast<int>(i + 1)))
      throw LayerError("Layer identity is invalid", static_cast<int>(i),
                       "intent");
    if ((row.intent != LayerIntent::Cut &&
         row.intent != LayerIntent::Engrave) ||
        (i == 0 && row.intent != LayerIntent::Cut) ||
        (i == 7 && row.intent != LayerIntent::Engrave))
      throw LayerError("Protected or invalid layer intent", static_cast<int>(i),
                       "intent");
    auto name = trim(row.name);
    // Controls in the original input must not be silently trimmed away.
    if (!validName(row.name, false) || !validName(name))
      throw LayerError(
          "Name requires 1-40 characters and no control characters",
          static_cast<int>(i), "name");
    if (!std::regex_match(row.color, color))
      throw LayerError("Color requires #RRGGBB", static_cast<int>(i), "color");
    auto &l = out[i];
    l.id = row.id;
    l.name = name;
    l.color = row.color;
    l.intent = row.intent;
    std::transform(
        l.color.begin(), l.color.end(), l.color.begin(),
        [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    l.suggested = {number(row.feed, false, static_cast<int>(i), "feed"),
                   number(row.power, false, static_cast<int>(i), "power"),
                   number(row.pierce, true, static_cast<int>(i), "pierce")};
    if (l.intent == LayerIntent::Engrave && l.suggested.pierceMs)
      throw LayerError("Engrave has no pierce time", static_cast<int>(i),
                       "pierce");
  }
  return out;
}
void resultImpact(const LayerProject &p, LayerImpact &impact) {
  impact.parts = impact.affectedParts.size();
  for (const auto &r : p.results)
    if (std::any_of(r.partIds.begin(), r.partIds.end(), [&](const auto &id) {
          return impact.affectedParts.contains(id);
        })) {
      ++impact.results;
      if (r.locked)
        ++impact.locked;
    }
}
using Reasons = std::map<std::string, std::set<std::string>>;
Reasons editReasons(const LayerProject &p,
                    const std::array<ProjectLayer, 8> &next) {
  Reasons reasons;
  for (const auto &part : p.parts)
    for (size_t i = 0; i < 8; ++i) {
      if (!std::any_of(part.contours.begin(), part.contours.end(),
                       [&](const auto &c) { return c.layerId == next[i].id; }))
        continue;
      if (p.layers[i].intent != next[i].intent)
        reasons[part.id].insert("LayerIntentChanged");
      if (p.layers[i].suggested != next[i].suggested)
        reasons[part.id].insert("LayerSuggestionsChanged");
    }
  return reasons;
}
void invalidate(LayerProject &p, const Reasons &reasons) {
  for (auto &part : p.parts)
    if (reasons.contains(part.id))
      ++part.craftRevision;
  for (auto &result : p.results)
    for (const auto &id : result.partIds) {
      if (auto it = reasons.find(id); it != reasons.end())
        result.stale.insert(it->second.begin(), it->second.end());
    }
}
std::vector<size_t> matching(const LayerProject &p, const LayerWorkspace &w,
                             const AssignDraft &d) {
  check(p, w, d.token);
  const auto *part = currentPart(p, w);
  if (w.resultContext || !part || part->contours.empty())
    throw LayerError("Activate a source part to assign layers");
  if (std::none_of(p.layers.begin(), p.layers.end(),
                   [&](const auto &l) { return l.id == d.target; }))
    throw LayerError("Unknown target LayerId");
  if (d.filter && *d.filter != ContourKind::Cutoff &&
      *d.filter != ContourKind::Hole && *d.filter != ContourKind::Mark)
    throw LayerError("Invalid geometry filter");
  for (const auto &ref : d.refs)
    if (ref.partId != part->id || ref.epoch != part->epoch ||
        std::none_of(part->contours.begin(), part->contours.end(),
                     [&](const auto &c) { return c.localId == ref.localId; }))
      throw LayerError("Invalid contour reference - request rejected");
  std::vector<size_t> out;
  for (size_t i = 0; i < part->contours.size(); ++i) {
    const auto &c = part->contours[i];
    if (std::none_of(p.layers.begin(), p.layers.end(),
                     [&](const auto &l) { return l.id == c.layerId; }))
      throw LayerError("Invalid active contour binding");
    if ((d.all ||
         std::any_of(d.refs.begin(), d.refs.end(),
                     [&](const auto &r) { return r.localId == c.localId; })) &&
        (!d.filter || c.kind == *d.filter))
      out.push_back(i);
  }
  return out;
}
} // namespace
LayerError::LayerError(const std::string &message, int r, std::string f)
    : std::runtime_error(message), row(r), field(std::move(f)) {}
std::string layerId(int slot) {
  return "layer-" + std::string(slot < 10 ? "0" : "") + std::to_string(slot);
}
std::array<ProjectLayer, 8> defaultLayers() {
  const char *colors[] = {"#00FF00", "#FFFF00", "#0000FF", "#8383FF",
                          "#00FFFF", "#FF00FF", "#FF0000", "#FF7F38"};
  std::array<ProjectLayer, 8> out;
  for (int i = 0; i < 8; ++i)
    out[i] = {layerId(i + 1),
              i == 0   ? "Default Cut"
              : i == 7 ? "Mark / Engrave"
                       : "Layer " + std::to_string(i + 1),
              colors[i],
              i == 7 ? LayerIntent::Engrave : LayerIntent::Cut,
              {}};
  return out;
}
LayerToken layerToken(const LayerProject &p, const LayerWorkspace &w) {
  auto *part = currentPart(p, w);
  return {p.generation,
          p.contentRevision,
          part ? part->epoch : 0,
          w.partId,
          w.resultId,
          w.resultContext,
          {w.selected.begin(), w.selected.end()}};
}
LayersDraft editLayers(const LayerProject &p, const LayerWorkspace &w) {
  LayersDraft d;
  d.token = layerToken(p, w);
  for (size_t i = 0; i < 8; ++i) {
    const auto &l = p.layers[i];
    d.layers[i] = {l.id,
                   l.name,
                   l.color,
                   l.intent,
                   numberText(l.suggested.feedMmMin),
                   numberText(l.suggested.powerW),
                   numberText(l.suggested.pierceMs)};
  }
  return d;
}
void setLayerIntent(LayersDraft &d, size_t row, LayerIntent intent) {
  if (row >= 8 || row == 0 || row == 7)
    throw LayerError("This layer has a protected intent");
  auto &l = d.layers[row];
  if (l.intent == intent)
    return;
  l.intent = intent;
  l.feed.clear();
  l.power.clear();
  l.pierce.clear();
}
LayerImpact previewLayers(const LayerProject &p, const LayerWorkspace &w,
                          const LayersDraft &d) {
  check(p, w, d.token);
  auto next = normalized(d);
  LayerImpact impact;
  for (size_t i = 0; i < 8; ++i)
    if (next[i] != p.layers[i])
      ++impact.changed;
  for (const auto &[id, reasons] : editReasons(p, next))
    impact.affectedParts.insert(id);
  resultImpact(p, impact);
  return impact;
}
LayerImpact applyLayers(LayerProject &p, const LayerWorkspace &w,
                        const LayersDraft &d) {
  auto impact = previewLayers(p, w, d);
  if (!impact.changed)
    return impact;
  if(p.contentRevision==std::numeric_limits<std::uint64_t>::max())
    throw LayerError("Project revision capacity reached");
  auto next = normalized(d);
  auto reasons = editReasons(p, next);
  p.layers = std::move(next);
  ++p.contentRevision;
  invalidate(p, reasons);
  return impact;
}
AssignDraft assignLayers(const LayerProject &p, const LayerWorkspace &w) {
  AssignDraft d;
  d.token = layerToken(p, w);
  d.refs = w.selected;
  matching(p, w, d);
  return d;
}
LayerImpact previewAssign(const LayerProject &p, const LayerWorkspace &w,
                          const AssignDraft &d) {
  auto indices = matching(p, w, d);
  const auto *part = currentPart(p, w);
  LayerImpact impact;
  impact.matched = indices.size();
  std::set<std::string> prior;
  for (auto i : indices) {
    const auto &c = part->contours[i];
    prior.insert(c.layerId);
    if (c.layerId != d.target)
      ++impact.changed;
  }
  impact.before =
      prior.size() > 1 ? "Mixed"
      : prior.empty()
          ? "None"
          : "L" + std::to_string(std::stoi(prior.begin()->substr(6)));
  if (impact.changed)
    impact.affectedParts.insert(part->id);
  resultImpact(p, impact);
  return impact;
}
LayerImpact applyAssign(LayerProject &p, const LayerWorkspace &w,
                        const AssignDraft &d) {
  auto impact = previewAssign(p, w, d);
  if (!impact.changed)
    return impact;
  if(p.contentRevision==std::numeric_limits<std::uint64_t>::max())
    throw LayerError("Project revision capacity reached");
  auto indices = matching(p, w, d);
  auto &part = *std::find_if(p.parts.begin(), p.parts.end(),
                             [&](const auto &x) { return x.id == w.partId; });
  for (auto i : indices)
    part.contours[i].layerId = d.target;
  ++p.contentRevision;
  invalidate(p, {{part.id, {"LayerAssignmentChanged"}}});
  return impact;
}
bool previewReady(const ProjectLayer &) { return false; }
std::string layerReadiness(const ProjectLayer &l) {
  std::vector<std::string> missing;
  if (!l.suggested.feedMmMin)
    missing.push_back("Feedrate");
  if (!l.suggested.powerW)
    missing.push_back("Power");
  if (l.intent == LayerIntent::Cut && !l.suggested.pierceMs)
    missing.push_back("Pierce time");
  std::string out = "Preview unavailable";
  if (missing.empty())
    return out + " - real engine capability not verified";
  out += " - Not set: ";
  for (size_t i = 0; i < missing.size(); ++i) {
    if (i)
      out += ", ";
    out += missing[i];
  }
  return out;
}
} // namespace ltc
