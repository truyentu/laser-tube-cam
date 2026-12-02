# TubeKit → project UI, English target

Current milestone (2026-11-09): B01 R01-P2 English HTML is prepared and browser-checked. Start at [OPEN-REVIEW.html](../OPEN-REVIEW.html); current candidates are linked by [APPROVALS.md](APPROVALS.md), with both UI/functions NOT_REVIEWED and no active baseline. Six target states and 12 function contracts are packaged; Circle dimensions/error are PROPOSED. See [final QA](drafts/tubekit/B01/REVIEW-QA.md). Sections below retain the intake method and chronological observations; earlier “no HTML” statements describe those earlier steps.

Roadmap tổng và thứ tự milestone: [ROADMAP-tubekit-inspire.md](ROADMAP-tubekit-inspire.md). File này giữ quy trình phối hợp nguồn, English contract và lịch sử khảo sát; scope/action matrix đợt đầu ở [BATCH-01-EVIDENCE.md](ui-reference/tubekit/BATCH-01-EVIDENCE.md).

## User requirement and current evidence

The user installed and opened C:/RayToolSoftWare/TubeKit and explicitly requires the inspired product UI to be English. English is already a requirement; it does not need a second approval. Layout, detailed wording and function behavior remain NOT_REVIEWED.

Read-only inspection confirms TubeKit.exe version 2.0.0.53437. The user's attached screenshot was actually viewed and shows an empty main window: ribbon across the top, part-entry actions on the left, black central viewport, layer colors on the right and nesting results below. This attachment is not yet a project-local source file; do not invent a path/hash for it or freeze it as if it were captured locally.

Two installed XML resources contain 2,327 and 987 resource entries with nonempty en-US strings. Entries include duplicates and inconsistent English wording; they do not establish that there are that many distinct UI controls/functions. Source hashes, observed version and desktop limitations are recorded in [SOURCE_INVENTORY.json](ui-reference/tubekit/SOURCE_INVENTORY.json). A selected set of raw resource matches and proposed target wording is in [GLOSSARY.en-US.json](ui-reference/tubekit/GLOSSARY.en-US.json).

## How to cover an incomplete manual

Use three complementary sources for each screen/state/action:

1. Running application: actual layout, navigation, selected/unavailable states, dialogs and visible results for the recorded build/profile. Capture a screenshot before and after each relevant action and record a short reproducible action sequence.
2. Manual: field meanings, units, conditions and intended workflow. Associate physical PDF page and printed label after locating and viewing that page. Treat edition differences explicitly.
3. Installed language resources: original Chinese/English labels and validation messages. Use these to locate terminology and candidate dialogs, then confirm their actual UI context. An XML label does not prove a control is reachable or enabled.

Missing behavior remains OPEN. Mark a target adaptation PROPOSED. Keep source observation and target design approval separate. A successful screenshot/demo does not approve the target.

## English UI contract

- Target UI labels, menus, dialogs, tooltips, validation messages, status text and units use consistent English. Conversation and explanatory review notes may remain Vietnamese.
- Keep original source text and source-resource identity in the evidence/glossary, outside the product UI.
- Use the installed en-US wording as evidence, then normalize terminology for the project. For example, the source contains Microjoint / Micro Connect / Micro Joint and Nest / Layout; select one target term per meaning after checking context.
- The glossary's proposed wording is not an approval or proof of behavior. Check ambiguous terms such as stair-railing breakdown and wrapping parts against the actual dialogs/manual.
- Check English layout with real text lengths. Do not assume that replacing Chinese captions leaves ribbon and dialog geometry usable.
- A Chinese source screenshot can sit beside an English target draft. Changing the reference application's language is optional and should be done through a supported UI if needed, rather than editing its installed configuration to obtain a screenshot.

## Work in small review batches

