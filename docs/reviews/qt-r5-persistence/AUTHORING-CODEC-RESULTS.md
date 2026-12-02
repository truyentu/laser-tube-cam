# R5 — authoring foundation and editable-project codec

Updated: **2026-11-13 23:34 +07:00**. This supersedes the 22:47 bootstrap findings
for the code completed here; it does not close Qt disk persistence or G4.
Subsequent [T05 adapter/transaction results](T05-STORE-RESULTS.md) add verified
atomic file storage; controller integration and final Qt/restart QA remain OPEN.

| Gate | Actual status |
| --- | --- |
| T03 value-only authoring / document state | GREEN |
| T04 editable `cam-project` codec | GREEN |
| Complete `cam-job` provenance / producer validation | OPEN; existing transport is an experimental fixture only |
| T05 Qt atomic Save/Open / restart | OPEN, not implemented |
| T06 Current/Checked/All job DTO / offset-once | OPEN |
| T07/T08 final Qt binary / visual / desktop QA | OPEN |
| G3 / G4 | OPEN; production output remains disabled |

## Implemented

- Replaced the second, incompatible layer catalogue with the existing eight
  `defaultLayers()` identities, labels, palette and suggestions.
- Added profile length/wall/seam/end recipe; parametric / STEP / DXF source
  recipe and asset binding; import/wrap/tiling values; parametric holes; contour
  enabled/layer state; the existing full Craft state and retained requests.
- Results now retain stock/repeats, placements, input stamps with captured
  contour inventory, layer revision, section/engine provenance and complete
  `(placementId, partId, epoch, localId)` order. Stale topology/section is kept
  as captured data; it is never rebound to current same-numbered contours.
- Added profile/source/Craft/reference/order/stock-span validation, stable UTF-8
  IDs and a checked project-owned ID cursor. Metadata includes creation and
  modification strings. Numeric geometry checks use the existing core tolerance.
- Removed mutable access to `DocumentState::project()`. Candidate commits validate
  first, reject stale tokens, recognize no-ops and check revision exhaustion before
  replacement. New/Open validate and check generation before replacement. Save
  acknowledgment accepts only its exact generation/revision token.
- Added shared typed authoring field lists for strict read/write; integer and
  boolean coercion is rejected. Unknown authoring fields are rejected in favor of
  the explicit optional `extensions` map, retained semantically as opaque JSON.
- Added streaming duplicate-key, depth, node, collection and aggregate-budget
  checks before the DOM; Base64 size/canonical padding is checked before decoded
  allocation. Asset digests are mandatory on read, verified against embedded
  bytes, and imported source bindings require the correct asset/media type.
- Invalid/missing resume context falls back to neutral context without changing
  content. JSON pointer tokens are escaped. The explicit G0 minimal empty
  envelope remains valid: absent auxiliary metadata has neutral defaults, and
  `layers: []` initializes the authoritative catalogue only for an empty project.
  Canonical Save emits the full eight rows and metadata.
- Reconciled the production fence name to `RequiredCapabilityMissing`.

## Verification receipts

Final Debug `core_tests` build exit **0**, compiler diagnostics **0**.
Focused R5 **55/55 PASS**; full core **226/226 PASS**. Selected baseline integrity
**11/11 PASS**. Scoped `git diff --check` exits 0; Git reports only existing
LF/CRLF conversion notices, not whitespace errors.

- [Machine-readable receipt](../../../debug_output/r5-authoring-final-verification.json)
- `debug_output/r5-t04-final-build.log`
- `debug_output/r5-t04-final-focused.log`
- `debug_output/r5-t04-final-core-tests.log`
- `debug_output/r5-t04-final-baseline-integrity.log`

Observed RED receipts (not retroactive claims about the original bootstrap):

| Receipt prefix under `debug_output/` | Observed missing behavior |
| --- | --- |
| `r5-t03-state-red-*` | invalid New/Open, UTF-8 and catalogue; 3 failures |
| `r5-t03-authoring-red-*` | transaction/counter/model validation and lossless round-trip; 8 failures |
| `r5-t03-green-t04-red-*` | 7 authoring checks GREEN, 9 codec failures |
| `r5-t03-edges-red-*` | stale section, inactive NaN and stock accounting; 3 failures |
| `r5-t04-contract-red-*` | dates and DuplicateId code; 2 failures |
| `r5-t04-review-red-fresh-*` | silently dropped fields and unescaped ID paths; 2 failures |
| `r5-t04-g0-defaults-red-*` | approved minimal empty envelope; 1 failure |

An earlier `r5-t04-review-red-tests.log` ran **zero tests** and is not a valid
receipt. A test source was edited while its compiler was already reading it;
the resulting object timestamp was newer despite holding the earlier contents.
The source was touched after build exit, recompiled, and the two intended tests
were observed failing. Final discovery/execution includes all 55 focused tests.
No files were deleted or build caches cleaned to address this.

Deterministic fixtures are under `tests/fixtures/ltcp/`: empty envelope, CUT
triangle DXF and a 9,325-byte copy of the approved D50/t2/L200 STEP. Their pinned
hashes are tested. The original approved STEP was only read. Tests cover five
profile kinds, all four Craft operations, repeated placements of one source,
stale state, portable asset bytes, limits, structured errors and the G4 fence.
These are transport/authoring tests, not geometry-regeneration acceptance.

## Review boundaries and next work

Review was performed inline; no agents were spawned. No Qt source was changed.
The project codec subgate is GREEN and can feed T05. The existing experimental
job record is still incomplete for source/placement/path provenance; T06 must
complete its validation and scope/offset-once tests before any preview acceptance.
G4 normal/arc/units/producers remains a separate technical gate.

T05 must connect the new owner to the existing controller without inventing data:

1. Reconcile `LibraryPart` / `LayerProject` / `DocumentState` ownership and source
   recipes/assets. Existing Qt mutations still use the legacy controller clock;
   the new pure-core fence is not yet an application-wide dirty guarantee.
2. Capture input stamps at result-producing commits, not at Save from possibly
   changed sources. `CamResult.partIds` is a unique source set; legacy
   `LayerResult.partIds` repeats one source ID per placement. Convert explicitly.
3. Restore assets and regenerate/validate supported geometry in a temporary
   candidate before replacement. Preserve authoring for unsupported profile
   producers; never coerce Ellipse/Stadium into Round or bind by row position.
4. Inject the atomic store, use `QSaveFile` with direct-write fallback disabled,
   test short write/commit failure/Cancel and stale Save completion, then bind
   the approved File flow. `.review.json` remains session memory, distinct from
   real project persistence.
5. Build a new Qt executable, run restart/workflow/visual QA and clean up owned
   processes. No current screenshot or old CTest receipt closes those gates.

The resource budget bounds DOM nodes, references, strings and decoded assets via
SAX accounting; it is not a measured OS heap cap. The JSON lexer may allocate one
scalar token, bounded by the encoded-file limit, before its SAX callback. The
file adapter must also check encoded file size before reading it into memory.

R41 remains the latest verified product, SHA-256
`E1AB2436013776140B2BD6C751B37C383DEC64F7E52C661CC7A48F43F6D654BF`.
No GUI was launched, no desktop input was sent, and no production job/file was
written. Core test processes exited. Final inventory contains only user TubeKit
PID **19852**, untouched. Native CUA and new Qt visual/restart QA were not run.
