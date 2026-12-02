# Plan28 T02 — exact overlay package

Updated: 2026-11-14 (Asia/Bangkok).

## Prepared revision

- Screen: `QT-CRAFT-VIEWPORT-011`.
- Candidate: `CV-R01-P1`, now frozen/APPROVED for the scoped UI/function target.
- Package: [REVIEW.html](../drafts/qt-craft-viewport/review/CV-R01-P1/REVIEW.html).
- Snapshot: `../drafts/qt-craft-viewport/review/CV-R01-P1/REVIEW_SNAPSHOT.json`.
- Scope: 17 concrete states (`CV-R01-*`) and contracts `CV-01` through `CV-08`.
- Package contains 84 hashed artifacts, including the B07/SL shell references,
  source/native evidence, target PNGs, `SPEC.md`, fixtures and function map.

## Checks

- Inspire `prepare`: PASS.
- Prepared viewer capture: PASS at 1366×768, DPR1; no broken images. The review
  page is scrollable (`scrollHeight` 1386) and the native-size target images are
  retained in the package.
- Project `inspire verify`: PASS for all 12 selected registry packages. This
  verifies existing registry/package integrity; it does not approve CV-R01-P1.
- Existing local workflow harness: 10/10 checks PASS (recorded in the source
  draft capture report).

## Boundaries

The package freezes a reviewable proposed representation only. It does not change
approved bytes, registry selection or Qt source. HTML geometry is illustrative;
actual OCCT presentation, controller/producers, numeric compensation and final
same-context Qt QA remain T03–T06. Fonts and equivalent icons are accepted
cosmetically; missing controls, layout drift and workflow drift remain blocking.

## Decision recorded

User approved the exact 17-state/8-contract package with “ok,duyệt,tiếp theo” on
2026-11-14. The decision is recorded at
`docs/approval-decisions/2026-11-14-qt-craft-viewport-r01.json`; the frozen
baseline is `docs/approved/QT-CRAFT-VIEWPORT-011/CV-R01-P1/`. This approves the
representation and function contracts only. Qt binding remains the separate T04
gate.
