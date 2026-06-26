#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QThread>
#include "MachineStatus.h"

namespace ltc {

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

    // MDI
    void sendMdi(const QString& gcode);

    // Motion
    void jog(int axis, double speed);
    void jogStop(int axis);
    void home(int joint = -1);

    // Overrides
    void setFeedOverride(int percent);
    void setSpindleOverride(int percent);

    // Machine
    void setEstop(bool on);
    void setMachineOn(bool on);

    // Gas/Coolant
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
    void handshake();
    void ensureMode(const QString& mode);

    QTcpSocket* socket_ = nullptr;
    QTimer* pollTimer_ = nullptr;
    QThread* commThread_ = nullptr;
    ConnectionConfig config_;
    MachineStatus status_;
    bool connected_ = false;
    QString currentMode_;
    QByteArray readBuffer_;
};

} // namespace ltc
