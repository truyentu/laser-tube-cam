#include "PartCorrectionFlow.h"
#include "DocumentController.h"

namespace ltc {
namespace {
QString pendingReasonFor(PartCorrectionOperation operation) {
  switch (operation) {
  case PartCorrectionOperation::DrawText:
  case PartCorrectionOperation::WrappingLine:
    return QStringLiteral("Unavailable until text/surface placement is specified");
  case PartCorrectionOperation::CurveSegment:
    return QStringLiteral("Unavailable until curve split point is selected");
  case PartCorrectionOperation::ManualContourVector:
    return QStringLiteral("Run Interference detection before confirming contour vector");
  default:
    return QString();
  }
}
} // namespace

PartCorrectionFlow::PartCorrectionFlow(DocumentController &controller, QObject *parent)
    : QObject(parent), controller_(controller) {}

bool PartCorrectionFlow::begin(PartCorrectionOperation operation, QString *error) {
  const auto workspace = controller_.layerWorkspace();
  if (workspace.busy) {
    if (error) *error = QStringLiteral("Workspace is busy - wait until stopped");
    return false;
  }
  context_ = controller_.capturePartCorrectionContext();
  const bool allowResultSplit = (operation == PartCorrectionOperation::SplitLongHole &&
                                 context_.resultContext && !workspace.resultId.empty());
  if (!allowResultSplit && (context_.partId.empty() || context_.resultContext)) {
    if (error) *error = QStringLiteral("Part correction requires an available source Part context");
    return false;
  }
  operation_ = operation;
  stagedStep_.reset();
  lastNoOp_ = false;
  active_ = true;
  emit changed();
  return true;
}

void PartCorrectionFlow::stageStep(PartCorrectionStep step) {
  stagedStep_ = std::move(step);
  emit changed();
}

void PartCorrectionFlow::clearStagedStep() {
  stagedStep_.reset();
  emit changed();
}

PartCorrectionAvailability PartCorrectionFlow::availability() const {
  if (!active_) {
    return {false, QStringLiteral("Part correction flow is not active")};
  }
  if (stagedStep_.has_value()) {
    return {true, QString()};
  }
  if (operation_ == PartCorrectionOperation::DrawText ||
      operation_ == PartCorrectionOperation::WrappingLine ||
      operation_ == PartCorrectionOperation::CurveSegment ||
      operation_ == PartCorrectionOperation::ManualContourVector) {
    return {false, pendingReasonFor(operation_)};
  }
  return {true, QString()};
}

bool PartCorrectionFlow::commit(QString *error) {
  if (!active_) {
    if (error) *error = QStringLiteral("Part correction flow is not active");
    return false;
  }
  const auto state = availability();
  if (!state.enabled || !stagedStep_.has_value()) {
    const QString reason = state.reason.isEmpty()
        ? QStringLiteral("Unavailable: Part correction parameters are not staged")
        : state.reason;
    if (error) *error = reason;
    emit rejected(reason);
    return false;
  }
  bool noOp = false;
  if (!controller_.applyPartCorrectionToCurrentPart(*stagedStep_, error, &noOp)) {
    if (error) emit rejected(*error);
    return false;
  }
  lastNoOp_ = noOp;
  active_ = false;
  stagedStep_.reset();
  emit finished(!noOp);
  return true;
}

void PartCorrectionFlow::cancel() {
  if (!active_) return;
  active_ = false;
  stagedStep_.reset();
  emit cancelled();
  emit finished(false);
}

} // namespace ltc
