# T06 — detached review DTO; production output OPEN

Updated: 2026-11-14. Read with [R42 review](REVIEW.md).

`JobPreview` is a value-only, read-only review boundary, deliberately distinct
from serializable `cam-job`. Current, Checked and All scopes are independent;
identity validation rejects missing/empty/stale/uncaptured selected results.
Selected results retain captured input stamps, qualified order, placements,
stock/repeats, source profile/Craft/contours and process-layer provenance.
Offsets remain placement metadata and are not baked into source geometry.

Observed RED→GREEN receipts: `debug_output/r5-t06-{red,green}-tests.log`.
Final **6/6 JobExport tests PASS**, also included in full **408/408 CTest PASS**.
The Qt preview/controller binding is covered by the final UI suite and inspected
Current/Checked/All/unchecked/stale/preview images on exact R42.

The existing approved Build review preview / Done / Cancel controls remain.
No writer, real path materialization or production capability override was added.
`requireProductionJobCapabilities()` still returns `RequiredCapabilityMissing`.

**Still OPEN:** complete production job DTO/codec provenance, normal/arc/units/
power/path producers and actual consumer offset-once verification. The test
preserving an offset of 302 mm establishes detached metadata retention only.
It does not establish consumer coordinate correctness or close G4.
