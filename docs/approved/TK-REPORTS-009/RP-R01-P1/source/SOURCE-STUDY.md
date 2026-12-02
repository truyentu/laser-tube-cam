# Reports V1 source study —2026-11-13

Scope: Plan23 M1. Sources are native TubeKit and manual, distinct from target fixture HTML.
Manual section2.9 physical/printed76 text and full PNG actually opened. Source PDF
SHA256 25c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8. See OBSERVATIONS.json for image pins.

## OBSERVED — native

- RP-O01: File flyout has Export and split Nesting report; lower menu has Quotation config para. Report main command opens Nesting report window; dropdown is not current/checked/all selector. Sources: 003-file-menu, 004-report-scope-menu.
- RP-O02: Separate report window, left Import/Export template, Simple/Detailed tree, User template, bottom Quotation config; upper Save template(disabled), Save as new template, Export excel file, Export pdf file, Printing; Print preview with horizontal/vertical scrolling. Sources: 006-report-simple, 007-report-maximized, 008-detailed-top.
- RP-O03: Part: Number, Part name, Count, Part length(mm). Tube: Number, Tube count, Tube length(mm), Cut distance(mm). Detailed summary: Nesting result, Count, Part count of single tube, Tube length, Remnant length, Utilization, Contour count, Cutting length, Price. Nest list has result row then source part rows, same-part count and thumbnails. Sources: 009-detailed-summary, 010-detailed-summary-right, 011-detailed-list-page2, 013-simple-list, 014-simple-part-tube-right.
- RP-O04: Fixture sources D100 L100 demand3 / D100 L200 demand2 / D80 L200 demand1. Three results, repeats1: placements3/span404/remnant5596/util6.733%; placements2/span302/remnant5698/util5.033%; placements1/span200/remnant5800/util3.333%. Part count ratios3/3,2/2,1/1; tube supply ratios2/999 and1/999. Native cutting lengths/contours/prices are visible but do not validate producer/formula for target. Sources: 019-report-closed, 010-detailed-summary-right.
- RP-O05: With result1 current and only result0 checked, report still shows all3sources/sections and tube counts2+1. Same as initially no checked results. This supports All results for this fixture only. Sources: 021-current1-checked0, 024-report-checked-recovered.
- RP-O06: General config para for report: Quotation para; Price unit CNY; Excluding currency conversion; Number/Thumbnail/Part name/Unit price of part, zeros; Confirm/Cancel. Cancel used, no price edit/Confirm. Sources: 017-pricing-config.
- RP-O07: Report/config closed; all results unchecked; result1 current, source0 selected; unchanged demands/results/locks. User process19852 retained. No app launched by agent. Sources: 028-context-restored.

Native all3result span=404+302+200=906mm, stock18000mm, remnant17094mm;
weighted span/stock=5.033333%. These sums are target arithmetic reconciled to
the visible rows, not an observed native grand-total field. Native same-part list
may repeat entries in placement order; target consolidates by source ID and labels
the count per stock explicitly. Native Count3/3 is observed with full placement;
general numerator semantics on partial demand remain OPEN. Target specifies them.

## Gap disposition

RP-G01 navigation and RP-G02 layouts: OBSERVED in this dossier. RP-G03 rows/units
reconciled for repeats1; repeats>1 and partial demand remain native OPEN. RP-G04
no-check vs checked0/current1 supports All results on retained fixture; empty and
post-change native behavior remain OPEN. These do not block proposed, explicit
target policies; they must not be relabeled OEM parity. RP-G05 pricing fields
observed, mutation/formula DEFERRED. RP-G06 controls observed; dialogs/files DEFERRED.

## Recovery, changes and final state

An after-capture expected Nesting report too early.022 receipt records input SENT,
not refusal before input. Recovery inventory found report;024 was opened and inspected,
then report closed.026 resumed unique user-owned TubeKit19852/HWND134390.027 uncheck
also activated result0, so028 separately restored result1.028 opened and inspected:
all checks off, result1 current, L302, source0 still selected; demands3/2/1 and
results404/302/200, lock0 retained, no modal. No source/demand/result/config mutation,
save/export/printing or file output. Transient navigation/checks only. User-owned
TubeKit remains open; zero agent-created app processes. Do not replay these handles.

Native screenshots UNVERIFIED; fresh native inventory/activation worked and scoped
GDI/input worked. No security/configuration/helper scope or installed-skill edits.
15 selected live PNGs + full manual PNG actually inspected in this continuation.
