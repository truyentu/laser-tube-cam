# UI Inspire checkpoint — Part correction E1 / PC-01 R corner adjust

Updated: 2026-11-16, Asia/Bangkok  
Scope/track: `TK-PART-CORRECTION-013` · `PC-R01-P1` · `E1/PC-01`  
Phase: **native behavior evidence / behavior card ready; producer still open**

## Latest user request

Continue the controlled native survey of TubeKit Part correction functions in
function order before selecting OpenCascade operations or writing producers.

## Completed in this slice

- Read manual evidence `E-PC-051` (printed/manual page 51 and full-page PNG).
- Used the user-owned TubeKit `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID
  `19852`, main HWND `134390`, title `EmpowerTubekit`.
- Reused the deterministic 80×80×200 mm, thickness-2 rectangular scratch
  fixture documented in [PC-01 fixture](../part-correction/fixtures/PC-01-r-corner-adjust-fixture.md).
- Captured and inspected the R-corner menu/dialog, Cancel, R1, R4, reopen and
  committed-zero→R0 branches. Evidence is in
  [PC-01 native matrix](../part-correction/native-evidence/PC-01-r-corner-adjust-20261116.md)
  and [PC-01 behavior card](../part-correction/behavior-survey/PC-01-r-corner-adjust.md).
- Restored the current TubeKit fixture to R0; no modal remains open.

## Classification and open gates

- `MANUAL`: processing-only adjustment, original drawing radius/dimensions
  retained, approximate ±3 mm guidance.
- `OBSERVED`: dialog/default, Cancel no-op, R1/R4 successful metadata changes,
  reopened current value, unchanged envelope metadata and R0 restoration.
- `INFERRED`: current field behaves like an absolute effective radius on this R0
  fixture.
- `OPEN`: exact 3-D edge geometry/topology, nonzero source-radius semantics,
  strict limit/negative validation, source IDs, layer/process ownership,
  Result/CAM invalidation, unsupported/mixed/stale branches, undo/redo and
  Save/Open persistence.

No Qt/source code, build, test, approved/prepared package or hardware state was
changed. Native CUA screenshot transport remains `UNVERIFIED`; the inspected
PNGs use the authorized exact-app fallback with fresh sidecars.

## Resume sequence

1. Run a nonzero source-radius rectangular fixture and measure drawing versus
   effective radius in the native output.
2. Check the strict ±3/negative/feasibility and unsupported/no-current branches.
3. Measure source IDs, layer/process ownership, Result/CAM invalidation and
   Save/Open/undo behavior.
4. Only then write the typed PC-01 producer contract; do not start OCCT code
   from the current UI/title evidence.

## Process boundary

TubeKit PID `19852` is user-owned and intentionally remains open at R0 with no
modal. No agent-created TubeKit process exists. The scratch generator build
under `debug_output/part-correction-behavior-pc01-20261116/fixture-tool/` was
not a running app and its executable could not start because of a missing local
OCCT/debug DLL dependency.
