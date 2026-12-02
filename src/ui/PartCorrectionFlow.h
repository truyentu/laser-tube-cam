#pragma once

#include <QObject>
#include <QString>
#include <core/part_correction.h>
#include <core/project_layers.h>
#include <cstdint>
#include <optional>
#include <string>

namespace ltc {

class DocumentController;

enum class PartCorrectionOperation {
  RCornerAdjust,
  Mirror,
  RotateSection,
  ReRotate,
  DrawText,
  WrappingLine,
  CurveSegment,
  MergeConnectingLine,
  BreakCurve,
  SplitLongHole,
  ReplaceAsLine,
  QuickSpecialToolpath,
  AutoAntiCollision,
  ManualContourVector
};

struct PartCorrectionContext {
  LayerToken token;
  std::uint64_t generation = 0;
  std::uint64_t revision = 0;
  std::uint64_t epoch = 0;
  std::string partId;
  bool resultContext = false;
};

struct PartCorrectionAvailability {
  bool enabled = false;
  QString reason;
};

class PartCorrectionFlow final : public QObject {
  Q_OBJECT

public:
  explicit PartCorrectionFlow(DocumentController &, QObject *parent = nullptr);

  DocumentController &controller() { return controller_; }
  const DocumentController &controller() const { return controller_; }

  bool begin(PartCorrectionOperation, QString *error = nullptr);
  const PartCorrectionContext &context() const { return context_; }
  PartCorrectionAvailability availability() const;

  void stageStep(PartCorrectionStep step);
  void clearStagedStep();
  bool hasStagedStep() const { return stagedStep_.has_value(); }

  bool commit(QString *error = nullptr);
  bool lastCommitWasNoOp() const { return lastNoOp_; }
  void cancel();
  bool active() const { return active_; }
  PartCorrectionOperation operation() const { return operation_; }

signals:
  void changed();
  void cancelled();
  void rejected(const QString &reason);
  void finished(bool committed);

private:
  DocumentController &controller_;
  PartCorrectionOperation operation_ = PartCorrectionOperation::RCornerAdjust;
  PartCorrectionContext context_;
  std::optional<PartCorrectionStep> stagedStep_;
  bool active_ = false;
  bool lastNoOp_ = false;
};

} // namespace ltc
