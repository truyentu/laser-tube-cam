# UI Function — LinuxCNC Communication Spec

Giao tiếp laser_asking ↔ LinuxCNC qua linuxcncrsh (TCP text protocol).
Thay thế hoàn toàn grblHAL — LinuxCNC là target duy nhất.

Sources: [linuxcncrsh docs](http://linuxcnc.org/docs/master/html/es/man/man1/linuxcncrsh.1.html), [Python interface](https://linuxcnc.org/docs/devel/html/config/python-interface.html)

---

## 1. Architecture

```
┌──────────────────────────────────────────────────────┐
│ laser_asking (Qt6, C++ — Windows hoặc Linux)          │
│                                                        │
│ ┌─────────────┐     ┌─────────────────────────┐      │
│ │ UI Thread   │ ←─→ │ LinuxCncComm (QThread)  │      │
│ │             │     │  QTcpSocket             │      │
│ │ Viewport    │     │  TX queue               │      │
│ │ Controls    │     │  Response parser        │      │
│ │ Status      │     │  Status poller          │      │
│ └─────────────┘     └───────────┬─────────────┘      │
└─────────────────────────────────┼────────────────────┘
                                  │ TCP port 5007
                                  ▼
┌──────────────────────────────────────────────────────┐
│ LinuxCNC Machine (Linux PC, RT kernel)                 │
│                                                        │
│ linuxcncrsh ← NML → Task Controller → Motion → HAL   │
│ (TCP server)                                           │
│                                                        │
│ HAL → Mesa/Parallel port → Step/Dir → Motors + Laser  │
└──────────────────────────────────────────────────────┘
```

### Tại sao linuxcncrsh (không phải Python module)?

| Option | Ưu | Nhược |
|--------|-----|-------|
| **linuxcncrsh (TCP)** | UI chạy bất kỳ OS, remote OK, text-based đơn giản | Latency ~1-5ms |
| Python module (NML) | Native, fast, full API | Phải chạy trên CÙNG machine Linux |
| Custom HAL component | Realtime access | Quá phức tạp, overkill |

**Chọn linuxcncrsh** — laser_asking chạy trên Windows workstation hoặc Linux PC riêng, remote control LinuxCNC machine qua mạng LAN.

---

## 2. Connection Protocol

### 2.1 Handshake

```
Client connects to TCP port 5007
Server: (nothing — waits for hello)

Client: hello EMC laser_asking 1.0\r\n
Server: HELLO ACK EMCNETSVR 1.1\r\n

Client: set enable EMCTOO\r\n
Server: set enable EMCTOO\r\n  (echo)

Client: set echo off\r\n
Server: set echo off\r\n
(từ giờ server không echo commands nữa)

Client: set verbose on\r\n
(verbose → response kèm label)

→ Connection established, ready for commands
```

### 2.2 Connection Config

```
┌────────────────────────────────────────────────────┐
│ LinuxCNC Connection                                 │
├────────────────────────────────────────────────────┤
│                                                    │
│ IP Address:    [192.168.1.100]                    │
│ Port:          [5007]                              │
│ Server name:   [EMCNETSVR   ]  (match linuxcncrsh)│
│ Connect pass:  [EMC         ]  (hello password)   │
│ Enable pass:   [EMCTOO      ]  (control password) │
│                                                    │
│ Status poll rate: [10]  Hz (during Run)           │
│ Timeout:          [3000] ms                       │
│ Auto-reconnect:   [☑]                             │
│                                                    │
│        [Test Connection]  [Save]                  │
└────────────────────────────────────────────────────┘
```

### 2.3 Connect Sequence (code)

```cpp
void LinuxCncComm::connectToMachine() {
    socket_->connectToHost(ip_, port_);
    // Wait connected signal...
    
    // Handshake
    send("hello " + connectPass_ + " laser_asking 1.0");
    expect("HELLO ACK");
    
    send("set enable " + enablePass_);
    send("set echo off");
    send("set verbose on");
    send("set wait_mode done");  // commands block until executed
    
    // Read machine state
    send("get machine");    // ON or OFF
    send("get estop");      // ON or OFF
    send("get mode");       // MANUAL/AUTO/MDI
    
    // Nếu estop ON → machine off → cần user action
    // Nếu machine OFF → power on: set estop off → set machine on
    
    emit connected(machineInfo);
    startStatusPolling();
}
```

---

## 3. Status Polling

### 3.1 Polling Commands

Mỗi poll cycle gửi batch GET commands:

```
get abs_act_pos            → position (all axes)
get program_status         → IDLE / RUNNING / PAUSED
get program_line           → current G-code line number
get feed_override          → override %
get spindle_override       → spindle override %
get spindle                → spindle state (forward/off)
get flood                  → flood coolant state
get mist                   → mist coolant state
get error                  → error string or "OK"
```

### 3.2 Response Parsing

```
Responses format (verbose on):
  GET ABS_ACT_POS X 118.624 Y 1652.345 Z 0.000 A 1.571
  GET PROGRAM_STATUS RUNNING
  GET PROGRAM_LINE 342
  GET FEED_OVERRIDE 100
  GET SPINDLE FORWARD
  GET FLOOD OFF
  GET MIST ON
  GET ERROR OK
```

### 3.3 Parse → MachineStatus

```cpp
struct MachineStatus {
    // Position
    double posX, posY, posZ, posA;
    
    // State
    enum State { Idle, Running, Paused, Estop, Off } state;
    
    // Program
    int programLine;
    QString programStatus;  // IDLE/RUNNING/PAUSED
    
    // Overrides
    int feedOverride;       // percent
    int spindleOverride;    // percent
    
    // Spindle/Laser
    bool spindleOn;         // laser active
    QString spindleDir;     // forward/reverse/off
    
    // Coolant/Gas
    bool floodOn;           // gas 1
    bool mistOn;            // gas 2
    
    // Error
    QString error;          // "OK" or error text
};
```

### 3.4 Poll Rates

| State | Rate | Lý do |
|-------|------|-------|
| Machine OFF / ESTOP | 1 Hz | Chỉ check recovery |
| Idle | 2 Hz | Sẵn sàng, ít thay đổi |
| Running | 10 Hz | Smooth viewport update |
| Paused | 5 Hz | Moderate |

---

## 4. Machine Control Commands

### 4.1 Power On / Off

```
Power ON sequence:
  set estop off        → release e-stop
  set machine on       → power on servos/drives
  
Power OFF:
  set machine off      → disable drives
  set estop on         → activate e-stop
```

### 4.2 Homing

```
Home all joints:
  set mode manual          → switch to manual mode
  set home -1              → home ALL joints

Home single joint:
  set mode manual
  set home 0               → home joint 0 (X)
  set home 1               → home joint 1 (Y)
  set home 2               → home joint 2 (Z)
  set home 3               → home joint 3 (A)

Wait for completion:
  set joint_wait_homed -1 30    → wait max 30s for all joints
  get joint_homed -1            → verify YES YES YES YES
```

### 4.3 Mode Switching

LinuxCNC có 3 modes — PHẢI ở đúng mode mới gửi được command:

| Mode | Khi nào | Commands khả dụng |
|------|---------|-------------------|
| MANUAL | Jog, homing | jog, jog_incr, jog_stop, home |
| MDI | Send single G-code line | mdi |
| AUTO | Run program file | open, run, pause, resume, step |

```
set mode manual     → cho phép jog
set mode mdi        → cho phép send G-code line
set mode auto       → cho phép run file
```

### 4.4 Jog

```
Continuous jog:
  set mode manual
  set teleop_enable on       → teleop mode (jog by axis, not joint)
  set jog 0 100.0            → jog axis X at 100 mm/s (continuous)
  ...
  set jog_stop 0             → stop jog X

Incremental jog:
  set mode manual
  set teleop_enable on
  set jog_incr 0 100.0 10.0  → jog axis 0(X) at 100mm/s, distance 10mm
  
Axis mapping:
  Axis 0 = X (axial)
  Axis 1 = Y (feed)
  Axis 2 = Z (height)
  Axis 3 = A (rotary) — speed in °/s
```

### 4.5 Send MDI (single G-code command)

```
set mode mdi
set mdi G0 X50 A90         → execute single line
set wait done               → wait until motion complete

Dùng cho:
  - Manual G-code commands (từ Console tab)
  - Return Zero: set mdi G0 X0 Y0 A0
  - Frame: set mdi G0 X_min A_min ... (bounding box)
  - Laser test: set mdi M3 S500 → G4 P0.1 → M5
```

### 4.6 Run Program (Auto mode)

```
Load + Run:
  set mode auto
  set open /home/cnc/output.ngc     → load G-code file
  set run                            → start from line 1
  set run 100                        → start from line 100

Pause / Resume:
  set pause                          → pause execution
  set resume                         → resume

Step (single line):
  set step                           → execute 1 line then pause

Abort:
  set abort                          → stop immediately
```

**Quan trọng:** LinuxCNC load file trực tiếp — KHÔNG stream line-by-line như grblHAL.

### 4.7 Feed Override

```
set feed_override 120       → set feed to 120%
set feed_override 50        → slow down to 50%

get feed_override           → current value

Range: 0 — 200% (configurable in INI)
```

### 4.8 Spindle/Laser Override

```
set spindle_override 80     → laser power to 80% of programmed
set spindle_override 100    → restore
```

### 4.9 Coolant/Gas Control

```
set flood on                → M8 equivalent (Gas 1)
set flood off               → M9 gas off
set mist on                 → M7 equivalent (Gas 2)  
set mist off
```

---

## 5. Program File Delivery

### Workflow (khác hoàn toàn vs grblHAL streaming)

```
grblHAL: app streams G-code line-by-line qua serial → buffer management

LinuxCNC: 
  1. App export G-code → file trên disk
  2. Transfer file đến LinuxCNC machine (SCP/NFS/shared folder)
  3. LinuxCNC load file: "set open /path/file.ngc"
  4. LinuxCNC run: "set run"
  5. LinuxCNC handles toàn bộ execution internally
```

### File Transfer Options

| Method | Setup | Pros | Cons |
|--------|-------|------|------|
| **Shared folder (NFS/Samba)** | Mount trên cả 2 machine | Instant, no copy needed | Network dependency |
| **SCP/SFTP** | SSH key auth | Secure, reliable | Transfer time |
| **FTP** | vsftpd on Linux CNC | Simple | Insecure |
| **USB** | Manual copy | Offline capable | Not automated |

### Recommended: Shared folder

```
LinuxCNC machine exports: /home/cnc/programs/ (via NFS or Samba)
Windows workstation mounts: \\192.168.1.100\programs → Z:\

Export workflow:
1. User clicks [Export] → save to Z:\output.ngc
2. User clicks [Start] → app sends: set open /home/cnc/programs/output.ngc
3. App sends: set run
4. LinuxCNC executes from file
```

### Config trong settings

```
┌────────────────────────────────────────────────────┐
│ File Transfer                                       │
├────────────────────────────────────────────────────┤
│                                                    │
│ Method: [Shared folder  ▼]  (Shared/SCP/Manual)   │
│                                                    │
│ ── Shared Folder ──                                │
│ Local path:  [Z:\programs       ] [Browse]        │
│ Remote path: [/home/cnc/programs]                  │
│   (LinuxCNC sees files at this path)              │
│                                                    │
│ ── SCP (alternative) ──                            │
│ SSH user:    [cnc]                                │
│ SSH key:     [~/.ssh/id_rsa] [Browse]             │
│ Remote dir:  [/home/cnc/programs]                 │
│                                                    │
│ ── Auto Transfer ──                                │
│ Auto-transfer on Export: [☑]                      │
│ Auto-transfer on Start:  [☑]                      │
│                                                    │
│     [Test Path]  [Save]                           │
└────────────────────────────────────────────────────┘
```

---

## 6. Error Handling

### Error detection

```
Mỗi poll cycle: get error
Response: "OK" → no error
Response: "error message text" → display to user

Hoặc: command response indicates error:
  "SET MODE ERROR: Can't switch to MDI while running"
  "SET OPEN ERROR: file not found"
```

### Machine states cần handle

| State | Detection | UI Action |
|-------|-----------|-----------|
| ESTOP active | `get estop` → "ON" | Red indicator, block all, show [Release ESTOP] |
| Machine OFF | `get machine` → "OFF" | Gray indicator, show [Power ON] |
| Alarm/Fault | `get joint_fault` → fault info | Red, show fault details |
| Program error | `get error` → text | Log + notification |
| File not found | `set open` → ERROR | Dialog: check file path |
| Mode conflict | `set mode` → ERROR | Auto-retry after current op completes |

### Recovery sequences

```
From ESTOP:
  1. set estop off       → release
  2. set machine on      → power up
  3. set home -1         → re-home all
  4. Ready

From joint fault:
  1. get joint_fault -1  → identify which joint
  2. set override_limits on  → temporarily override
  3. Jog away from limit
  4. set override_limits off
  5. Re-home affected joint
```

---

## 7. INI File Reading (Optional)

```
Đọc config từ LinuxCNC INI file qua linuxcncrsh:

get ini AXIS_X MAX_VELOCITY      → max speed X
get ini AXIS_X MAX_ACCELERATION  → max accel X
get ini AXIS_A MAX_VELOCITY      → max rotary speed
get ini TRAJ MAX_LINEAR_VELOCITY → overall max
get ini EMCIO TOOL_TABLE         → tool table path

Purpose: populate Machine Settings UI tự động
khi connect → read INI → fill UI fields
```

---

## 8. Timing & Latency

| Operation | Expected latency | Notes |
|-----------|-----------------|-------|
| TCP connect | <100ms | LAN |
| Command + response | 1-5ms | Text protocol overhead |
| Status poll round-trip | 5-10ms | Multiple GET commands |
| Mode switch | 50-200ms | Internal state change |
| Program load (open) | 100-500ms | File parsing |
| Jog start | <10ms | Immediate motion |
| Run start | 50-100ms | Motion planner init |
| Pause response | <50ms | Deceleration time varies |

---

## 9. Implementation Class

```cpp
class LinuxCncComm : public IMachineComm {
    Q_OBJECT
    
private:
    QTcpSocket* socket_;
    QTimer* pollTimer_;
    QString ip_;
    int port_;
    QString connectPass_, enablePass_;
    QStringList responseBuffer_;
    
    // State
    bool connected_ = false;
    bool enabled_ = false;
    QString currentMode_;  // "MANUAL"/"AUTO"/"MDI"
    
    // Helpers
    QString sendAndWait(const QString& cmd, int timeoutMs = 3000);
    void ensureMode(const QString& mode);
    
public:
    // IMachineComm interface
    bool connect(const ConnectionConfig& cfg) override;
    void disconnect() override;
    
    void sendLine(const QString& gcode) override {
        ensureMode("MDI");
        sendAndWait("set mdi " + gcode);
    }
    
    void startProgram(const QString& filePath) override {
        ensureMode("AUTO");
        sendAndWait("set open " + filePath);
        sendAndWait("set run");
    }
    
    void pause() override { sendAndWait("set pause"); }
    void resume() override { sendAndWait("set resume"); }
    void stop() override { sendAndWait("set abort"); }
    
    void jog(Axis axis, double speed) override {
        ensureMode("MANUAL");
        sendAndWait("set teleop_enable on");
        sendAndWait(QString("set jog %1 %2").arg(int(axis)).arg(speed));
    }
    
    void jogIncr(Axis axis, double speed, double distance) override {
        ensureMode("MANUAL");
        sendAndWait("set teleop_enable on");
        sendAndWait(QString("set jog_incr %1 %2 %3")
            .arg(int(axis)).arg(speed).arg(distance));
    }
    
    void jogStop(Axis axis) override {
        sendAndWait(QString("set jog_stop %1").arg(int(axis)));
    }
    
    void home(Axis axis) override {
        ensureMode("MANUAL");
        int joint = (axis == Axis::All) ? -1 : int(axis);
        sendAndWait(QString("set home %1").arg(joint));
    }
    
    void setFeedOverride(int percent) override {
        sendAndWait(QString("set feed_override %1").arg(percent));
    }
    
    void setSpindleOverride(int percent) override {
        sendAndWait(QString("set spindle_override %1").arg(percent));
    }
    
    MachineStatus getStatus() override; // poll GET commands
};
```

---

## 10. So sánh với grblHAL (tham khảo)

| Feature | grblHAL | LinuxCNC | Ghi chú |
|---------|---------|----------|---------|
| Transport | Serial USB | TCP/IP | LinuxCNC = remote native |
| G-code delivery | Stream line-by-line | Load file + run | LinuxCNC đơn giản hơn |
| Buffer management | Character counting | Không cần (LinuxCNC tự handle) | Bỏ buffer logic |
| Jog | $J=G91... | set jog / set jog_incr | Syntax khác, concept giống |
| Override | Single bytes (0x91...) | set feed_override N | LinuxCNC trực tiếp hơn |
| Status | ? → <State\|MPos:...> | Multiple get commands | Parse khác nhau |
| Modes | Implicit (auto-detect) | Explicit (MANUAL/MDI/AUTO) | Phải switch mode |
| Pause | ! (realtime char) | set pause | |
| Resume | ~ (realtime char) | set resume | |
| Stop | 0x18 (soft reset) | set abort | |
| Home | $H / $HX | set home -1 / set home 0 | |
| E-stop | No control (hardware only) | set estop on/off | LinuxCNC software estop |
