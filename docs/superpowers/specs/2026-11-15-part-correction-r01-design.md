# Part correction R01 implementation design

Date: 2026-11-15  
Scope: `PC-R01-P1`, UI/flow slice approved after live TubeKit and manual survey

## Goal

Close the LaserTubeCam gaps visible in the TubeKit Part correction area while
keeping unsupported geometry, surface, topology and collision producers
explicitly unavailable. The first implementation slice provides the native
menu/destination workflow and a real PC-14 transaction boundary; it does not
pretend that an unavailable producer produced geometry or a safe collision
result.

## Architecture

Add a `PartCorrectionFlow` owned by `MainWindow` and backed by
`DocumentController`. The flow owns the active operation, a staged draft and a
`PartCorrectionContext` captured at open time. The context includes
`LayerToken`, project generation/content revision, source part id/epoch,
selection and result/lock state. Ribbon actions only start an operation; forms,
palettes and selection modes update the draft. `DocumentController` remains the
only commit boundary.

The flow exposes the fourteen PC contracts as operation identifiers. Producers
are capability-gated. A destination can show the TubeKit controls while its
commit action is disabled with a specific reason such as missing surface
mapper, topology producer or cutting-head solver.

## UI behavior

The three Part correction ribbon actions receive real `QMenu` instances with
the live TubeKit entries: Section (4), Curve (8) and Collision (2). Forms and
states follow the approved PC-R01 package: native labels and controls,
8-layer choice, Confirm/Cancel, staged previews, Finish/Cancel selection
modes, the rotate palette, long-hole scope controls, and collision vector
editing/detection/default controls. Escape, close, right-click cancellation
and disabled reasons are explicit. The shell, group placement and viewport
dimensions remain inherited from the selected View baseline.

## Transaction rules

`Cancel`, close, Escape, validation error and no-op leave document bytes,
revisions, CAM cache and Results unchanged. Commit revalidates the captured
context, stopped Part workspace, capabilities, inputs and affected Result
locks. A changed commit increments `contentRevision` once, clears the affected
CAM cache/pipeline from Toolpath, marks affected retained Results stale and
preserves unrelated demand/order/lock data. It never auto-runs Craft, Nest,
Sort or Export. A stale context or locked affected Result rejects atomically.

## Testing and evidence

Write failing tests first for action maps, destination controls, disabled
reasons, staged cancellation, no-op, stale/context/Result/lock guards,
detection freshness and revision/cache invalidation. Then build the new
executable, run focused tests and serial CTest, and capture the final binary at
1366x768/DPR1 against the selected PC-R01 baseline. Geometry, collision safety,
OEM parity and hardware acceptance remain OPEN until real producers and their
tests exist.

## Non-goals

This slice does not implement font outlines/surface projection, curve
topology migration, long-hole recognition, special-toolpath generation,
head-envelope collision solving, vector interpolation or hardware motion.
Those are separate producer slices using this same flow and transaction
boundary.
