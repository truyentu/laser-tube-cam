# Plan: Phase 9 — Polish + Linux Deploy

> **For agentic workers:** Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Cross-platform verify, Linux build, packaging, final polish cho production deploy.

**Specs Reference:**
- [spec-ui-architecture.md](../UI/spec-ui-architecture.md) §11 (Cross-Platform Strategy)
- [ROADMAP.md](../ROADMAP.md) §4 Phase 9

**Architecture:** Verify code builds clean trên Linux (Debian 12). Package thành installable format. Setup auto-start. Final UI polish (icons, tooltips, keyboard shortcuts đầy đủ).

**Depends on:** All phases (1-8) complete

---

### Task 1: Linux build verification

**Files:**
- Modify: `CMakeLists.txt` (fix any Windows-specific paths/flags)
- Create: `scripts/build-linux.sh`

- [ ] **Step 1: Setup Linux build environment (VM or target machine)**

```bash
# Debian 12 + LinuxCNC
sudo apt update
sudo apt install build-essential cmake git
sudo apt install qt6-base-dev libqt6opengl6-dev qt6-tools-dev
sudo apt install libocct-*-dev
sudo apt install linuxcnc-uspace  # optional, for integration test
```

- [ ] **Step 2: Clone + build on Linux**

```bash
git clone <repo> ~/laser_asking
cd ~/laser_asking
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
```

- [ ] **Step 3: Fix any compile errors (platform-specific)**

Common fixes: path separators, missing includes, int/size_t warnings.

- [ ] **Step 4: Run tests on Linux**

```bash
cd build && ctest --output-on-failure
```

- [ ] **Step 5: Create build script**

```bash
#!/bin/bash
# scripts/build-linux.sh
set -e
mkdir -p build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/laser_asking
make -j$(nproc)
make install
echo "Build complete: /opt/laser_asking/bin/laser_asking"
```

- [ ] **Step 6: Commit**

```
build: verify and fix Linux build (Debian 12 + Qt6 + OCCT)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 2: LinuxCNC integration test

**Files:**
- Create: `scripts/test-linuxcnc-sim.sh`
- Create: `configs/linuxcnc/tube_laser.ini` (sample INI for tube machine)
- Create: `configs/linuxcnc/tube_laser.hal` (sample HAL)

- [ ] **Step 1: Create sample LinuxCNC config for 4-axis tube laser**

```ini
# configs/linuxcnc/tube_laser.ini
[EMC]
MACHINE = Tube Laser Cutter
VERSION = 1.1

[DISPLAY]
DISPLAY = axis
# linuxcncrsh chạy song song via [APPLICATIONS]
# KHÔNG thay thế DISPLAY — user vẫn cần AXIS/Gmoccapy để debug

[APPLICATIONS]
# Start linuxcncrsh alongside main UI — laser_asking connects qua đây
APP = linuxcncrsh -p 5007

[AXIS_X]
MAX_VELOCITY = 166.67
MAX_ACCELERATION = 500.0
MIN_LIMIT = 0
MAX_LIMIT = 500

[AXIS_A]
MAX_VELOCITY = 3600.0
MAX_ACCELERATION = 7200.0
WRAPPED_ROTARY = 1
```

**Note:** `[APPLICATIONS]APP = linuxcncrsh -p 5007` khiến LinuxCNC auto-start linuxcncrsh khi boot. laser_asking connect tới port 5007. LinuxCNC native UI (AXIS/Gmoccapy) vẫn chạy song song cho debugging/override.

- [ ] **Step 2: Test full workflow**

```bash
# Terminal 1: Start LinuxCNC sim
linuxcnc configs/linuxcnc/tube_laser.ini &

# Terminal 2: Start laser_asking
./build/laser_asking
# → Connect (localhost:5007) → Home → Load file → Dry Run
```

- [ ] **Step 3: Verify: connect, home, jog, load, dry run, status updates**

- [ ] **Step 4: Document any issues → fix**

- [ ] **Step 5: Commit**

```
test: LinuxCNC integration test configs + verification script

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 3: Packaging (AppImage or .deb)

**Files:**
- Create: `packaging/AppImage/AppRun`
- Create: `packaging/AppImage/laser_asking.desktop`
- Create: `packaging/debian/control` (if .deb)
- Create: `scripts/package.sh`

- [ ] **Step 1: Create .desktop file**

```ini
[Desktop Entry]
Name=Laser Asking
Comment=Tube Laser Cutting CAM + Controller
Exec=laser_asking
Icon=laser_asking
Type=Application
Categories=Engineering;
```

- [ ] **Step 2: Create packaging script**

```bash
#!/bin/bash
# AppImage packaging
# Or simple tar.gz with run script
mkdir -p dist/laser_asking
cp build/laser_asking dist/laser_asking/
cp -r configs/ dist/laser_asking/
cp scripts/run.sh dist/laser_asking/
tar -czf laser_asking-linux-x64.tar.gz -C dist laser_asking/
```

- [ ] **Step 3: Test: extract package on clean machine → runs**

- [ ] **Step 4: Commit**

```
build: Linux packaging script (tar.gz distribution)

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

### Task 4: Final UI polish

**Files:**
- Modify: `src/ui/MainWindow.cpp` (keyboard shortcuts, tooltips)
- Create: `resources/icons/` (application icons if needed)
- Modify: `src/ui/*.cpp` (tooltip consistency)

- [ ] **Step 1: Verify all keyboard shortcuts from spec work**

| Shortcut | Action | Verify |
|----------|--------|--------|
| Ctrl+O | Open | ☐ |
| Ctrl+S | Save | ☐ |
| Ctrl+G | Generate | ☐ |
| Ctrl+E | Export | ☐ |
| Space | Play/Pause sim | ☐ |
| F3 | Fit viewport | ☐ |
| F1 | Start (machine) | ☐ |
| F2 | Pause (machine) | ☐ |
| Esc | Stop | ☐ |
| Ctrl+H | Home all | ☐ |

- [ ] **Step 2: Add missing tooltips to all buttons/widgets**

- [ ] **Step 3: Window title shows filename + dirty state**

```
"laser_asking — model.step *"  (dirty)
"laser_asking — model.step"    (clean)
```

- [ ] **Step 4: Recent files in File menu**

- [ ] **Step 5: Build + final manual test**

- [ ] **Step 6: Commit**

```
polish(ui): keyboard shortcuts, tooltips, window title, recent files

Co-Authored-By: Claude Opus 4.8 (1M context) <noreply@anthropic.com>
```

---

## Verification

- [ ] Build on Linux: clean compile, no warnings
- [ ] All tests pass on Linux
- [ ] Connect LinuxCNC sim: full workflow works
- [ ] Package extracts + runs on clean Debian 12
- [ ] All keyboard shortcuts functional
- [ ] Window title reflects file + dirty state
- [ ] Tooltips on all interactive elements

## Files Changed Summary

| File | Action |
|------|--------|
| `CMakeLists.txt` | MODIFY (install targets) |
| `scripts/build-linux.sh` | CREATE |
| `scripts/package.sh` | CREATE |
| `scripts/test-linuxcnc-sim.sh` | CREATE |
| `configs/linuxcnc/tube_laser.ini` | CREATE |
| `configs/linuxcnc/tube_laser.hal` | CREATE |
| `packaging/laser_asking.desktop` | CREATE |
| `src/ui/MainWindow.cpp` | MODIFY (shortcuts, polish) |
| `resources/icons/` | CREATE |
