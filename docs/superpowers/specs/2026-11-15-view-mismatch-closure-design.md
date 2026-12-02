# View Mismatch Closure R51 Design

## Goal

Close the remaining Select / Display / View / Measure mismatches against the
approved TubeKit references within the supported Qt scope, then freeze the View
capability before moving to the next function cluster.

## Authority and scope

- Design authorities: approved `VW-R01-P1`, `MP-R01`, `MM-R02-P2`, and the
  verified A13 Qt binary/evidence package.
- New work uses an R51 revision. Approved packages, R50 evidence, and prepared
  snapshots remain immutable.
- Target context for visual comparison is client `1366x768`, DPR1, exact
  selected state, and a recorded fixture. Font rasterization and equivalent
  icons remain `ACCEPTED_COSMETIC`.
- Included: UI/layout/state/workflow corrections, controlled scene/fixture
  parity, supported View producers with real fixtures, and grouped-Result
  export policy verification.
- Excluded from closure: Auto Merge, optional layer override, arbitrary CAD/OEM
  parity, Machine/hardware acceptance, and Part correction.

## Design

R51 uses a traceable evidence-first loop. Each mismatch receives a stable ID,
source provenance, expected behavior, implementation delta, acceptance test, and
one of `OBSERVED`, `MANUAL`, `INFERRED`, `APPROVED`, `OPEN`, `DEFERRED`, or
`EXCLUDED`. TubeKit captures and manual pages are evidence; they do not by
themselves authorize an OEM algorithm or an unbounded product feature.

The work is divided into three implementation layers:

1. **UI and workflow layer.** Align controls, groups, menus, dialogs, labels,
   selected/disabled/error/stale states, Apply/Cancel/no-op behavior and
   clipping. The existing shell and approved panel hierarchy are retained.
2. **Scene and fixture layer.** Reproduce the same geometry, units, coordinate
   system, camera, zoom, viewport and state when the source fixture is
   available. If the source fixture cannot be reproduced, the comparison stays
   `CONTEXT_MISMATCH`; a schematic substitute cannot be used to claim parity.
3. **Producer and engine layer.** Treat Similar, geometric Nest, Y/Face Sort,
   Section/Travel producers and any required export consumer as separate
   contracts. Each must have a real fixture, deterministic behavior checks,
   stale/cancel/error coverage, and evidence from the final binary.

The current Manual Merge path remains the supported producer for Pseudo. Its
20-state MM-R02-P2 behavior, Undo/Redo, and grouped-Result export rejection are
retained while R51 validates the surrounding View consumers.

## Evidence flow

1. Read the relevant manual text and open the corresponding page images.
2. Observe the exact TubeKit process/window and capture a fresh baseline before
   each guarded action. Use the authorized GDI fallback if native Computer Use
   remains unavailable; record the transport as a separate limitation.
3. Capture the after-frame and receipt for each state-changing action. Do not
   reuse stale coordinates or infer a completed action from an input return code.
4. Compare the Qt capture against the selected approved target and the native
   source. Record regional visual results separately from behavior and engine
   results.

## Acceptance gates

R51 may close the View supported scope only when all of the following are true:

- The supported Select / Display / View / Measure controls and MM-01…06
  workflow have no unexplained UI, state, or workflow mismatch.
- The 35 audited top-level View entries have current evidence, including
  accepted exclusions and explicit OPEN producer gaps.
- Scene comparisons use the same fixture/context, or are explicitly marked
  `CONTEXT_MISMATCH` with no parity claim.
- Supported producer tests, focused tests, all-target build, serial CTest,
  exact baseline integrity and the final 20-state capture matrix pass.
- R51 evidence, `CURRENT.md`, `PROJECT_STATUS.md`, and
  `QT_CAPABILITY_STATUS.md` agree on PASS, OPEN, and excluded items.

Native/OEM/Machine/hardware acceptance remains a separate gate and does not get
silently promoted by a UI or test pass.

## Verification and risks

- Visual fidelity, behavior QA, baseline integrity, and engine acceptance are
  reported as separate results.
- The main risk is confusing a matching control layout with matching geometry or
  OEM algorithm behavior. The fixture and provenance fields prevent that.
- A failed native capture is recorded as `UNVERIFIED`; the authorized GDI route
  may continue only within the exact TubeKit executable/PID/window scope.
- No file deletion, approved-package rewrite, security change, or hardware
  command is part of R51.

## Planned artifacts

- New R51 source/evidence/review revision under `docs/reviews/qt-view/`.
- New raw captures and receipts under `debug_output/view-r51-*/`.
- A mismatch ledger and contract updates under `docs/`.
- Updated capability/current checkpoints after the final-binary verification.
