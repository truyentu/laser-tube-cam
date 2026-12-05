#pragma once

#include <QWidget>
#include <set>
#include <map>
#include <QColor>
#include <QJsonObject>
#include <core/tube_profile.h>
#include <core/part_draw_spec.h>
#include <core/toolpath.h>
#include <core/cut_feature.h>
#include <core/result_scene.h>
#include <core/cam_path_scene.h>
#include <filesystem>
#include <optional>
#include "ViewTools.h"
#include "SimulationTrajectory.h"

namespace ltc {

void configureSafeViewportSurfaceFormat();

class ITubeAnalyzer;
enum class CraftPickMode {
    None,
    StartPick,
    MicrojointPick,
    ManualCutoffPick,
    BridgePick,
    DrawTextPick,
    WrappingLinePick,
    CurveSegmentPick
};

enum class ViewportBgPreset {
    IceSteelLight = 0, // Default Option C: #B8C7D9 -> #E2E8F0 (SolidWorks / Inventor Light CAD)
    SteelHorizon  = 1, // Option A: #2B3D54 -> #4B627E (CAD Steel Horizon)
    SoftSlate     = 2, // Option B: #334155 -> #52637A (Soft Industrial Slate)
    ClassicBlack  = 3  // Classic #000000
};

class TubeViewerWidget : public QWidget {
    Q_OBJECT

public:
    explicit TubeViewerWidget(QWidget* parent = nullptr);
    ~TubeViewerWidget() override;

    void displayTube(const TubeProfile& profile);
    void displayStepShape(const std::filesystem::path& stepFile);
    bool displaySourceGeometry(const ImportedGeometry &, const std::optional<SourceAsset> &);
    bool displaySmartDrawPreview(const PartDrawSpec &committed,
                                 const std::optional<SmartDrawFeature> &pendingCutter = std::nullopt,
                                 bool hasCommittedSolid = true);
    QJsonObject smartDrawPreviewDiagnostics() const;

    // Display shape from analyzer (already in normalized coordinate frame)
    void displayAnalyzerShape(ITubeAnalyzer& analyzer);

    void displayToolpath(const ToolpathSet& toolpaths, const TubeProfile& profile);
    // Display the detached current-part CAM scene. This is presentation-only:
    // it never generates paths or mutates the document/cache.
    bool displayCamPathScene(const CamPathScene& scene);
    void clearPathOverlay();
    QJsonObject camSceneDiagnostics() const;
    void showCamSceneStatus(const QString& reason, bool current);
    void displayFeatureBoundaries(const FeatureList& features);
    bool displayResultScene(const ResultScene& scene);
    void showResultUnavailable(const QString& reason);
    void highlightResultPlacement(const QString& placementId);
    void setMergePlacementRange(bool active,const std::vector<std::string>& ids);
    void showResultContourState(const std::vector<std::string>& order,
        const std::set<std::string>& selected, const QString& active, bool manual,
        bool redraw = true);
    void setSourceLayerColors(const std::map<int,QColor>& colors);
    void applyHBeamRootLayer2VisualSplit(const TubeProfile& profile,
                                         const FeatureList& features,
                                         const std::map<int, QColor>& colors,
                                         const ProcessLabelsConfig& processLabels,
                                         const std::set<int>& layer1FeatureIds = {},
                                         const QColor& layer2CutColor = QColor("#FFFF00"));

    // Selection highlight (multi-select)
    void highlightFeatures(const std::set<int>& featureIds);
    void clearHighlight();
    void highlightContours(const std::set<ContourRef>& refs);

    // Origin coordinate system — bộ trục XYZ tại gốc phôi (0,0,0) trong không gian
    // 3D, khác với triedron xám ở góc viewport. setOriginAxes() nhận profile để
    // tính độ dài trục theo đường kính ống.
    void setOriginAxes(const TubeProfile& profile);
    void setShowOriginAxes(bool visible);

    // Serial number — số thứ tự cắt hiển thị cạnh mỗi biên dạng (tên lấy theo
    // TubeKit). Nhãn do displayToolpath() tạo; hàm này chỉ bật/tắt hiển thị.
    void setShowFeatureLabels(bool visible);
    // Boundary traversal starts only; independent of future authored Craft intent.
    void setShowPathStarts(bool visible);
    bool showPathStarts() const;
    void setViewPreset(const QString& preset);
    void setTubeKitCamViewPreset(const QString& preset);
    void setViewContext(const QString& token,bool available);
    void setViewOverlayData(const ViewInventory&,std::shared_ptr<const CamPathScene>);
    void setViewOverlay(const QString& name,bool visible);
    void setMeasureMode(bool active);
    bool isMeasureMode() const;
    bool acceptMeasurePoint(const Vec3& point);
    QJsonObject viewToolDiagnostics() const;
    void setCraftPickContext(const QString &,bool available);
    void setCraftPickMode(CraftPickMode);
    bool cancelOrStepBackCraftPick();
    CraftPickMode craftPickMode() const;
    double craftPickToleranceMm() const;
    bool acceptCraftPoint(const Vec3 &,std::optional<ContourRef> preferred=std::nullopt,
                          Qt::KeyboardModifiers mods=Qt::NoModifier);

