# Settings / Layers V1 — SL-R02-P1 exact review scope

Screen `TK-LAYERS-008`; baseline candidate `TK-LAYERS-008-SL-R02-P1`. **UI / FUNCTIONS NOT_REVIEWED.** English en-US, 1366×768. User authorized HTML authoring on 2026-11-10; that is not design approval. Eight fixed layers are the existing product choice.

## Review scope

17 named states and four functions SL-01…SL-04. `REVIEW.html` compares actual rendered screenshots with contextual manual/native evidence; the live prototype uses local fixtures. Only this Settings/Layers delta is presented for new approval. The shell inherits selected B07 assets and structure; only the listed Settings/Layers delta is new. Supporting Create/Import/Nest/export/playback/snapshot commands illustrate fixture boundaries; other retained B07 controls show a scope notice. This fixture does not replace full B01–B07 functionality.

| Function | Concrete behavior for review |
| --- | --- |
| SL-01 Project layers | One editor from the titlebar Project layers entry. Stage the whole 8-row catalogue, switch rows without losing drafts, validate and Apply atomically. Name/color are metadata; L1/L8 protected roles keep their intents. Cancel/close/Escape discard all draft rows. |
| SL-02 Assign layer | Separate explicit Process → Assign layer action, current source part only. Selected/all-current-part scope, All/Cutoff/Hole/Mark filter, target L1 independent of active swatch, before/Mixed and matching/changed counts. Apply only differing refs; no part/result/epoch confusion. |
| SL-03 Preview suggestions | Optional mm/min, W, ms in the same editor. Complete finite en-US numeric values; blank is unset. Feed/power >0, pierce ≥0. Engrave has no piercing. Missing fields or unverified real engine capability keep preview unavailable. |
| SL-04 Ownership / view | Swatches change active view only. Project units mm/deg and English are read-only in V1. Editor remains inspectable for result/empty context. Dirty New/Open use Save/Discard/Cancel; no staged edits survive a destination. |

Full rules and SL-A01…A24 acceptance definitions are preserved in `CONTRACT.md`; `FUNCTIONS.json` pins the four function contracts. This SPEC narrows layout approval to the listed states. Unchanged approved workflows remain selected by the project registry.

## State inventory

| State ID | Review focus |
| --- | --- |
| SL-workspace | Eight view-only swatches; source selection versus checks; separate Settings/Assign entries |
| SL-empty | Empty library; Assign unavailable; Settings available |
| SL-editor | Catalogue, stable slot labels, protected roles and no-op Apply |
| SL-metadata | Staged name/color change; zero affected parts/results |
| SL-invalid | Invalid field, error message and no partial commit |
| SL-assign | Selected source contour; one matching/changed; affected/locked counts |
| SL-all | All current-part contours + Hole filter |
| SL-mixed | Mixed prior layers; 3 matching / 2 changing |
| SL-no-selection | Zero matching; Apply disabled |
| SL-suggestions | Valid fixture values with explicit 0 ms; capability still unavailable |
| SL-intent | Intent change clears all staged suggestions; affected counts before Apply |
| SL-engrave | Protected Mark/Engrave role, disabled/unset pierce time |
| SL-result | Settings inspect from result; Assign unavailable behind modal |
| SL-stale | Assignment keeps locked/unlocked rows and order; stale Nest lock guard |
| SL-import | Recognized default and explicit source→target mapping proposal |
| SL-import-blocked | Mixed segment mapping blocks import, including recognition OFF |
| SL-dirty | Save snapshot / Discard / Cancel boundary |

## Data and revision contract

Project owns catalogue and contour bindings; workspace owns current/checked/selected/active view; dialogs own drafts. Stable refs include PartId, topology epoch and local contour ID. pA/c1 and pB/c1 deliberately share a local ID to expose identity mistakes.

Name/color-only Apply increments content once and refreshes display metadata without geometric staleness. Assignment increments current-part aggregate Craft revision once. Intent/suggestions increment each referencing part once, even across multiple changed rows. Affected results retain IDs, locks, placements and committed order while acquiring explicit stale reasons. Suggestions-only edits conservatively stale Nest too; no extra processRevision is introduced. No automatic Craft/Nest/Sort is run. Unused-layer edits affect no part/result revision.

Initial/Create cut contours use L1 regardless of swatch. Import marking OFF maps new contours to L1; ON uses verified Mark→L8/Cut→L1 unless supported explicit mapping overrides it. Unknown source keys require explicit fallback acknowledgment. Unknown target IDs and mixed segment mapping reject atomically. Missing reader capability disables recognition and does not claim preserved mapping.

Snapshot is deep-copy memory in this tab, lost on reload. It retains catalogue/bindings/unset vs 0/revisions/stale/locks/order; load clears transient checks/selection, resets view L1 and revalidates structure before replacing. It is not `.ltcp` serialization. Dirty Open captures the intended destination snapshot before saving the current document.

## Evidence and deliberate differences

`SOURCE-NOTES.md` identifies actual inspected images. Native Settings 04 is preferences; Layer config 09 is feature→layer mapping. Neither is the proposed catalogue/suggestions editor. Manual 55/56 describes per-segment layer/process technology. V1 uses whole contours, with mixed-segment import rejected. Manual 13 describes marking recognition, without validating our complete mapping table semantics.

The selected B07 target workspace informs hierarchy and view-only swatches. Moving from 10 to 8 swatches is an intentional new delta, not an edit to B07. L1/L8 initial roles, editable metadata, explicit Assign, suggestions and invalidation are target proposals. Fixture values (e.g. 1200 mm/min, 500 W, 0 ms) are examples, not machine defaults or tested limits.

## Verification and fidelity boundaries

FINAL-QA/QA-SUMMARY separate model, browser, pointer, visual and integrity results. FIDELITY.md/json and FIDELITY.html compare exact B07 and actual R02 render; AUTHORING-PLAN.md maps inherited regions and explicit deltas. QT-FIDELITY-MAP.md maps existing Qt source/widgets and the required per-slice actual-capture gate. Shell PASS is not whole-state/native parity or new approval. Supporting workflows remain governed by selected baselines.

17selected1366×768images were opened. CSS is scoped to new dialogs. Technical injections are in review-tools.html; no fixture toolbar is inserted into target ribbon/workflow. No Qt/src edits, build or native capture.

## OPEN / deferred / excluded

Native selected-contour assignment, native recipe editor/cardinality/metadata editing, changed-value rollback/persistence and source edition/build match remain OPEN. Target approval will not prove native parity.

Qt upgrade is not implemented here. Future handoff must reconcile existing model/controller/Qt bindings with the selected baselines and these newly reviewed rules. Real engine power W versus legacy W/% ambiguity, missing capabilities, technical G0/version/assets, and ADR-002 normal/arc production gates remain open. No real CAD reader, topology/segment editing, solver, disk codec, G-code, machine recipe, controller or hardware behavior is validated by this package.

Dynamic add/delete/reorder layers, per-layer visibility controls, editable units/language, tolerance/machine configuration, recipe libraries and optimized preview-only revision paths are deferred. B03 kerf/lead/etc remain in their approved forms, without duplicate editors here.
