#include "LinuxCncComm.h"

namespace ltc {

LinuxCncComm::LinuxCncComm(QObject* parent)
    : QObject(nullptr)  // nullptr because we moveToThread
{
    (void)parent;
    commThread_ = new QThread();
    this->moveToThread(commThread_);
    connect(commThread_, &QThread::finished, this, &QObject::deleteLater);
    commThread_->start();
}

LinuxCncComm::~LinuxCncComm() {
    if (commThread_) {
        commThread_->quit();
        commThread_->wait();
        delete commThread_;
    }
}

bool LinuxCncComm::isConnected() const { return connected_; }
MachineStatus LinuxCncComm::lastStatus() const { return status_; }

void LinuxCncComm::connectToMachine(const ConnectionConfig& cfg) {
    config_ = cfg;

    socket_ = new QTcpSocket(this);
    connect(socket_, &QTcpSocket::connected, this, &LinuxCncComm::onSocketConnected);
    connect(socket_, &QTcpSocket::disconnected, this, &LinuxCncComm::onSocketDisconnected);
    connect(socket_, &QTcpSocket::readyRead, this, &LinuxCncComm::onReadyRead);
    connect(socket_, &QAbstractSocket::errorOccurred, this, &LinuxCncComm::onSocketError);

    socket_->connectToHost(cfg.ip, cfg.port);
}

void LinuxCncComm::disconnect() {
    if (pollTimer_) {
        pollTimer_->stop();
        delete pollTimer_;
        pollTimer_ = nullptr;
    }
    if (socket_) {
        socket_->disconnectFromHost();
        socket_->deleteLater();
        socket_ = nullptr;
    }
    connected_ = false;
    emit disconnected();
}

void LinuxCncComm::onSocketConnected() {
    QTimer::singleShot(500, this, &LinuxCncComm::handshake);
}

void LinuxCncComm::onSocketDisconnected() {
    connected_ = false;
    if (pollTimer_) pollTimer_->stop();
    emit disconnected();
}

void LinuxCncComm::onSocketError(QAbstractSocket::SocketError err) {
    (void)err;
    QString reason = socket_ ? socket_->errorString() : "Unknown error";
    connected_ = false;
    emit connectionFailed(reason);
}

void LinuxCncComm::onReadyRead() {
    readBuffer_ += socket_->readAll();
}

void LinuxCncComm::handshake() {
    sendCommand("hello " + config_.connectPass + " laser_asking 1.0");
    sendCommand("set enable " + config_.enablePass);
    sendCommand("set echo off");
    sendCommand("set verbose on");

    connected_ = true;

    pollTimer_ = new QTimer(this);
    connect(pollTimer_, &QTimer::timeout, this, &LinuxCncComm::pollStatus);
    pollTimer_->start(config_.pollRateMs);

    emit connected();
}

QString LinuxCncComm::sendCommand(const QString& cmd) {
    if (!socket_ || socket_->state() != QAbstractSocket::ConnectedState)
        return {};

    readBuffer_.clear();
    socket_->write((cmd + "\r\n").toUtf8());
    socket_->flush();

    // Wait for response (blocking on comm thread — acceptable)
    socket_->waitForReadyRead(1000);
    readBuffer_ += socket_->readAll();

    QString reply = QString::fromUtf8(readBuffer_).trimmed();
    qDebug() << "[LinuxCNC]" << cmd << "→" << reply;
    return reply;
}

void LinuxCncComm::pollStatus() {
    if (!connected_) return;

    // Position
    QString posReply = sendCommand("get abs_act_pos");
    // Parse "X Y Z A ..." from reply
    QStringList parts = posReply.split(' ', Qt::SkipEmptyParts);
    if (parts.size() >= 4) {
        status_.posX = parts[0].toDouble();
        status_.posY = parts[1].toDouble();
        status_.posZ = parts[2].toDouble();
        status_.posA = parts[3].toDouble();
    }

    // Program status
    status_.programStatus = sendCommand("get program_status").toUpper().trimmed();
    status_.programLine = sendCommand("get program_line").toInt();
    status_.feedOverride = sendCommand("get feed_override").toInt();

    // Derive state
    if (status_.programStatus.contains("RUN")) status_.state = MachineStatus::Running;
    else if (status_.programStatus.contains("PAUSE")) status_.state = MachineStatus::Paused;
    else status_.state = MachineStatus::Idle;

    // Auto-save breakpoint on Running → Paused/Idle transition
    if (prevState_ == MachineStatus::Running &&
        (status_.state == MachineStatus::Paused || status_.state == MachineStatus::Idle)) {
        saveBreakpoint();
    }
    prevState_ = status_.state;

    emit statusUpdated(status_);
}

void LinuxCncComm::ensureMode(const QString& mode) {
    if (currentMode_ != mode) {
        sendCommand("set mode " + mode);
        currentMode_ = mode;
    }
}

// --- Program ---
void LinuxCncComm::loadProgram(const QString& remotePath) {
    ensureMode("auto");
    sendCommand("set open " + remotePath);
}

void LinuxCncComm::runProgram(int startLine) {
    ensureMode("auto");
    sendCommand(QString("set run %1").arg(startLine));
}

void LinuxCncComm::pause() {
    sendCommand("set pause");
}

void LinuxCncComm::resume() {
    sendCommand("set resume");
}

void LinuxCncComm::stop() {
    sendCommand("set abort");
}

// --- MDI ---
void LinuxCncComm::sendMdi(const QString& gcode) {
    ensureMode("mdi");
    sendCommand("set mdi " + gcode);
}

// --- Motion ---
void LinuxCncComm::jog(int axis, double speed) {
    ensureMode("manual");
    // Enable teleop mode (axis-letter jog, required after homing)
    sendCommand("set teleop_enable on");
    // linuxcncrsh expects units/second; UI sends mm/min (or deg/min for rotary)
    double speedPerSec = speed / 60.0;
    // Map axis index to letter for teleop mode
    static const char* axisLetters[] = {"x", "y", "z", "a", "b", "c", "u", "v", "w"};
    const char* letter = (axis >= 0 && axis < 9) ? axisLetters[axis] : "x";
    sendCommand(QString("set jog %1 %2").arg(letter).arg(speedPerSec, 0, 'f', 4));
}

void LinuxCncComm::jogStop(int axis) {
    ensureMode("manual");
    static const char* axisLetters[] = {"x", "y", "z", "a", "b", "c", "u", "v", "w"};
    const char* letter = (axis >= 0 && axis < 9) ? axisLetters[axis] : "x";
    sendCommand(QString("set jog_stop %1").arg(letter));
}

void LinuxCncComm::home(int joint) {
    ensureMode("manual");
    if (joint < 0) {
        sendCommand("set home -1");  // home all
    } else {
        sendCommand(QString("set home %1").arg(joint));
    }
}

// --- Overrides ---
void LinuxCncComm::setFeedOverride(int percent) {
    sendCommand(QString("set feed_override %1").arg(percent / 100.0, 0, 'f', 2));
}

void LinuxCncComm::setSpindleOverride(int percent) {
    sendCommand(QString("set spindle_override %1").arg(percent / 100.0, 0, 'f', 2));
}

// --- Machine ---
void LinuxCncComm::setEstop(bool on) {
    sendCommand(on ? "set estop on" : "set estop off");
}

void LinuxCncComm::setMachineOn(bool on) {
    sendCommand(on ? "set machine on" : "set machine off");
}

// --- Gas/Coolant (DEPRECATED — use blow()/o2()) ---
void LinuxCncComm::setFlood(bool on) {
    sendCommand(on ? "set flood on" : "set flood off");
}

void LinuxCncComm::setMist(bool on) {
    sendCommand(on ? "set mist on" : "set mist off");
}

// --- Guard ---
bool LinuxCncComm::canMdi() const {
    return connected_ && status_.state != MachineStatus::Running;
}

// --- Laser/Gas control (M64/M65 digital outputs) ---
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
    if (durationMs > 500) durationMs = 500;  // safety cap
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

// --- Actions ---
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

void LinuxCncComm::ptLoc() {
    if (!breakpoint_.valid || !canMdi()) return;
    ensureMode("mdi");
    sendCommand("set mdi G53 G0 Z20");
    sendCommand(QString("set mdi G0 X%1 A%2")
        .arg(breakpoint_.x, 0, 'f', 3).arg(breakpoint_.a, 0, 'f', 3));
    sendCommand(QString("set mdi G0 Z%1").arg(breakpoint_.z, 0, 'f', 3));
}

void LinuxCncComm::stepForward() {
    ensureMode("auto");
    sendCommand("set step");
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

// --- Breakpoint ---
void LinuxCncComm::saveBreakpoint() {
    breakpoint_.x = status_.posX;
    breakpoint_.y = status_.posY;
    breakpoint_.z = status_.posZ;
    breakpoint_.a = status_.posA;
    breakpoint_.programLine = status_.programLine;
    breakpoint_.valid = true;
}

} // namespace ltc
