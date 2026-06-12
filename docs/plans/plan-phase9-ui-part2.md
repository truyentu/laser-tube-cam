# Phase 9: Qt UI (Part 2/2) — TubeViewer, FeatureTree, PropertyPanel

> Continues from [plan-phase9-ui-part1.md](plan-phase9-ui-part1.md)

---

## Task 3: TubeViewer (Pimpl — OCCT AIS)

**Files:**
- Create: `src/ui/viewer/TubeViewer.h`
- Create: `src/ui/viewer/TubeViewer.cpp`

- [ ] **Step 1: Implement TubeViewer.h (OCCT-free)**

```cpp
#pragma once

#include <QWidget>
#include <core/tube_profile.h>
#include <core/cut_feature.h>
#include <core/toolpath.h>
#include <memory>

namespace ltc::ui {

class TubeViewerImpl;  // pimpl — OCCT internals hidden

enum class ViewPreset { Iso, Front, Top, UnwrapFlat };

class TubeViewer : public QWidget {
    Q_OBJECT

public:
    explicit TubeViewer(QWidget* parent = nullptr);
    ~TubeViewer();

    void displayTube(const ltc::TubeProfile& profile);
    void displayFeatures(const ltc::FeatureList& features);
    void displayToolpath(const ltc::ToolpathSet& paths);
    void highlightFeature(int featureId);
    void setViewPreset(ViewPreset preset);
    void fitAll();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    std::unique_ptr<TubeViewerImpl> impl_;
};

} // namespace ltc::ui
```

- [ ] **Step 2: Implement TubeViewer.cpp (OCCT includes here)**

```cpp
#include "TubeViewer.h"

// OCCT headers — ONLY in this .cpp file
#include <V3d_View.hxx>
#include <V3d_Viewer.hxx>
#include <AIS_InteractiveContext.hxx>
#include <AIS_Shape.hxx>
#include <OpenGl_GraphicDriver.hxx>
#include <Aspect_DisplayConnection.hxx>
#include <Aspect_NeutralWindow.hxx>
#include <BRepPrimAPI_MakeCylinder.hxx>
#include <BRepPrimAPI_MakeBox.hxx>
#include <Quantity_Color.hxx>
#include <Graphic3d_MaterialAspect.hxx>

#include <QResizeEvent>
#include <QMouseEvent>

namespace ltc::ui {

class TubeViewerImpl {
public:
    Handle(V3d_Viewer)              viewer;
    Handle(V3d_View)                view;
    Handle(AIS_InteractiveContext)  context;
    Handle(AIS_Shape)               tubeShape;

    bool initialized = false;
    QPoint lastMousePos;

    void init(WId winId, int width, int height) {
        Handle(Aspect_DisplayConnection) displayConn = new Aspect_DisplayConnection();
        Handle(OpenGl_GraphicDriver) driver = new OpenGl_GraphicDriver(displayConn);

        viewer = new V3d_Viewer(driver);
        viewer->SetDefaultLights();
        viewer->SetLightOn();

        context = new AIS_InteractiveContext(viewer);

        view = viewer->CreateView();

        Handle(Aspect_NeutralWindow) window = new Aspect_NeutralWindow();
        window->SetNativeHandle((Aspect_Drawable)winId);
        window->SetSize(width, height);
        view->SetWindow(window);

        if (!window->IsMapped()) window->Map();

        view->SetBackgroundColor(Quantity_NOC_GRAY90);
        view->MustBeResized();
        view->TriedronDisplay(Aspect_TOTP_LEFT_LOWER, Quantity_NOC_BLACK, 0.08);

        initialized = true;
    }
};

TubeViewer::TubeViewer(QWidget* parent)
    : QWidget(parent), impl_(std::make_unique<TubeViewerImpl>()) {
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_NoSystemBackground);
    setMouseTracking(true);
    setMinimumSize(400, 300);
}

TubeViewer::~TubeViewer() = default;

void TubeViewer::displayTube(const ltc::TubeProfile& profile) {
    if (!impl_->initialized) {
        impl_->init(winId(), width(), height());
    }

    impl_->context->RemoveAll(false);

    TopoDS_Shape shape;
    if (profile.isRound()) {
        shape = BRepPrimAPI_MakeCylinder(
            gp_Ax2(gp_Pnt(0, 0, 0), gp_Dir(1, 0, 0)),
            profile.outerRadius, profile.length).Shape();
    } else {
        // Simplified box for rect tube visualization
        shape = BRepPrimAPI_MakeBox(
            gp_Pnt(0, -profile.width/2, -profile.height/2),
            profile.length, profile.width, profile.height).Shape();
    }

    impl_->tubeShape = new AIS_Shape(shape);
    impl_->tubeShape->SetTransparency(0.5);
    impl_->tubeShape->SetColor(Quantity_NOC_GRAY70);
    impl_->context->Display(impl_->tubeShape, false);

    fitAll();
}

void TubeViewer::displayFeatures(const ltc::FeatureList& /*features*/) {
    // TODO: draw feature boundaries as colored wires
}

void TubeViewer::displayToolpath(const ltc::ToolpathSet& /*paths*/) {
    // TODO: draw toolpath as green polylines, rapids as red dashed
}

void TubeViewer::highlightFeature(int /*featureId*/) {
    // TODO: highlight selected feature in orange
}

void TubeViewer::setViewPreset(ViewPreset preset) {
    if (!impl_->initialized) return;
    switch (preset) {
        case ViewPreset::Iso:   impl_->view->SetProj(V3d_XposYposZpos); break;
        case ViewPreset::Front: impl_->view->SetProj(V3d_Xpos); break;
        case ViewPreset::Top:   impl_->view->SetProj(V3d_Zpos); break;
        default: break;
    }
    impl_->view->FitAll();
    impl_->view->Redraw();
}

void TubeViewer::fitAll() {
    if (!impl_->initialized) return;
    impl_->view->FitAll();
    impl_->view->Redraw();
}

void TubeViewer::resizeEvent(QResizeEvent*) {
    if (impl_->initialized) {
        impl_->view->MustBeResized();
    }
}

void TubeViewer::paintEvent(QPaintEvent*) {
    if (impl_->initialized) {
        impl_->view->Redraw();
    }
}

void TubeViewer::mousePressEvent(QMouseEvent* event) {
    impl_->lastMousePos = event->pos();
    if (event->button() == Qt::MiddleButton) {
        impl_->view->StartRotation(event->pos().x(), event->pos().y());
    }
}

void TubeViewer::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() & Qt::MiddleButton) {
        impl_->view->Rotation(event->pos().x(), event->pos().y());
    } else if (event->buttons() & Qt::RightButton) {
        impl_->view->Pan(event->pos().x() - impl_->lastMousePos.x(),
                         impl_->lastMousePos.y() - event->pos().y());
    }
    impl_->lastMousePos = event->pos();
}

void TubeViewer::mouseReleaseEvent(QMouseEvent*) {}

void TubeViewer::wheelEvent(QWheelEvent* event) {
    if (!impl_->initialized) return;
    double delta = event->angleDelta().y() > 0 ? 1.1 : 0.9;
    impl_->view->SetZoom(delta);
}

} // namespace ltc::ui
```

