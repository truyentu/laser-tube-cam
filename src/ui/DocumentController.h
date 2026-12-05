#pragma once
#include <ordering/ResultOrderOptimizer.h>

#include "PipelineWorker.h"
#include <QObject>
#include <QThread>
#include <unordered_map>
#include <functional>
#include <core/selection_manager.h>
#include <core/tube_document.h>
#include <core/layer_import.h>
#include <core/result_workflow.h>
#include <core/import_options.h>
#include <core/railing_authoring.h>
#include <core/report_snapshot.h>
#include <core/cam_path_scene.h>
#include <pipeline/PipelineRunner.h>
#include <pipeline/CamGeneration.h>
#include <postprocessor/custom/CustomPostProcessor.h>
#include <io/LtcpFormat.h>
#include <io/IAtomicFileStore.h>
#include "JobExportFlow.h"
#include "PartCorrectionFlow.h"

namespace ltc {

struct WrappingPartSpec {
  TubeProfile sectionProfile;
  QString dxfPath;
  double rotateAngleDeg = 0.0;
  double wrapStartingMm = 0.0;
  double leftDistanceMm = 10.0;
  double rightDistanceMm = 10.0;
  bool nestedHoleRecognition = false;
};

struct PreparedLayerImport {
  bool success = false;
  QString message;
  LibraryPart source;
  std::vector<ImportContourEvidence> evidence;
  LayerToken token;
};
struct DocumentSnapshot {
  TubeDocument document;
  std::string currentPartId;
  bool dirty = false;
};

// Detached, read-only presentation data for the current source part. A
// missing scene is intentional: callers keep source geometry visible and
// explain the unavailable/stale boundary instead of drawing a partial overlay.
struct CamPathPresentation {
  std::shared_ptr<const CamPathCache> cache;
  std::shared_ptr<const CamPathScene> scene;
  QString unavailableReason;
  bool available() const { return static_cast<bool>(scene); }
};

class DocumentController : public QObject {
  Q_OBJECT

public:
  explicit DocumentController(QObject *parent = nullptr);
  ~DocumentController();

  // --- Document access ---
  const TubeDocument &doc() const;

  // Mutable access — only use before generate() to sync params.
  TubeDocument &docMutable();

