# Laser Tube Cutting CAM — Implementation Roadmap

> Cập nhật authority 2026-11-09: nội dung bên dưới là kế hoạch triển khai lịch sử, có phần scope/baseline đã thay đổi. Giữ quyết định hiện hành trong [DECISIONS.md](DECISIONS.md), đặc biệt ADR-002/003 về CAM/Machine riêng, workflow thủ công và output chính .ltcp; dùng [PROJECT_STATUS.md](PROJECT_STATUS.md) cho trạng thái kiểm chứng hiện tại. Workflow app/manual → HTML review → approval → handoff được theo dõi tại [TubeKit Inspire roadmap](ROADMAP-tubekit-inspire.md). Các spec cũ không tự tạo approval cho UI mới.

Master document quy định cách triển khai project từ spec design → implementation plans → code.

---

## 1. Project Scope

```
laser_asking = Complete Laser Tube Cutting CAM + Controller
  - CAM: Import 3D → Feature Recognition → Toolpath → Optimize → Export G-code
  - Controller UI: Connect LinuxCNC → Jog → Run → Monitor
  - Deploy: Develop Windows → Production Linux (single machine)
```

### Hiện trạng (baseline)

| Component | Status | Files |
|-----------|--------|-------|
| Pipeline (8 stages) | ✅ Working | src/pipeline/, src/toolpath/, src/compensation/, src/ordering/ |
| OCCT geometry | ✅ Working | src/geometry/ |
| Basic UI (Qt6) | ✅ Working (MVP) | src/ui/MainWindow, TubeViewerWidget |
| Animation | ✅ Working | src/ui/AnimationController |
| Tests | ✅ 96/97 pass | tests/ |
| Spec Design | ✅ Complete (18 files) | docs/UI/ |
| LinuxCNC comm | ❌ Not started | — |
| Machine Mode UI | ❌ Not started | — |
| PostProcessor | ❌ Not started | — |
| DocumentController | ❌ Not started | — |

---

## 2. Spec Design Files — Reference Map

### Dùng khi nào

| Spec file | Dùng cho Phase | Nội dung chính |
|-----------|----------------|----------------|
| **spec-ui-architecture.md** | ALL | Core architecture, DocumentController, threading, wiring, cross-platform |
| **spec-ui-layout.md** | ALL | 8 zones tổng quan, dual mode switching |
| **spec-ui-layout-cam-mode.md** | 2, 3 | Feature Tree, Params Panel tabs |
| **spec-ui-layout-machine-mode.md** | 6 | Vertical toolbar, TubePro control, Status bar |
| **spec-ui-layout-viewport.md** | 4 | Rendering layers, interaction, display toggles |
| **spec-ui-layout-shared.md** | 2, 5 | Menu, Toolbar, Timeline, Log panel |
| **spec-ui-func-import.md** | 2 | Import workflow, recognition, project file |
| **spec-ui-func-toolpath-edit.md** | 3 | Lead-in, Comp, StartPt, MJ, Cool, Rev |
| **spec-ui-func-pipeline.md** | 5 | Generate pipeline flow, progress, errors |
| **spec-ui-func-simulation.md** | 4 | Animation playback, cone marker |
| **spec-ui-func-export.md** | 7 | PostProcessor, G-code structure |
| **spec-ui-func-linuxcnc-comm.md** | 6 | Full LinuxCNC protocol, commands |
| **spec-ui-func-machine-comm.md** | 6 | Comm summary (redirect to linuxcnc-comm) |
| **spec-ui-func-machine-control.md** | 6 | Jog, Home, Start/Stop flow |
| **spec-ui-func-machine-panel-buttons.md** | 6 | Từng button chi tiết + LinuxCNC commands |
| **spec-ui-func-settings-machine.md** | 6, 8 | Connection, Axes, Limits, Laser config |
| **spec-ui-func-settings-process.md** | 3, 7 | Cutting, Pierce, Corner, Gas params |
| **spec-ui-func-settings-app.md** | 8 | Units, Production, Export, Viewport prefs |

### Quy tắc reference trong plan

