#include "DocumentController.h"
#include <QFile>
#include <QTextStream>
#include <geometry/api/GeometryFactory.h>
#include <import/DxfImportStage.h>
#include <import/StepImportStage.h>

namespace ltc {

DocumentController::DocumentController(QObject* parent)
    : QObject(parent)
{
    workerThread_ = new QThread(this);
    worker_ = new PipelineWorker();
    worker_->moveToThread(workerThread_);

    connect(workerThread_, &QThread::finished, worker_, &QObject::deleteLater);
    connect(worker_, &PipelineWorker::stageStarted,
            this, &DocumentController::onStageStarted);
    connect(worker_, &PipelineWorker::pipelineComplete,
            this, &DocumentController::onPipelineComplete);

    workerThread_->start();
}

DocumentController::~DocumentController() {
    workerThread_->quit();
    workerThread_->wait();
}

const TubeDocument& DocumentController::doc() const { return doc_; }
TubeDocument& DocumentController::docMutable() { return doc_; }

bool DocumentController::isDirty() const { return dirty_; }
bool DocumentController::isGenerating() const { return generating_; }

bool DocumentController::hasToolpaths() const {
    return !doc_.toolpaths.paths.empty();
}

bool DocumentController::hasFeatures() const {
    return !doc_.features.features.empty();
}

void DocumentController::markDirty() { setDirty(true); }

void DocumentController::selectFeature(int featureId) {
    if (selectedFeatureId_ != featureId) {
        selectedFeatureId_ = featureId;
        emit featureSelected(featureId);
    }
}

void DocumentController::deselectFeature() {
    if (selectedFeatureId_ >= 0) {
        selectedFeatureId_ = -1;
        emit featureDeselected();
    }
}

int DocumentController::selectedFeatureId() const { return selectedFeatureId_; }

void DocumentController::setFeatureEnabled(int featureId, bool enabled) {
    for (auto& f : doc_.features.features) {
        if (f.id == featureId) {
            f.enabled = enabled;
            setDirty(true);
            emit featuresChanged();
            return;
        }
    }
}

void DocumentController::setDirty(bool d) {
    if (dirty_ != d) {
        dirty_ = d;
        emit dirtyStateChanged(d);
    }
}

void DocumentController::importStep(const QString& path) {
    auto stepReader = GeometryFactory::createStepReader();
    auto analyzer = GeometryFactory::createTubeAnalyzer();

    StepImportStage importStage;
    auto result = importStage.execute(path.toStdString(), *stepReader, *analyzer);

    if (!result.success) {
        emit importComplete(false, QString::fromStdString(result.errorMessage));
        return;
    }

    doc_.importedGeom.source = ImportSource::STEP;
    doc_.importedGeom.originalFile = path.toStdString();
    doc_.importedGeom.shapeHandle = result.shapeHandle;
    doc_.profile = result.profile;
    doc_.pipelineState.invalidateFrom(PipelineStage::Import);
    doc_.pipelineState.stageValid[0] = true;

    setDirty(true);

    QString msg = QString("STEP: %1 tube, R=%2mm, L=%3mm")
        .arg(doc_.profile.isRound() ? "Round" : "Rect")
        .arg(doc_.profile.outerRadius, 0, 'f', 1)
        .arg(doc_.profile.length, 0, 'f', 1);

    emit featuresChanged();
    emit documentChanged();
    emit importComplete(true, msg);
}

void DocumentController::importDxf(const QString& path) {
    auto dxfReader = GeometryFactory::createDxfReader();
    DxfImportStage importStage;
    auto result = importStage.execute(path.toStdString(), *dxfReader);

    if (!result.success) {
        emit importComplete(false, QString::fromStdString(result.errorMessage));
        return;
    }

    doc_.importedGeom.source = ImportSource::DXF;
    doc_.importedGeom.originalFile = path.toStdString();
    doc_.importedGeom.dxfCutContours = result.cutContours;
    doc_.importedGeom.dxfEngraveContours = result.engraveContours;
    doc_.importedGeom.dxfMarkContours = result.markContours;
    doc_.pipelineState.invalidateFrom(PipelineStage::Import);
    doc_.pipelineState.stageValid[0] = true;

    setDirty(true);

    QString msg = QString("DXF: %1 cut, %2 engrave, %3 mark")
        .arg(result.cutContours.size())
        .arg(result.engraveContours.size())
        .arg(result.markContours.size());

    emit featuresChanged();
    emit documentChanged();
    emit importComplete(true, msg);
}

void DocumentController::generate() {
    if (!doc_.importedGeom.hasGeometry()) {
        emit generateComplete(false, {"No geometry loaded"});
        return;
    }

    if (generating_) return;  // block double-invoke
    generating_ = true;

    emit generateStarted();

    // Invoke worker on its thread (queued connection via moveToThread)
    QMetaObject::invokeMethod(worker_, "runPipeline",
        Qt::QueuedConnection, Q_ARG(ltc::TubeDocument*, &doc_));
}

void DocumentController::onStageStarted(int stageIndex, const QString& stageName) {
    emit stageProgress(stageIndex, stageName);
}

void DocumentController::onPipelineComplete(bool success, const QStringList& warnings) {
    generating_ = false;

    if (success) {
        setDirty(false);
        emit toolpathsChanged();
    }

    emit featuresChanged();
    emit generateComplete(success, warnings);
    emit documentChanged();
}

void DocumentController::exportGcode(const QString& path) {
    if (doc_.gcode.isEmpty()) {
        emit exportComplete(false, "No G-code generated. Run Generate first.");
        return;
    }

    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << QString::fromStdString(doc_.gcode.content);
        emit exportComplete(true, path);
    } else {
        emit exportComplete(false, "Cannot write file: " + path);
    }
}

} // namespace ltc
