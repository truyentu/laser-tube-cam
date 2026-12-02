# <ID> — <Title>

- **Milestone / Priority:** `<Mx> / <Px>`
- **Manual Reference:** `docs/raytools/TubeKit.pdf` pages `<pages>` (text + full-page PNG inspected)
- **Raw Captures Directory:** `debug_output/full-survey-<id>-20261124/`

## 1. UI Entry & Controls
- **Navigation path:** (exact button / split-button chevron / dialog title & window size)
- **Visible controls & sub-modes:** (list all tabs, fields, checkboxes, buttons; separate `OBSERVED` vs `MANUAL`)
- **Key screenshots:** (list exact filenames in `debug_output/...` actually opened and viewed)

## 2. Inputs, Units & Defaults
- **Parameters & units:** (field name, unit `mm` / `deg`, observed initial value)
- **Coupled / conditional controls:** (which checkboxes enable/disable which fields)

## 3. Eligibility & Scope
- **Supported tube / contour types:** (round, rect, profile steel, hole vs cutoff vs nested result)
- **Application scope:** (`Selected` vs `All`, current part vs checked library parts vs nesting results)

## 4. Core Behavior (Before -> After)
- **Qualified positive case(s):** (fixture used, exact action taken, visible change in 3D/2D viewport, normal vectors, result table, and RichEdit log lines)

## 5. Cancel & Validation
- **Cancel / Escape behavior:** (verifies no geometry/history mutation on Cancel)
- **Basic invalid / ineligible guard:** (1 bounded check: empty selection, out-of-range input, or unsupported profile message)

## 6. Undo/Redo & Engineering Open Items
- **Rollback verification:** (exact `Undo` steps executed, workspace returned clean for next package)
- **Open for Engineering (Design phase):** (internal OEM formulas/tolerances intentionally not reverse-engineered; recommendations for `LaserTubeCam` OCCT/Qt design)
