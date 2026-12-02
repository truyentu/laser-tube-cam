# Merge → Pseudo — dependency contract for completing View

2026-11-15 · **PROPOSED / NOT APPROVED / NOT IMPLEMENTED**.

The active task remains Select / Display / View / Measure. This is the producer
needed by Select pseudo-cutting line and Advanced → Pseudo cutting. It does not
move the task to Part correction. VW-R01-P1 stays selected and unchanged.

## Why the existing model cannot supply this function

**OBSERVED:** the actual TubeKit Auto merge dialog says that merging parts into
one long part makes the middle cutting line a pseudo cutting line, with no
material-inspection action. See [actual dialog](../../../debug_output/view-complete-r02-native/06-auto-merge.png).
Ordinary Result Select Pseudo produced no selected line in the existing source
study; no positive native Merge was performed.

**MANUAL:** physical/printed66 defines Current nest / All nest and optional
internal-cutoff layer change. Pages67–68 describe minimum-length and tail
strategies, with tail priority. Pages69–71 describe Undo/Redo, contiguous manual
range selection and rejection of merging an already merged part again.
[Page66](../../ui-reference/tubekit/VIEW-PSEUDO-R01-source/manual/TK-MANUAL-pdf-066.png)
and [page71](../../ui-reference/tubekit/VIEW-PSEUDO-R01-source/manual/TK-MANUAL-pdf-071.png)
were extracted, read and opened in this continuation. Original PDF hash:
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
The installed application is newer than the manual; edition/build equivalence
and exact native classification/count after Confirm are not established.

**CODE:** `LayerResult` has placements and an order but no merged membership.
`ContourKind` has Cutoff / Hole / Mark. Neighboring placement, color, layer and
equal X coordinates are insufficient evidence of membership. View selection
must remain read-only; it must not generate or guess Merge relationships.

## Approaches and recommendation

| Approach | Result | Trade-off |
| --- | --- | --- |
| **A — real Result-owned Merge groups, recommended** | Persist qualified membership and explicit internal-cutoff identities; View consumes validated producer output | A bounded authoring producer and strict IO support are required before positive Pseudo selection |
| B — temporary view-only tags | Can illustrate highlighting | Cannot close the requested function; no authentic authoring/persistence workflow |
| C — full OEM Auto + Manual Merge | Larger workflow including automatic strategies and Microjoint options | Requires its own source survey, exact UI review and additional geometry/Craft acceptance; unnecessary for a first real positive View workflow |

Recommend **A**, beginning with a real contiguous manual Merge producer. This
is a declared bounded target adaptation. It does not claim Auto Merge, native
algorithm parity, machine unloading or a material-inspection implementation.

## Six proposed technical contracts

### MP-01 — producer input and eligibility

Input is one fresh Result plus at least two contiguous, unmerged placements in
stock order, with compatible supported Round or Rectangular profiles and exact
current source stamps. Each source must have exactly two closed, planar,
full-profile axial cutoff boundaries identifiable at its start and end. Holes
and marks may exist but never supply an axial boundary. Angled/ambiguous ends,
missing boundaries, stale/busy/locked Result and an existing merged member are
rejected atomically with a reason. No geometry is synthesized to make a rejected
request eligible. All source dimensions, units and existing finite/budget guards
remain in force.

### MP-02 — membership and derived classification

Store a stable Result-owned group ID, ordered placement IDs, qualified internal
cutoff refs and the provenance required to revalidate them. Source PartIds,
local contour IDs and placed occurrence IDs stay separate. The group's outer
start and end cutoffs remain ordinary cutoffs. For every interior join, the
actual end cutoff of the preceding member and start cutoff of the following
member are the proposed target Pseudo refs; they retain their own identities
and actual geometry, including a nonzero placement gap. They are not collapsed
into a common line. This explicit target rule is not a recovered OEM algorithm.

Pseudo is orthogonal, Result-specific classification; source Cutoff/Hole/Mark
bindings and the source library never acquire guessed pseudo flags. Group
membership, not layer/color, determines the classification. An optional
Result-only display layer override must not rewrite the source layer catalogue
or source assignments.

### MP-03 — atomic authoring command and undo

Prepare a detached candidate against exact generation/content/result/source
stamps. Commit checks the same token on the GUI thread and publishes all group
metadata or nothing. A real change increments project content revision once
and marks the project dirty; it does not increment source Craft revisions or
regenerate source paths. Original demand, child placements, stock repeats,
used-span/remnant and utilization remain correct and separately accounted.
Cancel/no-op/invalid/late context produces no authoring change. Undo/Redo
restores exact membership/classification/overrides in one operation and
invalidates dependent presentation caches. Structural placement edits involving
a group must operate on the whole group or reject with a reason, never silently
detach a child or retain stale Pseudo refs.

### MP-04 — disk and output boundaries

Add strict versioned required-capability dispatch for editable Merge metadata.
Older supported projects without groups retain their current behavior. Missing,
duplicate, cross-Result, noncontiguous or unresolved references are rejected;
no partial Open or silent dropping. Save/Open must preserve membership and
classifications and reconstruct a positive selectable Result.

The current machine-neutral job schema has no accepted Merge/material-handling
semantics. Export of a grouped Result must explicitly reject with the existing
unsupported-capability mechanism until a separate G4 extension is approved and
verified. Ungrouped output keeps its existing behavior. Grouping never sends a
machine command and never turns a preview connector into a motion path.

### MP-05 — Select / Advanced integration

Validated current Result groups supply a Pseudo predicate to `ViewInventory`.
Select Pseudo replaces selection with exact qualified internal refs; a valid
empty result clears selection. Ordinary Part context contains no Pseudo refs.
The proposed target treats ordinary Cutoff and Pseudo as disjoint type choices;
All still includes both. Advanced adds Pseudo to the existing Type OR rule,
preserving layer OR, group AND, approved empty=any, length/range boundaries and
Keep union / Clear replace behavior. Invalid/stale/cancel preserves selection
and authoring. Running these queries never creates a group or edits project
bytes, revisions, source CAM or disk.

### MP-06 — completion evidence

Required acceptance includes: a real eligible manual Merge command; positive
Pseudo selection over two/three members; ordinary cutoffs excluding internal
refs; Advanced Pseudo + layer/size/Keep/Clear/Cancel; another occurrence of the
same source not selected accidentally; no-match; locked/stale/ambiguous-end and
late-token rejection; Undo/Redo; Save/close/Open with strict invalid-reference
and capability rejection; grouped Export rejection and ungrouped regression.
Test transformed/rotated Result geometry and project invariance of all View
queries independently. Capture the exact final executable and inspect actual
Pseudo selection and Advanced UI against the selected target.

## UI boundary and execution order

This document requests **technical producer/consumer design approval only**.
It does not grant UI approval or implementation acceptance. The View menu,
Advanced layout, eight layers and the selected shell already have approval;
their two missing Pseudo consumers stay within that design. A new Manual Merge
authoring entry/mode must first receive an exact source-to-target UI package
review under [UI fidelity](../../ui-inspire/UI-FIDELITY.md); no unreviewed Merge
dialog is to be inserted into Qt. Full Auto Merge remains separately scoped.

After a decision: record/freeze this technical contract without changing its
presented bytes, prepare the narrow Manual Merge UI package from the selected
shell and native/manual sources, then execute the producer/IO/command/View
tests and exact-app QA. Keep Plan30 open until MP-06 passes; Part correction
does not supersede it.

Inline self-review: recommendation and adaptation are explicit; source facts
and proposed behavior are separated; producer, persistence, selection and output
ownership are defined; no fixture tag or disabled placeholder counts as completion.
