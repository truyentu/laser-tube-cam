# Laser Tube Cutting CAM — Project Rules

## CODING STANDARDS

**BAT BUOC doc** `docs/CODING_STANDARDS.md` truoc khi viet code.

Quick summary (chi tiet xem file):
- Namespace: `ltc::` (top), `ltc::ui::` (UI), `ltc::tol::` (tolerances)
- Files: header <100 dong, impl <300 dong, test <400 dong
- Float comparison: LUON dung `#include <core/tolerances.h>`, KHONG hardcode numbers
- OCCT: CHI trong `src/geometry/occt/*.cpp` va `src/ui/viewer/TubeViewer.cpp`
- No exceptions. Dung `Result<T,E>` hoac `std::optional`.
- No `shared_ptr`. Dung `unique_ptr` (owning) hoac raw ptr/ref (non-owning).
- Commit: `type(scope): description` — moi commit = 1 behavior duy nhat

## PROJECT ARCHITECTURE

- Document-centric pipeline: TubeDocument holds state, PipelineRunner orchestrates
- 8 stages: Import → Recognition → Unwrap → Toolpath → Compensate → Ordering → Kinematics → PostProcess
- OCCT isolated qua geometry/api/ interfaces
- Specs: `docs/spec-00` through `docs/spec-09`
- Plans: `docs/plans/plan-phase*.md`

## KHI IMPLEMENT

1. Doc plan file tuong ung TRUOC khi code
2. Follow TDD: test truoc → fail → implement → pass → commit
3. Chay `ctest` sau moi task
4. KHONG tao file ngoai structure da define trong plan

## TOLERANCES

Moi gia tri so sanh float PHAI dung constants tu `src/core/tolerances.h`:
- `ltc::tol::coincident` (0.001mm) — point comparison
- `ltc::tol::gapClose` (0.01mm) — DXF gap closing  
- `ltc::tol::chordCut` (0.01mm) — cutting discretization
- KHONG hardcode `0.001`, `1e-6`, etc. trong code
