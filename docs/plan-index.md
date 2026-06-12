# Laser Tube Cutting CAM — Implementation Plan Index

> **For agentic workers:** Each phase is a separate plan file. Implement in order — each phase builds on the previous.

**Goal:** Build a complete CAM application that generates G-code for laser tube cutting machines.

**Architecture:** Document-centric pipeline (TubeDocument → 8 processing stages → G-code). OCCT isolated behind interfaces. Pluggable post-processor.

**Tech Stack:** C++20, Qt 6, OpenCascade 8.x, CMake 3.25+, Google Test

---

## Phases

| # | Plan file | Deliverable | Depends on |
|---|-----------|-------------|------------|
| 1 | [plan-phase1-core.md](docs/plan-phase1-core.md) | Build system + core types + unit tests | — |
| 2 | [plan-phase2-geometry.md](docs/plan-phase2-geometry.md) | Geometry engine interfaces + OCCT impl | Phase 1 |
| 3 | [plan-phase3-import.md](docs/plan-phase3-import.md) | STEP + DXF import pipeline | Phase 2 |
| 4 | [plan-phase4-recognition.md](docs/plan-phase4-recognition.md) | Feature recognition from STEP | Phase 3 |
| 5 | [plan-phase5-unwrap.md](docs/plan-phase5-unwrap.md) | Surface unwrap + DXF wrapping | Phase 2 |
| 6 | [plan-phase6-toolpath.md](docs/plan-phase6-toolpath.md) | Toolpath generation (discretize, direction, start) | Phase 5 |
| 7 | [plan-phase7-compensation.md](docs/plan-phase7-compensation.md) | Kerf + lead-in/out + cut ordering | Phase 6 |
| 8 | [plan-phase8-machine.md](docs/plan-phase8-machine.md) | Kinematics + post-processor | Phase 7 |
| 9 | [plan-phase9-ui.md](docs/plan-phase9-ui.md) | Qt UI (viewer + params + tree) | Phase 8 |

---

## Integration Milestones

After each phase, the system should be testable end-to-end at that level:

- **After Phase 3:** Load STEP/DXF file → get clean geometry (command-line test)
- **After Phase 5:** Load → recognize features → unwrap to 2D → verify round-trip
- **After Phase 7:** Load → full pipeline → compensated ordered toolpath (CLI output)
- **After Phase 8:** Load → full pipeline → G-code file output (CLI tool complete)
- **After Phase 9:** GUI application works

---

## Scope per Phase (estimated effort)

| Phase | Estimated tasks | LOC estimate | Risk |
|-------|----------------|--------------|------|
| 1 | ~8 tasks | ~800 | Low — pure types |
| 2 | ~10 tasks | ~1500 | Medium — OCCT integration |
| 3 | ~8 tasks | ~1200 | Medium — file parsing |
| 4 | ~6 tasks | ~1000 | High — topology analysis |
| 5 | ~6 tasks | ~800 | Low — math |
| 6 | ~6 tasks | ~600 | Low — algorithms |
| 7 | ~8 tasks | ~1000 | Medium — geometry ops |
| 8 | ~6 tasks | ~800 | Low — transforms |
| 9 | ~8 tasks | ~1500 | Medium — Qt/OCCT viewer |

Total: ~66 tasks, ~9,200 LOC estimated for MVP.