| Batch | Candidate scope | Evidence work before HTML |
| --- | --- | --- |
| TK-MAIN-001 | Empty / loaded / selected main workspace | Capture source states, inventory ribbon/parts/layers/results, check enabled-state conditions |
| TK-PART-001 | Add Standard Part, beginning with one simple tube profile | Open actual dialog; inspect fields, units, preview, valid/invalid input, OK/Cancel and resulting part |
| TK-IMPORT-001 | Import Parts | Inspect file picker, import options, preview, supported formats, failure/cancel and part-list result |
| TK-CRAFT-001 | One craft at a time: Lead, Compensation, Microjoints | Inspect selection rules, parameter dialog, apply/cancel and visible contour changes |
| TK-NEST-001 | Nesting and result interaction | Inspect quantity/stock inputs, nesting options, result list and editing |
| TK-ORDER-001 | Sorting, simulation, export/save | Record state transitions and data effects using a local fixture |

These are proposed design-scope IDs, not approved screens or a claim that their complete source behavior has been inspected. The first useful review combines TK-MAIN-001 empty state with the first verified TK-PART-001 dialog. Use fixture files and retain the existing manual workflow/CAM–Machine separation; the project's primary output remains .ltcp per ADR-003.

## Concrete review and implementation path

After each source batch is inspected, build an English HTML draft with its function/data map. Compare source images beside the actual HTML/rendered target; include relevant popup, confirmation/cancel and error states. Capture and visually inspect the draft at the project target viewport. Record intentional adaptations and unresolved semantics.

Prepare the exact relocatable review snapshot before presenting final approval. The user may approve layout and identified functions separately. Freeze only that scope in a new approved baseline, selected by one project registry. Introduce that registry when the first real project review is created; the isolated TEACH01 skill test is not this project's product baseline.

Implementation consumes the active approved SPEC/images/functions and preserves open dependencies. Do not jump directly from the source screenshot to Qt/product changes. Source functionality and target feature availability must be represented honestly.

## Current desktop limitation and next check

Computer Use found the running window. Native image capture failed twice, including once after refreshing the window selection and activating it. Accessibility inspection reported that TubeKit has higher Windows integrity than the helper and returned only the title bar. This establishes the accessibility restriction; it does not prove the screenshot timeout has the same cause.

The user has been asked to try reopening TubeKit under ordinary user privileges, if the application permits that, after saving any work. Then rediscover the window and test screenshot/accessibility again. Do not change Windows security settings or assume the helper has gained access. If normal launch is not supported, use user-provided captures/recordings and manuals for source inspection until a permitted desktop capture/control route is available. Current menu/popup behavior remains unverified.

### Follow-up: actual token and shortcut inspection

The user reports launching normally under an administrator account. Read-only token queries establish that the reopened TubeKit process (PID 10732 at observation) is Elevated=true, elevation type Full, integrity High. Its Explorer launcher (PID 6484) is Elevated=false, Limited, Medium. The EXE contains an asInvoker requestedExecutionLevel entry. The desktop shortcut C:/Users/Public/Desktop/TubeKit.lnk targets that EXE and has the RunAs flag (0x2000) set. No compatibility-layer value for the exact EXE path was found in the checked current-user/local-machine Layers keys.

The shortcut flag is a concrete candidate for why ordinary-looking desktop launches still elevate. Confirm with a normal direct EXE launch after the user saves/closes the existing instance; do not assert that this has already been tested or fixed. Administrator group membership alone is not the same as process elevation. Keep the capture timeout as a separate issue until a new screenshot succeeds. Diagnostic code/results are under debug_output/tubekit-access-diagnostics/. No shortcut, account, registry, manifest, UAC or helper privilege setting was modified.

### Follow-up: direct EXE launch verified

The user reports double-clicking TubeKit.exe directly with no UAC prompt. Two read-only token queries in this follow-up confirm TubeKit PID 18384 is Elevated=false, elevation type Limited, integrity Medium (RID 8192). The previous higher-integrity accessibility restriction is resolved for this instance. This supports the shortcut RunAs flag as the earlier elevation trigger without modifying that shortcut or Windows settings.

