# Plan: Machine Control Commands Implementation

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Implement 15 machine control methods trong LinuxCncComm + wire signals từ MachineControlPanel.

**Specs Reference:**
- [spec-machine-control-commands.md](../spec-machine-control-commands.md)

**Architecture:** Thêm methods vào LinuxCncComm, update gas control từ coolant sang digital output, wire MachineControlPanel signals → LinuxCncComm slots.

**Depends on:** Phase 6 (LinuxCncComm base class exists)

---

### Task 1: Laser control methods (shutter, aiming, laserPulse)

**Files:**
- Modify: `src/ui/LinuxCncComm.h`
- Modify: `src/ui/LinuxCncComm.cpp`

- [ ] **Step 1: Add state + methods to header**

```cpp
// In LinuxCncComm.h, add to public slots:
void shutter(bool on);
void aiming(bool on);
void laserPulse(int powerPercent, int durationMs);
void follow(bool on);
void blow(bool on);
void o2(bool on);

// Add signals:
void shutterStateChanged(bool on);

// Add to private:
bool shutterOn_ = false;
bool aimingOn_ = false;
bool followOn_ = false;
```

- [ ] **Step 2: Implement shutter/aiming/laserPulse/follow/blow/o2**

```cpp
void LinuxCncComm::shutter(bool on) {
    ensureMode("mdi");
    sendCommand(on ? "set mdi M64 P3" : "set mdi M65 P3");
    shutterOn_ = on;
    emit shutterStateChanged(on);
}

void LinuxCncComm::aiming(bool on) {
    if (!shutterOn_) return;
    ensureMode("mdi");
    if (on) {
        sendCommand("set mdi M68 E0 Q1");
        sendCommand("set mdi M64 P0");
    } else {
        sendCommand("set mdi M65 P0");
        sendCommand("set mdi M68 E0 Q0");
    }
    aimingOn_ = on;
}

void LinuxCncComm::laserPulse(int powerPercent, int durationMs) {
    if (!shutterOn_) return;
    if (durationMs > 500) durationMs = 500;
    ensureMode("mdi");
    sendCommand(QString("set mdi M68 E0 Q%1").arg(powerPercent));
    sendCommand("set mdi M64 P0");
    sendCommand(QString("set mdi G4 P%1").arg(durationMs / 1000.0, 0, 'f', 3));
    sendCommand("set mdi M65 P0");
    sendCommand("set mdi M68 E0 Q0");
}

void LinuxCncComm::follow(bool on) {
    ensureMode("mdi");
    sendCommand(on ? "set mdi M68 E1 Q1" : "set mdi M68 E1 Q0");
    followOn_ = on;
}

void LinuxCncComm::blow(bool on) {
    ensureMode("mdi");
    sendCommand(on ? "set mdi M64 P2" : "set mdi M65 P2");
}

void LinuxCncComm::o2(bool on) {
    ensureMode("mdi");
    sendCommand(on ? "set mdi M64 P1" : "set mdi M65 P1");
}
```

- [ ] **Step 3: Remove old setFlood/setMist (replaced by o2/blow)**

Remove `setFlood()` and `setMist()` methods — no longer needed.

- [ ] **Step 4: Build + verify**

- [ ] **Step 5: Commit**

```
feat(machine): laser control commands (shutter, aiming, pulse, follow, blow, o2)

Use M64/M65 digital outputs for independent gas/laser control.
Remove setFlood/setMist (replaced by o2/blow via digital outputs).

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Action commands (frame, dryRun, returnZero, ptLoc, step, returnMid)

**Files:**
- Modify: `src/ui/LinuxCncComm.h`
- Modify: `src/ui/LinuxCncComm.cpp`

- [ ] **Step 1: Add breakpoint struct + methods to header**

```cpp
// In LinuxCncComm.h:
public slots:
    void frame(double xMin, double xMax, double aMin, double aMax);
    void dryRun(const QString& strippedFilePath);
    void returnZero();
    void ptLoc();
    void stepBack(int lines = 5);
    void stepForward();
    void returnMid(double tubeLength);
    void setWorkOffset(double offX, double offZ);

private:
    struct Breakpoint {
        double x = 0, y = 0, z = 0, a = 0;
        bool valid = false;
    };
    Breakpoint breakpoint_;
    void saveBreakpoint();
