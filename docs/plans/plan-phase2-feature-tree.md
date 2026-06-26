# Plan: Phase 2 — Feature Tree Widget

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Interactive Feature Tree (left panel) với grouped display, checkbox enable/disable, click-to-select đồng bộ viewport.

**Specs Reference:**
- [spec-ui-layout-cam-mode.md](../UI/spec-ui-layout-cam-mode.md) §1 (Left Panel — Feature Tree)
- [spec-ui-architecture.md](../UI/spec-ui-architecture.md) §4 (Widget ↔ Controller binding)
- [spec-ui-func-import.md](../UI/spec-ui-func-import.md) §4 (Post-Import Display)

**Architecture:** Thay thế QTreeWidget hiện tại bằng FeatureTreeWidget custom. Widget lắng nghe controller signals (featuresChanged, featureSelected) và emit user actions (featureClicked, featureToggled). Features grouped by type, hiển thị sequence number + position.

**Depends on:** Phase 1 (DocumentController signals)

---

### Task 1: Create FeatureTreeWidget class

**Files:**
- Create: `src/ui/FeatureTreeWidget.h`
- Create: `src/ui/FeatureTreeWidget.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-layout-cam-mode.md §1

- [ ] **Step 1: Create header**

```cpp
// src/ui/FeatureTreeWidget.h
#pragma once

#include <QTreeWidget>
#include <core/cut_feature.h>

namespace ltc {

class FeatureTreeWidget : public QTreeWidget {
    Q_OBJECT

public:
    explicit FeatureTreeWidget(QWidget* parent = nullptr);

    // Populate tree from feature list
    void setFeatures(const FeatureList& features);

    // Selection
    void selectFeature(int featureId);
    void clearSelection();

    // Grouping mode
    enum GroupMode { ByType, ByOrder, ByPriority };
    void setGroupMode(GroupMode mode);

signals:
    void featureClicked(int featureId);
    void featureDoubleClicked(int featureId);
    void featureToggled(int featureId, bool enabled);
    void orderChanged(std::vector<int> newOrder);

private slots:
    void onItemClicked(QTreeWidgetItem* item, int column);
    void onItemDoubleClicked(QTreeWidgetItem* item, int column);
    void onItemChanged(QTreeWidgetItem* item, int column);

private:
    void buildTree(const FeatureList& features);
    QTreeWidgetItem* createFeatureItem(const CutFeature& feature, int seqNum);
    QString featureTypeName(FeatureType type) const;
    QString featurePositionText(const CutFeature& feature) const;

    GroupMode groupMode_ = ByType;
    const FeatureList* features_ = nullptr;  // non-owning ref
};

} // namespace ltc
```

- [ ] **Step 2: Implement core methods**

```cpp
// src/ui/FeatureTreeWidget.cpp
#include "FeatureTreeWidget.h"

namespace ltc {

FeatureTreeWidget::FeatureTreeWidget(QWidget* parent)
    : QTreeWidget(parent)
{
    setHeaderHidden(true);
    setColumnCount(1);
    setIndentation(12);
    setRootIsDecorated(true);

    connect(this, &QTreeWidget::itemClicked,
            this, &FeatureTreeWidget::onItemClicked);
    connect(this, &QTreeWidget::itemDoubleClicked,
            this, &FeatureTreeWidget::onItemDoubleClicked);
    connect(this, &QTreeWidget::itemChanged,
            this, &FeatureTreeWidget::onItemChanged);
}

void FeatureTreeWidget::setFeatures(const FeatureList& features) {
    features_ = &features;
    buildTree(features);
}

// ... implementation details in Step 3
} // namespace ltc
```

- [ ] **Step 3: Implement buildTree (grouped by type)**

Build tree structure:
- Group headers: "▼ Holes (3)", "▼ Slots (2)", "▼ Cutouts (2)", "▼ End Cuts (2)"
- Under each: feature items with checkbox + sequence num + name + position

```cpp
void FeatureTreeWidget::buildTree(const FeatureList& features) {
    blockSignals(true);
    clear();

    // Group features by type
    std::map<FeatureType, std::vector<const CutFeature*>> groups;
    for (const auto& f : features.features) {
        groups[f.type].push_back(&f);
    }

    int seq = 1;
    for (auto& [type, feats] : groups) {
        auto* groupItem = new QTreeWidgetItem(this);
        groupItem->setText(0, QString("▼ %1 (%2)")
            .arg(featureTypeName(type)).arg(feats.size()));
        groupItem->setExpanded(true);
        groupItem->setFlags(groupItem->flags() & ~Qt::ItemIsSelectable);

        for (const auto* f : feats) {
            auto* item = createFeatureItem(*f, seq++);
            groupItem->addChild(item);
        }
    }

    blockSignals(false);
}
```

- [ ] **Step 4: Implement createFeatureItem**

```cpp
QTreeWidgetItem* FeatureTreeWidget::createFeatureItem(
    const CutFeature& feature, int seqNum)
{
    auto* item = new QTreeWidgetItem();
    item->setCheckState(0, Qt::Checked);
    item->setText(0, QString("%1. %2  %3")
        .arg(seqNum)
        .arg(featureTypeName(feature.type))
        .arg(featurePositionText(feature)));
    item->setData(0, Qt::UserRole, feature.id);  // store featureId
    return item;
}
```

- [ ] **Step 5: Implement signal handlers**

```cpp
void FeatureTreeWidget::onItemClicked(QTreeWidgetItem* item, int) {
    QVariant data = item->data(0, Qt::UserRole);
    if (data.isValid()) {
        emit featureClicked(data.toInt());
    }
}

