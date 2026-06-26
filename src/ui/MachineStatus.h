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

struct ConnectionConfig {
    QString ip = "127.0.0.1";
    int port = 5007;
    QString connectPass = "EMC";
    QString enablePass = "EMCTOO";
    int pollRateMs = 100;
};

} // namespace ltc
