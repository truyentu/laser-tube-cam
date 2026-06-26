# UI Function — Machine Communication (LinuxCNC)

> **Target duy nhất: LinuxCNC** via linuxcncrsh (TCP text protocol).
> Chi tiết đầy đủ protocol → [spec-ui-func-linuxcnc-comm.md](spec-ui-func-linuxcnc-comm.md)

---

## 1. Architecture

```
┌──────────────────────────────────────────────────────┐
│ laser_asking (Qt6, C++ — Windows hoặc Linux)          │
│                                                        │
│ UI Thread ←signals→ LinuxCncComm (QThread)            │
│  - Viewport              - QTcpSocket                  │
│  - Controls              - Command queue               │
│  - Status display        - Status poller (GET cmds)    │
└──────────────────────┬───────────────────────────────┘
                       │ TCP port 5007 (LAN)
                       ▼
┌──────────────────────────────────────────────────────┐
│ LinuxCNC (Linux PC, RT kernel)                         │
│ linuxcncrsh ← NML → Task → Motion → HAL → Hardware   │
└──────────────────────────────────────────────────────┘
```

---

## 2. Connection

| Param | Default |
|-------|---------|
| Protocol | linuxcncrsh (TCP text) |
| IP | 192.168.1.100 |
| Port | 5007 |
| Connect password | EMC |
| Enable password | EMCTOO |

### Handshake

```
→ hello EMC laser_asking 1.0
← HELLO ACK EMCNETSVR 1.1
→ set enable EMCTOO
→ set echo off
→ set verbose on
→ Connected + ready
```

### Disconnect

```
1. If running: set abort
2. set spindle off (laser OFF)
3. set flood off / set mist off (gas OFF)
4. quit
5. Close TCP socket
6. Switch CAM Mode
```

### Connection Lost

```
TCP socket disconnect detected:
→ If running: mark as paused (LinuxCNC holds position)
→ Auto-retry 3× at 2s intervals
→ Success: re-handshake → query state → offer Resume
→ Fail: switch CAM Mode + alarm notification
```

---

## 3. LinuxCNC Protocol Summary

### Command Structure

| Type | Format | Example |
|------|--------|---------|
| Query | `get <subcommand>` | `get abs_act_pos` |
| Action | `set <subcommand> [params]` | `set mode mdi` |
| MDI | `set mdi <gcode>` | `set mdi G0 X50 A90` |
| Program | `set open`, `set run` | `set open /path/file.ngc` |

### Key GET Commands

| Command | Returns |
|---------|---------|
| `get abs_act_pos` | Position: X Y Z A |
| `get program_status` | IDLE / RUNNING / PAUSED |
| `get program_line` | Current G-code line number |
| `get feed_override` | Feed override % |
| `get spindle_override` | Spindle override % |
| `get spindle` | Spindle state |
| `get flood` / `get mist` | Coolant/gas state |
| `get error` | "OK" or error text |
| `get estop` | ON / OFF |
| `get machine` | ON / OFF |
| `get mode` | MANUAL / MDI / AUTO |
| `get joint_homed` | Homed status per joint |

### Key SET Commands

| Command | Action |
|---------|--------|
| `set mode manual/mdi/auto` | Switch machine mode |
| `set estop on/off` | E-stop control |
| `set machine on/off` | Power servos |
| `set home -1` / `set home N` | Home all / single joint |
| `set jog <axis> <speed>` | Continuous jog |
| `set jog_incr <axis> <speed> <dist>` | Step jog |
| `set jog_stop <axis>` | Stop jog |
| `set mdi <gcode>` | Execute MDI command |
| `set open <file>` | Load G-code file |
| `set run [line]` | Run program |
| `set pause` | Pause program |
| `set resume` | Resume program |
| `set step` | Execute one line |
| `set abort` | Stop/abort |
| `set feed_override <pct>` | Set feed override |
| `set spindle_override <pct>` | Set spindle override |
| `set flood on/off` | Gas control |
| `set mist on/off` | Gas control |
| `set teleop_enable on` | Enable axis jog (vs joint jog) |

