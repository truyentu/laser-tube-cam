# Reports R41 — visual findings

Authority: registry-selected TK-REPORTS-009-RP-R01-P1. Fonts and equivalent icons
are ACCEPTED_COSMETIC under the user's2026-11-12 decision. Missing controls,
wrong state/columns, clipping and workflow are still defects. All 21 final a03 actual/comparison images were opened; helper success alone did not assign visual disposition.

| Finding | Evidence / cause | Disposition |
| --- | --- | --- |
| R41-F01 clipped toolbar/template captions | a01 actual Simple; real Qt content rectangle narrower than caption. Regression RED in `R41-clipping-red-a02.log` | Horizontal button padding reduced within approved button bounds; a02 actual text visibly fits. Final a03 recapture inspected; captions fit. |
| R41-F02 section rows gray instead of white | a01 Simple; unscoped canvas background cascaded into group widgets | Scoped canvas stylesheet; a03 Simple/Summary and all final groups inspected |
| R41-F03 Summary capture still at paper top | a01 Summary; fixture OCCT work overran preexisting capture timer before delayed anchor callback | Synchronous anchor; a02 Summary inspected at correct section. a03 Summary anchor is correct after fixture construction |
| R41-F04 shared/right capture state differs | a02 Shared starts at top while approved targets totals; Simple-right wrongly scrolls vertically to Part heading | Capture selectors now use totals for Shared and top+horizontal for Simple-right; a03 final recapture inspected |
| R41-F05 weighted diagnostic is stale | a02 Weighted; adding sourceB after resultA correctly invalidated resultA | Diagnostic source creation reordered before results; stale guard is unchanged. a03 weighted totals inspected: 1606/20000/8.03% |
| R41-F06 short-paper surplus gap before note | a02 repeats; preferred-height children consumed minimum-page spare height | Bottom stretch absorbs spare height; a03 repeat capture inspected; short-paper stretch is stable |
| Names and thumbnails differ | Native commands produce unique `Circle D100 (2)` and real stock names rather than HTML `Nest1/2`; schematic thumbnail remains recognizable | Approved label/renderer adaptation; retain source identity, no relabeling/invented geometry |
| Report row heights / native scrollbars / typography | Qt font/rendering changes line heights and scrollbar appearance; all columns remain scrollable | ACCEPTED_COSMETIC where only typography/renderer changes; do not treat hidden/clipped controls as cosmetic |
| Workspace/menu fixture | Approved B07 schematic vs actual OCCT three-source context; existing session/legacy File entries retained | Full workspace CONTEXT_MISMATCH. Audit unchanged regions/new File entries separately; no whole-workspace parity claim |

a01 and a02 are superseded diagnostic iterations. Final a03 hash, inspected
state matrix and desktop boundary are recorded in `REVIEW.md` and
`debug_output/reports-v1-20261113/R41-comparisons-a03.json`. Approved/prepared
images are unchanged.
