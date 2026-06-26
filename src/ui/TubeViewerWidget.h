#pragma once

#include <QWidget>
#include <core/tube_profile.h>
#include <core/toolpath.h>
#include <core/cut_feature.h>
#include <filesystem>

namespace ltc {

class TubeViewerWidget : public QWidget {
    Q_OBJECT

public:
    explicit TubeViewerWidget(QWidget* parent = nullptr);
    ~TubeViewerWidget() override;

    void displayTube(const TubeProfile& profile);
    void displayStepShape(const std::filesystem::path& stepFile);
    void displayToolpath(const ToolpathSet& toolpaths, const TubeProfile& profile);
    void displayFeatureBoundaries(const FeatureList& features);

    // Selection highlight
    void highlightFeature(int featureId);
    void clearHighlight();

    // Display toggles
    void setShowTube(bool visible);
    void setShowBoundaries(bool visible);
    void setShowToolpath(bool visible);
    void setShowLaserCone(bool visible);

    // Animation support
    void updateFrame(double x, double a, bool laserOn);
    void createLaserMarker(double tubeRadius, double standoff);
    void setSeamAngle(double angleDeg);

    void clearAll();
    void fitAll();

signals:
    void featureClicked(int featureId);
    void emptyClicked();
    void contextAction(const QString& action, int featureId);

protected:
    void showEvent(QShowEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    QPaintEngine* paintEngine() const override;

private:
    class Impl;
    Impl* impl_;
};

} // namespace ltc
