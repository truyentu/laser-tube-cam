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

    return QString::fromUtf8(readBuffer_).trimmed();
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

    emit statusUpdated(status_);

    // Check program complete
    if (status_.programStatus.contains("IDLE") && status_.state == MachineStatus::Idle) {
        // Could emit programComplete if was running before
    }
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
    sendCommand(QString("set jog %1 %2").arg(axis).arg(speed));
}

void LinuxCncComm::jogStop(int axis) {
    ensureMode("manual");
    sendCommand(QString("set jog_stop %1").arg(axis));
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

// --- Gas/Coolant ---
void LinuxCncComm::setFlood(bool on) {
    sendCommand(on ? "set flood on" : "set flood off");
}

void LinuxCncComm::setMist(bool on) {
    sendCommand(on ? "set mist on" : "set mist off");
}

} // namespace ltc
