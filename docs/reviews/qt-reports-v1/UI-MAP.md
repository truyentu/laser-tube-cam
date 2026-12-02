# Reports V1 — approved target to Qt map

2026-11-13. Authority: TK-REPORTS-009-RP-R01-P1 manifest
`FAE1520BD4F3DBDD25CB3A2B0939F9649E47D1CECDF87F340FDAC7B8A01952FB`.
All20review variants and TK-R01…06 approved by explicit user reply. Frozen source
text may still say PROPOSED/NOT_REVIEWED; registry/decision determine target status.
Simple, detailed-summary, output and empty full PNGs opened before Qt edits.

| Region/control | Target geometry at1366×768 | Qt object/source | Rule |
| --- | --- | --- | --- |
| Existing workspace/ribbon/results/playback/layers | B07/SL shell unchanged | Existing MainWindow/RibbonToolbar | Only new File entries; no panel/group/column change |
| Report modal/full surface | 0,0,1366,768; background#f0f0f0 | `reportsDialog` / ReportsDialog | Owner client area, title32px, no native frame |
| Title/Close | title x10,y0,h32; right close42×30 | `reportClose` | Close/Escape restore workspace/focus; no mutation |
| Sidebar | x10,y42,w208 | report sidebar widget | White; template tools row then261px tree then quotation row |
| Import/Export template | x16/111,y48,~89×27 | `reportImportTemplate`, `reportExportTemplate` | Enabled→scope notice; no file picker |
| Simple/Detailed | x25,y89/112,w178,h23 | `reportSimple`, `reportDetailed` | Selected blue/dotted; single selection; snapshot unchanged |
| User template | x25,y146 | static heading | Visible, no editable-template producer |
| Quotation | x10,y348,w208,h39 | `reportQuotation` | Scope notice; preserve scroll/template |
| Toolbar | x307,y42,w754,h42 | toolbar widget | Save(disabled), Save as new; right Excel/PDF/Printing |
| Scope/template label | x311,y90,h16 | `reportScope`, `reportTemplateLabel` | All results read-only; Simple/Detailed current selection |
| Print preview tab | x307,y111,~81×26 | static label | Visible caption, no print producer |
| Preview | x307,y137,w754,h592 | `reportPreview` QScrollArea | Both scroll axes, border#aaa/gray viewport |
| Paper | preview inset16; width890,padding32/44 | report paper widget | White, continuous sections, width stable; longer rows grow |
| Part info columns | Number7.5%,Name62.5%,Count16%,Length14% | real labels/table cells | placed/requested; source IDs stay distinct |
| Tube info | Number12%,Used count25%,Length25%,Distance38% | real labels/table cells | Per-section/length stock counts; distance Not available |
| Detailed summary | Result22%,Count6%,parts10%,length10%,remnant10%,util10%,contours8%,cut14%,price10% normalized | real labels/table cells | Preserve all9columns; right via horizontal scroll |
| Nest list | result5columns then source6columns | real labels/table cells | Result repeats/per-stock counts distinct; schematic thumbnail |
| Totals | max620px | named totals labels/table | Weighted unrounded arithmetic, unplaced/overplaced visible |
| Footer | y739,h29,w1366 | `reportStatus` | Actual stock/placed counts or unavailable reason |
| Scope notice | centered470px,~178px | `reportNotice`, title/reason/OK | Background dimmed, Escape/OK closes notice only |
| Empty/Stale/Invalid paper | x324,y154,w680,min300px | `reportUnavailable` | Reason and return instruction; no numerical report |

Allowed deltas: native Qt scrollbar/icon rendering and font ACCEPTED_COSMETIC;
existing extra session/legacy File entries preserved; real source/result names
follow actual producer, not forced to fixture labels. Different geometry/name
contexts must be recorded. Missing/clipped controls, reordered groups/columns,
incorrect All-results/guard/no-op workflow remain defects. No broad mask or
approved screenshot updates.
