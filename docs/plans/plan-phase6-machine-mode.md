# Plan: Phase 6 — Machine Mode + LinuxCNC (Part 1: Communication)

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** LinuxCNC TCP communication layer + Machine Mode UI skeleton.

**Specs Reference:**
- [spec-ui-func-linuxcnc-comm.md](../UI/spec-ui-func-linuxcnc-comm.md) (Full protocol)
- [spec-ui-layout-machine-mode.md](../UI/spec-ui-layout-machine-mode.md) §1-2 (Left toolbar, Right panel)
- [spec-ui-func-machine-panel-buttons.md](../UI/spec-ui-func-machine-panel-buttons.md) (Button details)

**Architecture:** LinuxCncComm class (QThread + QTcpSocket) handles TCP communication. MachineControlPanel (right panel) + MachineStatusBar (bottom) display state. Mode toggle switches between CAM/Machine layouts.

**⚠ Design Notes:**
- LinuxCncComm runs trên QThread riêng. QTcpSocket PHẢI owned bởi cùng thread (Qt requirement). Poll timer cũng trên thread đó. Status emit qua queued signal → UI thread.
- Connection config: Phase này dùng hardcoded config hoặc simple QInputDialog cho IP/port. Full MachineConfigDialog = Phase 8.
- Start button cần G-code file. Nếu Phase 7 chưa xong: dùng manual .ngc file cho testing. Full integration sau Phase 7.

**Depends on:** Phase 1 (DocumentController for mode switch). Partially depends Phase 7 (G-code file for Start button — workaround: use manual file).

---

### Task 1: Create LinuxCncComm class (TCP connection + handshake)

**Files:**
- Create: `src/machine/LinuxCncComm.h`
- Create: `src/machine/LinuxCncComm.cpp`
- Create: `src/machine/MachineStatus.h`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-func-linuxcnc-comm.md §2-3

- [ ] **Step 1: Define MachineStatus struct**

```cpp
// src/machine/MachineStatus.h
#pragma once
#include <QString>

namespace ltc {

struct MachineStatus {
    enum State { Idle, Running, Paused, Estop, Off, Homing, Alarm };
    State state = Off;

    double posX = 0, posY = 0, posZ = 0, posA = 0;
    double feedRate = 0;
    double spindleSpeed = 0;
    int feedOverride = 100;
    int spindleOverride = 100;

    bool floodOn = false;   // gas 1
    bool mistOn = false;    // gas 2
    bool spindleOn = false; // laser

    int programLine = 0;
    QString programStatus;  // "IDLE"/"RUNNING"/"PAUSED"
    QString error;          // "OK" or error text

    bool allHomed = false;
};

} // namespace ltc
```

- [ ] **Step 2: Create LinuxCncComm header**

```cpp
// src/machine/LinuxCncComm.h
#pragma once
#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include "MachineStatus.h"

namespace ltc {

struct ConnectionConfig {
    QString ip = "127.0.0.1";
    int port = 5007;
    QString connectPass = "EMC";
    QString enablePass = "EMCTOO";
    int pollRateMs = 100;
};

class LinuxCncComm : public QObject {
    Q_OBJECT
public:
    explicit LinuxCncComm(QObject* parent = nullptr);
    ~LinuxCncComm();

    bool isConnected() const;
    MachineStatus lastStatus() const;

public slots:
    void connectToMachine(const ConnectionConfig& cfg);
    void disconnect();

    // Program
    void loadProgram(const QString& remotePath);
    void runProgram(int startLine = 0);
    void pause();
    void resume();
    void stop();
    void step();

    // MDI
    void sendMdi(const QString& gcode);

    // Motion
    void jog(int axis, double speed);
    void jogIncr(int axis, double speed, double distance);
    void jogStop(int axis);
    void home(int joint = -1);

    // Overrides
    void setFeedOverride(int percent);
    void setSpindleOverride(int percent);

    // Machine
    void setEstop(bool on);
    void setMachineOn(bool on);

    // Gas
    void setFlood(bool on);
    void setMist(bool on);

signals:
    void connected();
    void disconnected();
    void connectionFailed(const QString& reason);
    void statusUpdated(const MachineStatus& status);
    void errorOccurred(const QString& msg);
    void programComplete();

private slots:
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketError(QAbstractSocket::SocketError err);
    void onReadyRead();
    void pollStatus();

private:
    QString sendCommand(const QString& cmd);
    void parseStatusResponse(const QString& response);
    void handshake();
    void ensureMode(const QString& mode);

    QTcpSocket* socket_ = nullptr;
    QTimer* pollTimer_ = nullptr;
    ConnectionConfig config_;
    MachineStatus status_;
    bool connected_ = false;
    QString currentMode_;
    QStringList responseBuffer_;
};

} // namespace ltc
```

