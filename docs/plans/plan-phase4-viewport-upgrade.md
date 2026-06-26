# Plan: Phase 4 — Viewport Upgrade

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Viewport interactive: click-to-select features, highlight, display toggles, context menu.

**Specs Reference:**
- [spec-ui-layout-viewport.md](../UI/spec-ui-layout-viewport.md) §3-5 (Interaction, Display Toggles)
- [spec-ui-architecture.md](../UI/spec-ui-architecture.md) §5 (Viewer Interface)
- [spec-ui-func-simulation.md](../UI/spec-ui-func-simulation.md) §4-5 (Path visualization)

**Architecture:** TubeViewerWidget gains click detection (BVH hit-test trên AIS_Shape), highlight (color override), display toggle menu. Click feature → emit signal → controller → tree syncs. Context menu cho right-click.

**Depends on:** Phase 1 (controller), Phase 2 (selection sync)

---

### Task 1: Feature click detection in viewport

**Files:**
- Modify: `src/ui/TubeViewerWidget.h` (add signals, feature ID mapping)
- Modify: `src/ui/TubeViewerWidget.cpp` (mouse click → hit-test → emit)

**Spec reference:** spec-ui-layout-viewport.md §3

- [ ] **Step 1: Store feature ID → AIS_Shape mapping + enable selection mode**

```cpp
// In TubeViewerWidget (Impl or header):
std::map<int, Handle(AIS_Shape)> featureShapes_;  // featureId → boundary shape
std::map<int, Handle(AIS_Shape)> toolpathShapes_; // featureId → toolpath shape
int highlightedId_ = -1;
```

Populate during `displayFeatureBoundaries()`:
```cpp
// After creating AIS_Shape for boundary:
featureShapes_[feature.id] = shape;
// Enable selection on this shape:
context->SetSelectionModeActive(shape, AIS_Shape::SelectionMode(TopAbs_WIRE), true);
```

Note: Selection mode phải set khi display shape. Không set → `HasDetected()` sẽ không bao giờ true.

- [ ] **Step 2: Override mousePressEvent for pick detection**

```cpp
void TubeViewerWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        // OCCT pick detection
        auto context = viewer_->GetContext();
        context->MoveTo(event->pos().x(), event->pos().y(), view_, true);
        if (context->HasDetected()) {
            auto shape = context->DetectedInteractive();
            int featureId = findFeatureId(shape);
            if (featureId >= 0) {
                emit featureClicked(featureId);
                event->accept();
                return;
            }
        }
    }
    // Fall through to orbit/pan
    QWidget::mousePressEvent(event);
}
```

- [ ] **Step 3: Add signal to header**

```cpp
signals:
    void featureClicked(int featureId);
    void pointClicked(int featureId, int pointIdx);
    void emptyClicked();  // click on nothing → deselect
```

- [ ] **Step 4: Wire in MainWindow**

```cpp
connect(viewer_, &TubeViewerWidget::featureClicked,
        controller_, &DocumentController::selectFeature);
connect(viewer_, &TubeViewerWidget::emptyClicked,
        controller_, &DocumentController::deselectFeature);
```

- [ ] **Step 5: Build + test**

Test: Click on feature boundary/toolpath in viewport → tree selects that feature.

- [ ] **Step 6: Commit**

```
feat(ui): viewport click-to-select features

OCCT pick detection → emit featureClicked → controller → tree syncs.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Feature highlight in viewport

**Files:**
- Modify: `src/ui/TubeViewerWidget.h`
- Modify: `src/ui/TubeViewerWidget.cpp`

**Spec reference:** spec-ui-layout-viewport.md §3 (Selection highlight)

- [ ] **Step 1: Implement highlightFeature() — highlight BOUNDARY shape only**

```cpp
void TubeViewerWidget::highlightFeature(int featureId) {
    clearHighlight();
    // Highlight boundary shape (pink → white). Toolpath giữ nguyên color.
    auto it = featureShapes_.find(featureId);  // boundary shapes only
    if (it != featureShapes_.end()) {
        auto context = viewer_->GetContext();
        context->SetColor(it->second, Quantity_NOC_WHITE, true);
        // Increase width for visibility
        auto drawer = new Prs3d_Drawer();
        drawer->SetLineAspect(new Prs3d_LineAspect(Quantity_NOC_WHITE, Aspect_TOL_SOLID, 3.0));
        context->SetLocalAttributes(it->second, drawer, true);
        highlightedId_ = featureId;
    }
}

void TubeViewerWidget::clearHighlight() {
    if (highlightedId_ >= 0) {
        auto it = featureShapes_.find(highlightedId_);
        if (it != featureShapes_.end()) {
            // Restore to pink, width 1.5
            auto context = viewer_->GetContext();
            context->SetColor(it->second, Quantity_NOC_PINK, true);
            context->UnsetLocalAttributes(it->second, true);
        }
        highlightedId_ = -1;
    }
}
```

Note: CHỈ highlight boundary shape. Toolpath (red/green/orange) giữ nguyên — đã có color-coding theo segment type.

- [ ] **Step 2: Connect from controller signal (already done in Phase 2 Task 3)**

Verify connection exists:
```cpp
connect(controller_, &DocumentController::featureSelected,
        viewer_, &TubeViewerWidget::highlightFeature);