```

- [ ] **Step 2: Implement frame**

```cpp
void LinuxCncComm::frame(double xMin, double xMax, double aMin, double aMax) {
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin, 0, 'f', 3).arg(aMin, 0, 'f', 3));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMax, 0, 'f', 3).arg(aMin, 0, 'f', 3));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMax, 0, 'f', 3).arg(aMax, 0, 'f', 3));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin, 0, 'f', 3).arg(aMax, 0, 'f', 3));
    sendCommand(QString("set mdi G0 X%1 A%2").arg(xMin, 0, 'f', 3).arg(aMin, 0, 'f', 3));
}
```

- [ ] **Step 3: Implement dryRun, returnZero, returnMid, setWorkOffset**

```cpp
void LinuxCncComm::dryRun(const QString& strippedFilePath) {
    ensureMode("auto");
    sendCommand("set open " + strippedFilePath);
    sendCommand("set run 0");
}

void LinuxCncComm::returnZero() {
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z0");
    sendCommand("set mdi G53 G0 X0 A0");
}

void LinuxCncComm::returnMid(double tubeLength) {
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");
    sendCommand(QString("set mdi G0 X%1 A0").arg(tubeLength / 2.0, 0, 'f', 3));
}

void LinuxCncComm::setWorkOffset(double offX, double offZ) {
    ensureMode("mdi");
    sendCommand(QString("set mdi G10 L2 P1 X%1 Z%2").arg(offX, 0, 'f', 3).arg(offZ, 0, 'f', 3));
}
```

- [ ] **Step 4: Implement saveBreakpoint + ptLoc**

```cpp
void LinuxCncComm::saveBreakpoint() {
    breakpoint_.x = status_.posX;
    breakpoint_.y = status_.posY;
    breakpoint_.z = status_.posZ;
    breakpoint_.a = status_.posA;
    breakpoint_.valid = true;
}

void LinuxCncComm::ptLoc() {
    if (!breakpoint_.valid) return;
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");
    sendCommand(QString("set mdi G0 X%1 A%2")
        .arg(breakpoint_.x, 0, 'f', 3).arg(breakpoint_.a, 0, 'f', 3));
    sendCommand(QString("set mdi G0 Z%1").arg(breakpoint_.z, 0, 'f', 3));
}
```

- [ ] **Step 5: Implement stepBack + stepForward**

```cpp
void LinuxCncComm::stepBack(int lines) {
    int targetLine = status_.programLine - lines;
    if (targetLine < 0) targetLine = 0;
    ensureMode("auto");
    sendCommand(QString("set run %1").arg(targetLine));
}

void LinuxCncComm::stepForward() {
    ensureMode("auto");
    sendCommand("set step");
}
```

- [ ] **Step 6: Call saveBreakpoint() when program pauses/stops**

In `pollStatus()`, detect state transition Running→Paused or Running→Idle → call `saveBreakpoint()`.

```cpp
// In pollStatus(), after deriving state:
MachineStatus::State prevState = status_.state;
// ... update status_ ...
if (prevState == MachineStatus::Running &&
    (status_.state == MachineStatus::Paused || status_.state == MachineStatus::Idle)) {
    saveBreakpoint();
}
```

- [ ] **Step 7: Build + verify**

- [ ] **Step 8: Commit**

```
feat(machine): action commands (frame, dryRun, returnZero, ptLoc, step, returnMid)

Frame traces bbox. DryRun runs stripped G-code. PtLOC saves/restores
breakpoint position. StepForward/Back for debugging. ReturnMid/Zero
for positioning. SetWorkOffset for manual centering.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Wire MachineControlPanel signals → LinuxCncComm

**Files:**
- Modify: `src/ui/MainWindow.cpp` (setupMachineWidgets connections)
- Modify: `src/ui/MachineControlPanel.h` (add missing signals)

- [ ] **Step 1: Add missing signals to MachineControlPanel**

```cpp
// Already have: shutterToggled, aimingToggled, laserToggled, followToggled, blowToggled, o2Toggled
// Add:
signals:
    void laserPulseRequested(int power, int durationMs);
    void returnMidRequested();
```

- [ ] **Step 2: Wire laser/gas signals in setupMachineWidgets**

```cpp
// Replace old flood/mist connections with:
connect(machinePanel_, &MachineControlPanel::shutterToggled,
        linuxCnc_, &LinuxCncComm::shutter);
connect(machinePanel_, &MachineControlPanel::aimingToggled,
        linuxCnc_, &LinuxCncComm::aiming);
connect(machinePanel_, &MachineControlPanel::laserToggled,
        this, [this](bool on) {
    if (on) linuxCnc_->laserPulse(50, 100);  // default burst
});
connect(machinePanel_, &MachineControlPanel::followToggled,
        linuxCnc_, &LinuxCncComm::follow);
connect(machinePanel_, &MachineControlPanel::blowToggled,
        linuxCnc_, &LinuxCncComm::blow);
connect(machinePanel_, &MachineControlPanel::o2Toggled,
        linuxCnc_, &LinuxCncComm::o2);
```

