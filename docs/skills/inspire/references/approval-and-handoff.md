# Scoped approval, integrity and handoff

Read this before freezing approval or selecting a baseline. Reuse an existing project's registry and verifier; the following is a default for new projects, not a migration requirement.

## Authority

One registry, usually `docs/APPROVALS.md`, selects each active scope's package. A human-readable table and a structured JSON block may coexist in that same file. If both exist, keep them consistent; do not maintain a second independent authority.

Keep current progress in `PROJECT_STATUS.md`. It may include historical notes; those notes do not override the active registry or a later explicit user decision. Files in drafts can include already-reviewed working companions. Derive the pending list from approval state, not filenames or folder contents.

Use states such as `NOT_REVIEWED`, `PARTIALLY_APPROVED` and `APPROVED`. Record which aspect is approved: layout, function IDs, source semantics or another explicit scope. Preserve unresolved/deferred/excluded items separately. An approved scope can contain an acknowledged technical dependency that remains unresolved.

## When the user approves

1. Resolve the exact version/screen/state/action the user reviewed. Ask only if their approval has materially ambiguous scope; reuse already-recorded authorization.
2. Record the decision date, user's statement or a faithful summary, screen/component IDs, aspects approved, remaining unreviewed items and technical gates.
3. Freeze the reviewed evidence and rules in a new `approved/<ID>/<baseline>/` directory. Keep previous baselines unchanged.
4. Select the new package in the registry and append its approval/history entry. Refresh the pending index and project review links.
5. Run the project's read-only verifier or compare the pinned hashes with actual files. Report drift; never overwrite approved bytes or regenerate their recorded hashes to make a check pass.

Do not infer approval from “continue”, “make the draft”, viewing a page, successful checks or a screenshot being present. A menu/component's approval does not automatically include its destinations or child dialogs.

### What to freeze

- `SPEC.md`: scope, decisions, behavior, intentional differences, open items and exclusions.
- Native reviewed image(s), with state/profile/language identified.
- A function map in JSON/table form and relevant data/source semantics.
- `BASELINE.json`: identity, decision evidence, artifact hashes, source references/hashes and verification status.

An approved target rule can differ from the current prototype binding. State that difference; never infer that every demo behavior was approved with its layout.

Include reviewed HTML only when it is self-contained or its local dependency tree can be preserved. Do not quietly rewrite reviewed HTML after approval just to relocate paths. Prepare a relocatable package before review, or freeze the reviewed native images and specification with the original draft's identity/hash instead. Do not make an approved package depend on a mutable draft file.

### Minimal structured registry example

The example approves layout only. Replace IDs, dates, decision evidence, paths and hashes with the actual reviewed scope; it is not an approval fixture to copy unchanged into a real registry.

````markdown
<!-- APPROVAL_REGISTRY -->
```json
{
  "schema_version": 1,
  "authority": "APPROVALS.md",
  "approval_is_not_implementation_test": true,
  "screens": [
    {
      "id": "UI01",
      "layout": "APPROVED",
      "functions": "NOT_REVIEWED",
      "baseline_id": "UI01-B01",
      "baseline": "approved/UI01/B01/BASELINE.json",
      "manifest_sha256": "SHA256_OF_ACTUAL_BASELINE_JSON"
    }
  ]
}
```
````

### Manifest essentials

Use the project's format where one exists. A new format needs `screen_id`, `baseline_id`, approval scope/evidence, an `artifacts` list of package-relative paths and SHA-256 hashes, source references and their hashes where pinned, explicit open dependencies, and `implementation_verified: false` until evidence establishes otherwise. The registry pins the manifest hash; the manifest does not hash itself.

Keep paths inside the intended project/package, including when resolving symlinks. Hash source/reference files read-only. For example, an available PowerShell tool can calculate an actual file digest:

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath 'docs/approved/UI01/B01/layout.png'
```

Prefer a project's existing verifier for repeat checks. A hash match establishes byte integrity against the recorded digest, not that a real user authorized the decision or that the design is correct. Keep approval evidence and verification evidence distinct.

## Changes after approval

Modify the current draft, record the changed scope, render/review that concrete revision and freeze a new baseline when approved. Do not delete old baselines, silently modify an approved package, reopen unaffected decisions or assume a new layout approves an old unresolved function.

Update the registry/pending index only for the user's decision. Approved companions can remain in drafts for historical reference. Do not automatically delete or move user files as cleanup.

## Implementation handoff

Give the implementation agent a clear order:

1. Project entry guide/`AGENTS.md`, then the single approval registry.
2. Integrity results and the selected package for each requested scope.
3. Its SPEC, native images, function rules, data meanings and permitted adaptations.
4. Current status, open/deferred decisions, technical dependencies and acceptance scenarios with actual run status.
5. The requested implementation scope and any remaining panel/runtime/architecture choices that materially affect it.

Manual screenshots do not establish a calculation algorithm, storage schema, controller API, real I/O mapping or safe machine behavior. Choose those only from appropriate evidence and the user's authorized technical work. Design approval alone does not choose a framework or authorize machine operation.

Stop at the user's requested outcome. If they asked for design review, provide review artifacts; if they asked for handoff, provide the package map. Do not start product coding or hardware commissioning from this skill's invocation alone.
