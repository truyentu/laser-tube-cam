# T05 — controller integration verified for supported recipes

2026-11-14. G0/Plan25 implementation continues inline; no agents/worktrees/
commits or approved/prepared package changes. Final R42 verification is in
[REVIEW](REVIEW.md). This is not full G3/R5 acceptance.

## Observed tests so far

- Source/authoring capture: 6 RED failures, then **6/6 GREEN**.
  `debug_output/r5-t05-controller-{red,green}-tests.log`.
- Controller file transactions: 6 RED failures plus one preservation check that
  already passed; then the combined **13/13 GREEN**.
  `debug_output/r5-t05-file-controller-{red,green}-tests.log`.
- Disk dialog flow: **4/4 RED**, then combined **17/17 GREEN**.
  `debug_output/r5-t05-disk-flow-{red,green}-tests.log`.
- Final controller/disk-flow/edge suite **24/24 PASS**, full CTest **408/408 PASS**.
  Old topology, asset IDs/extensions, catalogue dependencies, counter exhaustion
  and demand-view notification are now covered. Final R42 was built, regional
  images inspected, separate-process disk Open and live Pillow/GDI Save/Open
  verified; see the final review for exact evidence and remaining limits.

## Implemented boundary

Imported bytes are accepted before geometry parsing; path-based readers consume
a private snapshot of those exact bytes. Library copies retain them, options and
source geometry revision. Source paths do not supply bytes during Save.
Result-producing Nest/manual commits capture source/demand/epoch/contour/Craft/
layer stamps; Save converts order using full placement inventory, never string
splitting, and refuses a result with no captured input provenance.

The existing `LayerProject` generation/contentRevision remains the controller's
single runtime clock, shared with layer/Craft dialogs. `savedRevision_` is the
disk acknowledgment; `dirty_` is only the last emitted signal. Save hands this
clock and a validated portable snapshot to the headless `DocumentState`/atomic
transaction, then additionally checks the live token before acknowledging.
New/Open generation cannot be cleaned by a late commit. Session retention never
acknowledges disk Save; opening a retained review copy remains dirty.

Open decodes and validates the DTO, reconstructs supported geometry in a temporary
controller, checks exact contour identity/kinds and stock section, and validates
captured provenance before replacing live state. Source/results/selection/dirty/
filename remain unchanged on failure. Runtime derived outputs are not restored.
Engine mismatch is an additive stale reason. New/Open clear transient selection.

The disk dialogs use the verified store and preserve baseline dimensions/anchors.
Canceled or failed Save clears pending destination; success alone advances New/
Open. See [mapping](UI-MAP.md) for the bounded G0 engineering delta.

## Open gates

- STEP importer currently has no verified wall-thickness producer. STEP disk
  restoration is explicitly rejected; imported STEP with wall0 cannot be saved
  as a valid G0 profile. No thickness is fabricated.
- Parametric geometry reconstruction currently supports the actual straight
  Circle producer; Ellipse/Stadium, other parametric profiles/holes/end planes,
  non-default DXF wrap/tiling/seam recipes remain explicit unsupported producers.
  Codec support is broader than runtime geometry support.
- Legacy session tests now distinguish review retention from disk-clean state;
  the relevant wider regressions pass. This does not extend runtime producers.
- T06 detached preview/scope/provenance is verified; full job codec/path consumer
  and offset-once remain OPEN. T07 bounded visual/desktop evidence and T08
  checkpoint are published. G4 production output stays disabled.
