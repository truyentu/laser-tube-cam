# R5 T04 — Dependency installed; initial codec, incomplete

Historical checkpoint at 22:47. See [authoring/codec results](AUTHORING-CODEC-RESULTS.md)
for the subsequent implemented fixes, 226 core checks and current remaining gates.

Updated: **2026-11-13 22:47 +07:00**. Status: `IN_PROGRESS`, not persistence
acceptance. [G0 decision](../../decisions/2026-11-13-qt-r5-g0-persistence.md) is
approved and [nlohmann/json 3.12.0](DEPENDENCY.md) is pinned inside the project.

## Actual implementation and checks

- Added `src/io/` DTOs, initial project/job JSON reader/writer, validation,
  Base64 and SHA-256 asset digest helpers. No Qt File action uses this code yet.
- Initial project round-trip test failed because default layers were retained
  before reading saved layers. Reader now clears that default vector before
  filling it from the file; the same round-trip passes.
- **12/12 LTCP bootstrap tests PASS**: basic round-trip, discriminator/type
  rejection, duplicate keys, unknown required capabilities, numeric/part limits,
  experimental job separation, stale/empty job guard, independent SHA-256 known
  vectors, binary Base64 round-trip, stale project retention, strict demand
  integer type, tampered digest, and encoded byte limit. Some tests exercise
  multiple branches; this count does not establish full contract coverage.
- Final Debug `core_tests` build exit **0**, full core tests **192/192 PASS**.
  Logs: `debug_output/r5-dependency-final-build.log`,
  `debug_output/r5-dependency-final-core-tests.log`,
  `debug_output/r5-t04-bootstrap-tests.log`.
- Compile-time header version check and configure-time dependency SHA-256 check
  passed. Selected UI baseline integrity remains **11/11 PASS**.

## Review findings and remaining work

1. **T03 model is a partial foundation.** `CamPart` has no complete source recipe,
   source asset binding/import options, length/wall/end recipe, layer bindings or
   per-contour Craft values. `CamResult` lacks stock/repeats/placement ownership,
   input stamps and full identity-qualified order. Complete these records before
   claiming project persistence; otherwise round-trip would lose authoring data.
2. `DocumentState` exposes mutable content without a transaction; New/Open do not
   yet validate the candidate. Initial overflow test only checks starting values,
   so real revision/generation exhaustion is UNVERIFIED. Original T03 tests and
   implementation were introduced together; no original RED receipt exists.
3. Reader currently builds a JSON DOM before per-collection limits are checked.
   Depth/aggregate count limits and decoded asset checks before allocation remain
   required; current test names must not be read as full limits-before-allocation
   acceptance.
4. Retention of optional extensions, complete ID/reference/order validation,
   mandatory digest validation, invalid resume-context fallback and correct
   field-level error paths remain incomplete. Production capability error naming
   must be reconciled with `RequiredCapabilityMissing` in G0.
5. Experimental job records have no accepted normal/arc model and do not yet
   represent all source/placement/order provenance or offset-once semantics.
   They are codec fixtures only; **G4 remains OPEN**.
6. T05 atomic store/controller transaction, T06 output binding, T07 actual Qt QA,
   T08 full final-binary QA and restart Save/Open have not been executed.

The 22:15 T03 completion wording was too broad and is superseded by these
findings. Current status/plan now identify the missing model coverage explicitly.
No remaining issue here requires re-approval of the already approved G0 contract.

## Runtime and product boundary

No desktop input or Qt product build in this dependency step. R41 executable
SHA-256 was rechecked and remains
`E1AB2436013776140B2BD6C751B37C383DEC64F7E52C661CC7A48F43F6D654BF`.
Agent-created test processes exited; only user TubeKit PID **19852** remained in
the last scoped inventory and was untouched. Approved/prepared bytes are intact.
Native Computer Use was not retried; its earlier UNVERIFIED status is unchanged.