### Status Poll Rate

| State | Rate |
|-------|------|
| Off/Estop | 1 Hz |
| Idle | 2 Hz |
| Running | 10 Hz |
| Paused | 5 Hz |

---

## 4. G-code Delivery (File-Based)

LinuxCNC **KHÔNG** stream line-by-line. Workflow:

```
1. PostProcessor exports G-code → local .ngc file
2. Transfer file to LinuxCNC machine:
   - Shared folder (NFS/Samba) — recommended
   - SCP/SFTP — alternative
3. App sends: set mode auto
4. App sends: set open /remote/path/output.ngc
5. App sends: set run
6. LinuxCNC executes file internally
7. App monitors: get program_status + get program_line
```

**Không cần buffer management** — LinuxCNC motion planner handles internally.

---

## 5. Jog Protocol

### Step Jog (single click)

```
set mode manual
set teleop_enable on
set jog_incr 0 83.3 10.0     → axis 0(X), 83.3mm/s, 10mm
```

### Continuous Jog (hold button)

```
set jog 0 83.3               → start continuous jog X at 83.3mm/s
set jog_stop 0               → stop (on release)
```

### Axis Mapping

```
Axis 0 = X (axial)
Axis 1 = Y (chuck feed)
Axis 2 = Z (height)
Axis 3 = A (rotary, speed in °/s)
```

---

## 6. Feed/Spindle Override

```
set feed_override 120        → 120% feed
set feed_override 50         → 50% feed
set spindle_override 80      → 80% laser power

Direct percentage — no incremental bytes needed.
```

---

## 7. Error Handling

### Error Detection

```
Every poll cycle: get error
"OK" → no error
Any text → display in Log + notification
```

### Recovery Sequences

| Error | Detection | Recovery |
|-------|-----------|----------|
| ESTOP active | `get estop` → ON | `set estop off` → `set machine on` → home |
| Machine OFF | `get machine` → OFF | `set machine on` |
| Joint fault | `get joint_fault` → fault | `set override_limits on` → jog away → home |
| Program error | `get error` → text | `set abort` → fix G-code → reload |
| File not found | `set open` → ERROR response | Check path + transfer |
| Connection lost | TCP disconnect | Auto-reconnect → re-handshake |

---

## 8. Interface (C++)

```cpp
class LinuxCncComm : public QObject {
    Q_OBJECT
public:
    bool connect(const ConnectionConfig& cfg);
    void disconnect();

    // Program control
    void loadProgram(const QString& remotePath);
    void runProgram(int startLine = 0);
    void pause();
    void resume();
    void stop();
    void step();

    // MDI (single G-code line)
    void sendMdi(const QString& gcode);

    // Motion
    void jog(int axis, double speed);
    void jogIncr(int axis, double speed, double distance);
    void jogStop(int axis);
    void home(int joint = -1);  // -1 = all

    // Overrides
    void setFeedOverride(int percent);
    void setSpindleOverride(int percent);

    // Machine
    void setEstop(bool on);
    void setMachineOn(bool on);
    void setMode(const QString& mode);  // "manual"/"mdi"/"auto"

    // Gas
    void setFlood(bool on);
    void setMist(bool on);

signals:
    void connected(const MachineInfo& info);
    void disconnected();
    void statusUpdated(const MachineStatus& status);
    void errorOccurred(const QString& msg);
    void programComplete();
    void connectionLost();
};
```

---

## 9. Thread Model

```
UI Thread:
  - Calls LinuxCncComm methods (queued to comm thread)
  - Receives signals (statusUpdated, error, etc)
  - Updates viewport, panels, indicators

Comm Thread (QThread):
  - Owns QTcpSocket
  - Sends commands, reads responses
  - Status poll timer (QTimer)
  - Emits signals → UI thread (Qt::QueuedConnection)

Data safety:
  - Command queue: QMutex protected
  - MachineStatus: copy-on-emit (no shared mutable state)
  - Mode tracking: internal state in comm thread
```