- [ ] **Step 3: Commit**

```powershell
git add src/ui/viewer/
git commit -m "feat(ui): implement TubeViewer with OCCT AIS (pimpl pattern)"
```

---

## Task 4: FeatureTreeModel

**Files:**
- Create: `src/ui/tree/FeatureTreeModel.h`
- Create: `src/ui/tree/FeatureTreeModel.cpp`

- [ ] **Step 1: Implement FeatureTreeModel.h**

```cpp
#pragma once

#include <QAbstractItemModel>
#include <core/cut_feature.h>

namespace ltc::ui {

class FeatureTreeModel : public QAbstractItemModel {
    Q_OBJECT

public:
    explicit FeatureTreeModel(QObject* parent = nullptr);

    void setFeatures(const ltc::FeatureList& features);

    // QAbstractItemModel interface
    QModelIndex index(int row, int col, const QModelIndex& parent = {}) const override;
    QModelIndex parent(const QModelIndex& child) const override;
    int rowCount(const QModelIndex& parent = {}) const override;
    int columnCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;

private:
    ltc::FeatureList features_;
    QString featureTypeName(ltc::FeatureType type) const;
};

} // namespace ltc::ui
```

- [ ] **Step 2: Implement FeatureTreeModel.cpp**

```cpp
#include "FeatureTreeModel.h"

namespace ltc::ui {

FeatureTreeModel::FeatureTreeModel(QObject* parent)
    : QAbstractItemModel(parent) {}

void FeatureTreeModel::setFeatures(const ltc::FeatureList& features) {
    beginResetModel();
    features_ = features;
    endResetModel();
}

QModelIndex FeatureTreeModel::index(int row, int col, const QModelIndex&) const {
    if (row < 0 || row >= (int)features_.features.size()) return {};
    return createIndex(row, col);
}

QModelIndex FeatureTreeModel::parent(const QModelIndex&) const {
    return {};  // flat list for MVP
}

int FeatureTreeModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return static_cast<int>(features_.features.size());
}

int FeatureTreeModel::columnCount(const QModelIndex&) const { return 1; }

QVariant FeatureTreeModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || role != Qt::DisplayRole) return {};
    int row = index.row();
    if (row < 0 || row >= (int)features_.features.size()) return {};

    const auto& f = features_.features[row];
    return QString("#%1 %2").arg(f.id).arg(featureTypeName(f.type));
}

QString FeatureTreeModel::featureTypeName(ltc::FeatureType type) const {
    switch (type) {
        case ltc::FeatureType::CircularHole: return "Hole";
        case ltc::FeatureType::OvalHole:     return "Oval";
        case ltc::FeatureType::RectSlot:     return "Slot";
        case ltc::FeatureType::CopeCut:      return "Cope";
        case ltc::FeatureType::MiterCut:     return "Miter";
        case ltc::FeatureType::FreeformCutout: return "Cutout";
        case ltc::FeatureType::StraightEndCut: return "End Cut";
        case ltc::FeatureType::AngledEndCut: return "Angled End";
        case ltc::FeatureType::CompoundEndCut: return "Compound End";
        case ltc::FeatureType::Engrave:      return "Engrave";
        case ltc::FeatureType::Mark:         return "Mark";
        default: return "Unknown";
    }
}

} // namespace ltc::ui
```