- [ ] **Step 3: Implement connect/handshake (socket on dedicated thread)**

```cpp
// LinuxCncComm constructor: create thread, move self to it
LinuxCncComm::LinuxCncComm(QObject* parent) : QObject(nullptr) {
    // NOTE: parent = nullptr vì sẽ moveToThread
    thread_ = new QThread();
    this->moveToThread(thread_);
    connect(thread_, &QThread::finished, this, &QObject::deleteLater);
    thread_->start();
}

// connectToMachine called from UI thread → queued → executes on comm thread
void LinuxCncComm::connectToMachine(const ConnectionConfig& cfg) {
    config_ = cfg;
    // Socket PHẢI tạo trên cùng thread mà nó sẽ dùng
    socket_ = new QTcpSocket(this);  // parent = this → lives on comm thread
    connect(socket_, &QTcpSocket::connected, this, &LinuxCncComm::onSocketConnected);
    connect(socket_, &QTcpSocket::disconnected, this, &LinuxCncComm::onSocketDisconnected);
    connect(socket_, &QTcpSocket::readyRead, this, &LinuxCncComm::onReadyRead);
    socket_->connectToHost(cfg.ip, cfg.port);
}

void LinuxCncComm::onSocketConnected() {
    QTimer::singleShot(500, this, &LinuxCncComm::handshake);
}

void LinuxCncComm::handshake() {
    sendCommand("hello " + config_.connectPass + " laser_asking 1.0");
    sendCommand("set enable " + config_.enablePass);
    sendCommand("set echo off");
    sendCommand("set verbose on");
    connected_ = true;
    // Poll timer also on comm thread
    pollTimer_ = new QTimer(this);
    connect(pollTimer_, &QTimer::timeout, this, &LinuxCncComm::pollStatus);
    pollTimer_->start(config_.pollRateMs);
    emit connected();  // queued signal → UI thread receives
}
```

**Thread model:**
- LinuxCncComm + QTcpSocket + QTimer ALL live on comm thread
- UI thread calls public slots via queued connection (automatic since moveToThread)
- Signals emitted → queued → delivered to UI thread

- [ ] **Step 4: Implement pollStatus**

```cpp
void LinuxCncComm::pollStatus() {
    // Batch GET commands
    status_.posX = sendCommand("get abs_act_pos 0").toDouble();
    status_.posY = sendCommand("get abs_act_pos 1").toDouble();
    status_.posZ = sendCommand("get abs_act_pos 2").toDouble();
    status_.posA = sendCommand("get abs_act_pos 3").toDouble();
    status_.programStatus = sendCommand("get program_status").trimmed();
    status_.programLine = sendCommand("get program_line").toInt();
    status_.feedOverride = sendCommand("get feed_override").toInt();
    status_.error = sendCommand("get error").trimmed();

    // Derive state
    if (status_.programStatus == "RUNNING") status_.state = MachineStatus::Running;
    else if (status_.programStatus == "PAUSED") status_.state = MachineStatus::Paused;
    else status_.state = MachineStatus::Idle;

    emit statusUpdated(status_);
}
```

- [ ] **Step 5: Implement jog/home/run/pause/stop**

Each method: ensureMode → sendCommand. See spec for exact commands.

- [ ] **Step 6: Build + basic test (connect to nothing → connectionFailed)**

- [ ] **Step 7: Commit**