void FeatureTreeWidget::onItemChanged(QTreeWidgetItem* item, int) {
    QVariant data = item->data(0, Qt::UserRole);
    if (data.isValid()) {
        bool enabled = (item->checkState(0) == Qt::Checked);
        emit featureToggled(data.toInt(), enabled);
    }
}

void FeatureTreeWidget::selectFeature(int featureId) {
    // Find item with matching featureId, highlight it
    for (int g = 0; g < topLevelItemCount(); g++) {
        auto* group = topLevelItem(g);
        for (int i = 0; i < group->childCount(); i++) {
            auto* item = group->child(i);
            if (item->data(0, Qt::UserRole).toInt() == featureId) {
                setCurrentItem(item);
                scrollToItem(item);
                return;
            }
        }
    }
}
```

- [ ] **Step 6: Add to CMakeLists.txt, build**

Run: `cmake --build build`

- [ ] **Step 7: Commit**

```
feat(ui): create FeatureTreeWidget with grouped display

- Features grouped by type (Holes/Slots/Cutouts/EndCuts)
- Checkbox enable/disable per feature
- Click emits featureClicked(id) signal
- Sequence number + position text display

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Replace QTreeWidget in MainWindow with FeatureTreeWidget

**Files:**
- Modify: `src/ui/MainWindow.h` (replace QTreeWidget* with FeatureTreeWidget*)
- Modify: `src/ui/MainWindow.cpp` (swap widget, update setupFeatureTree/updateFeatureTree)

**Spec reference:** spec-ui-architecture.md §4

- [ ] **Step 1: Replace declaration in header**

```cpp
// Remove: QTreeWidget* featureTree_ = nullptr;
// Add:
#include "FeatureTreeWidget.h"
FeatureTreeWidget* featureTree_ = nullptr;
```

- [ ] **Step 2: Update setupFeatureTree()**

```cpp
void MainWindow::setupFeatureTree() {
    featureTree_ = new FeatureTreeWidget();
    // Add to left panel layout (replace old QTreeWidget creation)
}
```

- [ ] **Step 3: Update updateFeatureTree()**

```cpp
void MainWindow::updateFeatureTree() {
    featureTree_->setFeatures(controller_->doc().features);
}
```

- [ ] **Step 4: Build + test**

Run: `cmake --build build`
Test: Open file → tree shows grouped features.

- [ ] **Step 5: Commit**

```
refactor(ui): replace QTreeWidget with FeatureTreeWidget

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Wire selection — Tree ↔ Controller ↔ Viewport

**Files:**
- Modify: `src/ui/DocumentController.h` (add selection methods + signals)
- Modify: `src/ui/DocumentController.cpp`
- Modify: `src/ui/MainWindow.cpp` (connect signals)
- Modify: `src/ui/TubeViewerWidget.h` (add highlightFeature)
- Modify: `src/ui/TubeViewerWidget.cpp`

**Spec reference:** spec-ui-architecture.md §4-5

- [ ] **Step 1: Add selection to DocumentController**

```cpp
// In DocumentController.h:
public:
    void selectFeature(int featureId);
    void deselectFeature();
    int selectedFeatureId() const;

signals:
    void featureSelected(int featureId);
    void featureDeselected();

private:
    int selectedFeatureId_ = -1;
