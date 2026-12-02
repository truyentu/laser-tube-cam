# T11 — Qt Apply/Export GREEN; T12/M5 scoped QA complete

Final checkpoint2026-11-14: [REVIEW.md](REVIEW.md), [EVIDENCE.json](EVIDENCE.json),
[visual](VISUAL-QA.md), [desktop](DESKTOP.md). Exact final R44 SHA256
`6E1ED6D98838CB7290AC5FB34F19553BF8E3728EF3F4E667FC571CDA0DAF9869`.
Focused22/22 PASS again after resume. Full634/634 precedes final explanatory-copy
edit; affected96/96 after that final build. All d01 captures/engine and three
`desktop-*-final-a01` runs use this final hash. No live build/session/pending input.
M5 GREEN / G4 implementation REVIEW_READY; user acceptance remains pending.
All QA processes closed; user TubeKit untouched. Full workspace/native limits
are explicit in final review. The old hash/session pointers below are HISTORY.

## Historical implementation/TDD handoff (superseded pointers)

# T11 — Qt Apply/Export binding (GREEN; T12 final QA in progress)

## Latest verified checkpoint — 2026-11-14

T11 focused CTest **22/22 PASS**; full rebuilt regression **634/634 PASS**
(`debug_output/g4-t12-final-ctest-a02.log`, JUnit alongside). Final R44 SHA256
`8EEC8B5DBE7085BF4A22B9B4712175AA195F234D9215E4FAD38892CA3D8DE980`.
All-target build and final product build exit0. No source edits after those builds.

T12 found and reproduced two extra runtime RED regressions: a long receipt clipped
the byte line, and an already-dirty revision change did not immediately disable
Export. Receipt now has accessible scrolling inside the original48px region;
markDirty emits documentChanged after its revision update. Both GREEN in22/22 and
634/634. Earlier b01 screenshots/failure receipts are retained as superseded.

Current execution: unified session **77645**, sequential final captures
`debug_output/g4_t12_final_captures.py c01`. Each state must use the exact hash
above; inspect RUN.json/logs before continuing. Do not start a concurrent desktop
session while app-owned captures run. Form/preview/all/unchecked/unsupported c01
images opened; remaining state inspection and real engine run follow.
Desktop Save As/Cancel/overwrite is still pending. The opt-in desktop driver now
saves its own editable fixture before input and records unchanged state plus strict
job read-back on dialog finish, so normal app Close does not discard unsaved data.
Native CUA/@oai/sky initialization still fails with kernel-assets os error3;
authorized exact-R44 Pillow/GDI remains the desktop route. G4/M5 OPEN pending T12.

The sections below retain earlier T11 history; their pending/build pointers are
superseded by this latest checkpoint.

Updated 2026-11-14. Authority: user approved all nine states and five contracts
of G4-EXPORT-R01-P3; registry and decision remain the approval authority.

## Observed TDD

- Initial compile RED: JobExportFlow API absent, then runtime stub RED 10/10.
- First implementation 9/10; one test incorrectly assumed New generates a
  different persisted project ID. Existing runtime uses generation to distinguish
  instances. Corrected the oracle to generation plus old/new diameter; no product
  identity behavior changed.
- Edge suite 15/16; File menu had not yet been routed to the staged flow.
- Controller destruction during store reproduced an access violation in a
  separate RED test. Added QPointer checks after the atomic call before touching
  dialog/controller; no receipt is delivered to a destroyed owner.
- Current focused run 17/17 PASS, log
  `debug_output/g4-t11-final-focused-a01.log`. This precedes the three extra
  inline-review regressions added for qualified missing-path errors, rejected
  competing preview ownership and the displayed manual order.
- Affected layer suite 109/110 before the test contract migration. Its one
  failing test still expected the old unconditional RequiredCapabilityMissing
  notice. Updated assertions to the approved write-enabled typed preview, kept
  name/scope/result selection/no-write/dirty/revision assertions, added actual
  validated cache and no legacy toolpaths. Rerun pending.

## Implementation under verification

`JobExportFlow` stages a detached const job from accepted sources, scoped Results
and validated chart paths. `assembleCamJob` and strict codec validation gate
per-job capabilities; no caller boolean releases unsupported paths. Existing
legacy production/experimental guards remain in their original modules.

Destination identity uses normalized paths and filesystem equivalence for
existing aliases. Context/operation/source stamps are rechecked before begin.
Atomic write owns its original snapshot and never acknowledges project Save.
Dialog preserves scope/name/Done/Cancel/Close; native chooser owns overwrite;
busy disables exits; error retains preview and retry; success displays exact
path/bytes. File menu/ribbon/context share staged Export; legacy G-code remains
explicitly separate. No new Generate/Prepare control or implicit Apply/Nest/Sort.

## Remaining / running

- Finalize the three review regressions after observing runtime RED.
- Build/test the final source. Build chain currently targets layer_ui_tests,
  persistence_ui_tests and laser-tube-cam-ui with R44 output name; no concurrent
  build should be started until it exits. Log
  `debug_output/g4-t12-r44-build-a01.log`, unified exec session 39972.
- T12 real-source final-binary export/read-back, desktop/native chooser Cancel,
  overwrite/error, scoped actual-vs-approved visual, source/job/binary hashes
  and process closure remain. G4 and full R5 OPEN.

## Tool boundary

CUA failed to initialize twice around one reset with `failed to write kernel
assets: The system cannot find the path specified (os error 3)`. No CUA input.
Native UNVERIFIED; use existing authorized Qt/Pillow/GDI helper, now explicitly
scoped to R44. Selector runtime RED then 32/32 data-only helper checks PASS.
Pillow13 runtime: `C:/Users/admin/.agents/skills/inspire/.runtime/python/python.exe`.
User TubeKit PID19852 remains untouched. Baseline verify12 packages PASS.