```
Mỗi implementation plan PHẢI:
1. List specs tham khảo ở đầu file (chỉ list files LIÊN QUAN, không list hết)
2. Mỗi task reference section cụ thể: "Xem spec-ui-layout-cam-mode.md §1"
3. Khi spec và code conflict → spec wins (update code)
4. Khi spec không rõ / thiếu → hỏi user trước khi implement
```

---

## 3. Implementation Phases — Dependency Order

```
Phase 1 ─── Phase 2 ─── Phase 3 ─── Phase 4
  │             │           │           │
  │             │           │           └── Viewport upgrade
  │             │           └── Params Panel reactive
  │             └── Feature Tree + Selection
  └── DocumentController (foundation)
                                              ┐
Phase 5 ──────────────────────────────────────┤
  Pipeline Async + Error                      │
                                              ├── All independent after Phase 1
Phase 6 ──────────────────────────────────────┤
  Machine Mode + LinuxCNC                     │
                                              │
Phase 7 ──────────────────────────────────────┤
  PostProcessor + Export                      │
                                              ┘
Phase 8 ─── Phase 9
  Settings    Polish + Package
```

### Phase dependency graph

```
[Phase 1: DocumentController] ← FOUNDATION, mọi thứ phụ thuộc vào đây
     │
     ├── [Phase 2: Feature Tree] ← cần controller signals
     │        │
     │        └── [Phase 3: Params Panel] ← cần selection từ Phase 2
     │                 │
     │                 └── [Phase 4: Viewport Upgrade] ← cần selection + params
     │
     ├── [Phase 5: Async Pipeline] ← cần controller (có thể song song Phase 2-4)
     │
     ├── [Phase 6: Machine Mode] ← cần controller + có thể song song Phase 2-5
     │
     └── [Phase 7: PostProcessor] ← cần pipeline output, independent

[Phase 8: Settings Dialogs] ← sau khi core features xong
[Phase 9: Polish + Linux Deploy] ← cuối cùng
```

---

## 4. Phase Definitions

### Phase 1: DocumentController (Foundation)

| Item | Value |
|------|-------|
| **Goal** | Tách logic khỏi MainWindow, tạo mediator layer |
| **Specs** | spec-ui-architecture.md §2-4 |
| **Input** | Current MainWindow::onGenerate(), TubeDocument |
| **Output** | DocumentController class với signals/slots, pipeline qua controller |
| **Test** | Generate qua controller → same result as before |
| **Size** | ~3 tasks, 2-3 ngày |

### Phase 2: Feature Tree Widget

| Item | Value |
|------|-------|
| **Goal** | Interactive Feature Tree với selection ↔ viewport |
| **Specs** | spec-ui-layout-cam-mode.md §1, spec-ui-architecture.md §4, spec-ui-func-import.md §4 |
| **Input** | FeatureList từ pipeline |
| **Output** | FeatureTreeWidget: grouped, checkable, selectable, reorderable |
| **Test** | Click feature → highlight viewport, check/uncheck → enable/disable |
| **Depends** | Phase 1 (controller signals) |
| **Size** | ~4 tasks, 3-4 ngày |

### Phase 3: Params Panel (Reactive)

| Item | Value |
|------|-------|
| **Goal** | Right panel tabs với per-feature params, dirty tracking |
| **Specs** | spec-ui-layout-cam-mode.md §2, spec-ui-func-toolpath-edit.md, spec-ui-func-settings-process.md |
| **Input** | Selected feature từ Phase 2, ProcessParams |
| **Output** | ParamsPanel: 3 tabs, reactive dirty state, batch apply |
| **Test** | Change param → dirty indicator, Generate → clean |
| **Depends** | Phase 2 (selection) |
| **Size** | ~4 tasks, 3-4 ngày |

### Phase 4: Viewport Upgrade

