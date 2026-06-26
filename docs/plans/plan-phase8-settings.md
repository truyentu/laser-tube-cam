# Plan: Phase 8 — Settings Dialogs

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** 3 settings dialogs (Machine Config, Process Settings, App Preferences) + QSettings persistence.

**Specs Reference:**
- [spec-ui-func-settings-machine.md](../UI/spec-ui-func-settings-machine.md) (Connection, Axes, Limits, Laser, Chuck)
- [spec-ui-func-settings-process.md](../UI/spec-ui-func-settings-process.md) (Cutting, Pierce, Corner, Gas)
- [spec-ui-func-settings-app.md](../UI/spec-ui-func-settings-app.md) (Units, Production, Export, Viewport)

**Architecture:** Each settings dialog = QDialog with tabs/sections. Values persist via QSettings (INI format for portability). Machine config stored globally (~/.config/laser_asking/). Process params stored per-project (.ltc file). LinuxCNC INI values read-only (queried via `get ini`).

**Depends on:** Phase 6 (machine connection for INI reading)

---

### Task 1: Machine Configuration Dialog

**Files:**
- Create: `src/ui/dialogs/MachineConfigDialog.h`
- Create: `src/ui/dialogs/MachineConfigDialog.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-func-settings-machine.md §2-7

- [ ] **Step 1: Create dialog with tabs (Connection, Axes, Motion, Homing, Laser, Chuck)**

```cpp
class MachineConfigDialog : public QDialog {
    Q_OBJECT
public:
    explicit MachineConfigDialog(QWidget* parent = nullptr);

    ConnectionConfig getConnectionConfig() const;
    void setConnectionConfig(const ConnectionConfig& cfg);

    void loadSettings();   // from QSettings
    void saveSettings();   // to QSettings

private:
    void setupConnectionTab();
    void setupAxesTab();
    void setupMotionTab();
    void setupHomingTab();
    void setupLaserTab();
    void setupChuckTab();

    QTabWidget* tabs_;
    // Connection
    QLineEdit* ipEdit_;
    QSpinBox* portEdit_;
    QLineEdit* connectPassEdit_;
    QLineEdit* enablePassEdit_;
    // ... other fields per tab
};
```

- [ ] **Step 2: Implement each tab layout (fields from spec)**

- [ ] **Step 3: Implement loadSettings/saveSettings with QSettings**

```cpp
void MachineConfigDialog::loadSettings() {
    QSettings s("laser_asking", "machine");
    ipEdit_->setText(s.value("connection/ip", "127.0.0.1").toString());
    portEdit_->setValue(s.value("connection/port", 5007).toInt());
    // ... all fields
}

void MachineConfigDialog::saveSettings() {
    QSettings s("laser_asking", "machine");
    s.setValue("connection/ip", ipEdit_->text());
    s.setValue("connection/port", portEdit_->value());
    // ... all fields
}
```

- [ ] **Step 4: Wire to MainWindow menu (Machine → Machine Configuration)**

- [ ] **Step 5: Build + test**

- [ ] **Step 6: Commit**

```
feat(ui): Machine Configuration dialog (6 tabs, QSettings persistence)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Process Settings (per-project, in ParamsPanel Process tab)

**Files:**
- Modify: `src/ui/ParamsPanel.cpp` (Process tab already exists from Phase 3)
- Create: `src/core/ProjectFile.h` (save/load .ltc)
- Create: `src/core/ProjectFile.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-func-settings-process.md, spec-ui-func-import.md §6

- [ ] **Step 1: Create ProjectFile class for .ltc save/load**

```cpp
class ProjectFile {
public:
    static bool save(const QString& path, const TubeDocument& doc);
    static bool load(const QString& path, TubeDocument& doc);
};
```

Uses JSON format (QJsonDocument) to serialize TubeDocument state.

- [ ] **Step 2: Implement save (tube profile + params + feature states)**

- [ ] **Step 3: Implement load (restore full state)**

- [ ] **Step 4: Wire to File → Save / File → Open Project in MainWindow**

- [ ] **Step 5: Build + test (save → close → reopen → state restored)**

- [ ] **Step 6: Commit**

```
feat(core): ProjectFile .ltc save/load (JSON-based persistence)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: App Preferences Dialog

**Files:**
- Create: `src/ui/dialogs/PreferencesDialog.h`
- Create: `src/ui/dialogs/PreferencesDialog.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-func-settings-app.md §1-5

- [ ] **Step 1: Create dialog with sections (Units, Production, Export, Viewport, Files)**

- [ ] **Step 2: Implement units section (metric/imperial, speed format, etc.)**

- [ ] **Step 3: Implement production section (job end behavior, frog-jump, cycle)**

- [ ] **Step 4: Implement viewport prefs (display defaults, background, rendering)**

- [ ] **Step 5: Implement persistence (QSettings global scope)**

- [ ] **Step 6: Wire to Edit → Preferences menu**

- [ ] **Step 7: Build + test**

- [ ] **Step 8: Commit**

```
feat(ui): App Preferences dialog (Units/Production/Viewport/Export)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: PostProcessor Settings Dialog

**Files:**
- Create: `src/ui/dialogs/PostProcessorDialog.h`
- Create: `src/ui/dialogs/PostProcessorDialog.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-func-settings-app.md §3 (PostProcessor section), spec-ui-func-export.md §12

- [ ] **Step 1: Create dialog (G-code format, axis letters, M-codes, Z heights)**

- [ ] **Step 2: Populate PostProcessorConfig from dialog values**

- [ ] **Step 3: Wire to Tools → PostProcessor Settings menu**

- [ ] **Step 4: Build + test (change M-code → export → verify in G-code output)**

- [ ] **Step 5: Commit**

```
feat(ui): PostProcessor Settings dialog (axis mapping, M-codes, heights)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest`
- [ ] Machine Config: open → edit → save → reopen → values persisted
- [ ] Project save/load: save .ltc → close → open .ltc → all state restored
- [ ] Preferences: change units → display updates throughout app
- [ ] PostProcessor: change M-codes → export → G-code uses new codes

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/dialogs/MachineConfigDialog.h/cpp` | CREATE |
| `src/ui/dialogs/PreferencesDialog.h/cpp` | CREATE |
| `src/ui/dialogs/PostProcessorDialog.h/cpp` | CREATE |
| `src/core/ProjectFile.h/cpp` | CREATE |
| `src/ui/MainWindow.cpp` | MODIFY (menu wiring) |
| `CMakeLists.txt` | MODIFY |
