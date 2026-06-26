#pragma once

#include <QObject>
#include <QThread>
#include <core/tube_document.h>
#include <pipeline/PipelineRunner.h>
#include "PipelineWorker.h"

namespace ltc {

class DocumentController : public QObject {
    Q_OBJECT

public:
    explicit DocumentController(QObject* parent = nullptr);
    ~DocumentController();

    // --- Document access ---
    const TubeDocument& doc() const;

    // Mutable access — only use before generate() to sync params.
    TubeDocument& docMutable();

    // --- Pipeline commands ---
    void importStep(const QString& path);
    void importDxf(const QString& path);
    void generate();
    void exportGcode(const QString& path);

    // --- Selection ---
    void selectFeature(int featureId);
    void deselectFeature();
    int selectedFeatureId() const;

    // --- Feature management ---
    void setFeatureEnabled(int featureId, bool enabled);

    // --- State ---
    bool isDirty() const;
    bool hasToolpaths() const;
    bool hasFeatures() const;
    bool isGenerating() const;
    void markDirty();

signals:
    // --- Pipeline feedback ---
    void importComplete(bool success, const QString& message);
    void generateStarted();
    void stageProgress(int stageIndex, const QString& stageName);
    void generateComplete(bool success, const QStringList& warnings);
    void exportComplete(bool success, const QString& message);

    // --- Selection ---
    void featureSelected(int featureId);
    void featureDeselected();

    // --- Data changed ---
    void documentChanged();
    void featuresChanged();
    void toolpathsChanged();
    void dirtyStateChanged(bool dirty);

private slots:
    void onStageStarted(int stageIndex, const QString& stageName);
    void onPipelineComplete(bool success, const QStringList& warnings);

private:
    TubeDocument doc_;
    QThread* workerThread_ = nullptr;
    PipelineWorker* worker_ = nullptr;
    bool dirty_ = false;
    bool generating_ = false;
    int selectedFeatureId_ = -1;

    void setDirty(bool d);
};

} // namespace ltc
