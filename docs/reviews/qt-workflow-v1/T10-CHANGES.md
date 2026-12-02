# T10 — Export preview scope/accounting/intent audit

2026-11-13, plan22 sequential continuation. Selected B06 TK-E04/E05 and B07
TK-W05 remain the authorities; no production serializer is authorized here.

Read existing ResultExportDialog, DocumentController::buildResultExportSummary,
result_workflow and existing scope/stale/Cancel tests. Opened exact B07
screens/export-preview.png: preview includes source Craft revision and per-contour
Compensation intent. Current controller summary includes scoped stock/order but
omits this approved intent. This is a code/reference finding; current candidate
desktop verification follows T09, not yet claimed.

Proposed bounded fix: after a successful fresh-result guard, report unique source
IDs, source Craft revision/epoch, and explicitly present/absent Compensation intent
for result-owned placement contours. Use the existing LibraryPart::craft and
LayerPart registry; never substitute the active source. Missing source provenance
must remain unavailable, not zero/no-compensation. Freshness is guaranteed by the
existing stale propagation gate, not a new claim of a stored toolpath snapshot.
No result/source mutation, automatic stages or file output.

Regression before patch: real controller Circle A/B with different Compensation
intents; explicit shared Nest; Current/Selected/All summaries must carry the
correct source IDs/revisions/intents, preserve project/dirty, and reject stale.
Also cover repeats accounting using a labelled diagnostic fixture separately
from desktop production. Existing ExportDialog guard/Cancel regressions remain.

Build/normalized screenshots/live desktop and exit receipts are pending. Font
and equivalent icon differences remain ACCEPTED_COSMETIC.