  // --- Pipeline commands ---
  void importStep(const QString &path, const ImportOptions &options={});
  void importDxf(const QString &path);
  PreparedLayerImport prepareDxf(const QString &path) const;
  bool commitImport(const PreparedLayerImport &, const LayerImportOptions &, QString *error=nullptr);
  bool activatePart(const std::string &partId);
  bool setPartDemand(const std::string &partId, int demand);
  bool createCircle(double diameter, double length, double wall,
                    QString *error = nullptr);
  bool createStandardPart(const PartDrawSpec &, QString *error = nullptr);
  bool createSmartDrawnPart(PartDrawSpec spec, QString *error = nullptr);
  bool updateSmartDrawnPart(const std::string &partId, PartDrawSpec spec, QString *error = nullptr);
  static bool measureWrappingDxfBounds(const QString &dxfPath, double rotateAngleDeg,
                                       Vec2 *outSizeMm, QString *error = nullptr);
  bool createWrappingPart(const WrappingPartSpec &spec, QString *error = nullptr);
  bool importProjectEedf(const QString &path, QString *error = nullptr);
  bool createCompiledAuthoringParts(const std::vector<CompiledAuthoringPart> &parts,
                                    bool singleSmartDrawFlag,
                                    QString *error = nullptr);
  bool applyTwoDEdits(const std::string &partId,
                      const std::vector<CamTwoDContour> &newTwoDEdits,
                      const std::vector<std::pair<std::string, std::string>> &existingLayerAssignments = {},
                      QString *error = nullptr);
  bool canDifferentiateProcess() const;
  bool applyProcessDifferentiation(QString *error=nullptr);
  bool setProcessLabels(const ProcessLabelsConfig &,QString *error=nullptr);
  DocumentSnapshot captureSnapshot();
  io::LtcpProject captureProject();
  bool saveProject(const QString &,io::IAtomicFileStore &,QString *error=nullptr);
  bool openProject(const QString &,io::IAtomicFileStore &,QString *error=nullptr);
  QString projectFilename() const {return projectFilename_;}
  QString lastProjectNotice() const {return lastProjectNotice_;}
  // C187: opaque vendor extension JSON (e.g. mach3wpfDatumSync) carried into G3 saves and G4 job exports.
  const std::map<std::string,std::string> &extensionFields() const {return doc_.extensionFields;}
  void setExtensionField(const std::string &key,const std::string &json) {doc_.extensionFields[key]=json;}
  bool restoreSnapshot(const DocumentSnapshot &, QString *error=nullptr);
  bool newProject(bool discardChanges, QString *error=nullptr);
  // Session-local deep copy only; never serializes or reads a project file.
  bool retainSnapshot(const QString &filename, QString *error=nullptr);
  bool hasRetainedSnapshot() const { return retainedSnapshot_.has_value(); }
  QString retainedSnapshotName() const { return retainedName_; }
  std::optional<DocumentSnapshot> retainedSnapshotForOpen() const { return retainedSnapshot_; }
  bool openRetainedSnapshot(QString *error=nullptr);
  CamGenerationRequest snapshotCam(const std::string &partId) const;
  CamGenerationRequest beginCamGeneration(const std::string &partId);
  bool completeCamGeneration(const CamGenerationCandidate &);
  void cancelCamGeneration();
  void requestCamGeneration(const std::string &partId);
  bool compileCamPaths(const std::string &partId, QString *error=nullptr);
  std::shared_ptr<const CamSourcePaths> camPaths(const std::string &partId) const;
  CamPathPresentation camPathPresentation() const;
  void generate();
  void exportGcode(const QString &path);
  Result<std::string, QString> compileG4Gcode(
      ResultScope scope,
      const QString &currentResultId,
      const QStringList &checkedResultIds,
      const PostProcessorOptions &opts = {},
      PostProcessAuditReport *outAudit = nullptr);

  // --- Selection (multi-select) ---
  void selectFeature(int featureId);           // Single select (replaces)
  void toggleFeature(int featureId);           // Toggle (for Shift+click)
  void deselectFeature(int featureId);         // Deselect one
  void clearSelection();                       // Deselect all
  void selectAllFeatures();                    // Select all in doc
  void reverseSelection();                     // Reverse within doc scope
  bool replaceFeatureSelection(const LayerToken&,const std::set<int>&,QString* error=nullptr);
  int selectedFeatureId() const;               // First selected (legacy)
  std::vector<int> selectedFeatureIds() const; // All selected IDs
  bool isFeatureSelected(int featureId) const;

  // --- Feature management ---
  void setFeatureEnabled(int featureId, bool enabled);

  // --- State ---
  bool isDirty() const;
  bool hasToolpaths() const;
  bool hasFeatures() const;
  bool isGenerating() const;
  void markDirty();