```

- [ ] **Step 3: Build + test**

Test: Click feature → boundary turns white/bright. Click another → previous restores.

- [ ] **Step 4: Commit**

```
feat(ui): highlight selected feature in viewport (white glow)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Display toggles menu

**Files:**
- Modify: `src/ui/TubeViewerWidget.h` (add display options state)
- Modify: `src/ui/TubeViewerWidget.cpp` (toggle visibility per layer)
- Modify: `src/ui/MainWindow.cpp` (add display menu/button)

**Spec reference:** spec-ui-layout-viewport.md §5 (Display Toggles)

- [ ] **Step 1: Define DisplayOptions struct**

```cpp
struct DisplayOptions {
    bool tubeBody = true;
    bool featureBoundaries = true;
    bool toolpath = true;
    bool travelPaths = false;      // off by default
    bool startPoints = true;
    bool directionArrows = false;
    bool sequenceNumbers = false;
    bool laserCone = true;
};
```

- [ ] **Step 2: Add setDisplayOption method**

```cpp
void TubeViewerWidget::setDisplayOption(const QString& option, bool visible) {
    // Show/hide corresponding AIS objects
    if (option == "boundaries") {
        for (auto& [id, shape] : boundaryShapes_)
            visible ? context_->Display(shape) : context_->Erase(shape);
    }
    // ... same for toolpath, travel, startpoints, etc.
    view_->Redraw();
}
```

- [ ] **Step 3: Add ⚙ button with dropdown menu in viewport corner**

In MainWindow or as overlay widget on viewport:
```cpp
QMenu* displayMenu = new QMenu();
auto* actBoundaries = displayMenu->addAction("☑ Feature Boundaries");
actBoundaries->setCheckable(true);
actBoundaries->setChecked(true);
connect(actBoundaries, &QAction::toggled, [this](bool on) {
    viewer_->setDisplayOption("boundaries", on);
});
// ... repeat for each option
```

- [ ] **Step 4: Build + test**

Test: Toggle off "Toolpath" → red lines disappear. Toggle on → reappear.

- [ ] **Step 5: Commit**

```
feat(ui): viewport display toggles (boundaries, toolpath, travel, etc.)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: Right-click context menu

**Files:**
- Modify: `src/ui/TubeViewerWidget.cpp` (contextMenuEvent)
- Modify: `src/ui/MainWindow.cpp` (handle context actions)

**Spec reference:** spec-ui-layout-viewport.md §3 (Context menu)

- [ ] **Step 1: Override contextMenuEvent**

```cpp
void TubeViewerWidget::contextMenuEvent(QContextMenuEvent* event) {
    QMenu menu;

    // Check if clicked on a feature
    int featureId = pickFeatureAt(event->pos());

    if (featureId >= 0) {
        menu.addAction("Set Start Point Here");
        menu.addSeparator();
        menu.addAction("Set Lead-in: Line");
        menu.addAction("Set Lead-in: Arc");
        menu.addAction("Remove Lead-in");
        menu.addSeparator();
        menu.addAction("Toggle Inner/Outer");
        menu.addAction("Reverse Direction");
        menu.addSeparator();
        menu.addAction("Properties...");
    } else {
        menu.addAction("Fit All (F3)");
        menu.addAction("Reset View (F4)");
        menu.addSeparator();
        menu.addAction("Top View");
        menu.addAction("Front View");
        menu.addAction("Isometric View");
    }

    QAction* selected = menu.exec(event->globalPos());
    if (selected) {
        emit contextAction(selected->text(), featureId);
    }
}
```

- [ ] **Step 2: Add contextAction signal**

```cpp
signals:
    void contextAction(const QString& action, int featureId);
```

- [ ] **Step 3: Handle actions in MainWindow**

```cpp
connect(viewer_, &TubeViewerWidget::contextAction,
        this, [this](const QString& action, int featureId) {
    if (action == "Fit All (F3)") viewer_->fitAll();
    else if (action == "Reset View (F4)") viewer_->resetView();
    // ... etc
});
```

- [ ] **Step 4: Build + test**

Test: Right-click on feature → context menu appears. Right-click empty → view menu.

- [ ] **Step 5: Commit**

```
feat(ui): viewport right-click context menu

Feature context: lead-in, reverse, properties.
Empty context: view presets (fit, reset, top/front/iso).

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest` (96/97)
- [ ] Click feature in viewport → tree selects + highlight
- [ ] Click empty → deselect
- [ ] Display toggles hide/show layers
- [ ] Right-click → context menu (feature or view)
- [ ] Selection syncs bidirectionally: tree ↔ viewport

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/TubeViewerWidget.h` | MODIFY (signals, display options, highlight) |
| `src/ui/TubeViewerWidget.cpp` | MODIFY (pick, highlight, toggle, context menu) |
| `src/ui/MainWindow.cpp` | MODIFY (wire signals, display menu) |
| `CMakeLists.txt` | No change |
