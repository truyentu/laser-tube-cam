#pragma once

#include "cam_project.h"
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace ltc {

struct DocumentStateError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

struct DocumentToken {
  std::uint64_t generation = 0;
  std::uint64_t contentRevision = 0;

  bool operator==(const DocumentToken &) const = default;
};

// Runtime clock can be carried across controller handoffs; never serialized.
struct DocumentClock {
  std::uint64_t generation = 1, contentRevision = 0, savedRevision = 0;
};

class DocumentState {
public:
  DocumentState() = default;
  explicit DocumentState(CamProject project) : project_(std::move(project)) {
    validateCamProject(project_);
  }
  DocumentState(CamProject project, DocumentClock);

  const CamProject &project() const { return project_; }
  bool commitContent(CamProject, const DocumentToken &);

  std::uint64_t generation() const { return generation_; }
  std::uint64_t contentRevision() const { return contentRevision_; }
  std::uint64_t savedRevision() const { return savedRevision_; }
  bool isDirty() const { return contentRevision_ != savedRevision_; }

  void markContentChanged();
  void markDerivedOperation() const noexcept {}

  DocumentToken token() const { return {generation_, contentRevision_}; }
  bool accepts(const DocumentToken &token) const {
    return token.generation == generation_ && token.contentRevision == contentRevision_;
  }

  // Save may commit only the exact revision/generation that was encoded.
  bool commitSave(const DocumentToken &encodedToken);

  // New/Open replace content and create a fresh runtime generation. Loaded
  // projects enter a clean state because their bytes are now the saved source.
  void newProject(CamProject project = {});
  void openProject(CamProject project);

private:
  CamProject project_;
  std::uint64_t generation_ = 1;
  std::uint64_t contentRevision_ = 0;
  std::uint64_t savedRevision_ = 0;

  static std::uint64_t incrementChecked(std::uint64_t value, const char *what);
};

} // namespace ltc
