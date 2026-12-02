# Wave2A UI mapping and capture scope

Authority: Plan 34 and APPROVALS.md select TK-MAIN-001/B07-R01-P1 and TK-CRAFT-003/B03-R01-P1. B02 StandardPartDialog is immutable. Opened reference images before UI edits: B07 screens/part-context.png; B03 screens-v3/comp.png and start-tool.png. Baseline manifests and screenshot hashes will be recorded in R54-EVIDENCE.json.

| Region / control | Reference and existing Qt geometry | Implementation / permitted delta |
| --- | --- | --- |
| Graphic process ribbon | B07 12 controls, 398x102; columns 100/112/100/75 | RibbonToolbar setupGraphicProcessGroup geometry/captions unchanged; attach actions/menus only |
| Shell | B07 library left, central viewport/playback, narrow layer strip, Results/Log bottom | Reuse existing shell, no hierarchy/column redesign |
| Basic Craft frames | Existing Start 576x606, Lead 390x638, Compensation 620x444, Microjoint 800x464, menu 240x120 | Preserve sizes and existing objectNames; scope fields/footer retain identity |
| Pick strip | B03 start-tool overlay below viewport title, finish action right | craftPickStrip inside viewer; Start/Microjoint text, width/auto-start inputs in microjoint mode; no shell changes |
| Compensation lower style area | Plan34 y282..390 inside existing 620x444 | Add craftCorner, craftExtended, craftExtendedMode in this bounded area |
| Other process actions | Plan34 / surveyed GP-01,02,07,09,12,13 | Overcut/Lead/Reverse/Clear menus; compact ClosureSizeDialog, MoveGraphicDialog, OutsidePlateDialog, CheckLeadDialog |

Capture matrix: compensation extended dialog (enabled/disabled/Cancel/Apply), oblique Max and Min paths with white raw reference, picked start+Overcut, picked microjoints and Finish, Lead/Clear menus, Move dialog and shifted hole, Angle outside plate leads. Atomic history, no-op, validation and three-cycle disk persistence are separate behavior checks.

Review classification: actual engine geometry differs from schematic approved fixtures, so compare shell/control regions and explicitly mark full fixture CONTEXT_MISMATCH. Font/raster and equivalent icons are ACCEPTED_COSMETIC per user decision 2026-11-12. Missing controls, clipping, wrong menu/state/layout are blocking. No approved bytes or historical executable may be changed.