- [ ] **Step 3: Commit**

```powershell
git add src/ui/tree/
git commit -m "feat(ui): implement FeatureTreeModel"
```

---

## Task 5: PropertyPanel

**Files:**
- Create: `src/ui/params/PropertyPanel.h`
- Create: `src/ui/params/PropertyPanel.cpp`

- [ ] **Step 1: Implement PropertyPanel.h**

```cpp
#pragma once

#include <QWidget>
#include <core/tube_profile.h>
#include <core/process_params.h>

class QDoubleSpinBox;
class QCheckBox;
class QComboBox;

namespace ltc::ui {

class PropertyPanel : public QWidget {
    Q_OBJECT

public:
    explicit PropertyPanel(QWidget* parent = nullptr);

    void setProfile(const ltc::TubeProfile& profile);
    ltc::ProcessParams getParams() const;

signals:
    void paramChanged();

private:
    void setupUI();

    // Kerf
    QDoubleSpinBox* kerfWidth_ = nullptr;
    // Lead-in
    QComboBox*      leadInType_ = nullptr;
    QDoubleSpinBox* leadInRadius_ = nullptr;
    QDoubleSpinBox* overcut_ = nullptr;
    // Cutting
    QDoubleSpinBox* feedrate_ = nullptr;
    QDoubleSpinBox* power_ = nullptr;
    QDoubleSpinBox* pierceTime_ = nullptr;
    // Ordering
    QCheckBox*      insideFirst_ = nullptr;
    QCheckBox*      optimizeTravel_ = nullptr;
    QCheckBox*      endCutLast_ = nullptr;
};

} // namespace ltc::ui
```

- [ ] **Step 2: Implement PropertyPanel.cpp**