Computer Use initially reported that the returned main window was minimized. After activation and a refreshed window binding, main-window accessibility succeeds and exposes part-entry buttons, disabled part operations, ribbon/menu entries, layer buttons and result-table headers. These are accessibility observations, not a claim that every menu has been opened or every entry is visibly enabled.

Native screenshot capture still returns `window capture timed out: timed out waiting on channel`, including one retry after refreshing selection and activating the window. Clicking the currently observed Add Standard Part element fails with `coordinate input geometry is unavailable`. Reobservation returns only the main window with log focus; no standard-part dialog or input result was verified. Stop retrying this capture/input route for this session; do not use stale coordinates or alter security settings. Continue with user-provided captures and manual images for source geometry and dialogs, alongside the live accessibility inventory and English resources.

Live evidence is in `ui-reference/tubekit/evidence/live-session-20261109/`: `SESSION.json`, `TK-MAIN-001-empty.accessibility.json` and `TK-MAIN-001-after-input-failure.accessibility.json`. Token evidence is `../debug_output/tubekit-access-diagnostics/tokens-after-direct-exe.json`. No new screenshot exists. Target scopes remain NOT_REVIEWED.

### Latest steering: manual-first understanding

The user has supplied an English main-window screenshot with Standard part already open and states Add works normally. This resolves the source chooser's visual availability: Circle, Square, Rectangle, Ellipse, Stadium shape and Cancel are actually visible. The attachment has no local source path/hash. Agent input/capture failures remain tool limitations; do not diagnose the app as broken or claim successful agent interaction.

At the user's request, first read the manual before drafting. The study read all 77 pages of extracted text and inspected 18 full-page images; see [manual workflow study](research-tubekit-manual-workflow-2026-11-09.md). Use its object/state distinctions and source page map for subsequent HTML. Manual revision is still not matched to build 2.0.0.53437. The initial chooser is now understood from both manual and user image; dimensions/validation after profile selection remain OPEN. No draft, implementation, design approval or new baseline was created during this study.

### Combined manual/app workflow and first review scope

Concrete source/action/state mapping and review deliverables are now in [BATCH-01-EVIDENCE.md](ui-reference/tubekit/BATCH-01-EVIDENCE.md). Read-only inspection of the currently open English Standard part popup succeeded and saved `ui-reference/tubekit/evidence/live-session-20261109/TK-PART-001-chooser-en.accessibility.json`. It confirms the five profile labels and Cancel, matching the user image/manual page 13; no click, profile selection or part creation was performed. Technical tab names in accessibility are not evidence of reachable wizard steps.

The proposed first review covers main empty, profile chooser and clearly marked loaded/selected fixtures at the existing 1366 x 768 target. Post-profile dimensions remain OPEN or explicitly PROPOSED if drafted as a target adaptation. Then grow through one repeatable round-tube fixture into Craft, Nest, Sort/Simulation and Export. This entry documents the method and scope; no HTML draft or product code has been created in this planning turn, and target scopes remain NOT_REVIEWED.

### B01 authoring and direct-control follow-up

At the user's direction, the agent attempted Circle directly from refreshed chooser accessibility: coordinate-input geometry unavailable. Reobserved then sent Tab successfully, focusing Cancel without activating it. Alternate native inventory returned native pipe unavailable. No OEM dimensions or creation was observed, and no app/security configuration was changed.

B01 now contains empty/chooser/proposed dimensions/error/loaded/selected states, local fixture interactions, source/native-image viewers and scoped function maps. Two immutable R01-P2 snapshots are current; the registry and root entry point to them. Final integrity/link/browser evidence is in REVIEW-QA.md. English source attachments still lack local files; manual PDF5 remains context only and PDF13 establishes chooser only. Implementation remains NOT_STARTED; explicit scope approval is still pending.
