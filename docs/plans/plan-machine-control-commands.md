# Plan: Machine Control Commands Implementation

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Implement 15 machine control methods trong LinuxCncComm + wire signals từ MachineControlPanel.

**Specs Reference:**
- [spec-machine-control-commands.md](../spec-machine-control-commands.md)

**Architecture:** Thêm methods vào LinuxCncComm, update gas control từ coolant sang digital output, wire MachineControlPanel signals → LinuxCncComm slots.

**Depends on:** Phase 6 (LinuxCncComm base class exists)

**⚠ Design Notes:**
- LinuxCncComm lives on comm thread (moveToThread). All slots called via queued connection from UI — automatic.
- Methods gọi `ensureMode("mdi")` PHẢI check `!isRunning()` trước — switch mode khi program running = abort program.
- setFlood/setMist giữ lại trong Task 1 (deprecated), remove trong Task 3 sau khi rewire xong.

---

### Task 1: Laser control methods (shutter, aiming, laserPulse, follow, blow, o2)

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

// Add helper:
bool canMdi() const;  // returns false if program running
```

- [ ] **Step 2: Implement canMdi guard**

```cpp
bool LinuxCncComm::canMdi() const {
    // Don't switch to MDI while program running — would abort it
    return connected_ && status_.state != MachineStatus::Running;
}
```

- [ ] **Step 3: Implement shutter/aiming/laserPulse/follow/blow/o2**

```cpp
void LinuxCncComm::shutter(bool on) {
    if (!canMdi()) return;
    ensureMode("mdi");
    sendCommand(on ? "set mdi M64 P3" : "set mdi M65 P3");
    shutterOn_ = on;
    emit shutterStateChanged(on);
}

void LinuxCncComm::aiming(bool on) {
    if (!canMdi() || !shutterOn_) return;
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
    if (!canMdi() || !shutterOn_) return;
    if (durationMs > 500) durationMs = 500;
    ensureMode("mdi");
    sendCommand(QString("set mdi M68 E0 Q%1").arg(powerPercent));
    sendCommand("set mdi M64 P0");
    sendCommand(QString("set mdi G4 P%1").arg(durationMs / 1000.0, 0, 'f', 3));
    sendCommand("set mdi M65 P0");
    sendCommand("set mdi M68 E0 Q0");
}

void LinuxCncComm::follow(bool on) {
    if (!canMdi()) return;
    ensureMode("mdi");
    sendCommand(on ? "set mdi M68 E1 Q1" : "set mdi M68 E1 Q0");
    followOn_ = on;
}

void LinuxCncComm::blow(bool on) {
    if (!canMdi()) return;
    ensureMode("mdi");
    sendCommand(on ? "set mdi M64 P2" : "set mdi M65 P2");
}

void LinuxCncComm::o2(bool on) {
    if (!canMdi()) return;
    ensureMode("mdi");
    sendCommand(on ? "set mdi M64 P1" : "set mdi M65 P1");
}
```

- [ ] **Step 4: Keep setFlood/setMist as deprecated (remove in Task 3)**

Mark with comment: `// DEPRECATED — use blow()/o2() instead. Remove after rewiring.`

- [ ] **Step 5: Build + verify**

- [ ] **Step 6: Commit**

```
feat(machine): laser control commands (shutter, aiming, pulse, follow, blow, o2)

Use M64/M65 digital outputs for independent gas/laser control.
Add canMdi() guard to prevent mode switch during program execution.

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
    void stepForward();
    void returnMid(double tubeLength);
    void setWorkOffset(double offX, double offZ);

private:
    struct Breakpoint {
        double x = 0, y = 0, z = 0, a = 0;
        int programLine = 0;
        bool valid = false;
    };
    Breakpoint breakpoint_;
    MachineStatus::State prevState_ = MachineStatus::Off;
    void saveBreakpoint();
```

**Note:** `stepBack()` REMOVED from plan. Reason: `set run N` re-executes all G-code from line N including laser commands — dangerous. Alternative: user uses PtLOC to return to breakpoint, then manually re-pierce.

- [ ] **Step 2: Implement frame**

