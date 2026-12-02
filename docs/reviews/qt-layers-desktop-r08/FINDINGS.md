# Settings/Layers — final37b6 desktop QA

2026-11-11. [All35actual PNGs](REVIEW.html) · [manifest/33guardedreceipts](EVIDENCE.json) · [normalized R02/Qt review](../qt-layers-font-r01/REVIEW.html).

Exact executable SHA256 `37b6b86b3bb090de5b23cf72874dec9b1721b1b22bfa38f7603f3e149cedc9b5`, Debug/Machine OFF. This new evidence does not borrow desktop coverage from preceding binary18dc.

## Observed behavior

| Images | Observation |
| --- | --- |
|01–04 | Empty app → Project layers; live Name field caret, native Computer Use literal ` QA` input visibly stages Layer2 QA and1changedlayer. |
|05–06 | Row switch toL8 retains stagedL2name; protected intent and no-pierce field disabled. Clicking disabled intent opens no popup; PNG05/06 bytes identical. |
|07–09 | Cancel closes; reopen shows Layer2,0changes/No changes. Staged QA name discarded. Close editor without edits. |
|11–17 | Initially observed ImportSTEP modal was empty and canceled. File→Import legacy DXF, Quickaccess, fixture selection/filename verified, Open imports1cut/0engrave/0mark,1contourL1/Craft0. |
|18–22 | Process→Assign; Selected0/0/None/disabledApply. All1matching/0changes/BeforeL1; dropdown visibly has8targets; targetL2 gives1matching/1change/BeforeL1. |
|23–28 | Pending Cancel keeps contourL1/Craft0. Reopen/All confirms BeforeL1; selectL2 again gives1/1/BeforeL1 and enabledApply. |
|29–34 | Apply closes: contourL2/Craft1, no results/preview data. Reopen/All shows BeforeL2. Same targetL2 gives1matching/0changes/disabledApply. |
|35–36 | Click disabledApply keeps dialog; PNG34/35 identical. FinalCancel keepsL2/Craft1 and closes modal. |

35successful PNGs were actually opened via image tools.33guardedreceipts include the failed after-capture from09; one native text action is recorded separately in [keyboard provenance](../../../debug_output/qt-layers-desktop-r08/KEYBOARD-ACTION.json). Accessibility exposes only the modal pane, while GDI03 shows the Name caret and GDI04 verifies the typed text. No invented modal handle/control was used.

## Retained failure and recovery

Click09 Add from file successfully opened **Import Part from STEP**, but requested after-title OpenDXFFile found0windows. Therefore PNG10 does not exist. The receipt remains beside09; input was not replayed. Fresh scoped list and image11 established the actual STEP dialog; Cancel12 returned to empty main; observed File menu13 and Import legacyDXF14 led to the intended native Open. This was an incorrect route/title expectation, not a Qt hang or screenshot timeout.

Fixture is the pre-existing137byte `triangle-host-readable.dxf`, SHA256 `2a0395ee3fd154ad2a8bf9761baafcd981be7053dae5cf9dfbf9238cf9acefaa`, read through native Open. No source file/ACL changed. QA edits are in memory only; no save/export/solver/controller operation.

## Final state and limits

Last observed [36-final-main](../../../debug_output/qt-layers-desktop-r08/36-final-main.png),18:55:26.381682 Asia/Bangkok: title laser_asking*, agent-created QA triangle,1checkedpart/demand1,1contourL2,0selected,activeviewL1,Craft1,0results,stopped/no previewdata/modal/job. Left running; no input after36. Fresh-observe before next action; do not relink while open.

Pillow/GDI captures include native frame and a maximized window extending beyond desktop bounds; they do not prove1366×768client geometry. Normalized app-owned captures establish that viewport separately. Sampled hit guards are not per-pixel occlusion proof; every PNG was inspected. Native screenshot timeout remains NOT_FIXED. RuntimeDPR2, positive-selected/filter/stale/locked-result desktop branches were not newly exercised. No implementation, full-workspace, engine or persistence acceptance is inferred.