    // Display toggles
    void setShowTube(bool visible);
    void setBackgroundColor(const QColor& color);
    void setViewportBgPreset(ViewportBgPreset preset);
    ViewportBgPreset viewportBgPreset() const;
    bool isLightViewport() const;
    void setViewportGradientEnabled(bool enabled);
    bool isViewportGradientEnabled() const;
    void setShowChuckDeadZone(bool visible);
    bool showChuckDeadZone() const;
    void setViewportFullscreenState(bool active);
    bool isViewportFullscreen() const;
    // C187: read-only semi-transparent red bands for Mach3WPF Flow 2B bend exclusion zones (no-op when empty).
    void setBendExclusionZones(const std::vector<std::pair<double, double>> &zones, double tubeRadiusMm);
    const std::vector<std::pair<double, double>> &bendExclusionZones() const;
    double bendExclusionRadiusMm() const;
    void setShowBoundaries(bool visible);
    void setShowToolpath(bool visible);
    void setShowLaserCone(bool visible);

    // Animation & 4-Axis XYZA Head Simulation support
    void updateFrame(double x, double a, bool laserOn);
    void createLaserMarker(double tubeRadius, double standoff);
    void setSeamAngle(double angleDeg);
    void setActiveCuttingHeadPreset(const CuttingHeadPreset &preset);
    void setSystemDisplayPrefs(CircleExpressionMode circleMode, SystemUnitMode unitMode);
    void applyDynamicSimulationPose(const SimPose4Axis &pose,
                                    const std::vector<SimPolylineChain> &travelLinks,
                                    const QString &headModel = QStringLiteral("BC.BM03E.1002"));
    void applyDynamicSimulationPose(const SimTrajectory4Axis &traj,
                                    const SimPose4Axis &pose,
                                    const QString &headModel = QStringLiteral("BC.BM03E.1002"));
    void setSimulationPlaying(bool playing);
    void clearDynamicSimulationPose();
    QJsonObject simulationDiagnostics() const;

    void clearAll();
    void fitAll();

    // Tube info overlay (Task 1.1)
    void setTubeInfo(const TubeProfile& profile, std::optional<double> nominalCornerRadiusMm = std::nullopt);
    void setShowTubeInfo(bool visible);

    // Actual OCCT framebuffer for app-owned review captures (not an HTML fixture).
    bool saveRenderedView(const QString& path);

signals:
    void craftPointPicked(const ltc::Vec3 &,const std::optional<ltc::ContourRef> &,double widthMm,bool moveStart);
    void craftSegmentPicked(ltc::CraftPickMode mode, const ltc::Vec3 &startPt,
                            const std::optional<ltc::ContourRef> &startRef,
                            const ltc::Vec3 &endPt,
                            const std::optional<ltc::ContourRef> &endRef);
    void partCorrectionPointPicked(ltc::CraftPickMode mode, const ltc::Vec3 &pt,
                                   const std::optional<ltc::ContourRef> &ref,
                                   Qt::KeyboardModifiers mods);
    void partCorrectionWrapSegmentPicked(const ltc::Vec3 &startPt, const ltc::Vec3 &endPt,
                                         Qt::KeyboardModifiers mods);
    void partCorrectionPickCancelled(ltc::CraftPickMode mode);
    void measureModeChanged(bool active);
    void measurementCompleted(const QString& summary);
    void resultPlacementClicked(const QString& resultId, const QString& placementId);
    void resultContourClicked(const QString& resultId, const QString& contourId);
    void featureClicked(int featureId);
    void contourClicked(const ltc::ContourRef& contour);
    void emptyClicked();
    // Click vào thân ống → chọn toàn bộ biên dạng (như TubeKit). Tách khỏi
    // emptyClicked() vì hai thao tác cho kết quả trái ngược nhau.
    void tubeClicked();
    void contextAction(const QString& action, int featureId);
    void autoNestRequested();
    void rapidOverlayToggled(bool enabled);
    void chuckDisplayToggled(bool enabled);
    void pathStartsToggled(bool enabled);
    void fullscreenToggleRequested(bool active);
    void viewportPresetChanged(ltc::ViewportBgPreset preset, bool isLight);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    QPaintEngine* paintEngine() const override;

private:
    void layoutViewCaptions();
    std::optional<Vec3> pickViewPoint(const QPoint&);
    void refreshViewOverlays();
    void refreshPlacedViewPaths();
    void updateMeasurePreview(const Vec3&);
    void updateWrapPreview(const Vec3&, bool shiftAlternate);
    void applyDynamicSimulationPoseImpl(const SimTrajectory4Axis *trajOrNull,
                                        const SimPose4Axis &pose,
                                        const std::vector<SimPolylineChain> &travelLinks,
                                        const QString &headModel);
    class Impl;
    Impl* impl_;
};

} // namespace ltc
