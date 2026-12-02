# Qt R49 — View consumers and real Merge/Pseudo dependency

2026-11-15. **The approved MP-01…06 producer/IO and Pseudo consumers are verified.**
Select / Display / View / Measure remain the active scope; Part correction is deferred.
The new Manual Merge authoring UI is **not approved or bound**, so end-to-end Merge
creation through normal Qt controls remains OPEN. The current handoff is a written
proposal, not an exact prepared source-to-target package.

[Actual Qt ↔ approved](R49-REVIEW.html) · [Per-command matrix](FUNCTION-MATRIX-R02.md) ·
[Evidence](R49-EVIDENCE.json) · [Engineering review](R49-VERIFICATION.md).

Executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r49.exe`, Debug,
Machine OFF. SHA256 `81BB685EF485E0D629DA849C99C1C98D65BBA47DD3CE478567330538F239ADBA`.
The retained user R46 window is an older executable.

## Resulting behavior

- Real contiguous Result-owned Merge groups retain qualified internal cutoff refs,
  source stamps and placement occurrence identities. No source geometry/layer is
  changed and no pseudo classification is guessed from adjacency or color.
- Select Pseudo and Advanced Pseudo now dispatch through the actual QAction and
  select only those internal refs. Ordinary Cutoff excludes them; All includes them.
  Layer/size/Keep/Clear, no-match, Cancel and stale-context rules remain in force.
- Atomic Merge/Undo/Redo fence generation/revision, preserve the project filename
  and increment content revision once. Structural placement edits reject on a
  grouped Result. Invalid/ambiguous axial ends reject before publication.
- Strict LTCP Save/Open declares `result-merge/1.0`, preserves repeated-source
  occurrences and validates references. Old ungrouped files remain compatible;
  historical stale groups remain nonselectable. Grouped job export rejects explicitly.
- Fit retains actual source/Result entry points above placement/playback controls.
  View-only actions preserve serialized authoring, revisions and disk bytes.

## Verification

All-target build exit0; serial **CTest714/714 PASS**; the formerly intermittent
Merge ownership test passed **100/100** repetitions on the final tests. Desktop
guard helpers **60/60 PASS**; **14 selected baselines PASS**. Original RED evidence
and detailed findings are retained in [R49-VERIFICATION](R49-VERIFICATION.md).

All **29 final states** were opened: 14 exact approved/actual pairs and 15 actual
supplementary contexts, client1366×768/DPR1. [Manifest](comparisons-r49c03/PAIRS.json)
pins every actual/target/pair hash. Menus, Advanced fields/buttons, enabled/error
states and Measure readouts are readable; no blocking scoped control overlap was
observed. Fonts/equivalent icons are ACCEPTED_COSMETIC. Actual OCCT fit/projection,
remnant preview and controller summaries are assessed separately from schematic SVG;
supplementary contexts do not establish full-workspace pixel parity.

Final guarded GDI desktop QA used owned PID22720 and opened14PNGs. Real input changed
Select all6 → Pseudo2; the unmerged third occurrence remained excluded. Advanced
Pseudo + All size showed Matched2/Selected2, Confirm retained2; reopening with a
zero-match staged filter and Cancel retained2. Serialized authoring and the saved
fixture both hash to `89AD7942ACFB39C5A71675138F8BE6C1D78271EDEA30CA3267D591830E89C0A2`;
dirty stayed false. The exact process closed normally and no R49 window remains.
User TubeKit19852 / R46 PID16104 were preserved. [Desktop receipts](../../../debug_output/view-r49-desktop-c01/).

One popup attempt was refused before input after the menu window changed identity;
fresh inventory/capture of the stable Select window recovered it. One capture-script
assertion read Part IDs as Result selection; the script was corrected and the last
three states recaptured without changing the executable. Both failed attempts are
retained and are not counted as successful product tests.

## Remaining gates

Manual Merge authoring entry/mode requires the exact new UI package and its review
before Qt binding, as explicitly required by the approved contract/registry. Its
producer was invoked by diagnostic/test commands for positive QA, not by an invented
product button. Full Auto Merge, exact OEM algorithm/Advanced metric, arbitrary CAD,
full-workspace/native transport and user implementation acceptance remain separate.
Native Computer Use initialization still failed with os error3; authorized GDI worked.
English-only is the approved target exclusion. No Machine/hardware acceptance is claimed.