```cpp
#include "PropertyPanel.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>

namespace ltc::ui {

PropertyPanel::PropertyPanel(QWidget* parent) : QWidget(parent) {
    setupUI();
}

void PropertyPanel::setupUI() {
    auto* layout = new QVBoxLayout(this);

    // Kerf group
    auto* kerfGroup = new QGroupBox("Kerf Compensation");
    auto* kerfLayout = new QFormLayout(kerfGroup);
    kerfWidth_ = new QDoubleSpinBox;
    kerfWidth_->setRange(0.0, 1.0); kerfWidth_->setSingleStep(0.01);
    kerfWidth_->setValue(0.2); kerfWidth_->setSuffix(" mm");
    kerfLayout->addRow("Width:", kerfWidth_);
    layout->addWidget(kerfGroup);

    // Lead-in group
    auto* leadGroup = new QGroupBox("Lead-In/Out");
    auto* leadLayout = new QFormLayout(leadGroup);
    leadInType_ = new QComboBox;
    leadInType_->addItems({"Arc", "Line", "None"});
    leadLayout->addRow("Type:", leadInType_);
    leadInRadius_ = new QDoubleSpinBox;
    leadInRadius_->setRange(0.5, 20.0); leadInRadius_->setValue(3.0);
    leadInRadius_->setSuffix(" mm");
    leadLayout->addRow("Radius:", leadInRadius_);
    overcut_ = new QDoubleSpinBox;
    overcut_->setRange(0.0, 5.0); overcut_->setValue(1.0);
    overcut_->setSuffix(" mm");
    leadLayout->addRow("Overcut:", overcut_);
    layout->addWidget(leadGroup);

    // Cutting group
    auto* cutGroup = new QGroupBox("Cutting");
    auto* cutLayout = new QFormLayout(cutGroup);
    feedrate_ = new QDoubleSpinBox;
    feedrate_->setRange(100, 50000); feedrate_->setValue(3000);
    feedrate_->setSuffix(" mm/min");
    cutLayout->addRow("Feedrate:", feedrate_);
    power_ = new QDoubleSpinBox;
    power_->setRange(0, 10000); power_->setValue(1000);
    power_->setSuffix(" W");
    cutLayout->addRow("Power:", power_);
    pierceTime_ = new QDoubleSpinBox;
    pierceTime_->setRange(0, 2000); pierceTime_->setValue(200);
    pierceTime_->setSuffix(" ms");
    cutLayout->addRow("Pierce Time:", pierceTime_);
    layout->addWidget(cutGroup);

    // Ordering group
    auto* orderGroup = new QGroupBox("Ordering");
    auto* orderLayout = new QVBoxLayout(orderGroup);
    insideFirst_ = new QCheckBox("Inside first"); insideFirst_->setChecked(true);
    optimizeTravel_ = new QCheckBox("Optimize travel"); optimizeTravel_->setChecked(true);
    endCutLast_ = new QCheckBox("End cut last"); endCutLast_->setChecked(true);
    orderLayout->addWidget(insideFirst_);
    orderLayout->addWidget(optimizeTravel_);
    orderLayout->addWidget(endCutLast_);
    layout->addWidget(orderGroup);

    layout->addStretch();

    // Connect signals
    auto notify = [this]() { emit paramChanged(); };
    connect(kerfWidth_, &QDoubleSpinBox::valueChanged, this, notify);
    connect(leadInType_, &QComboBox::currentIndexChanged, this, notify);
    connect(leadInRadius_, &QDoubleSpinBox::valueChanged, this, notify);
    connect(overcut_, &QDoubleSpinBox::valueChanged, this, notify);
    connect(feedrate_, &QDoubleSpinBox::valueChanged, this, notify);
    connect(power_, &QDoubleSpinBox::valueChanged, this, notify);
    connect(insideFirst_, &QCheckBox::toggled, this, notify);
    connect(optimizeTravel_, &QCheckBox::toggled, this, notify);
    connect(endCutLast_, &QCheckBox::toggled, this, notify);
}

void PropertyPanel::setProfile(const ltc::TubeProfile& /*profile*/) {
    // Could display tube info — MVP just shows params
}

ltc::ProcessParams PropertyPanel::getParams() const {
    ltc::ProcessParams p;
    p.kerf.width = kerfWidth_->value();
    p.leadInOut.leadInType = static_cast<ltc::LeadInOutParams::LeadType>(leadInType_->currentIndex());
    p.leadInOut.leadInRadius = leadInRadius_->value();
    p.leadInOut.overcut = overcut_->value();
    p.cutting.feedrate = feedrate_->value();
    p.cutting.power = power_->value();
    p.cutting.pierceTime = pierceTime_->value();
    p.insideFirst = insideFirst_->isChecked();
    p.optimizeTravel = optimizeTravel_->isChecked();
    p.endCutLast = endCutLast_->isChecked();
    return p;
}

} // namespace ltc::ui
```

- [ ] **Step 3: Build full UI**

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DUSE_OCCT=ON -DBUILD_UI=ON -DQt6_DIR="C:/Qt/6.x/msvc2022_64/lib/cmake/Qt6"
cmake --build build --config Debug
```

Expected: Full application compiles and links.

- [ ] **Step 4: Commit**

```powershell
git add src/ui/params/
git commit -m "feat(ui): implement PropertyPanel with process params"
```

---

## Phase 9 Completion Checklist

```
[ ] MainWindow — menu bar, toolbar, dock widgets, status bar
[ ] TubeViewer — OCCT AIS viewer with pimpl (rotate/pan/zoom)
[ ] FeatureTreeModel — QAbstractItemModel for feature list
[ ] PropertyPanel — kerf, lead-in, cutting, ordering params
[ ] Import STEP/DXF via file dialogs
[ ] Generate toolpath trigger (F5)
[ ] Export G-code to file
[ ] Param change → debounced regenerate
[ ] Output log for messages/warnings
[ ] No OCCT in ui/ headers (pimpl isolation)
[ ] Builds with BUILD_UI=ON + Qt6 + OCCT
```

---

## All Phases Complete 🎉

MVP pipeline: STEP/DXF import → recognition → unwrap → toolpath → kerf/lead-in → ordering → kinematics → G-code, with Qt viewer.
