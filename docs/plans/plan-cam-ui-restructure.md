# Implementation Plan: CAM Mode UI Restructure

**Spec:** docs/spec-cam-ui-restructure.md
**Reference:** docs/tubekit/01-ui-structure.md, docs/tubekit/mockup-cam-ui.html
**Scope:** Phase A — Layout restructure only (no new functions, existing features rewired)

---

## Task 1: RibbonToolbar Widget (new)

**Files:** Create `src/ui/RibbonToolbar.h` + `.cpp`

**Steps:**
1. Create `RibbonToolbar` class (QWidget, not QToolBar — for custom layout control)
2. Implement `createLargeGroup(label, actions)` — VBox: HBox(icon buttons 52×68) + label
3. Implement `createSmallRowsGroup(label, rows_of_actions)` — VBox: 3×HBox(text buttons 22px) + label
4. Implement group separator (QFrame VLine, 1px #ccc)
5. Build 7 groups:
   - View: Select*, Display, View, Measure (large) — *Select active by default
   - Part Correction: Section▼, Curve▼, Anti-collision▼, 2D edit (large)
   - Graphic Process: 3 rows × 5 buttons (small text + ▼ arrows)
   - Special: Intersect▼, Weld Comp, Clear▼ (large)
   - Nest: Nest (single large 36×36)
   - Sort: Sort▼, Simulate (small stacked)
   - File: Export + Generate (large) + Report▼ (small)
6. Style: light grey gradient background, border-bottom 1px

**Wire:** 
- Generate button → existing `onGenerate()` slot
- Export button → existing `onExport()` slot  
- Simulate → existing animation play
- Other buttons → stub slots (log "Not implemented yet")

---

## Task 2: PartsListWidget (new)

**Files:** Create `src/ui/PartsListWidget.h` + `.cpp`

**Steps:**
1. Create class inheriting QWidget
2. Layout: VBox { miniToolbar, scrollArea, addSection }
3. Mini toolbar: 6 QToolButtons ([+][-][⬡][📋][🗑][🎨]), [+] = green when active
4. Empty state: show 7 full-width QPushButtons (icon left + text centered)
   - Add from file, Add standard part, Add wrapping part, Draw part, Add railing part, Quick create part, Dismantling of stair railings
5. Has-parts state: QScrollArea with custom part item widgets
   - Each item: QHBoxLayout { thumbnail(44×44) + VBox{name, desc, qty spinbox} }
   - Active item: green left border + light green background
   - Bottom: 3 quick-add buttons (Add from file, Draw, Quick create)
6. Signals: `addFromFileRequested()`, `partSelected(int)`, `partQuantityChanged(int, int)`
7. Public slots: `setDocument(const TubeDocument&)`, `clearParts()`

**Wire:**
- "Add from file" → existing `onOpenStep()` slot
- `partSelected` → viewer `highlightFeature` (future, stub for now)
- After import → update parts list with detected part info

---

## Task 3: LayerPanelWidget (new)

**Files:** Create `src/ui/LayerPanelWidget.h` + `.cpp`

**Steps:**
1. Create class inheriting QWidget
2. Layout: VBox { closeBtn, 10× colorSwatch, settingsBtn }
3. Fixed width 32px, light grey background
4. 10 QToolButtons (18×18), colored backgrounds:
   - Colors: #1a237e, #2196f3, #4fc3f7, #00bcd4, #4caf50, #ffeb3b, #ff9800, #f44336, #e91e63, #9c27b0
5. Click swatch → select (dark border highlight), emit `layerSelected(int)`
6. Double-click → emit `layerDoubleClicked(int)` (future: open layer editor dialog)
7. Close button (×) → hide panel
8. Settings button (⚙) → emit `settingsRequested()`
9. Store active layer index

**Data model** (add to existing headers):
```cpp
struct ProcessLayer {
    QString name;
    QColor color;
    double power = 100;
    double speed = 3000;
    double frequency = 1000;
    double duty = 60;
    QString gasType = "N2";
    double gasPressure = 12;
};
```

---

## Task 4: NestingResultsWidget (new)

**Files:** Create `src/ui/NestingResultsWidget.h` + `.cpp`

**Steps:**
1. Create class inheriting QWidget
2. Layout: VBox { QTabWidget }
3. Tab 1 "Nesting Results": QTableWidget with 8 columns (☐/Name/Count/Parts/Total Length/Remnant/Utilization/Lock)
   - Empty for now (placeholder for future nesting)
   - Style: light grey, headers sticky
4. Tab 2 "Log": Move existing LogWidget content here (reuse LogWidget as child)
5. Tab 3 "G-code Preview": QTextEdit (readonly, monospace) — existing G-code preview
6. Height ~150px (user can resize dock)
7. Signals: `resultSelected(int)`, `resultLockToggled(int, bool)`

**Wire:**
- Existing log messages → Tab 2
- Existing G-code preview → Tab 3

---

## Task 5: MainWindow Restructure

**Files:** Modify `src/ui/MainWindow.h` + `.cpp`

**Steps:**
1. **Remove** from header:
   - `FeatureTreeWidget* featureTree_`
   - `QDockWidget* featureTreeDock_`
   - `QDockWidget* paramsDock_`
   
   **KEEP (hidden, used internally):**
   - `ParamsPanel* paramsPanel_` — still needed for `getProcessParams()` in onGenerate()

2. **Add** to header:
   - `RibbonToolbar* ribbonToolbar_`
   - `PartsListWidget* partsListWidget_`
   - `LayerPanelWidget* layerPanel_`
   - `NestingResultsWidget* nestingResults_`
   - `QDockWidget* partsListDock_`
   - `QDockWidget* layerDock_`
   - `QDockWidget* nestingDock_`

3. **Refactor setupUi():**
   - Remove: setupFeatureTree()
   - Keep but hide: setupParamsPanel() — paramsPanel_ exists but invisible (behind-the-scenes param source)
   - Add: setupRibbonToolbar(), setupPartsListPanel(), setupLayerPanel(), setupNestingPanel()
   - Keep: setupCenterPanel() (viewer), setupMachineWidgets(), setupAnimationPanel()
   - Keep: setupMenuBar() — menu bar stays ABOVE ribbon

4. **setupRibbonToolbar():**
   - Create RibbonToolbar
   - Wire Generate/Export/Simulate to existing slots
   - Stub buttons log "Not implemented"
   - Add as QToolBar (below menu bar, above viewport)
   - Mode badge (CAM/MACHINE) → right corner of ribbon area

5. **setupPartsListPanel():**
   - Create PartsListWidget in left QDockWidget
   - Wire "Add from file" → onOpenStep()
   - Wire partSelected → future feature selection
   - Width: 200px (portrait-friendly), max 260px

6. **setupLayerPanel():**
   - Create LayerPanelWidget in right QDockWidget  
   - Fixed width 32px
   - Wire layerSelected → future layer assignment

7. **setupNestingPanel():**
   - Create NestingResultsWidget in bottom QDockWidget
   - Pass existing `logWidget_` pointer → NestingResultsWidget addTab(logWidget_, "Log")
   - LogWidget pointer stays valid in MainWindow (still call logWidget_->appendLog())
   - Move existing G-code preview as tab 3
   - Height 150px

8. **Replace `updateFeatureTree()`:**
   - Was: `updateFeatureTree()` → populate FeatureTreeWidget
   - Now: `partsListWidget_->setDocument(doc)` → update parts list

9. **Update importComplete handler:**
   - Call `partsListWidget_->setDocument(doc)` (new)
   - Keep `paramsPanel_->setDocument(doc)` (hidden but still syncs params internally)
   - Auto-generate still works (already implemented)

10. **Update mode switching (toggleMachineMode):**
    - CAM mode: show ribbon, partsListWidget, layerPanel, nestingResults, hide machinePanel/statusBar
    - Machine mode: hide ribbon + layerPanel + nestingResults, show machinePanel + machineStatusBar
    - PartsListWidget: ALWAYS visible (can load parts in both modes)
    - AnimToolbar: hidden by default, "Simulate" button toggles visibility
    - ModeBadge: visible in both modes (corner of ribbon or toolbar area)

11. **Update onPipelineComplete:**
    - Refresh viewport (existing)
    - `partsListWidget_->setDocument(doc)` (update part info)
    - Log to logWidget_ (pointer still valid via NestingResultsWidget tab)

---

## Task 6: CMakeLists.txt Update

**Files:** Modify `src/ui/CMakeLists.txt`

**Steps:**
1. Add new source files: RibbonToolbar, PartsListWidget, LayerPanelWidget, NestingResultsWidget
2. Keep FeatureTreeWidget and ParamsPanel in build (still compiled, just not shown in UI)
   - Reason: ParamsPanel still used internally; FeatureTree can be removed later when PartsListWidget fully replaces its functionality

---

## Task 7: Build & Verify

**Steps:**
1. Build project
2. Fix compile errors (missing includes, broken references to removed widgets)
3. Run app in CAM mode:
   - [ ] Ribbon toolbar visible with all 7 groups
   - [ ] Left panel shows "No parts" → 7 buttons
   - [ ] Right panel shows 10 layer colors
   - [ ] Bottom shows Nesting Results (empty) + Log + G-code tabs
   - [ ] Status bar shows Select/Sort dropdowns
4. Open STEP file:
   - [ ] Part appears in parts list (thumbnail + name + qty)
   - [ ] Auto-generate runs → cut paths appear on 3D (green)
   - [ ] Log appears in bottom Tab 2
   - [ ] G-code appears in bottom Tab 3
5. Switch to Machine mode:
   - [ ] Ribbon hides
   - [ ] Machine panel appears (right)
   - [ ] Jog/Shutter still work
6. Switch back to CAM:
   - [ ] Everything restores

---

## Execution Order

```
Task 1 (RibbonToolbar)     ← can build independently
Task 2 (PartsListWidget)   ← can build independently  
Task 3 (LayerPanelWidget)  ← can build independently
Task 4 (NestingResults)    ← can build independently
         ↓ all ready
Task 5 (MainWindow wire)   ← integrates all
Task 6 (CMakeLists)        ← build config
Task 7 (Verify)            ← final check
```

Tasks 1-4 are independent — can implement in any order.
Task 5 integrates everything and is the critical path.

---

## Estimated Effort

| Task | Effort | LOC estimate |
|------|--------|--------------|
| Task 1: RibbonToolbar | 2 hours | ~200 lines |
| Task 2: PartsListWidget | 2 hours | ~250 lines |
| Task 3: LayerPanelWidget | 1 hour | ~120 lines |
| Task 4: NestingResultsWidget | 1 hour | ~150 lines |
| Task 5: MainWindow restructure | 3 hours | ~300 lines (modify) |
| Task 6: CMakeLists | 10 min | ~5 lines |
| Task 7: Build & verify | 1 hour | debug/fix |
| **Total** | **~10 hours** | **~1000 lines** |

---

## Risk Mitigation

| Risk | Mitigation |
|------|-----------|
| Breaking existing CAM functions | Wire existing slots (onGenerate, onExport, onOpenStep) to new buttons — same logic, new trigger |
| Breaking Machine mode | Machine mode widgets unchanged, only visibility toggle updated |
| ParamsPanel removal loses data | **KEEP ParamsPanel hidden** — still used internally for getProcessParams(). Future: migrate to Process Settings dialog |
| FeatureTree removal loses click-to-highlight | Viewport click (featureClicked) still works independently. Keep FeatureTree in build, just don't show |
| Large refactor = many compile errors | Build after each task (1-4 independently) before integrating in Task 5 |
| LogWidget pointer invalidation | NestingResultsWidget receives LogWidget* as tab — pointer stays valid, appendLog() calls unchanged |
| Portrait layout (1080px width) | Left panel 200px (not 260), ribbon buttons compact. Future: responsive hide labels |
| Menu bar conflict with ribbon | Keep menu bar above ribbon — no conflict, menu has Machine/File/Edit items ribbon doesn't cover |
| Animation toolbar placement | Keep animToolbar_ hidden by default. "Simulate" in ribbon toggles its visibility |
| ProcessLayer struct location | Place in `src/core/process_params.h` alongside existing process structs |