- [ ] **Step 3: Wire action signals**

```cpp
connect(machinePanel_, &MachineControlPanel::frameRequested, this, [this]() {
    // Compute bbox from toolpaths
    const auto& doc = controller_->doc();
    if (doc.toolpaths.paths.empty()) return;
    double xMin = 1e9, xMax = -1e9, aMin = 1e9, aMax = -1e9;
    for (const auto& path : doc.toolpaths.paths) {
        for (const auto& pt : path.points) {
            xMin = std::min(xMin, pt.x);
            xMax = std::max(xMax, pt.x);
            aMin = std::min(aMin, pt.a);
            aMax = std::max(aMax, pt.a);
        }
    }
    QMetaObject::invokeMethod(linuxCnc_, "frame", Qt::QueuedConnection,
        Q_ARG(double, xMin), Q_ARG(double, xMax),
        Q_ARG(double, aMin), Q_ARG(double, aMax));
});

connect(machinePanel_, &MachineControlPanel::returnZeroRequested, this, [this]() {
    QMetaObject::invokeMethod(linuxCnc_, "returnZero", Qt::QueuedConnection);
});

connect(machinePanel_, &MachineControlPanel::returnMidRequested, this, [this]() {
    double len = controller_->doc().profile.length;
    QMetaObject::invokeMethod(linuxCnc_, "returnMid", Qt::QueuedConnection, Q_ARG(double, len));
});

connect(machinePanel_, &MachineControlPanel::ptLocRequested, this, [this]() {
    QMetaObject::invokeMethod(linuxCnc_, "ptLoc", Qt::QueuedConnection);
});

connect(machinePanel_, &MachineControlPanel::backRequested, this, [this]() {
    QMetaObject::invokeMethod(linuxCnc_, "stepBack", Qt::QueuedConnection, Q_ARG(int, 5));
});

connect(machinePanel_, &MachineControlPanel::forwardRequested, this, [this]() {
    QMetaObject::invokeMethod(linuxCnc_, "stepForward", Qt::QueuedConnection);
});
```

- [ ] **Step 4: Wire dryRun (needs DocumentController export)**

```cpp
connect(machinePanel_, &MachineControlPanel::dryRunRequested, this, [this]() {
    // Export stripped G-code (no laser commands)
    const auto& doc = controller_->doc();
    if (doc.gcode.isEmpty()) {
        logWidget_->appendLog("No G-code — Generate first", LogWidget::Warning);
        return;
    }
    // Strip laser commands
    QString stripped;
    for (const auto& line : QString::fromStdString(doc.gcode.content).split('\n')) {
        if (line.contains("M62") || line.contains("M63") ||
            line.contains("M64") || line.contains("M65") ||
            line.contains("M67") || line.contains("M68")) continue;
        stripped += line + "\n";
    }
    // Write to temp file
    QString dryPath = QDir::tempPath() + "/laser_asking_dryrun.ngc";
    QFile f(dryPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write(stripped.toUtf8());
        f.close();
        QMetaObject::invokeMethod(linuxCnc_, "dryRun", Qt::QueuedConnection,
            Q_ARG(QString, dryPath));
        logWidget_->appendLog("DryRun started (no laser)", LogWidget::Info);
    }
});
```

- [ ] **Step 5: Remove old flood/mist connections**

Remove the old `o2Toggled → setFlood` and `blowToggled → setMist` connections.

- [ ] **Step 6: Build + verify**

- [ ] **Step 7: Commit**

```
feat(ui): wire all MachineControlPanel signals to LinuxCncComm

Shutter/Aiming/Laser/Follow/Blow/O2 toggle → LinuxCNC MDI.
Frame/DryRun/ReturnZero/PtLOC/Back/Forward/ReturnMid → actions.
DryRun exports stripped G-code (no laser commands) to temp file.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest -C Debug`
- [ ] Shutter toggle → MDI M64/M65 P3 (check log)
- [ ] Aiming toggle → low power + gate (requires shutter ON first)
- [ ] Laser button → single pulse burst
- [ ] Blow/O2 → independent toggle (not affecting each other)
- [ ] Frame → traces 4 corners via G0
- [ ] ReturnZero → Z first, then X/A
- [ ] PtLOC → saves/restores position after pause
- [ ] StepForward → single-step mode
- [ ] DryRun → runs motion without laser

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/LinuxCncComm.h` | MODIFY (add 12 methods + breakpoint state) |
| `src/ui/LinuxCncComm.cpp` | MODIFY (implement all methods) |
| `src/ui/MachineControlPanel.h` | MODIFY (add missing signals) |
| `src/ui/MainWindow.cpp` | MODIFY (wire signals, remove old connections) |
