# T08 Results ? job assembly and Results consumer

Updated: 2026-11-14

## Outcome

T08/M3 is GREEN for the approved machine-neutral contract. `assembleCamJob` now selects Current/Checked/All independently through the existing preview guard, snapshots only referenced sources/layers/paths, and rejects stale or missing path stamps. Qualified `(partId, epoch, localId)` identities are used for paths and order; order is validated as a complete placed-contour permutation.

The headless consumer evaluates part-local analytic chart curves, applies placement offset exactly once, rotates Round position and normal once, keeps repeats as separate stock instances, and rejects unsupported Rectangle/Square rotations. Arc extrema and leads are included in stock envelope checks. Sampling is bounded by chord and max-segment budgets without replacing the stored `ChartArc`. Optional layer suggestions remain optional; Engrave pierce and intent mismatches reject.

## Verification

- 14/14 focused CTest passed: 13 `CamJob.*` tests plus actual producer integration `CamJobActual.ProducerPathsAssembleAndEvaluateThroughResults`.
- 284/284 direct core tests passed in the final run; 106/106 direct `g4_geometry_tests` passed, including the actual integration.
- Debug build succeeded for `core_tests` and `g4_geometry_tests`.
- Evidence and preflight: [T08-EVIDENCE.json](T08-EVIDENCE.json), [T08-INPUTS.json](T08-INPUTS.json).

## Scope boundary

This is a detached machine-neutral job and reference consumer. It does not enable production export, G-code, machine output, Qt Results UI, or final product binary acceptance. `RequiredCapabilityMissing` remains intact for the next codec/output and Qt gates.
