# {{PROJECT_NAME}} — visual reference and UI review

## Entry points

- Approval authority: [active registry]({{APPROVALS_URL}}).
- Current work: [project status]({{STATUS_URL}}).
- Screens awaiting review: [pending index]({{PENDING_INDEX_URL}}).
- Source catalogue: [reference index]({{SOURCE_INDEX_URL}}).

The approval registry selects the active design. A new draft remains pending even when an earlier baseline is still approved.

## Working agreement

1. Read the registry first to select each active approved scope; then read current status and relevant decisions.
2. Inspect actual source images together with the manual text. Keep source identity, physical page, printed label and image path traceable.
3. Work in the current draft. Include UI, important function/data contracts, relevant confirm/cancel/error states and explicit proposed adaptations.
4. When tools allow it, render the HTML, inspect native screenshots and verify the relevant interactions before presenting it.
5. The user approves a concrete scope. Freeze its evidence/specification/hashes in a new approved package, update the registry and refresh the pending list. Keep old baselines unchanged.
6. Implementation uses selected approved packages. Carry unresolved dependencies and test status forward explicitly.

## Meaning of approval

Layout, function behavior, data meaning, product acceptance, calculation validation and hardware authorization are separate. Parent/menu approval does not approve its destination screens. Existing recorded approvals remain effective for their stated scope.

Do not select the newest filename as the baseline. An approved working companion may remain under drafts; only the registry determines the active package and pending scope.

## Handoff

Give the implementation agent the project entry, registry, selected package paths and integrity results, current status, open decisions and acceptance scenarios. Preserve the distinction between source evidence, target rules, demo fixtures and verified implementation.
