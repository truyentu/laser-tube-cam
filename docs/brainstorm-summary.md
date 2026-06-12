# Laser Tube Cutting CAM — Brainstorm Summary

## Mục tiêu

Phát triển phần mềm CAM cho máy cắt ống laser, tương tự Bochu Fscut/Friendliness:
- Load file 3D (STEP) → nhận diện cut features → sinh toolpath
- Import 2D pattern (DXF) → wrap lên bề mặt ống
- Output G-code cho controller tự phát triển
- Về sau tích hợp mini-CAD để vẽ ống trực tiếp

## Target Controller

- G-code standard
- Target: FreeRTOS STM32H743 hoặc LinuxCNC
- Controller tự phát triển — linh hoạt về G-code format

## MVP Scope

- Profile ống: tròn, vuông, chữ nhật (các profile phức tạp: phase sau)
- Chiều dài ống: tối đa 6 mét
- Input: STEP (3D) + DXF (2D wrap)
- Output: G-code

## Tech Stack Decision

**C++20 / Qt 6 / OpenCascade 8.x** — project riêng biệt

### Lý do:
- Đã có project CAD dùng cùng stack tại `E:\DEV_CONTEXT_PROJECTs\solidworks`
- Kiến trúc đã proven: OCCT isolated qua GeometryService interface, AIS viewer trong QWidget
- STEP import/export, sketch system, boolean operations đã implemented
- Toàn bộ CAM production software (Fscut, Lantek, Trumpf, SprutCAM) đều dùng C++ native
- Performance tối đa cho toolpath generation trên ống 6m
- Không cần maintain C++/CLI wrapper như hybrid approach

### Reference project (solidworks):
```
E:\DEV_CONTEXT_PROJECTs\solidworks\
├── src/geometry/api/     → GeometryService interface (OCCT-free)
├── src/geometry/occt/    → OCCT implementation (PRIVATE)
├── src/viewport/occt/    → AIS viewer in QWidget
├── src/sketch/           → 2D sketch system
├── src/document/         → Feature tree, stable references
└── src/partstudio/       → Rebuild engine, feature executors
```

Có thể tái sử dụng pattern kiến trúc, nhưng đây là project riêng (repo riêng, binary riêng).

## Các hướng cần brainstorm tiếp

- [ ] Kiến trúc module/pipeline (geometry engine → toolpath → post-processor)
- [ ] Tube surface unwrap algorithm (DXF → 3D surface mapping)
- [ ] Toolpath strategies cho từng loại cut (hole, slot, notch, cope, miter)
- [ ] Kerf compensation & lead-in/lead-out
- [ ] 4-axis coordination (XYZ + rotation axis)
- [ ] UI workflow: load tube → assign cuts → simulate → export
- [ ] File format cho project save/load

## Status

Đang brainstorm — chưa có code.
