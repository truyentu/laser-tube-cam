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
    bool canMdi() const;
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

    // Laser/Gas control (M64/M65 digital outputs)
    void shutter(bool on);
    void aiming(bool on);
    void laserPulse(int powerPercent, int durationMs);
    void follow(bool on);
    void blow(bool on);
    void o2(bool on);

    // Actions
    void frame(double xMin, double xMax, double aMin, double aMax);
    void dryRun(const QString& strippedFilePath);
    void returnZero();
    void ptLoc();
    void stepForward();
    void returnMid(double tubeLength);
    void setWorkOffset(double offX, double offZ);

    // DEPRECATED — use blow()/o2() instead
    void setFlood(bool on);
    void setMist(bool on);

signals:
    void connected();
    void disconnected();
    void connectionFailed(const QString& reason);
    void statusUpdated(const MachineStatus& status);
    void errorOccurred(const QString& msg);
    void programComplete();
    void shutterStateChanged(bool on);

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
    void saveBreakpoint();

    QTcpSocket* socket_ = nullptr;
    QTimer* pollTimer_ = nullptr;
    QThread* commThread_ = nullptr;
    ConnectionConfig config_;
    MachineStatus status_;
    bool connected_ = false;
    QString currentMode_;
    QByteArray readBuffer_;

    // Laser/gas state
    bool shutterOn_ = false;
    bool aimingOn_ = false;
    bool followOn_ = false;

    // Breakpoint
    struct Breakpoint {
        double x = 0, y = 0, z = 0, a = 0;
        int programLine = 0;
        bool valid = false;
    };
    Breakpoint breakpoint_;
    MachineStatus::State prevState_ = MachineStatus::Off;
};

} // namespace ltc