  const LayerProject &layerProject() const { return doc_.layerProject; }
  ReportSnapshot reportSnapshot() const;
  ReportSnapshot liveReportSnapshot() const;
  const SystemConfig &systemConfig() const { return doc_.systemConfig; }
  CuttingHeadPreset activeCuttingHeadPreset() const { return resolveActiveCuttingHeadPreset(doc_.systemConfig); }
  bool setSystemConfig(const SystemConfig &cfg, QString *error = nullptr);
  const ReportQuotationConfig &reportQuotation() const { return doc_.reportQuotation; }
  double partUnitPrice(const std::string &partId) const;
  bool setReportQuotation(const ReportQuotationConfig &quote, QString *error = nullptr);
  const std::vector<ReportUserTemplate> &reportUserTemplates() const { return doc_.reportUserTemplates; }
  bool setReportUserTemplates(std::vector<ReportUserTemplate> templates, QString *error = nullptr);
  LayerWorkspace layerWorkspace() const;
  LayersDraft beginLayerEdit() const;
  AssignDraft beginLayerAssign() const;
  LayerImpact commitLayers(const LayersDraft &);
  LayerImpact commitAssign(const AssignDraft &);
  void setActiveViewLayer(int slot);
  void setLayerResultContext(const std::string &resultId);
  void setLayerPartContext();
  void setPlaybackBusy(bool busy);
  bool canAssignLayers() const;
  bool canUseBasicCraft() const;
  CraftDraft beginCraft(CraftOperation) const;
  LayerImpact previewCraftDraft(const CraftDraft &) const;
  LayerImpact commitCraft(const CraftDraft &);
  LayerImpact placeContourStart(const ContourRef &,double normalizedRatio);
  LayerImpact placeContourMicrojoint(const ContourRef &,const ManualMicrojoint &);
  LayerImpact clearCraft(CraftClearKind);
  LayerImpact moveCraft(const MoveIntent &);
  LayerImpact reverseCraft(WindingTarget);
  LayerImpact applyLeadOutsidePlate(double inMm,double outMm);
  LayerImpact flipLead(bool enabled=true);
  LayerImpact setCraftClosure(ClosureMode,double lengthMm);
  LayerImpact applyIntersectHole(IntersectHoleMode mode);
  LayerImpact applyInnerContour();
  LayerImpact clearInnerContour(bool allCurrentPart);
  LayerImpact compensateAllSections(bool allCurrentPartWhenUnselected = false);
  LayerImpact applyWeldseamAvoidance(double seamAngleDeg, double seamWidthMm, double offsetDepthMm,
                                     bool allCurrentPart = false);
  LayerImpact applyMaleFemaleSplicing(SplicingKind kind, double offsetCutMm);
  LayerImpact applyGridCutoff(bool offsetStart, double startOffsetMm, int countX, int countY);
  LayerImpact applyCornerCutoff(bool offsetStart, double startOffsetMm, bool doubleLines, double distanceMm);
  LayerImpact addManualCutoffChord(const ContourRef &ref, Vec2 startChart, Vec2 endChart);
  LayerImpact applyArcFlycut(double fittingAccuracyMm, double maxIntervalMm, bool sortAlongY,
                             bool bySegment, double segmentLengthMm, bool bySurface);
  LayerImpact applySquareFlycut(double allowableDeviationMm, bool sortAlongY,
                                bool bySegment, double segmentLengthMm, bool bySurface);
  LayerImpact applyContourBridge(const ContourRef &a, const ContourRef &b, Vec2 pickStart, Vec2 pickEnd,
                                 double maxDistanceMm, double widthMm);
  LayerImpact applyBridgeGesture(Vec2 pickStart, Vec2 pickEnd, double maxDistanceMm, double widthMm);
  LayerImpact bridgeSelectedContours(double maxDistanceMm, double widthMm);
  double effectivePartLengthMm(const std::string &partId) const;
  bool checkLead(QString *error=nullptr) const;
  bool autoAdjustLeads(QString *error=nullptr);
  bool layerPreviewBlocked() const;
  bool canUseResult(const std::string &resultId, ResultAction action) const;
  bool buildResultExportSummary(ResultScope scope, const QString &currentResultId,
                                const QStringList &selectedResultIds,
                                QString *summary, QString *error = nullptr) const;
  std::shared_ptr<const PreparedJobExport> prepareJobExport(ResultScope, const QString &,
                                                     const QStringList &, QString *error = nullptr);
  std::optional<JobExportReceipt> writeJobExport(const std::shared_ptr<const PreparedJobExport> &,
                                                 const QString &, io::IAtomicFileStore &, QString *error = nullptr);
  bool isJobExportCurrent(const std::shared_ptr<const PreparedJobExport> &) const;
  void cancelJobExport(const std::shared_ptr<const PreparedJobExport> &);
  PartCorrectionContext capturePartCorrectionContext() const;
  bool commitPartCorrection(const PartCorrectionContext &, TubeDocument candidate,
                            const std::set<std::string> &affectedParts,
                            QString *error = nullptr);