```
feat(machine): LinuxCncComm TCP communication class

Handshake, status polling, jog, home, run/pause/stop, MDI.
Connects via linuxcncrsh protocol (port 5007).

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: Create MachineStatusBar (horizontal, below viewport)

**Files:**
- Create: `src/ui/MachineStatusBar.h`
- Create: `src/ui/MachineStatusBar.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-layout-machine-mode.md §3

- [ ] **Step 1: Create widget showing Position | Speed | Laser | Schedule**

```cpp
class MachineStatusBar : public QWidget {
    Q_OBJECT
public:
    explicit MachineStatusBar(QWidget* parent = nullptr);

public slots:
    void updateStatus(const MachineStatus& status);

private:
    // Position group
    QLabel *posX_, *posY_, *posZ_, *posA_;
    // Speed group
    QLabel *traceSpeed_, *speedX_, *speedY_, *speedB_;
    // Laser group
    QLabel *power_, *ratio_, *freq_, *focus_;
    // Schedule group
    QLabel *progress_, *totalTime_, *done_, *workTime_;
};
```

- [ ] **Step 2: Layout as horizontal groups with borders (match TubePro)**

- [ ] **Step 3: Implement updateStatus() — populate labels from MachineStatus**

- [ ] **Step 4: Build**

- [ ] **Step 5: Commit**

```
feat(ui): MachineStatusBar (Position/Speed/Laser/Schedule)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Create MachineControlPanel (right panel)

**Files:**
- Create: `src/ui/MachineControlPanel.h`
- Create: `src/ui/MachineControlPanel.cpp`
- Modify: `CMakeLists.txt`

**Spec reference:** spec-ui-func-machine-panel-buttons.md (all sections)

- [ ] **Step 1: Create widget with 5 sections (Laser/Gas, Feedrate, Jog, Actions, Start/Stop)**

```cpp
class MachineControlPanel : public QWidget {
    Q_OBJECT
public:
    explicit MachineControlPanel(QWidget* parent = nullptr);

signals:
    // Laser/Gas
    void shutterToggled(bool on);
    void aimingToggled(bool on);
    void laserPulseRequested();
    void followToggled(bool on);
    void blowToggled(bool on);
    void gasTypeChanged(const QString& type);

    // Jog
    void jogRequested(int axis, double speed);
    void jogStopRequested(int axis);
    void jogIncrRequested(int axis, double speed, double dist);

    // Actions
    void frameRequested();
    void dryRunRequested();
    void returnZeroRequested();
    void ptLocRequested();
    void backRequested();
    void forwardRequested();
    void returnMidRequested();
    void manualCenterRequested();
    void autoCenterRequested();

    // Process
    void startRequested();
    void pauseRequested();
    void continueRequested();
    void stopRequested();

    // Override
    void feedOverrideChanged(int percent);

private:
    void setupLaserGasSection();
    void setupFeedrateSection();
    void setupJogSection();
    void setupActionsSection();
    void setupProcessSection();

    // Jog state
    bool stepMode_ = false;
    bool highSpeed_ = true;
    double stepSize_ = 1.0;
};
```

- [ ] **Step 2: Implement each setup method (layout from mockUI)**

- [ ] **Step 3: Wire internal button clicks → emit signals**

- [ ] **Step 4: Build**

- [ ] **Step 5: Commit**

```
feat(ui): MachineControlPanel (Laser/Jog/Actions/Start-Stop)

TubePro-style right panel for Machine Mode.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: Mode toggle — integrate Machine Mode into MainWindow

**Files:**
- Modify: `src/ui/MainWindow.h` (add machine widgets, mode state)
- Modify: `src/ui/MainWindow.cpp` (mode toggle, wire LinuxCncComm ↔ panels)

**Spec reference:** spec-ui-layout.md §3 (Dual Mode Switching)

- [ ] **Step 1: Add machine widgets to MainWindow**

```cpp
// MainWindow.h:
LinuxCncComm* linuxCnc_ = nullptr;
MachineControlPanel* machinePanel_ = nullptr;
MachineStatusBar* machineStatusBar_ = nullptr;
QWidget* machineToolbarLeft_ = nullptr;  // vertical icon toolbar
bool machineMode_ = false;
```

