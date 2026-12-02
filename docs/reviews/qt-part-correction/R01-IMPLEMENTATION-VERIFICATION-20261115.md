# Part correction R01 — implementation verification

Updated: 2026-11-15, Asia/Bangkok.

## Result

The approved Approach 2 slice is implemented in the side-by-side candidate
binary `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-pc-r01.exe`.

- SHA256: `7B50B7E49A5A91BA81213C66B1A2990C3369AFF692FE8C824AA4337551BE2317`
- Serial CTest: **739/739 PASS**
- Focused Part correction + View/Merge/CamViewer/JobExport run: **126/126 PASS**
- PC-R01 tests: **13/13 PASS** (`#614–#626`; five PC-14 transaction tests,
  eight UI/availability/destination tests)
- Build: `laser-tube-cam-ui` Debug target succeeded in the side-by-side output
  directory. The user-owned R51 binary was not overwritten.

## TDD trace

The initial RED phase recorded missing `PartCorrectionFlow.h`, followed by
unresolved symbols before test-target wiring. GREEN added the flow/controller
boundary, exact action maps, destination widgets and availability bindings.
The final serial and focused runs above are the verification after the GREEN
implementation.

## Runtime evidence

The executable was launched as an agent-owned process (PID 25908), then closed
through its exact window with `WM_CLOSE`; the PID/window are absent. User-owned
TubeKit PID 19852 and LaserTubeCam R51 PID 22856 remain open and untouched.

The inspected PNGs and JSON sidecars are under
`debug_output/part-correction-r01-live-20261115/`:

- `pc-r01-empty.png` — empty source context; all three top-level Part
  correction buttons disabled with source-context reason.
- `pc-r01-part-created.png` — actual Circle D100/t2/L100 source Part and
  enabled Section/Curve/Collision controls.
- `pc-r01-section-menu.png` — `R corner adjust.`, `Mirror`, `Rotate section`,
  `Re-rotate`.
- `pc-r01-curve-menu-3.png` — all eight Curve entries in TubeKit order.
- `pc-r01-collision-menu.png` — `Auto anti-collision`, `Manual modify contour
  vector`.
- `pc-r01-draw-text-2.png` — font/text/height/layer/rotate/disrupt controls and
  unavailable surface-mapper notice.
- `pc-r01-split-long-hole.png` — scope/selection/equal-vs-max/segment/tolerance
  controls and process-loss/producer notice.
- `pc-r01-manual-vector.png` — cutting-head fields, detection/default controls
  and head-envelope/collision notice.
- `pc-r01-rotate-palette.png` — native-style rotate/re-rotate palette with
  disabled producer controls and Close.
- `pc-r01-wrapping-selection.png` — viewport selection mode with Finish and
  Cancel.

These are exact-app Pillow/ImageGrab screen captures with executable, PID/HWND,
foreground and five-point occlusion guards in each sidecar. The native CUA
transport timed out on first capture, retry and one reset; it remains
`UNVERIFIED` for this session. The fallback captures are implementation
evidence, not native CUA parity evidence.

The actual maximized window was captured at outer `1382×744`; it is therefore
`CLIENT_CONTEXT_MISMATCH` against the design target `1366×768/DPR1`. Controls,
labels, menu order, destination states and Finish/Cancel behavior were opened
and inspected; no final whole-workspace visual-fidelity PASS is claimed.

## Boundaries

`PartCorrectionFlow` and `DocumentController::commitPartCorrection` provide the
PC-14 atomic boundary: stale generation/revision/token/epoch, busy/result and
locked-result guards; no-op preservation; one content-revision increment;
affected CAM-cache invalidation; and `PartCorrectionChanged` stale marking.

The current build intentionally keeps geometry/topology, font surface mapping,
long-hole segmentation, special-toolpath production, cutting-head envelope and
collision/vector interpolation unavailable. Confirm remains disabled with a
reason, and no automatic Craft/Nest/Sort/export or hardware command is issued.
Geometry/OEM parity, persistence acceptance, Machine and hardware acceptance
remain **OPEN**.