```

```cpp
// In DocumentController.cpp:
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
```

- [ ] **Step 2: Add highlightFeature to TubeViewerWidget**

```cpp
// In TubeViewerWidget.h:
public:
    void highlightFeature(int featureId);
    void clearHighlight();
```

Implementation: find the AIS_Shape for that feature, change color to white/bright, set width thicker. On clearHighlight, restore original color.

- [ ] **Step 3: Wire signals in MainWindow**

```cpp
// Tree → Controller
connect(featureTree_, &FeatureTreeWidget::featureClicked,
        controller_, &DocumentController::selectFeature);

// Controller → Viewport
connect(controller_, &DocumentController::featureSelected,
        viewer_, &TubeViewerWidget::highlightFeature);
connect(controller_, &DocumentController::featureDeselected,
        viewer_, &TubeViewerWidget::clearHighlight);

// Controller → Tree (reverse sync: viewport click → tree)
connect(controller_, &DocumentController::featureSelected,
        featureTree_, &FeatureTreeWidget::selectFeature);
```

- [ ] **Step 4: Build + test**

Test: Click feature in tree → viewport highlights that feature (brighter color).

- [ ] **Step 5: Commit**

```
feat(ui): wire feature selection Tree ↔ Controller ↔ Viewport

Click feature in tree → controller → viewport highlights.
Selection state managed centrally by DocumentController.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: Feature enable/disable via checkbox

**Files:**
- Modify: `src/ui/DocumentController.h` (add setFeatureEnabled)
- Modify: `src/ui/DocumentController.cpp`
- Modify: `src/ui/MainWindow.cpp` (connect featureToggled signal)

**Spec reference:** spec-ui-layout-cam-mode.md §1 (checkbox behavior)

- [ ] **Step 1: Add setFeatureEnabled to controller**

```cpp
// DocumentController.h:
public:
    void setFeatureEnabled(int featureId, bool enabled);

// DocumentController.cpp:
void DocumentController::setFeatureEnabled(int featureId, bool enabled) {
    for (auto& f : doc_.features.features) {
        if (f.id == featureId) {
            f.enabled = enabled;  // Need to add 'enabled' field to CutFeature if not exists
            setDirty(true);
            emit featuresChanged();
            return;
        }
    }
}
```

- [ ] **Step 2: Add 'enabled' field to CutFeature if missing**

Check `src/core/cut_feature.h` — if no `enabled` field, add:
```cpp
bool enabled = true;  // false = skip in pipeline
```

- [ ] **Step 3: Wire in MainWindow**

```cpp
connect(featureTree_, &FeatureTreeWidget::featureToggled,
        controller_, &DocumentController::setFeatureEnabled);
```

- [ ] **Step 4: Update pipeline to skip disabled features (ALL stages)**

In ToolpathStage (already has skip logic for empty boundary):
```cpp
if (!feature.enabled) continue;  // skip disabled features
```

In CompensationStage::execute():
```cpp
const CutFeature* feature = features.findById(raw.featureId);
if (!feature || !feature->enabled) {
    // skip disabled — pass through without compensation
    output.compensatedPaths.paths.push_back(raw);
    continue;
}
```

In OrderingStage (buildAxialBins, priority assignment):
```cpp
for (const auto& f : features.features) {
    if (!f.enabled) continue;  // skip disabled in ordering
    if (!f.isEndCut()) {
        items.push_back({f.id, f.axialPosition});
    }
}
```

- [ ] **Step 5: Build + test**

Test: Uncheck feature → Generate → that feature has no toolpath.

- [ ] **Step 6: Commit**

```
feat(ui): feature enable/disable via tree checkbox

Uncheck feature → skip in pipeline. Dirty state tracked.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest` (96/97)
- [ ] Feature tree shows grouped features after Import/Generate
- [ ] Click feature → viewport highlights
- [ ] Uncheck feature → Generate → skipped
- [ ] Check again → Generate → included

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/FeatureTreeWidget.h` | CREATE |
| `src/ui/FeatureTreeWidget.cpp` | CREATE |
| `src/ui/MainWindow.h` | MODIFY |
| `src/ui/MainWindow.cpp` | MODIFY |
| `src/ui/DocumentController.h` | MODIFY |
| `src/ui/DocumentController.cpp` | MODIFY |
| `src/ui/TubeViewerWidget.h` | MODIFY |
| `src/ui/TubeViewerWidget.cpp` | MODIFY |
| `src/core/cut_feature.h` | MODIFY (add enabled field) |
| `src/toolpath/ToolpathStage.cpp` | MODIFY (skip disabled) |
| `CMakeLists.txt` | MODIFY |