- [ ] **Step 2: Create toggleMachineMode()**

```cpp
void MainWindow::toggleMachineMode() {
    machineMode_ = !machineMode_;
    if (machineMode_) {
        // Show machine widgets, hide CAM widgets
        featureTree_->hide();
        machineToolbarLeft_->show();
        paramsPanel_->hide();
        machinePanel_->show();
        timelineWidget_->hide();
        machineStatusBar_->show();
        // Switch toolbar
    } else {
        // Reverse
        featureTree_->show();
        machineToolbarLeft_->hide();
        paramsPanel_->show();
        machinePanel_->hide();
        timelineWidget_->show();
        machineStatusBar_->hide();
    }
}
```

- [ ] **Step 3: Wire LinuxCncComm signals → panels**

```cpp
connect(linuxCnc_, &LinuxCncComm::statusUpdated,
        machineStatusBar_, &MachineStatusBar::updateStatus);
connect(machinePanel_, &MachineControlPanel::jogRequested,
        linuxCnc_, &LinuxCncComm::jog);
connect(machinePanel_, &MachineControlPanel::startRequested, [this]() {
    linuxCnc_->loadProgram(lastExportPath_);
    linuxCnc_->runProgram();
});
connect(machinePanel_, &MachineControlPanel::pauseRequested,
        linuxCnc_, &LinuxCncComm::pause);
connect(machinePanel_, &MachineControlPanel::stopRequested,
        linuxCnc_, &LinuxCncComm::stop);
// ... all other signals
```

- [ ] **Step 4: Connect menu Machine → Connect (simple config for now)**

```cpp
// In menu "Machine":
connect(connectAction_, &QAction::triggered, [this]() {
    // Phase 8 sẽ có full MachineConfigDialog.
    // For now: simple hardcoded config hoặc QInputDialog
    ConnectionConfig cfg;
    cfg.ip = QSettings("laser_asking", "machine")
        .value("connection/ip", "127.0.0.1").toString();
    cfg.port = QSettings("laser_asking", "machine")
        .value("connection/port", 5007).toInt();
    linuxCnc_->connectToMachine(cfg);
});
connect(linuxCnc_, &LinuxCncComm::connected, [this]() {
    toggleMachineMode();  // switch to machine mode on success
    logWidget_->appendLog("Connected to LinuxCNC", LogWidget::Success);
});
connect(linuxCnc_, &LinuxCncComm::connectionFailed, [this](const QString& reason) {
    logWidget_->appendLog("Connection failed: " + reason, LogWidget::Error);
});
```

- [ ] **Step 5: Build + test mode toggle**

Test: Click Machine → Connect → (fail gracefully if no server) → UI switches mode on success.

- [ ] **Step 6: Commit**

```
feat(ui): Machine Mode toggle with LinuxCNC wiring

Connect → switch to Machine Mode (jog/status/control panels).
Disconnect → return to CAM Mode.

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build: `cmake --build build`
- [ ] Tests: `ctest`
- [ ] Mode badge toggles CAM ↔ Machine
- [ ] Machine Mode: right panel shows Jog/Actions/Start-Stop
- [ ] Machine Mode: bottom shows status bar (position/speed/laser/schedule)
- [ ] Connect attempt → connectionFailed if no server (graceful)
- [ ] If LinuxCNC sim available: connect → jog → verify position updates

## Files Changed Summary

| File | Action |
|------|--------|
| `src/machine/LinuxCncComm.h` | CREATE |
| `src/machine/LinuxCncComm.cpp` | CREATE |
| `src/machine/MachineStatus.h` | CREATE |
| `src/ui/MachineStatusBar.h` | CREATE |
| `src/ui/MachineStatusBar.cpp` | CREATE |
| `src/ui/MachineControlPanel.h` | CREATE |
| `src/ui/MachineControlPanel.cpp` | CREATE |
| `src/ui/MainWindow.h` | MODIFY |
| `src/ui/MainWindow.cpp` | MODIFY |
| `CMakeLists.txt` | MODIFY |