```cpp
void LinuxCncComm::frame(double xMin, double xMax, double aMin, double aMax) {
    if (!canMdi()) return;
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
    if (!canMdi()) return;
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z0");
    sendCommand("set mdi G53 G0 X0 A0");
}

void LinuxCncComm::returnMid(double tubeLength) {
    if (!canMdi()) return;
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");
    sendCommand(QString("set mdi G0 X%1 A0").arg(tubeLength / 2.0, 0, 'f', 3));
}

void LinuxCncComm::setWorkOffset(double offX, double offZ) {
    if (!canMdi()) return;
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
    breakpoint_.programLine = status_.programLine;
    breakpoint_.valid = true;
}

void LinuxCncComm::ptLoc() {
    if (!breakpoint_.valid || !canMdi()) return;
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");
    sendCommand(QString("set mdi G0 X%1 A%2")
        .arg(breakpoint_.x, 0, 'f', 3).arg(breakpoint_.a, 0, 'f', 3));
    sendCommand(QString("set mdi G0 Z%1").arg(breakpoint_.z, 0, 'f', 3));
}
```

- [ ] **Step 5: Implement stepForward**

```cpp
void LinuxCncComm::stepForward() {
    ensureMode("auto");
    sendCommand("set step");
}
```

- [ ] **Step 6: Auto-save breakpoint on state transition**

In `pollStatus()`, detect Running → Paused/Idle transition:

```cpp
// At end of pollStatus(), after updating status_.state:
if (prevState_ == MachineStatus::Running &&
    (status_.state == MachineStatus::Paused || status_.state == MachineStatus::Idle)) {
    saveBreakpoint();
}
prevState_ = status_.state;
```

- [ ] **Step 7: Build + verify**

- [ ] **Step 8: Commit**

```
feat(machine): action commands (frame, dryRun, returnZero, ptLoc, stepForward, returnMid)

Frame traces bbox via MDI G0. DryRun loads stripped file.
PtLOC saves breakpoint on pause/stop, restores on demand.
ReturnZero: Z-first safety. ReturnMid: tube center.
canMdi() guard on all MDI operations.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Wire MachineControlPanel signals → LinuxCncComm + cleanup

**Files:**
- Modify: `src/ui/MainWindow.cpp` (setupMachineWidgets connections)
- Modify: `src/ui/MachineControlPanel.h` (verify signals exist)
- Modify: `src/ui/LinuxCncComm.h/cpp` (remove deprecated setFlood/setMist)

- [ ] **Step 1: Remove old connections in setupMachineWidgets**

Remove:
```cpp
connect(machinePanel_, &MachineControlPanel::o2Toggled,
        linuxCnc_, &LinuxCncComm::setFlood);
connect(machinePanel_, &MachineControlPanel::blowToggled,
        linuxCnc_, &LinuxCncComm::setMist);
