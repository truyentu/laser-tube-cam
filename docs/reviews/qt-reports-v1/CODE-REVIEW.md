# Reports R41 — inline implementation review

2026-11-13. Plan24; inline review under the user's no-agent constraint. This is
not independent review or implementation acceptance. Final visual/desktop gates
are still executing; this document will be refreshed with their receipts.

## Reviewed boundaries

- `buildReportSnapshot` owns its values and never writes the project. Source IDs,
  section identity, stock ownership, placement IDs/lengths/offsets/span, positive
  repeats, finite totals and checked64-bit quantities are validated before a Ready
  snapshot is returned. Every stale row blocks the complete numerical report.
  Unknown cut geometry, price and distance are absent rather than fabricated0.
- Counts multiply occurrences by stock repeats once. Shared stock length is
  counted once per physical stock; weighted utilization uses unrounded total span
  divided by total stock length. Reserved tail reduces capacity once and remains
  part of remnant. Same display names do not merge different source IDs.
- `DocumentController::reportSnapshot() const` reads Library/LayerProject only;
  it does not call the mutating session `captureSnapshot`, synchronize sources,
  rebuild Nest or write dirty/revisions. Busy guards match layerWorkspace.
- ReportsDialog owns a detached snapshot. Template selection changes only the
  preview widget. Seven output/template/pricing destinations open bounded scope
  notices; built-in Save is disabled. Notices preserve template/scroll and Escape
  closes the notice before the report. Close restores the File button's focus.
- File menu retains existing session/export/legacy actions. New Nesting report
  and Quotation entries have independent busy availability; empty report is still
  reachable. Actual QMenu mouse-event integration is tested, not just QAction.
- R41 fallback selection remains an exact fixed executable allowlist with the
  existing identity/hash/freshness/foreground/one-attempt guards. No arbitrary
  executable, typing or process-kill fallback command was introduced.
- Opt-in normalized captures use actual Circle/manual-stock/bounded length-Nest
  commands for native/shared fixtures. Exact partial-repeats/weighted examples
  modify only a local copied model used to construct a detached report; these
  images are accounting diagnostics and cannot establish producer acceptance.
  Native source/result names are preserved rather than relabeled to HTML data.

## Verified so far

- Core38/38 (10ReportSnapshot,28existing ResultWorkflow/ProjectLayers), fresh log
  `debug_output/reports-v1-20261113/R41-core-final.log`.
- Controller3/dialog6/workflow13=22/22 in `R41-dialog-green.log`; recorded RED
  logs precede controller/dialog/File/helper implementation.
- Qt desktop helper29/29 and11selected baseline integrity checks PASS.

## Remaining gates

Final product build/hash, normalized regional inspection/fixes and actual desktop
chain are required. Font/equivalent icons are ACCEPTED_COSMETIC. Full workspace,
unobserved native branches, pricing/editable templates/print/Excel/PDF files,
geometric Nest/Craft and disk/LTCP/hardware remain separate OPEN scopes.
