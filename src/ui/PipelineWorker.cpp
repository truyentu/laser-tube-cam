#include "PipelineWorker.h"

namespace ltc {

PipelineWorker::PipelineWorker(QObject* parent)
    : QObject(parent) {}

void PipelineWorker::runCam(CamGenerationRequest request) {
    emit camComplete(generateCam(request));
}

void PipelineWorker::runPipeline(TubeDocument* doc) {
    const QStringList stageNames = {
        "Import", "Recognition", "Unwrap", "Toolpath",
        "Compensation", "Ordering", "Kinematics", "PostProcess"
    };

    QStringList allWarnings;
    bool success = true;

    // Emit stage progress (pipeline runs as single call for now)
    for (int i = 0; i < stageNames.size(); i++) {
        emit stageStarted(i, stageNames[i]);
    }

    // Run full pipeline
    // Legacy Generate remains a full explicit rebuild. The controller advances
    // the topology epoch afterwards; layer-aware process edits block this path.
    doc->pipelineState.invalidateFrom(PipelineStage::Recognition);
    runner_.rebuildFrom(*doc, PipelineStage::Import);

    // Check success
    success = !doc->toolpaths.paths.empty();

    // Emit per-stage completion
    for (int i = 0; i < stageNames.size(); i++) {
        StageResult result;
        result.success = doc->pipelineState.stageValid[i];
        emit stageComplete(i, result);
    }

    emit pipelineComplete(success, allWarnings);
}

} // namespace ltc
