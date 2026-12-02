# R5 G0 Persistence/Output — T01 Preflight

Updated: 2026-11-13 (Asia/Bangkok)

## Scope

R5 is the next selected track after the bounded Reports R41 implementation. This
preflight covers persistence/output contract inputs and implementation seams. It
does not approve G0, enable production export, or modify frozen UI packages.

## Pinned current state

- Final bounded Reports binary: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r41.exe`
- SHA256: `E1AB2436013776140B2BD6C751B37C383DEC64F7E52C661CC7A48F43F6D654BF`
- Existing selected baselines: 11; registry integrity: 11/11 PASS on this preflight.
- User TubeKit process: PID 19852, preserved and not automated in this preflight.
- Agent-created Qt processes: none retained after the capture-only `layers-workspace` check.

## Authority and inputs

1. `docs/APPROVALS.md` and the selected B01–B07, Settings/Layers R02, and Reports RP-R01-P1 packages.
2. `docs/decisions/2026-11-10-cam-delivery-sequence.md` for sequencing.
3. `docs/DECISIONS.md` ADR-002/ADR-003 for CAM/Machine boundary, `.ltcp`, units and no-auto workflow.
4. `docs/spec-qt-cam-workflow-integration.md` for the proposed two-kind envelope and G0/G3/G4 gates.
5. Plans 01–04 under `docs/plans/qt-cam/` as proposals requiring the G0 gate.
6. Existing `src/core`, `src/ui`, `src/pipeline`, and session snapshot tests.

The initial preflight recorded nlohmann/json as absent. It was subsequently
resolved after explicit user authorization by vendoring the pinned 3.12.0
single-header; see [dependency receipt](DEPENDENCY.md). The original preflight
facts remain unchanged.

## Reconciliation

| Requirement | Existing evidence | Disposition |
| --- | --- | --- |
| Stable persisted authoring model | `LayerProject` and `TubeDocument` are present; no `CamProject`/`ContourRef` persisted DTO | OPEN — T03 |
| Dirty/generation fencing | `DocumentController` has session dirty/snapshot behavior and layer generation fields; no complete Save/Open token contract | PARTIAL — T03/T05 |
| Strict project/job envelope | No `src/io` module and no LTCP reader/writer | OPEN — T02/T04 |
| Atomic disk store | `QSaveFile` is used by layout diagnostics; no project-store adapter | OPEN — T05 |
| Portable imported assets | Existing imports retain source provenance; no embedded asset table/hash round-trip | OPEN — T02/T04 |
| Current/Checked/All job scope | Result export preview and Reports snapshot have bounded read-only scope semantics | BOUNDED UI/INTENT; codec/output OPEN — T06 |
| Normal/arc/units producer | `CLPoint` has linear `x/a`, feedrate and ambiguous `power W or %`; no normal/arc fields | G4 OPEN; production output must remain disabled |
| nlohmann/json 3.12.0 | Not found in project SDK/cache during offline search; RapidJSON 1.10 exists but is not the selected ADR dependency | DEPENDENCY_OPEN; no substitution |
| Qt visual workflow | R41 Reports and R40 basic workflow are bounded verified; native transport remains UNVERIFIED | Reuse existing scoped fallback; no native parity claim |

## Preflight commands and results

- Inspire doctor: PASS (Node v26.13.0, Pillow/PyMuPDF available, Chrome available).
- Baseline integrity: PASS, 11 selected baselines, zero errors.
- R41 hash check: PASS, matches the checkpoint hash above.
- Capture-only `layers-workspace` on R41: exit 0, client 1366×768/DPR1, app-owned
  fixture image opened. This is visual evidence for current shell/fixture only;
  it does not close G0 or full-workspace parity.

## Next action

T02 is to write the reviewable G0 draft/decision. Codec and production output
implementation must wait for the G0 decision and an offline/authorized pinned
nlohmann dependency. If either remains open, the checkpoint records the blocker
and preserves the existing Reports preview notices.
