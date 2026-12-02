# T02 — G4 Export UI delta R01

2026-11-14. **PROPOSED / REVIEW REQUIRED BEFORE T11.** M2–M4 GREEN is recorded
separately; this document does not grant UI approval or change production fences.
Prepared review candidate: `G4-EXPORT-R01-P3`, screen `QT-G4-EXPORT-010`.

## Authority and inspected inputs

[G4 contract §8](G4-DRAFT.md) and the
[technical decision](../../decisions/2026-11-14-qt-g4-job.md) explicitly require
review of the new write control beyond B06's no-write scope. Latest user request
authorizes preparing this delta and continuing T11/T12 through their gates; it
does not identify an already reviewed new layout. Existing approvals remain valid.

Exact registry-selected manifests and selected PNG hashes are in
[UI-DELTA-INPUTS.json](UI-DELTA-INPUTS.json). No approved/prepared bytes changed.

| Authority | Selected scope | PNG inspected |
| --- | --- | --- |
| TK-FILES-006-B06-R02-P1 | TK-E03/E04/E05 scope/name/staged preview/Cancel and errors | export-current, export-preview, export-unchecked, export-stale |
| TK-MAIN-001-B07-R01-P3 | Ribbon/groups, panels, playback, Results, current vs checked context | workspace |
| TK-LAYERS-008-SL-R02-P1 | Fixed eight-layer strip; no reassignment by active swatch | qa/screens-r02/workspace; result context image also opened |
| TK-CRAFT-003-B03-R01-P3 | Existing Apply/Cancel/current-part Craft controls | screens-v3/comp |

MANUAL: physical/printed pages73–75, text and full PNGs opened. Page73 describes
all-results EPF package;74 current-result export;75 separate EPF/EEDF part export.
No new TubeKit interaction is claimed. Native payload/format compatibility is not
established by those images. `.ltcp` machine-neutral output remains the project's
approved technical adaptation, not a TubeKit format claim.

## Exact retained regions and Qt mapping

Coordinates below are client pixels at1366×768/DPR1, x/y/w/h. Form620×400,
preview820×488 are centered; fonts/equivalent icons ACCEPTED_COSMETIC.

| Region/control | Target/reference | Qt source/objectName |
| --- | --- | --- |
| Ribbon0/27/1366/105; library0/132/296/613; center299/132/1037/613; Results/Log y600 | B07 workspace; retain order, groups and columns | MainWindow/RibbonToolbar/PartsListWidget/NestingResultsWidget; unchanged by this delta |
| Layer strip1339/132/27/613 | Selected SL-R02 eight-layer strip; never revert to B07 historical ten | Existing layer controls; unchanged |
| Form373/184/620/400; header/title/Close | B06 export-current | ResultExportDialog; resultExportDialog/exportClose |
| Results selector; filename; available count; Build review preview; Cancel | Same placement and labels as B06, same three independent scopes | exportScope/exportFilename/exportBuildPreview/exportCancel |
| Preview273/140/820/488; summary288/250/790/316 | B06 export-preview; retain requested name, scope/count, per-result placements/repeats/stock/gap/tail/span/remnant/order | exportPreviewText; retained scrollable read-only area |
| Done939/591/65/27; Cancel1013/591/65/27; Close | B06 preview | exportDone/exportCancel/exportClose; close only, no write |
| NEW Export840/591/90/27 | Added left of Done; no other footer control moves | PROPOSED exportWrite in ResultExportDialog |
| Status/error/receipt in preview body | Summary shortens to254px;48px status below, same dialog bounds | PROPOSED exportWriteError/exportReceipt; no overlay on footer |
| Form error | B06 error placement; height may grow to456px for qualified source error | exportError; wrap without clipping, form controls retained |

The HTML review uses a **static draft composite**, not a rebuilt interactive
workspace or native capture: exact B07 workspace backdrop plus only the selected
SL-R02 strip at1339/132/27/613. Composition/hash is recorded in
`shell-context.png.json`. The modal is live HTML. Shell, CAD view, Craft and layer
workflows are not retested or reapproved by this fixture. Qt must retain its
existing actual shell/8-layer state; no new workspace design is proposed.

