# G4 Export delta — G4-EXPORT-R01-P3

2026-11-14. Screen `QT-G4-EXPORT-010`. **LAYOUT / FUNCTIONS NOT_REVIEWED.**
English en-US;1366×768/DPR1. New scope is only the G4 Export delta; B03/B06/B07/
SL-R02 approvals remain selected. This candidate does not approve product QA.

## Scope to approve

Nine modal layout states and five functions G4-E01…G4-E05. Form retains B06
Current/Checked/All, filename, Build review preview, Cancel/Close. Preview retains
B06 read-only per-result summary and Done/Cancel, adding Export .ltcp… to the
left of Done. Native destination chooser, atomic error/retry/receipt, context and
busy behaviors follow the contracts in FUNCTIONS.json and UI-DELTA.md.

Form620×400, preview820×488. Form errors may grow to620×456 for qualified text.
Preview error/success status uses48px inside the existing body and a254px
scrollable summary; footer never moves. Fonts/icons ACCEPTED_COSMETIC; missing
controls, clipping, layout and workflow drift must be fixed.

| State | Layout / behavior |
| --- | --- |
| form | Three scopes, basename, no write from Build review preview |
| preview | Current result; validated summary, Export .ltcp… / Done / Cancel |
| all | Two independently listed results; repeats/stock/order retained |
| write-error | Old file preserved, visible error and retry from same preview |
| success | Destination/bytes receipt; no No-file-written notice after success |
| context-changed | Export disabled; must reopen rather than write stale candidate |
| unsupported | Qualified source/contour error in staged form; no partial job |
| busy | Writing…; Export/Done/Cancel/Close disabled once write starts |
| unchecked | Explicit inherited error, prior result context retained |

## Function contracts

- G4-E01: Build scoped immutable preview from accepted producer/assembly validation.
  Missing derived paths may compile internally. No file, authoring commit or
  implicit Apply/Nest/Sort/legacy Generate.
- G4-E02: Export opens native Save As; cancel/overwrite cancel returns unchanged.
  Active editable project destination/aliases reject before write.
- G4-E03: Validated detached bytes → atomic store → exact-path/byte receipt.
  Failure preserves old file and offers retry. Never clears dirty/savedRevision
  or changes the editable project path. Done/Cancel close without writing.
- G4-E04: Recheck context before begin; context change requires reopening. Busy
  prevents competing actions. Late receipt cannot target a newer document or
  execute pending New/Open/Export; current operation owns its original snapshot.
- G4-E05: Ribbon/File/context use the same flow; no primary legacy G-code route
  and no added Generate/Prepare control. Existing Craft Apply/Cancel/no-op semantics
  and layout remain unchanged; technical T07 tests are separate evidence.

## Provenance and explicit limits

The static backdrop is a **draft composite** of approved B07 workspace and selected
SL-R02 eight-layer strip. `shell-context.png.json` records the exact crop and hash.
The modal is rendered HTML. This does not simulate the whole workspace, actual
CAD, new Craft interaction or native TubeKit. Shell/strip geometry is not offered
for new approval. B06 target screenshots are the modal references; manual pages
73–75 and B03/SL images are supporting/context references.

Native Windows chooser layout is OS-managed and **excluded from layout approval**.
Clicking Export in the live HTML opens a labeled workflow illustration only;
Qt must use the native chooser instead. The HTML never writes/downloads files,
connects to a machine or calls a solver. Success path/43,210bytes are sample
receipt values. Counters shown only by QA mode are review instrumentation, not
product UI or real DocumentState measurements.

Positive Checked scope, current-project path/alias guard, overwrite Cancel,
real file/dirty/token guards, worker ownership/late receipt and route integration
are contracts to implement and test in T11/T12. They are not proven by this HTML.
T10 real atomic tests remain separate; no Qt source/build/launch in this review.

After approval, preserve this exact snapshot, record the decision and select the
scoped delta without replacing any frozen B06/B07 package. Then execute T11 TDD
and T12 exact-final-binary behavior/visual/engine/process QA before closing G4.
