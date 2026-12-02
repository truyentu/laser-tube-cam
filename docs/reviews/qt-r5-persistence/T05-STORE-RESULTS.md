# R5 T05 — atomic store and file transaction subgate

Historical adapter checkpoint. Subsequent controller integration and exact R42
QA are recorded in [controller results](T05-CONTROLLER-RESULTS.md) and
[final review](REVIEW.md); the unconnected-UI statements below describe 23:56 only.

Updated: **2026-11-13 23:56 +07:00**. Status: **T05 PARTIAL**. The adapter and
headless file transaction are verified; the Qt controller/File workflow is not
connected yet. G3 and G4 remain OPEN.

## Implemented and checked

- `IAtomicFileStore` / `IAtomicWrite` allow injected failure testing.
  `writeAtomically` requires a complete write and successful commit, cancels on
  failure and preserves the backend's old destination contract.
- `QtAtomicFileStore` uses `QSaveFile` with
  `setDirectWriteFallback(false)`. Unicode paths and binary contents round-trip.
  Read checks file size before allocation and keeps checking its byte cap while
  reading, including a file that grows after the initial size query.
- Qt is isolated in the `io_qt` target; core and the headless `io` target do not
  link Qt. This dedicated adapter follows Plan25's atomic-store architecture;
  no widget/controller code was changed. The historical broad include/exception
  conventions in `CODING_STANDARDS.md` predate this approved architecture and the
  existing layer/Craft exception contract. No broad legacy refactor was made.
- `saveProjectFile` verifies the snapshot matches the `DocumentState`, captures
  its generation/revision, encodes the editable project, commits the file and
  acknowledges only that exact token. A successful old-file commit cannot clean
  newer content or another generation. Receipt distinguishes committed bytes from
  acknowledgment. `readProjectFile` passes the encoded-byte limit to the store
  before decoding a complete temporary portable DTO; it does not change live state.
- A real `cam-project` was saved under an isolated `debug_output/r5-atomic-store-*`
  directory and read back with sources/Craft/results/order/stale authoring values
  equal. This is file-adapter evidence, not Qt application restart evidence.

## Verification

Final Debug build of `core_tests` and `atomic_store_tests`: exit **0**.

| Check | Result |
| --- | --- |
| Full core | **233/233 PASS** |
| Atomic store target | **7/7 PASS** |
| Focused CTest across R5/core codec/file/store | **69/69 PASS** |
| Selected baseline integrity | **11/11 PASS**, from the same stage before adapter-only edits; approved bytes untouched |

RED receipts: `r5-t05-store-red-*` observed 6 missing adapter behaviors;
`r5-t05-transaction-red-*` observed all 7 missing file-transaction behaviors.
The final real-project integration test exercises the already GREEN composition;
it does not have a separate missing-behavior RED claim.

Logs under `debug_output/`:

- `r5-t05-final-refactor-build.log` (final header split; build/tests rerun)
- `r5-t05-final-core-tests.log`
- `r5-t05-final-atomic-tests.log`
- `r5-t05-focused-ctest.log`
- [Machine-readable receipt](../../../debug_output/r5-t05-final-verification.json)

The retained tiny QA files live only in new test directories under debug_output;
tests do not delete user files or overwrite external destinations. No `cam-job`,
G-code, machine axis or hardware output was produced. Full product CTest, a new
Qt binary, actual screenshots and live desktop/restart tests were not run.

## Remaining T05 integration and resume

Read the [controller ownership audit](T05-OWNER-AUDIT.md) before Qt edits.

1. Reconcile authoring owner with `DocumentController` / `TubeDocument` and
   source recipes/assets. The existing controller still exposes a legacy workset
   and dirty boolean; the new pure-core token is not yet its authoritative clock.
2. Capture source input stamps at actual Nest/manual-result commits. Never
   generate a supposedly captured stamp retrospectively at Save. Convert legacy
   per-placement `LayerResult.partIds` to the unique source set in `CamResult`.
3. Restore geometry/assets in a temporary candidate, validate complete inventory
   before replacing the controller, and preserve stale result provenance without
   rebinding old epochs. STEP/DXF byte round-trip alone is insufficient.
4. Inject the store into controller Save/Open, bind the approved File dialog flow
   and test Cancel/pending New/Open, invalid/missing asset, failed Save and actual
   old-document preservation at the application boundary. Keep `.review.json`
   session snapshots distinct from real editable `.ltcp` files.
5. Continue T06 job DTO/preview and T07/T08 exact new binary, restart, visual and
   scoped Pillow/GDI checks. The experimental job codec remains incomplete for
   full provenance/validation and G4 remains disabled.

User-owned TubeKit PID **19852** was preserved. No GUI was launched and no desktop
input was sent. All test processes exited; no agent-created app is retained.
R41 remains the latest verified product, with its previous hash unchanged.
