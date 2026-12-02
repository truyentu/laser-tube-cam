# R42 — editable project persistence and guarded preview

Updated: **2026-11-14 01:30 +07:00**. Plan25's supported persistence slice is
implemented and QA-reviewed. **Full R5, G3 and G4 remain OPEN.** This is an
implementation evidence package, not a new design approval or production format.

## Verified behavior

- Qt File Save/Open now uses real `cam-project` `.ltcp` files through the strict
  codec and atomic `QSaveFile` adapter. Session `.review.json` retention remains
  separate and cannot acknowledge a disk Save.
- Source bytes are captured at import acceptance; result input stamps are captured
  at Nest/manual commits. Saving does not reread mutable source paths or refresh
  stale provenance. The controller keeps one generation/revision clock.
- Open validates and reconstructs a temporary candidate. Invalid/missing assets,
  unsupported recipes and stale/late transactions cannot partially replace the
  live project. Cancel/failed Save clears a pending New/Open destination.
- Read-only export preview uses detached Current/Checked/All source/result/layer/
  Craft provenance. Empty/stale/missing-context inputs are rejected. Placement
  offsets, order and repeats remain metadata; preview neither writes a job nor
  cleans the project. Production capability validation remains fail-closed.

## Final binary and verification

`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r42.exe`

SHA256: `9777CF581DF55F68E8A0C24B68EB6F06C8CCFA8DC0E5C33E500AC9A8BA65B9BE`.
Existing Qt/OCCT project, Debug, Machine mode OFF; no separate HTML application.

| Gate | Evidence / result |
| --- | --- |
| Build | Final product and regression build logs retained under `debug_output/r5-r42-*build.log` |
| Behavior | Full CTest **408/408 PASS**; core **239/239**, controller/disk-flow/edge **24/24**, atomic adapter **7/7**, JobExport **6/6** are overlapping focused evidence, not additional totals |
| Helper policy | **53/53 PASS**, corrected discovery invocation; earlier module-import failure remains in the old log |
| Baseline integrity | Fresh official verifier **11/11 PASS**; registry and approved/prepared bytes unchanged |
| Regional visual | **12/12 pairs inspected**, 1366×768 client / DPR1, exact binary and reference hashes pinned; controls/layout within [declared engineering deltas](UI-MAP.md) |
| Full workspace | **CONTEXT_MISMATCH**: real OCCT bodies, names and richer identity panels differ from HTML schematic fixtures; no full-state/native parity claim |
| Native desktop capture | **UNVERIFIED**: two capture timeouts, then one reset/reinitialization ended with `failed to write kernel assets: ... path specified (os error 3)`; no further native retry |
| Pillow/GDI desktop | **24 actual PNGs inspected**, exact executable/PID guards; Save/Open/Cancel and pending-New cancellation exercised live |
| Engine/production output | **OPEN**; no accepted normal/arc/path/units producer or consumer offset-once acceptance; no production file/hardware output |

Fonts and equivalent icons are **ACCEPTED_COSMETIC** under the user's current
policy. This does not make a context-mismatched whole workspace PASS.

## Disk/restart and desktop evidence

- App-owned final-binary Save and separate-process Open:
  [Save receipt](../../../debug_output/qt-workspace-r02/r5-r42-save-a06/RUN.json),
  [Open receipt](../../../debug_output/qt-workspace-r02/r5-r42-open-a06/RUN.json).
  One real Circle, manual locked stock and length-Nest produce two results;
  regenerated geometry/accounting is visible and no toolpaths are restored.
- [Stale-current Open](../../../debug_output/qt-workspace-r02/r5-r42-stale-open-a07/RUN.json)
  uses a **constructed persisted-stale QA fixture** derived from that saved file.
  The inspected image shows Stale and disabled playback/export. Earlier
  `stale-open-a06` marked only the noncurrent result; its image displays a fresh
  current result and is not evidence of the visible stale-current branch.
- Desktop run `debug_output/r5-r42-desktop-a02/`: created Circle D100/L100/t2;
  Save Cancel; New → Save → Cancel; standalone Save kept the source and canceled
  the old destination; actual `.ltcp` written; Open Cancel kept the source;
  actual Open regenerated it and cleared transient library checks.
- Live file: `debug_output/r5-r42-desktop-a02/tube-job.ltcp`, **4037 bytes**,
  SHA256 `8D4B7E531F1D4AFE6168665B880F3458881551077E08C9A92400C5BA090BEB68`.
  No `tube-job.ltcp` was written to the project root. Live restart with arbitrary
  filename typing was not performed; separate-process Open above is app-owned QA.
- Agent-created PIDs **15420** and **23912** were closed normally through their
  inspected native close controls; process and window disappearance verified.
  Close after-capture correctly found no target. User TubeKit **19852** untouched.
  Three intermediate after-captures missed the changed dialog/foreground; fresh
  inventory/capture established the result without replaying the click.

Pinned files, images, checks and inspection boundaries: [EVIDENCE.json](EVIDENCE.json).
Regional comparison pins: [PINS.json](../../../debug_output/r5-r42-visual-a06/PINS.json).
Per-state findings and directly viewable pairs: [VISUAL-QA](VISUAL-QA.md).

## Remaining implementation gates and next work

1. Runtime source reconstruction currently accepts straight parametric Circle
   and supported DXF recipes. STEP wall thickness, other parametric profiles,
   holes/end planes and nondefault import/wrap/seam/tiling branches still lack
   accepted producers. Codec transport supports more recipes than the runtime.
   Complete these producer branches with real Save → restart → Open evidence
   before closing **G3**. Unsupported Open currently rejects and preserves live data.
2. Full `cam-job` serialization/provenance, accepted normal/arc/unit representation
   and a real consumer offset-once test remain **T04-job/T06/G4 OPEN**. The detached
   review DTO is not a production job. Keep production export disabled.
3. Full-workspace same-fixture fidelity and native screenshot recovery remain
   separate gates. The existing scoped Pillow/GDI route works within this run's
   visible, foreground desktop context; occluded/minimized/other-DPI cases are unverified.

Next authorized implementation work is to reconcile and implement supported
runtime reconstruction branches for G3, one producer at a time, then repeat the
failure-preserving disk/restart tests. G4 requires its separate producer decision
and acceptance; a green serializer or UI must not bypass it.
