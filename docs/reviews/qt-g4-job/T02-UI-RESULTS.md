# T02 — Export UI delta review-ready

2026-11-14. **APPROVED / FROZEN**. T11 in progress; T12 and G4 remain OPEN.

Exact candidate: **G4-EXPORT-R01-P3**, screen `QT-G4-EXPORT-010`.
[Review source↔draft](../../drafts/qt-g4-export/review/G4-EXPORT-R01-P3/REVIEW.html),
[SPEC](../../drafts/qt-g4-export/review/G4-EXPORT-R01-P3/SPEC.md),
[functions](../../drafts/qt-g4-export/review/G4-EXPORT-R01-P3/FUNCTIONS.json),
[snapshot](../../drafts/qt-g4-export/review/G4-EXPORT-R01-P3/REVIEW_SNAPSHOT.json).
User explicitly replied “Duyệt 9 states và 5 contracts, tiếp tục T11–T12”.
[Decision](../../approval-decisions/2026-11-14-g4-export-r01-p3.json) approves all
nine states/five contracts. Registry selects the new scoped
[baseline](../../approved/QT-G4-EXPORT-010/G4-EXPORT-R01-P3/BASELINE.json).
Historical NOT_REVIEWED in the immutable snapshot remains unchanged.

## What is ready

Read selected B03/B06/B07/SL baselines; opened reference PNGs and manual73–75
text/full PNGs. Pinned four manifests and13 source files, plus technical contract
and decision. [UI-DELTA](UI-DELTA.md) maps exact regions/control coordinates to Qt
widgets and separates the proposed adaptation from approved/native source facts.

The new flow retains B06 form/preview/Done/Cancel and adds Export .ltcp… left of
Done, native Save As, atomic error/retry/receipt and context/busy states. Craft
layout/Apply remain unchanged. It adds no Generate/Prepare step and no implicit
Apply/Nest/Sort/legacy pipeline. The chooser in HTML is explicitly an illustration;
its layout is excluded from approval. The backdrop is an explicitly labeled static
B07 composite with only the selected SL eight-layer strip; no shell redesign.

Prepared package:54 listed artifacts plus generated REVIEW.html, REVIEW_DATA.json
and FUNCTIONS.json; REVIEW_SNAPSHOT.json pins57 artifacts and19 source inputs.
P1/P2 remain immutable superseded snapshots: P2 clarified action/assertion counts;
P3 fixes the viewer's package title. Final product HTML/CSS/JS, images and function
contracts are identical across these packaging revisions. Only P3 is presented.

## Verification actually performed

- Final nine layout state PNGs opened: form, Current preview, All, write-error,
  success, context-changed, unsupported, busy, unchecked. No missing modal control,
  clipped footer or accidental overlap found. Font/equivalent icon differences
  remain ACCEPTED_COSMETIC. Proposed differences still require the user decision.
- Five interaction endpoint PNGs opened: destination Cancel, confirmation,
  invalid+Cancel, failure+retry and Done without write.
- **50/50 browser action/assertion checks PASS:**16 final layout checks +34
  interaction checks. Repeated state captures are not additional coverage.
  No broken images/browser errors/outer-page overflow in those selected reports.
- P2 packaged viewer/prototype smoke:25/25 checks PASS; two viewer PNGs and one
  packaged-interaction PNG opened. Product-byte/function/image identity checked
  against P3; these remain supporting evidence, not additional scenario coverage.
- Final P3 viewer:9/9 checks PASS for exact title, state selection, function
  selection and open-items navigation; full-page screenshot opened. Both source
  and draft images load; native-size image links remain available. Viewer vertical
  scrolling is intentional and distinct from the fixed-size product fixture.
- Read-only selected-baseline verification:11/11 PASS. Snapshot/artifact/source
  hashes, source-copy pins, T10 preserved inputs and final process inventory are
  recorded in [T02-UI-EVIDENCE.json](T02-UI-EVIDENCE.json).

Raw reports: mutable draft `R01/CAPTURE-REPORT-v3.json` and `CAPTURE-REPORT.json`;
prepared copies are pinned. Final viewer:
[PNG](../../../debug_output/g4-ui-delta-package-qa-p3/viewer-success.png) /
[report](../../../debug_output/g4-ui-delta-package-qa-p3/viewer-success.png.json).
[Draft visual notes](../../drafts/qt-g4-export/review/G4-EXPORT-R01-P3/VISUAL-QA.md).

## Limits and next action

qa-v2 retains the superseded ten-layer backdrop; it is modal interaction evidence
only. Final layout images are packaged screens-v3 with eight layers. HTML counters,
path/43,210byte receipt, busy and error states are simulations, not actual files,
DocumentState or native TubeKit/Qt behavior. Positive Checked, actual overwrite
Cancel, editable-project aliases, real token races/owner lifetime and dirty/path
isolation require T11/T12. Existing T10 disk tests are separate historical evidence.

No Qt source edit/build/launch, production fence change, real output, native
TubeKit input, full-workspace parity or hardware acceptance in T02. User TubeKit
and user Chrome remain untouched; helper-created headless browsers exited.
No agents/worktree/commit/deletion/install/security/provider/installed-skill edits.
Disk is low (about0.7GiB at final inventory); recheck before T11/T12 build and
reuse the existing build tree. Do not delete files without the required authority.

After explicit scoped UI decision: freeze exact P3 and verify registry, execute
T11 TDD/bind immutable candidate and typed per-job resolver, then T12 final binary
Apply/Export/read-back/Cancel/errors/dirty/visual/engine/process QA. Technical G4
approval already stands; contract§8 explicitly requires this delta review before
binding because B06 is no-write. M2–M4 remain GREEN; M5 and G4 remain OPEN.