  struct SplitLongHoleScopeRequest {
    bool applyCurrentDisplayed = true;
    bool currentAll = false;
    bool applyPartList = false;
    bool partListAll = false;
    std::vector<std::string> checkedPartIds;
    bool applyNestList = false;
    bool nestListAll = false;
    std::vector<std::string> checkedResultIds;
    std::set<std::string> selectedResultContourKeys;
    bool equalParts = true;
    double segmentLengthMm = 20.0;
    double toleranceMm = 0.1;
  };

  static std::vector<CamTwoDContour> generateDrawTextGlyphContours(
      const TubeProfile &profile,
      double seamAngleDeg,
      const QString &fontFamily,
      const QString &text,
      double heightMm,
      const std::string &layerId,
      bool rotate90,
      Vec2 placementChart);

  bool applyPartCorrectionToCurrentPart(PartCorrectionStep step,
                                        QString *error = nullptr,
                                        bool *outNoOp = nullptr);
  bool applyAutoAntiCollisionScope(const ContourVectorProfile &params,
                                   bool allSectionGroups,
                                   QString *error = nullptr,
                                   QStringList *failedPartNames = nullptr);
  bool applySplitLongHoleScopes(const SplitLongHoleScopeRequest &req,
                                QString *error = nullptr,
                                bool *outNoOp = nullptr);
  bool prepareResultPlayback(const std::string &resultId,
                             std::vector<std::string> *order,
                             QString *error = nullptr) const;
  bool sortResult(const std::string &resultId, const std::vector<std::string> &order,
                  QString *error = nullptr);
  bool sortResultAlongY(const std::string &,QString *error=nullptr);
  bool sortResultByFace(const std::string &,double segmentLengthMm,QString *error=nullptr);
  bool stepResultOrder(const std::string &,const std::string &selectedKey,StaticOrderStep,QString *error=nullptr);
  bool setResultLocked(const std::string &resultId,bool locked,QString *error=nullptr);
  bool autoNest(NestScope scope, const std::vector<std::string>& checkedPartIds,
                double stockLengthMm, double gapMm, double reservedTailMm,
                QString *error = nullptr);
  bool autoNest(NestRequest,QString *error=nullptr);
  const std::optional<NestRequest> &nestSessionSettings() const;
  // C187: pre-seed Nest dialog defaults (6 m stock, gap, >= 530 mm chuck dead zone) in Companion sessions.
  void seedNestSessionSettings(double stockLengthMm, double gapMm, double reservedTailMm);
  // Dialog section rows expand policy to member IDs. Selected sources in one
  // section must agree; availability is shared, including retained lock repeats.
  bool autoNest(NestScope scope, const std::vector<std::string>& checkedPartIds,
                const std::unordered_map<std::string, double>& stockByPart,
                double stockLengthMm, double gapMm, double reservedTailMm,
                QString *error = nullptr);
  bool autoNest(NestScope scope, const std::vector<std::string>& checkedPartIds,
                const std::unordered_map<std::string, double>& stockByPart,
                const std::unordered_map<std::string, int>& availabilityByPart,
                double stockLengthMm, double gapMm, double reservedTailMm,
                QString *error = nullptr);
  bool createManualStock(const std::string &partId, double stockLengthMm,
                         double gapMm, double reservedTailMm,
                         QString *error = nullptr,int repeats=1,
                         bool allowIdenticalCoEdge = false,
                         bool allowIslandCoEdge = false,
                         bool islandSamePartsOnly = false,
                         IslandToolpathMode islandToolpath = IslandToolpathMode::ChainingCut);
  bool verifyResult3DNonOverlap(const std::string &resultId,
                                double *maxOverlapVolumeMm3 = nullptr,
                                QString *error = nullptr) const;
  bool placeManualResult(const std::string &resultId, const std::string &partId,
                         QString *error = nullptr);
  bool moveManualPlacement(const std::string &resultId, const std::string &placementId,
                           int delta, QString *error = nullptr);
  bool removeManualPlacement(const std::string &resultId, const std::string &placementId,
                             QString *error = nullptr);
  bool rotateManualPlacement(const std::string &resultId, const std::string &placementId,
                             double deltaDeg, QString *error = nullptr);
  bool flipManualPlacement(const std::string &,const std::string &,QString *error=nullptr);
  std::optional<MergeDraft> prepareManualMerge(const std::string &resultId,
                                                const std::vector<std::string> &placementIds,
                                                QString *error = nullptr) const;
  bool commitManualMerge(const MergeDraft &, QString *error = nullptr);
  bool applyAutoMerge(const AutoMergeRequest &, QString *error = nullptr);
  bool undo(QString *error = nullptr);
  bool redo(QString *error = nullptr);
  bool canUndo() const;
  bool canRedo() const;
  std::size_t undoDepth() const { return undoHistory_.size(); }

signals:
  // --- Pipeline feedback ---
  void importComplete(bool success, const QString &message);
  void generateStarted();
  void stageProgress(int stageIndex, const QString &stageName);
  void generateComplete(bool success, const QStringList &warnings);
  void exportComplete(bool success, const QString &message);
  void projectNotice(const QString &message);

