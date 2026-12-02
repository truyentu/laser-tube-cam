# T11 — session workflow and approved dirty prompt

## Authority correction and actual behavior finding

Verified continuation: DirtyOpenPinsDestinationBeforeSavingTheCurrentDocument
passed after its recorded RED in t11-green-shortcut-red-tests.log and both fresh
workflow runs (final-workflow-tests.log14/14, final2-workflow-tests.log17/17).
The latter includes three existing Craft controller/dialog regressions. These
receipts are pinned to their build sequence; final desktop remains pending.

Dirty Open RED observed in `t11-open-red-tests.log`: Open offered the wrong
filename and restored demand2 instead of1. Implemented a copied destination/name
captured before dirty Save, owned by ProjectSessionFlow and copied again into the
Open dialog closure; restore still validates its token/snapshot. Current Save
retention remains independently available. Build `t11-open-green-build.log` is
active; GREEN/final-hash evidence still pending. The SL-R02 dirty presentation has
been restored in source. Save/Open backdrop now matches their selected B06 modal
region (candidate-save PNG showed a missing backdrop).

The B06-only dirty-layout finding below is **SUPERSEDED**, not an approved delta.
Opened selected SL-R02 `qa/screens-r02/dirty.png` next: its later, explicitly
approved Settings/Layers boundary is554×234, exactly the earlier product layout.
Restore that LayerDialog presentation. B06 file workflow semantics still apply;
there is no authority to replace the newer SL visual delta with the older B06
prompt. The temporary430×266 candidate is not final acceptance.

SL-R02 SPEC additionally says: "Dirty Open captures the intended destination
snapshot before saving the current document." Code currently stores just a
Destination enum and calls showOpen after retainSnapshot has replaced the only
retained slot. It can therefore offer/open the just-saved current document rather
than the original destination. Add DirtyOpenPinsDestinationBeforeSavingTheCurrentDocument
regression, observe RED, then pin a copied destination/name at requestOpen and
restore that captured target only after validation. Saving the current document
must retain its own snapshot independently. Cancel clears the pending target.
No disk persistence or new project-selection mechanism is introduced.

Candidate2 integrated MainWindow coverage12/12 passed (10 WorkflowUi plus two
existing dirty tests); this does not test the newly identified Dirty Open branch.
The new focused regression and final captures/desktop timeline remain pending.

## Superseded B06-only visual audit (preserved history)

2026-11-13. Observed R40 candidate SHA256
`d1efc5d9a4043842dbda3695b89778734d32977d11f1d19f8ba19d25562ba8a0`,
`debug_output/qt-workspace-r02/workflow-r40-candidate-dirty-a01/client.png`
and exact B06 `screens/dirty.png`, both opened at1366×768/DPR1.

The actual prompt inherits the Settings/Layers554×234 layout, including a large
blue heading and three footer actions. B06 approves a430×266 compact file dialog
with title/close, header, a body Discard action, and Save/Cancel footer. This is a
layout/control placement defect, not a font finding. Replace only the private
DirtyProjectDialog presentation in ProjectSessionFlow.cpp; preserve result codes,
objectNames, Save/Discard/Cancel state machine, session-memory scope and pending
destination cancellation. Close/Escape follow Cancel. Save/Open dialogs retain
their B06 geometry. No disk persistence or user-file operation is introduced.

Candidate F-C source demand was3 in the controller but the capture-only card had
not been refreshed after programmatic setPartDemand; it still displayed1. Refresh
the fixture card from the real document before capture. Do not claim this image
matches full B06 context; its wrong prompt is sufficient regional failure evidence.

Existing meaningful session tests cover pending destination, Cancel, invalid names,
restore validation/deep copy and checks reset. Add a real MainWindow integrated
Create/Layers/Craft/Nest/Manual/selected-review/Export/snapshot/stale/New/Open test
to verify that the newly joined UI resets transient playback and retains sources,
Craft/revisions/order/accounting. It is coverage of existing supported behavior,
not a missing engine regression. Capture recapture and final desktop timeline are
still pending; historical R39C receipts cannot replace final-hash QA.
