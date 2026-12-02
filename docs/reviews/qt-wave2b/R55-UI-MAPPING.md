# R55 scoped UI mapping and authorized deltas

Authority: Plan 35 and the user instruction to execute W2B-M1..M6. Registry selects the references below. Existing historical pending wording is not current approval status. All listed reference PNGs were opened before UI changes.

| Region | Manifest SHA256 | Exact PNG / SHA256 |
| --- | --- | --- |
| B04 | `74C220F4C9876A5F86A7D2DF4A70370DF3DF22B91D34092E766D3C5C0D19CB77` | `TK-NEST-004/B04-R02-P1/screens/nest.png` / `3BE6A3A5D47861ED89AD6349421A170C137F9C006BC3DB4A8606AF98A97FC895` |
| B05 menu | `DA25513895ACA9560B3EB18E6AA3915E3605498C27D5B1A418D43C5AF28A9B27` | `TK-SORT-005/B05-R02-P1/screens/sort-menu.png` / `DA321F5DE4AA10F8121DA8B7BB0E7610B828375C97A0E9ED24CD2545B71DBA9E` |
| B05 face | `DA25513895ACA9560B3EB18E6AA3915E3605498C27D5B1A418D43C5AF28A9B27` | `TK-SORT-005/B05-R02-P1/screens/sort-face.png` / `EEEEA94B5EA182ECADF611BBE8AE038278D4319A2CC9C159D539958541E4E37D` |
| MM | `AEC4202A4E350FCDE1F930CA37665F9BB1764AD1ECBD6225B6122FF0588247F9` | `TK-MERGE-014/MM-R02-P2/qa-a03/merge-menu.png` / `6B627EF958F39E54F951F3C2A6EA27E034537ADC9F56C87AAC204E3B2814FA85` |
| B07 | `AF5BE421E7949E0DB157AAD694A544551743A7B045EFC3DC4169FDB44E6E59F4` | `TK-MAIN-001/B07-R01-P1/screens/workspace.png` / `3ED69F288EF18B6DA3B2314081864801C96ED7047D79F6FEAC1C07B961DA9E05` |


| Region/control | Qt source / objectName | Inherited geometry and scoped delta |
| --- | --- | --- |
| Nest form, groups, footer and section table | LayerDialogs.cpp / nestDialog, nestAppliedTo, nestPartsTable, nestParameters, nestCommonLine, nestFooter | 820x516; error 820x556. Preserve group/table arrangement. Add Stock buttons inside applied group at (178,29,84,24), (268,29,88,24); enable utilization, rotation flags and Identical; Island and specific tail remain deferred. |
| Stock count and six placement actions | LayerDialogs.cpp / manualStockDialog, placementMenuDialog | Keep stock form; wire Available to repeats. Placement menu authorized expansion to 250x276, error 250x320, six 238x36 rows at x6, y38/77/116/155/194/233. |
| Sort menu and face form | MainWindow.cpp / resultSortMenu, faceSortDialog | Keep 250x159 and 430x240 (282 on error), header/footer/segment controls. Enable actual Y producer and face Confirm; replace unavailable caption with S-order description. |
| Playback | MainWindow.cpp / camPlayback | Keep 43px height and existing controls. Add four 24x22 static reorder arrows; no toolbar/panel redesign. |
| Merge dropdown and Auto merge form | RibbonToolbar.cpp, MainWindowManualMerge.cpp, LayerDialogs.cpp / mergeEntryMenu, merge-auto, autoMergeDialog | Keep dropdown 203px wide and Manual merge entry. Authorized Auto merge delta: 408x340 form with scope, tail/min thresholds, bounded deferred note, inline error, Confirm/Cancel. |
| Workspace shell | MainWindow / ribbon, library, viewer, Results, Log, layers | Retain selected B07 hierarchy/groups/panel widths/columns. Fixture geometry is independently evaluated; schematic reference geometry is CONTEXT_MISMATCH. |

QA matrix: all eight Plan35 production-driven states, exact final r55 hash, client1366x768 DPR1, each PNG opened directly; child bounds and text usability checked. Behavior, baseline integrity, visual fidelity and engine acceptance are separate results. Font/raster and equivalent icons: ACCEPTED_COSMETIC per user2026-11-12. Actual captures and final findings are recorded in R55-VERIFICATION.md and R55-EVIDENCE.json at M6.
