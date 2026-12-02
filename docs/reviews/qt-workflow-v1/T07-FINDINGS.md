# T07 — Basic Craft findings and verification ledger

SUPPORTED_SCOPE_CLOSED for batch UI/intent on R39C; geometric gates remain OPEN. Registry B03 is authority. No approved/prepared
bytes changed. Fonts and recognizable equivalent icons ACCEPTED_COSMETIC.

| Finding | Evidence | Resolution / remaining gate |
| --- | --- | --- |
| Four Craft actions disabled | Ribbon source and focused RED test t07-red.log | Wired source-context availability; GREEN focused test |
| No per-source Craft owner | loadSource clears legacy overrides | LibraryPart::craft, source epoch/local ID; core8/8 and controller2/2 RED→GREEN |
| No batch forms | CraftUi missing controls RED | Added four forms; two meaningful dialog interaction tests GREEN |
| Lead18px taller than selected target | r39a-pairs/lead-line.png and lead-arc.png opened | Group top/scope height corrected; R39C recapture inspected, corrected |
| Error panel8px below selected target | r39a-pairs/invalid-micro.png opened | Corrected origin; R39C recapture inspected, corrected |
| Lead subtitle clipped after header size correction | r39b lead-line/arc original PNGs opened | Fit subtitle into header; R39C recapture inspected, corrected |
| Direct capability notice retains overlapping old menu title | r39b start-tool original PNG opened | Hide old menu children before showing reason; R39C recapture inspected, corrected |
| Direct placement has no verified picked-point producer | Existing renderer/contract audit | Explicit capability destination, no fabricated marker; DEPENDENCY_OPEN |
| Whole workspace differs from B03 schematic fixture | r39a start-menu client image opened | CONTEXT_MISMATCH; regional dialog comparison only |

Initial R39A executable SHA256
`6108e2c2f46c0c0099c56a0ebd07e1aeb2bb25319e2f1ee0971f8ca965ed3e59`.
Full build exit0. This candidate is superseded by the measured layout correction;
it is not final desktop acceptance. Evidence under
`debug_output/qt-workspace-r02/r39a-craft-*`; all13 states inspected through original
dialog grabs or8 original-size comparison images. Comparisons and hashes in
`debug_output/qt-workflow-v1-20261113/r39a-pairs/PINS.json`.

Focused core8/8, controller/ribbon3/3, dialog2/2 and helper27/27 are actual new runs.
Raw RED/GREEN logs have t07 prefixes in debug_output/qt-workflow-v1-20261113.
The model negative tests that already passed the unavailable stub are not claimed
as independently RED; positive tests caught missing commit/preview behavior.

## Function disposition before final desktop QA

| ID | Implemented scope | Pending / separate gate |
| --- | --- | --- |
| C01 | Existing per-source contour selection used by captured token | Final desktop selected/all timeline |
| C02 | Menu and explicit unavailable reason | Picked-point start placement DEPENDENCY_OPEN |
| C03 | Start batch, priority order/flags, selected/all, validation, intent | Final image/live Apply; geometric start solver OPEN |
| C04/C05 | Independent leads, conditional radius/positions, scope/types | Final image/live Apply; trajectories/interference OPEN |
| C06 | Distance/style, Auto resolves by kind, atomic intent | Final image/live Apply; real offset/overlap OPEN |
| C07 | Menu and explicit unavailable reason | Picked-point microjoint placement DEPENDENCY_OPEN |
| C08/C09 | Count/interval/width/move-start, types and source path filter | Final image/live Apply; distribution/pseudo producer OPEN |
| C10 | Staged form, Cancel/close/Escape/no-op/revision/stale | Final desktop exits; no direct tool mode invented |

Snapshot validation rejects dangling/invalid Craft state before replacing document.
Inactive lead fields are normalized; no-op changes neither intent nor revisions.
Micro range below/above is strict and between inclusive, matching selected craft.js.
Length comes from sampled source boundary plus closure, not bbox or analytic solver.
No disk serialization, geometry mutation, Nest/Sort invocation or machine action.

Final receipts: [desktop](T07-DESKTOP.md), [validation](T07-VALIDATION.json). Full geometric/native/workspace acceptance is not inferred.