| Item | Value |
|------|-------|
| **Goal** | Click-to-select, highlight, display toggles, start point drag |
| **Specs** | spec-ui-layout-viewport.md §3-5, spec-ui-func-simulation.md |
| **Input** | FeatureList + ToolpathSet displayed |
| **Output** | Interactive viewport: click-select, context menu, display options |
| **Test** | Click feature in viewport → tree selects, toggle display → hide/show layers |
| **Depends** | Phase 1 (controller), Phase 2 (selection sync) |
| **Size** | ~5 tasks, 4-5 ngày |

### Phase 5: Async Pipeline + Error Handling

| Item | Value |
|------|-------|
| **Goal** | Pipeline trên worker thread, progress feedback, error surface |
| **Specs** | spec-ui-func-pipeline.md, spec-ui-architecture.md §3,6 |
| **Input** | DocumentController.generate() |
| **Output** | QThread pipeline, progress signals, StageResult, LogWidget |
| **Test** | Generate → progress bar → complete/error shown in log |
| **Depends** | Phase 1 |
| **Size** | ~4 tasks, 3-4 ngày |

### Phase 6: Machine Mode + LinuxCNC Communication

| Item | Value |
|------|-------|
| **Goal** | Full Machine Mode UI + LinuxCNC TCP connection |
| **Specs** | spec-ui-layout-machine-mode.md, spec-ui-func-linuxcnc-comm.md, spec-ui-func-machine-control.md, spec-ui-func-machine-panel-buttons.md |
| **Input** | G-code file exported |
| **Output** | LinuxCncComm class, MachineControlPanel, MachineStatusBar, mode toggle |
| **Test** | Connect LinuxCNC sim → jog → load file → run → pause → stop |
| **Depends** | Phase 1 (controller for mode switch), Phase 7 (G-code file to run) |
| **Size** | ~8 tasks, 6-8 ngày (biggest phase) |

### Phase 7: PostProcessor + Export

| Item | Value |
|------|-------|
| **Goal** | CLPoints → G-code file cho LinuxCNC |
| **Specs** | spec-ui-func-export.md |
| **Input** | Ordered ToolpathSet từ pipeline |
| **Output** | PostProcessor class, export dialog, G-code preview tab |
| **Test** | Generate → Export → valid .ngc file → load trong LinuxCNC sim |
| **Depends** | Phase 1 (pipeline output) |
| **Size** | ~5 tasks, 4-5 ngày |

### Phase 8: Settings Dialogs

| Item | Value |
|------|-------|
| **Goal** | Machine Config, Process Settings, App Preferences dialogs |
| **Specs** | spec-ui-func-settings-machine.md, spec-ui-func-settings-process.md, spec-ui-func-settings-app.md |
| **Input** | Settings values |
| **Output** | 3 settings dialogs, QSettings persistence, INI read from LinuxCNC |
| **Test** | Open dialog → change → save → reopen → persisted |
| **Depends** | Phase 6 (machine config needs connection) |
| **Size** | ~4 tasks, 3-4 ngày |

### Phase 9: Polish + Linux Deploy

| Item | Value |
|------|-------|
| **Goal** | Cross-platform verify, packaging, final polish |
| **Specs** | spec-ui-architecture.md §11 (Cross-Platform) |
| **Input** | All features working on Windows |
| **Output** | Linux build, AppImage/deb, auto-start config |
| **Test** | Build on Debian 12, connect real LinuxCNC, full workflow test |
| **Depends** | All phases |
| **Size** | ~3 tasks, 2-3 ngày |

---

## 5. Implementation Plan Format

Mỗi phase → 1 plan file tại `docs/plans/`:

```
docs/plans/
├── plan-phase1-document-controller.md
├── plan-phase2-feature-tree.md
├── plan-phase3-params-panel.md
├── plan-phase4-viewport-upgrade.md
├── plan-phase5-async-pipeline.md
├── plan-phase6-machine-mode.md
├── plan-phase7-postprocessor.md
├── plan-phase8-settings.md
└── plan-phase9-deploy.md
```

### Plan file template