  // --- Selection ---
  void selectionChanged(); // Emitted when selection changes (replaces
                           // featureSelected/featureDeselected)

  // --- Data changed ---
  void documentChanged();
  void featuresChanged();
  void toolpathsChanged();
  void dirtyStateChanged(bool dirty);
  void layersChanged();
  void libraryChanged();
  void currentPartChanged();
  void camPresentationChanged();
  void systemConfigChanged();
  void reportQuotationChanged();
  void reportTemplatesChanged();

private slots:
  void onStageStarted(int stageIndex, const QString &stageName);
  void onPipelineComplete(bool success, const QStringList &warnings);

private:
  TubeDocument doc_;
  SelectionManager selection_; // Task 2.1: Multi-select state
  QThread *workerThread_ = nullptr;
  PipelineWorker *worker_ = nullptr;
  bool dirty_ = false;
  bool generating_ = false;
  LayerWorkspace layerWorkspace_;
  bool playbackBusy_ = false;
  bool layerPreviewBlocked_ = false;
  std::optional<DocumentSnapshot> retainedSnapshot_;
  QString retainedName_;
  QString projectFilename_;
  QString lastProjectNotice_;
  std::uint64_t savedRevision_ = 0;
  std::uint64_t camOperationId_ = 0;
  std::optional<CamGenerationRequest> pendingCam_;
  std::shared_ptr<const PreparedJobExport> pendingJobExport_;
  mutable std::weak_ptr<const CamPathCache> presentationCache_;
  mutable std::shared_ptr<const CamPathScene> presentationScene_;
  mutable ProcessLabelsConfig presentationProcessLabels_;
  mutable std::vector<CamLayer> presentationLayers_;
  std::uint64_t jobExportCamOperation_ = 0;
  bool jobWriteBusy_ = false;
  struct HistoryEntry {
    DocumentSnapshot snapshot;
    LayerWorkspace workspace;
    std::uint64_t expectedGeneration = 0, expectedRevision = 0;
    bool craft = false;
  };
  std::vector<HistoryEntry> undoHistory_, redoHistory_;
  void pushUndoSnapshot(const DocumentSnapshot &,const LayerWorkspace &,bool craft=false);
  LayerImpact mutateCraft(const std::vector<ContourRef> &,const std::function<bool(ContourCraftIntent &,const ContourRef &)> &);
  void appendSource(LibraryPart source, const std::vector<std::string> &targets={});
  void storeActiveSource();
  void loadSource(const LibraryPart &source);
  void replaceValidatedDocument(DocumentSnapshot);
  void refreshPreviewGate();
  void finishLayerCommit(const LayerImpact &);
  std::vector<CraftContour> craftContours() const;

  void setDirty(bool d);
};

inline bool measureWrappingDxfBounds(const QString &dxfPath, double rotateAngleDeg,
                                     Vec2 *outSizeMm, QString *error = nullptr) {
  return DocumentController::measureWrappingDxfBounds(dxfPath, rotateAngleDeg, outSizeMm, error);
}

} // namespace ltc
