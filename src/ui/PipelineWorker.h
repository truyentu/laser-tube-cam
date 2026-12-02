#pragma once

#include <QObject>
#include <QThread>
#include <core/tube_document.h>
#include <pipeline/PipelineRunner.h>
#include <pipeline/CamGeneration.h>

namespace ltc {

struct StageResult {
    bool success = true;
    QString errorMessage;
    QStringList warnings;
};

class PipelineWorker : public QObject {
    Q_OBJECT

public:
    explicit PipelineWorker(QObject* parent = nullptr);
    void runCam(CamGenerationRequest request);

public slots:
    void runPipeline(TubeDocument* doc);

signals:
    void camComplete(const CamGenerationResult &);
    void stageStarted(int stageIndex, const QString& stageName);
    void stageComplete(int stageIndex, const StageResult& result);
    void pipelineComplete(bool success, const QStringList& allWarnings);

private:
    PipelineRunner runner_;
};

} // namespace ltc

Q_DECLARE_METATYPE(ltc::CamGenerationResult)