## Complete delta for review

1. Form information identifies machine-neutral CAM job. Build review preview
   still performs no write. It may internally compile missing derived paths from
   committed source/Craft; never invokes Apply/Nest/Sort/legacy Generate.
2. Successful typed per-job validation enables **Export .ltcp…** in preview;
   Done becomes secondary, retaining its position and close-only behavior.
   Optional layer suggestions stay optional; unsupported source/path fails with
   a qualified error rather than an invented default or partial export.
3. Export opens native Windows Save As (`CAM job (*.ltcp)`), seeded from the form
   basename. No additional custom product destination screen is introduced.
   The HTML chooser is explicitly a workflow illustration; its layout is excluded
   from approval and must not be copied into Qt.
4. Destination/overwrite Cancel returns to the same preview, no write or state
   mutation. Reject active editable project destination, including existing-file
   aliases, with `Choose a different destination; this is the open editable project.`
   Keep preview open for another choice. This branch is specified here; the HTML
   fixture does not implement filesystem alias checks.
5. Recheck generation/revision/operation/source/result context before begin.
   Pre-write changes disable Export and say `Context changed — reopen this dialog.`
   No stale candidate, pending New/Open or alternate export is executed.
6. While writing, Export says `Writing…`; Export/Done/Cancel/Close are disabled.
   Once atomic writing begins, the receipt describes exactly the staged bytes.
   A late receipt cannot acknowledge a newer document, trigger a pending action
   or claim a newer revision was written. Owner-safe completion is required.
7. Failure keeps preview and old destination, shows visible error and allows retry.
   Success shows destination/byte receipt and `Wrote machine-neutral CAM job`;
   no `No file written` notice remains after success. Dirty/savedRevision/project
   path/selection/checks/results remain unchanged. No machine-ready claim.
8. Ribbon/File/result context route to this same staged flow. Legacy G-code is
   not a primary CAM Export path. No new Generate/Prepare button or added workflow
   step; existing Craft controls/layout remain unchanged.

## States and function approval scope

Nine layout states: `form`, `preview` (Current), `all`, `write-error`, `success`,
`context-changed`, `unsupported`, `busy`, `unchecked`.
Five delta functions: G4-E01 preview/per-job capability; G4-E02 destination/Cancel/
path identity; G4-E03 atomic write/receipt/retry; G4-E04 context/busy/late receipt;
G4-E05 primary routes/Apply invariants. Detailed contracts are in the prepared
SPEC/FUNCTIONS. B06 filename/empty/stale errors remain inherited, not reopened.

HTML is a local simulation: receipt path/43,210bytes and counters are fixture
values, not an actual `.ltcp` file or a new numeric engine oracle. Current/All and
the unchecked branch are demonstrated; positive Checked scope, actual path
aliases, real disk/dirty/token and asynchronous lifetime require T11/T12 tests.

## T11/T12 acceptance after approval

- TDD controller candidate/write guards using existing `compileCamPaths`,
  `camPaths`, `captureProject`, `projectFilename` and typed assembler/codec/store.
  New flow API names remain implementation choices, not existing capabilities.
- Use one immutable candidate with exact token. Replace unconditional production
  rejection at the bound call site with a typed per-job report from validated
  supported producers; do not delete a guard or accept caller boolean capability.
- Build layer/persistence UI tests and meaningful path/Cancel/late-context cases;
  preserve editable project Save/Open behavior and atomic adapter.
- Final product binary expected R44 (not yet built): actual source fixture,
  Apply/Nest/Sort/Current/Checked/All/write/read-back/Cancel/errors/dirty verified.
  Visual compare dialog regions to this delta after approval; unchanged shell to
  B07/SL, unchanged Craft to B03. Same fixture/client/DPR required for full state.
- Record exact source/binary/fixture/job/image hashes and final process closure.
  Geometry tests, baseline integrity, behavior, visual and engine acceptance stay
  separate. T11/T12/M5/G4 remain OPEN until their evidence exists.
