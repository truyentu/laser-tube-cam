#include "document_state.h"
#include <limits>
#include <stdexcept>
#include <utility>

namespace ltc {

DocumentState::DocumentState(CamProject project, DocumentClock clock)
    : DocumentState(std::move(project)) {
  if (clock.generation == 0 || clock.savedRevision > clock.contentRevision)
    throw DocumentStateError("Invalid document clock");
  generation_ = clock.generation;
  contentRevision_ = clock.contentRevision;
  savedRevision_ = clock.savedRevision;
}

bool DocumentState::commitContent(CamProject candidate, const DocumentToken &expected) {
  if (!accepts(expected)) return false;
  validateCamProject(candidate);
  if (candidate == project_) return true;
  const auto revision = incrementChecked(contentRevision_, "Content revision");
  // CamProject's move contains standard containers with no throwing allocators.
  static_assert(std::is_nothrow_move_assignable_v<CamProject>);
  project_ = std::move(candidate);
  contentRevision_ = revision;
  return true;
}

std::uint64_t DocumentState::incrementChecked(std::uint64_t value, const char *what) {
  if (value == std::numeric_limits<std::uint64_t>::max()) {
    throw DocumentStateError(std::string(what) + " exhausted");
  }
  return value + 1;
}

void DocumentState::markContentChanged() {
  contentRevision_ = incrementChecked(contentRevision_, "Content revision");
}

bool DocumentState::commitSave(const DocumentToken &encodedToken) {
  if (!accepts(encodedToken)) return false;
  savedRevision_ = encodedToken.contentRevision;
  return true;
}

void DocumentState::newProject(CamProject project) {
  validateCamProject(project);
  generation_ = incrementChecked(generation_, "Document generation");
  project_ = std::move(project);
  contentRevision_ = 0;
  savedRevision_ = 0;
}

void DocumentState::openProject(CamProject project) {
  validateCamProject(project);
  generation_ = incrementChecked(generation_, "Document generation");
  project_ = std::move(project);
  contentRevision_ = 0;
  savedRevision_ = 0;
}

} // namespace ltc