```

- [ ] **Step 2: Add new laser/gas connections**

```cpp
// Laser section
connect(machinePanel_, &MachineControlPanel::shutterToggled, this, [this](bool on) {
    QMetaObject::invokeMethod(linuxCnc_, "shutter", Qt::QueuedConnection, Q_ARG(bool, on));
});
connect(machinePanel_, &MachineControlPanel::aimingToggled, this, [this](bool on) {
    QMetaObject::invokeMethod(linuxCnc_, "aiming", Qt::QueuedConnection, Q_ARG(bool, on));
});
connect(machinePanel_, &MachineControlPanel::laserToggled, this, [this](bool on) {
    if (on) QMetaObject::invokeMethod(linuxCnc_, "laserPulse", Qt::QueuedConnection,
        Q_ARG(int, 50), Q_ARG(int, 100));
});
connect(machinePanel_, &MachineControlPanel::followToggled, this, [this](bool on) {
    QMetaObject::invokeMethod(linuxCnc_, "follow", Qt::QueuedConnection, Q_ARG(bool, on));
});
connect(machinePanel_, &MachineControlPanel::blowToggled, this, [this](bool on) {
    QMetaObject::invokeMethod(linuxCnc_, "blow", Qt::QueuedConnection, Q_ARG(bool, on));
});
connect(machinePanel_, &MachineControlPanel::o2Toggled, this, [this](bool on) {
    QMetaObject::invokeMethod(linuxCnc_, "o2", Qt::QueuedConnection, Q_ARG(bool, on));
});
```

- [ ] **Step 3: Add action connections**

```cpp
connect(machinePanel_, &MachineControlPanel::frameRequested, this, [this]() {
    // Compute bbox from MACHINE paths (not CLPoints)
    const auto& doc = controller_->doc();
    if (doc.machinePaths.paths.empty()) {
        logWidget_->appendLog("No machine paths — Generate first", LogWidget::Warning);
        return;
    }
    double xMin = 1e9, xMax = -1e9, aMin = 1e9, aMax = -1e9;
    for (const auto& mpath : doc.machinePaths.paths) {
        for (const auto& pt : mpath.points) {
            xMin = std::min(xMin, pt.X);
            xMax = std::max(xMax, pt.X);
            aMin = std::min(aMin, pt.A);
            aMax = std::max(aMax, pt.A);
        }
    }
    QMetaObject::invokeMethod(linuxCnc_, "frame", Qt::QueuedConnection,
        Q_ARG(double, xMin), Q_ARG(double, xMax),
        Q_ARG(double, aMin), Q_ARG(double, aMax));
    logWidget_->appendLog("Frame: tracing bounding box", LogWidget::Info);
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

connect(machinePanel_, &MachineControlPanel::forwardRequested, this, [this]() {
    QMetaObject::invokeMethod(linuxCnc_, "stepForward", Qt::QueuedConnection);
});
```

- [ ] **Step 4: Add dryRun connection (strip + export + run)**

```cpp
connect(machinePanel_, &MachineControlPanel::dryRunRequested, this, [this]() {
    const auto& doc = controller_->doc();
    if (doc.gcode.isEmpty()) {
        logWidget_->appendLog("No G-code — Generate first", LogWidget::Warning);
        return;
    }
    // Strip laser/gas commands from G-code
    QString stripped;
    QStringList laserCmds = {"M62", "M63", "M64", "M65", "M67", "M68"};
    for (const auto& line : QString::fromStdString(doc.gcode.content).split('\n')) {
        QString trimmed = line.trimmed();
        // Skip empty lines and comments
        if (trimmed.isEmpty() || trimmed.startsWith(';')) {
            stripped += line + "\n";
            continue;
        }
        // Skip lines that START with laser/gas M-codes
        bool skip = false;
        for (const auto& cmd : laserCmds) {
            if (trimmed.startsWith(cmd)) { skip = true; break; }
        }
        // Also skip G4 dwell lines inside pierce sequences
        if (trimmed.startsWith("G4") && stripped.endsWith("; PIERCE\n")) {
            skip = true;
        }
        if (!skip) stripped += line + "\n";
    }
    // Write to temp file
    QString dryPath = QDir::tempPath() + "/laser_asking_dryrun.ngc";
    QFile f(dryPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write(stripped.toUtf8());
        f.close();
        QMetaObject::invokeMethod(linuxCnc_, "dryRun", Qt::QueuedConnection,
            Q_ARG(QString, dryPath));
        logWidget_->appendLog("DryRun started (no laser/gas)", LogWidget::Info);
    }
});
```

- [ ] **Step 5: Remove deprecated setFlood/setMist from LinuxCncComm**

Delete `setFlood()` and `setMist()` methods from .h and .cpp.

- [ ] **Step 6: Build + verify**

- [ ] **Step 7: Commit**

```
feat(ui): wire MachineControlPanel → LinuxCncComm + remove deprecated coolant

All panel buttons now connected to proper LinuxCNC commands.
Frame uses machinePaths bbox. DryRun strips laser commands robustly.
Remove setFlood/setMist (replaced by o2/blow digital outputs).

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest -C Debug`
- [ ] Shutter toggle → MDI M64/M65 P3 (check log)
- [ ] Aiming requires shutter ON first (blocked otherwise)
- [ ] Laser button → single pulse burst (max 500ms safety)
- [ ] Blow/O2 → independent toggle (not affecting each other)
- [ ] canMdi() blocks all MDI commands during program Running
- [ ] Frame → traces 4 corners via G0 (from machinePaths bbox)
- [ ] ReturnZero → Z first, then X/A
- [ ] PtLOC → auto-saves on pause, restores all axes
- [ ] StepForward → single-step mode
- [ ] DryRun → stripped file has no M62-M68, preserves G0/G1/comments

## Files Changed Summary

| File | Action |
|------|--------|
| `src/ui/LinuxCncComm.h` | MODIFY (add 12 methods + breakpoint + canMdi + state) |
| `src/ui/LinuxCncComm.cpp` | MODIFY (implement all, remove setFlood/setMist) |
| `src/ui/MachineControlPanel.h` | VERIFY (signals exist from Phase A4) |
| `src/ui/MainWindow.cpp` | MODIFY (rewire signals, add frame/dryRun/ptLoc logic) |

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
