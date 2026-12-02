# Reports V1 Qt implementation review

Updated: 2026-11-13 21:45 +07:00

This is an implementation review for Plan24 R41. It is not a new product
approval and does not change the frozen RP-R01-P1 package.

## Exact implementation under review

- Executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r41.exe`
- SHA256: `E1AB2436013776140B2BD6C751B37C383DEC64F7E52C661CC7A48F43F6D654BF`
- Approved target: `TK-REPORTS-009-RP-R01-P1`
- Scope: TK-R01..TK-R06; Simple/Detailed read-only Reports, All-results
  snapshot, section/stock/part tables, shared-stock and repeats accounting,
  empty/stale/no-current/busy guards, File bindings and deferred notices.
- Excluded: editable templates, pricing, quotation calculation, Excel/PDF
  producers, printing, disk/LTCP/G0, geometric Craft/Nest and hardware.

## Verification receipts

- Full CTest: **309/309 PASS**, receipt
  `debug_output/reports-v1-20261113/R41-ctest-rerun-20261113.log`.
- Qt desktop/helper tests: **29/29 PASS**, receipt
  `debug_output/reports-v1-20261113/R41-helper-rerun-20261113.log`.
  The usage-error lines are intentional negative-guard cases inside the suite;
  the process exit code is 0 and the unittest summary is OK.
- Reports model checks: **10/10 PASS**, receipt
  `debug_output/reports-v1-20261113/R41-reports-model-rerun-20261113.log`.
- Selected baseline integrity: **11/11 PASS**, receipt
  `debug_output/reports-v1-20261113/R41-baseline-postmanifest-20261113.log`.
- Final normalized batch: `r41-reports-a03-*`, manifest
  `debug_output/reports-v1-20261113/R41-comparisons-a03.json`.
  All 21 actual client PNGs and their approved/actual comparisons were opened.
  Controls, columns, state guards, scroll anchors and captions are visible;
  font/raster/equivalent-icon differences remain `ACCEPTED_COSMETIC`.

## Accounting and state findings

- Shared fixture: span `302`, remnant `5698`.
- Repeats diagnostic: span `606`, remnant `17394`.
- Weighted diagnostic: `1606 / 20000 = 8.03%`.
- Simple and Detailed keep the approved section order and read-only tables.
- Empty and stale states contain no numerical totals. No-current remains
  All-results scope. Busy keeps report entry guarded/disabled.
- Template, output and quotation actions show bounded notices and preserve the
  detached snapshot/scroll; no output producer or data mutation is performed.
- Actual source/result names from the bounded OCCT fixture are retained. They
  are not relabeled to HTML-only names; this is a declared fixture adaptation.

## Desktop evidence boundary

The exact R41 app was launched as PID `8736`. A fresh Pillow/GDI capture of the
Reports window (`desktop-r41-a01/04-report-fresh.png`) showed the Empty state.
Guarded desktop input then opened Add part -> Standard part -> Circle diameter,
and Escape returned to the clean workspace (`05-main-after-escape.png`,
`06-add-part.png`, `07-standard-part.png`, `08-circle-diameter.png`,
`09-main-after-cancel.png`). The input sequence used fresh image sidecars and
one action per after-frame. The app-created PID was closed with an exact
WM_CLOSE request and re-inventoried; no R41 process/window remained.

Native Computer Use inventory/capture could not initialize in this session
(`failed to write kernel assets: The system cannot find the path specified`).
After the required recovery boundary, native capture is therefore
**UNVERIFIED**. GDI evidence is app-scoped to the exact R41 executable and does
not claim native Computer Use parity. The desktop create-A/B/shared-Nest flow
with typed dimensions could not be completed because the authorized fallback
does not provide arbitrary text entry; app-owned capture fixtures and tests
cover the corresponding Reports states separately.

## Review conclusion

R41 is **user-approved for the bounded Reports V1 implementation scope**:
build, tests, model checks, baseline integrity and normalized visual checks are
green, and the supported UI/workflow is present in the final binary. The approval does not claim native transport recovery, full-workspace parity,
producer/output support, engine acceptance or closure of the explicitly listed
OPEN gates.