```markdown
# Plan: [Phase Name]

> **For agentic workers:** Use superpowers:executing-plans to implement.

**Goal:** [One sentence]
**Specs Reference:**
- [spec-file-1.md](../UI/spec-file-1.md) §section
- [spec-file-2.md](../UI/spec-file-2.md) §section

**Architecture:** [2-3 sentences approach]
**Depends on:** Phase N (must be complete)

---

### Task 1: [Name]

**Files:**
- Create: `src/ui/NewFile.h`, `src/ui/NewFile.cpp`
- Modify: `src/ui/MainWindow.cpp`
- Test: `tests/test_new_feature.cpp`

**Spec reference:** spec-ui-xxx.md §Y

- [ ] Step 1: Write failing test
- [ ] Step 2: Implement minimal
- [ ] Step 3: Verify test passes
- [ ] Step 4: Wire to existing code
- [ ] Step 5: Commit

### Task 2: [Name]
...
```

---

## 6. Quy tắc thực hiện

### Trước khi viết plan

```
1. Đọc roadmap này → xác định phase tiếp theo
2. Check dependencies → phase trước đã xong chưa?
3. Đọc specs liên quan (CHỈ files listed trong phase definition)
4. Đọc code hiện tại liên quan (explore trước khi plan)
5. Viết plan theo template
```

### Trong khi implement

```
1. Follow plan step-by-step
2. TDD: test trước → implement → verify
3. Mỗi task = 1 commit (hoặc ít hơn nếu quá nhỏ)
4. Chạy full test suite sau mỗi task: ctest
5. Nếu blocked → dừng, ghi vào plan, hỏi user
```

### Sau khi xong phase

```
1. Verify: build + test pass
2. Update roadmap: mark phase DONE
3. Update PROJECT_STATUS.md nếu cần
4. Commit tất cả
5. Chuyển sang phase tiếp theo
```

### Khi spec và reality conflict

```
1. Spec nói feature X nhưng code hiện tại không support?
   → Implement theo spec (đó là target)
   
2. Spec thiếu detail cho implementation?
   → Hỏi user hoặc make reasonable decision + document trong plan

3. Spec quá phức tạp cho 1 phase?
   → Split thành sub-phases, note trong plan

4. Phát hiện spec sai/outdated?
   → Fix spec TRƯỚC, rồi mới implement
```

---

## 7. Parallel Work Strategy

```
Phases có thể chạy song song (independent sau Phase 1):

Stream A (UI/UX):      Phase 2 → Phase 3 → Phase 4
Stream B (Core):       Phase 5 → Phase 7
Stream C (Machine):    Phase 6 → Phase 8

Nhưng recommend: sequential cho solo dev, tránh context switch.
Nếu 2 người: split Stream A + Stream B/C.
```

---

## 8. Estimated Timeline

| Phase | Duration | Cumulative |
|-------|----------|-----------|
| Phase 1 | 2-3 ngày | Week 1 |
| Phase 2 | 3-4 ngày | Week 1-2 |
| Phase 3 | 3-4 ngày | Week 2-3 |
| Phase 4 | 4-5 ngày | Week 3-4 |
| Phase 5 | 3-4 ngày | Week 4-5 |
| Phase 6 | 6-8 ngày | Week 5-7 |
| Phase 7 | 4-5 ngày | Week 7-8 |
| Phase 8 | 3-4 ngày | Week 8-9 |
| Phase 9 | 2-3 ngày | Week 9-10 |
| **Total** | **~30-40 ngày** | **~10 weeks** |

---

## 9. Progress Tracking

Cập nhật section này khi hoàn thành phases:

| Phase | Status | Start | Done | Notes |
|-------|--------|-------|------|-------|
| 1 | ⬜ Pending | — | — | |
| 2 | ⬜ Pending | — | — | |
| 3 | ⬜ Pending | — | — | |
| 4 | ⬜ Pending | — | — | |
| 5 | ⬜ Pending | — | — | |
| 6 | ⬜ Pending | — | — | |
| 7 | ⬜ Pending | — | — | |
| 8 | ⬜ Pending | — | — | |
| 9 | ⬜ Pending | — | — | |

Legend: ⬜ Pending │ 🔨 In Progress │ ✅ Done │ ⏸ Blocked
