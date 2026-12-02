# Manual Merge R01 — source study

Status: **WRITTEN_HANDOFF_ONLY / EXACT_PACKAGE_NOT_PREPARED / NOT_REVIEWED**  
Date: 2026-11-15  
Scope: the narrow authoring entry needed to expose the approved MP-01…06
producer. This package does not change VW-R01-P1 and does not authorize Qt
implementation.

## Evidence

- TubeKit manual pages 66–71 were read from the text extraction and opened as
  full PNGs: `docs/ui-reference/tubekit/VIEW-PSEUDO-R01-source/manual/`.
- The recorded native source set was reopened from
  `debug_output/view-complete-r02-native/`: merge-before, Merge menu,
  Auto merge help and Cancel states.
- The manual describes Current nest / All nest, contiguous manual range
  selection, Undo/Redo, and rejection of an already merged member.
- The native Auto merge help says that middle cutoffs become Pseudo after a
  merge and that no material-inspection action is performed.

## Boundaries

`OBSERVED` is limited to the evidence above. No positive native Merge Confirm
was obtained in the available session, so exact native grouping, internal
contour count, layer override behavior and filter composition remain
`OPEN`. The Qt target must use the already approved MP-01…06 producer contract
and must not infer membership from color, layer, proximity or equal X values.

The existing VW-R01-P1 shell remains the selected visual authority. A new entry
must inherit its ribbon/group placement, compact menu style, result context,
English labels and Apply/Cancel conventions. Fonts and equivalent icons are
`ACCEPTED_COSMETIC`; missing controls, changed hierarchy or altered workflow
are review failures.

## Proposed narrow workflow

1. In a fresh, unlocked Result context, open **Manual Merge**.
2. Show the ordered placement strip with stable occurrence IDs and the current
   stock span. Allow a contiguous range only; show the producer rejection
   reason for stale, locked, noncontiguous, already merged or ambiguous ends.
3. Show the selected range and the derived internal cutoff count. `Apply`
   commits the detached token; `Cancel` and invalid confirmation preserve the
   Result, selection, bytes and revision.
4. After Apply, Select Pseudo and Advanced→Pseudo consume the qualified refs.
   Undo/Redo restores the complete group atomically.

These are `PROPOSED` target states until the package is reviewed against the
selected shell and a same-context Qt capture is inspected. Auto Merge strategy,
tail optimization and machine/material handling are outside this package.

## Required review evidence

The next UI review must include the exact baseline/state IDs, control geometry,
enabled/disabled/error states, Apply/Cancel/no-op behavior, stale/late-token
guards, and a visual comparison at 1366×768, en-US, DPR1. It must also record
that no approved/prepared package was edited and that the user-owned TubeKit
process remains untouched.
