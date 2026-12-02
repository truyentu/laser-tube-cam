# TK-FILES-006 — B06 Files / Export R02

English en-US1366×768. **UI/functions NOT_REVIEWED.** 16 states / five contracts TK-E01…TK-E05. Seven earlier selected baselines unchanged. No Qt/CAM implementation.

## Source / fixture
44 native images actually opened; manual text/full images physical73–75. Exact metadata/hashes in source/OBSERVATIONS.json. CircleD100/t2/L100 demand3; locked onepart and current twopart results, stock6000, remnant5900/5798, utilization1.667/3.367%, usedspan100/202 with gap2. Target is a schematic local fixture; not CAD or a solver.

Native current EPF and all-results task package writes verified by actual file paths/sizes/hashes/logs. Checked package reaches Save As then canceled. Native format semantics/membership/round-trip remain OPEN. An initial setter defect created a new Documents EPF, preserved unchanged; corrected guarded physical typing verified later scratch files. Source dossier documents both without conflating them.

## Project boundary — PROPOSED
New/Open while dirty offers Save snapshot, Discard or Cancel. Save must be explicitly retained before pending destination proceeds. Cancel either dirty or Save clears pending intent and preserves prior document. Discard is applied only by explicit choice. New clears document; Open offers static three-profile fixture or retained snapshot. This is not an observed native project workflow.

Save accepts a basename ending.review.json, deep-copies part demand, result placements/repeats/stock/tail/gap/locks/order/strategy, current context, stale flag and last Nest config into the same tab. It writes no file, contains no CAD/Craft geometry and reload loses it. Open retained restores that copy and clears transient selection/checks/playback. Stale is preserved. Current and checked result scope are independent in target; native checkbox click also changed current.

## Explicit export — adapted from native
User chooses current, checked or all result scope and .ltcp basename. Fresh, nonempty chosen results required; invalid name, stale or empty/no-checked scope stays open without mutation. Native selected-none is a silent no-op; target explicit error is deliberate adaptation. Native uses context submenus/Save As; target unifies scope in a staged form.

Build review preview shows the exact scoped result count, placement/repeat counts, stock/gap/tail/span/remnant in mm and committed contour IDs/order. It is read-only, writes no file and does not clear dirty/stale or auto-run Nest/Sort. Cancel/Done preserves parts/results/order. Target .ltcp follows ADR-002/003; it does not claim EPF/EEDF compatibility. Native .eedf part export is separate and excluded from target B06 UI scope.

## States
- files-menu — Target adds proposed New/Open/Save; inspected source popup shows export/report only.
- save — Target tab-only project snapshot is proposed. Source image is task-package export, not project Save.
- open — Proposed fixture/tab-retained choice; no source project Open/parser claim.
- dirty — Proposed Save/Discard/Cancel prompt. No matching native dirty prompt observed.
- dirty-save — Proposed pending New destination shown during Save; Cancel must clear it.
- save-invalid — Proposed .review.json basename validation; no native project error claim.
- open-retained — Proposed retained snapshot choice includes two results/order; no file parsing.
- new-empty — Proposed empty target document, exact native empty state not captured in B06.
- export-current — Current EPF generated after guarded physical filename typing (19–20). Target .ltcp summary is adaptation.
- export-selected — Native checked row0/current row1 reached dialog; canceled. Target checked scope remains distinct from current.
- export-all — All EPF generated at scratch path (43–44); membership/payload unverified. Target unified scope picker proposed.
- export-unchecked — Native silent no-op; target shows an explicit error as a deliberate adaptation.
- export-invalid — Proposed target .ltcp basename rejection; source extension/error policy not established.
- export-empty — Proposed empty-result guard, not a native empty-session error.
- export-stale — Proposed stale guard after demand edit; no native stale-file policy claim.
- export-preview — Target shows summary only and writes no file; native screenshot confirms EPF write only.

## OPEN / excluded
- Manual edition/build match UNKNOWN. The retained app session was identified earlier as2.0.0.53437; About was not rechecked.
- Project New/Open/Save and dirty prompts were not found on inspected native surfaces. This is not proof of global absence. Target project actions, tab-only .review.json retention and filename validation remain PROPOSED.
- Native current-result and all-results task-package exports created new EPF files. File length/hash/log are verified; proprietary payload, result membership, units, layers, normals, toolpaths, repetitions and downstream/round-trip acceptance remain OPEN. No decryption attempted.
- Checked result task-package scope reached Save As and was canceled. Native export-selected with none checked silently closed the menu. Target explicit error is a deliberate PROPOSED adaptation. Target checkbox changes do not change current result; native checkbox click did.
- Parts export folder dialog offers .epf/.eedf, then canceled. Actual part EEDF generation/reimport remains OPEN. Part drawing and task/nesting package are separate source concepts.
- Target .ltcp follows ADR-002/003, is a human-readable summary in this HTML only. No LTCP specification, serializer, parser, disk write, CAD/Craft geometry, layers/normals/toolpath output or machine-ready file is implemented.
- Snapshot is a page-local deep copy of demand/results/stock/order/stale/config/current context, excludes selection/checks/playback/CAD/Craft. Reload loses it. Open fixture intentionally offers a separate static three-profile fixture.
- Native input uses authorized TubeKit-only Win32/Pillow fallback. Modern Save As initially ignored WM_SETTEXT binding and created one new Documents EPF; preserved unchanged. Guarded Unicode typing fixed subsequent scratch saves. Native Computer Use capture is still NOT_FIXED.
- No Qt/CAM implementation, machine connection/operation, production solver or toolpath/time/collision acceptance. Seven selected baselines remain immutable; B06 UI/functions NOT_REVIEWED.

## Verification
Read VERIFICATION.md, VISUAL-QA.md and CAPTURE-REPORT.json. Rendered states must actually be opened before exact new FILES-R02-P1 snapshot is prepared. Future explicit B06 approval only; demo PASS does not imply product or file-format acceptance.
