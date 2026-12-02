# Add Part & Smart Draw (Extrusion & Cutting) — AD-R01-P1

2026-11-25 Asia/Bangkok. **UI/functions NOT_REVIEWED; Qt R57 alignment NOT_STARTED (awaiting user review/decision).**

Scope: align **100% of the `Add part` entry surfaces (`Empty sidebar` + `+ ▾` anchored popup), `Add standard part` / `Add wrapping part` wizards, and the complete `Draw part` (`Smart Draw` extrusion base + extrusion cut features + `Create nested holes` sub-editor)** to native `TubeKit` (`EmpowerTubekit` + `TubeKit.pdf` pp. 11–25), while keeping the approved `MM-R02-P2` / `VW-R01-P1` / `SL-R02-P1` / `B07` main CAM shell untouched.

- **Screen / Baseline ID:** `TK-ADD-DRAW-015` / `AD-R01-P1`
- **Target Context:** English `en-US`, viewport `1366×768` at DPR `1.0`. Font raster/family and semantically equivalent SVG icons are `ACCEPTED_COSMETIC` per 2026-11-12 user rule.
- **No approved or historical binaries/packages modified:** `15/15` existing `docs/APPROVALS.md` baselines and `r51..r56` binaries remain byte-identical.

## Explicit Layout & Workflow Delta vs Current `Qt r56` (Fixes All 24 Audited Mismatches `M-01..M-24`)

1. **Empty-State Parts Sidebar & `+ ▾` Popup (`M-01..M-04`):**
   - When `library.empty()`, the `296px` left library pane displays `No parts added. Please select:` + **all 7 native icon+text buttons** (`Add from file`, `Add standard part`, `Add wrapping part`, `Draw part`, `Add railing part`, `Quick create part`, `Dismantling of stair railings`).
   - Clicking `[+ ▾]` opens an **anchored 7-item icon dropdown directly below `[+ ▾]`** (`Add from file(U)`, `Add standard part(V)`, `Add wrapping part(W)`, `Draw part (X)`, `Add railing part`, `Quick create part`, `Dismantling of stair railings`) instead of `r56`'s centered 6-button dialog. Removed invented `Add profile steel...` and `Other authoring tools...`; open structural steel profiles live inside `Draw part (X) -> Main tube`.
2. **`Add standard part` & `Add wrapping part` Wizards (`M-22..M-24`):**
   - Unified `511×348` (`Standard part`) and `511×369` (`Wrap`) wizards: Page 0 uses **1 horizontal row of 5 borderless colored section outlines** (`Circle`, `Square`, `Rectangle`, `Ellipse`, `Stadium shape`) that advance immediately on click (`[Cancel]` only).
   - `Wrap` Page 1 shows outer cross-section dimensions only; Page 2 places `Rotate angle` top-right and splits **`Wrap para`** (`Wrap starting`, `Left section distance`, `Right section distance`, **`Nested hole recognition`**), **`Part para`** (`Tube thickness`), and **`Section preview`** into 3 columns with `[Back] / [Next] / [Cancel]`.
3. **`Draw part` (`Smart Draw`) Full-Workspace Shell, QAT, Ribbon & PropertyGrid (`M-05..M-07, M-20..M-21`):**
   - Full-workspace CAD layout (`260px` left dock stack `Resource tree -> Para -> Preview` + `1102px` black 3D viewport).
   - Title bar includes **5 Quick Access Toolbar buttons (`New`, `Open`, `Save`, `Undo`, `Redo`)**; Ribbon uses **3 labeled groups (`Design`, `Generate part`, `Display`)**; `Para` uses a **2-column CAD PropertyGrid** with top `Type` selector and `[Apply]`.
   - `View ▾` exposes **all 8 presets** (`Front`, `Rear`, `Bottom`, `Top`, `Left`, `Right`, `Full view`, `Adapt to the window`). `Resource tree` names all cuts `Extrusion cut--<Feature>` with `Copy feature / Delete feature / Hidden feature` context menu.
4. **100% Extrusion Base & Extrusion Cut Feature Coverage (`M-08..M-19`):**
   - **`Main tube ▾` (12 profiles):** `Circle`, `Rectangle`, `Waist shape` (`Oblate`), `Ellipse`, `Angle steel`, `U steel`, **`Hot-rolled angle steel`**, **`Hot-rolled U steel`**, **`Flat steel`**, `H steel`, **`C steel`**, **`T steel`** (`Length=100 mm` default).
   - **`Branch ▾` (5 items):** `Circle`, `Rectangle`, `Waist shape`, `Ellipse`, plus **`Nested hole`** opening the **`Create nested holes`** 2D millimeter-grid sub-editor (`New`, `Circular hole`, `Square hole`, `Elliptical hole`, `Stadium shape`, `Adapt to the window`, `Confirm`). Standard `Branch` includes **`Reverse cut`** and planar **`Array`** (`Enable`, `Arrange by X/Y branch`, `Offset(X)`, `Array count(X)`, `Offset(Y)`, `Array count(Y)`).
   - **`Sharp V-groove ▾` (6 items):** `Sharp V-groove`, **`Round V-groove`**, **`Left 90 °V groove`**, **`Right 90 °V groove`**, **`Cut bottom V-groove`**, **`Bottom release hole`**.
   - **`Cut ▾` (2 items in native order):** **`Arc tube top`** then **`Cut`** (`Left cutting surface`), with tightly bounded translucent green 3D cutter previews.

## Review & Mechanical Boundaries

- **4-Axis Mechanical Rule (`ADR-001`):** UI preserves 100% of `TubeKit`'s authoring controls; any orientation/bevel parameter exceeding 4-axis `(X, Y, Z, A)` normal-to-surface cutting (such as 5-axis weld kerf or `F/M joint` tab bevels) must either map to valid 4-axis normal contours or fail closed with an explicit reason rather than silently fabricating 5-axis toolpaths.
- **Separate Downstream Authoring Modules:** `Add railing part`, `Quick create part`, and `Dismantling of stair railings` appear in exact native positions in both the empty sidebar and `+ ▾` popup; their dedicated sub-windows (`TubeKit.pdf` pp. 18–25) remain separate review packages unless explicitly scoped.
- **Coordinate Axis Convention:** Native `TubeKit` `Draw part` uses `+Y` along tube length (`OBSERVED`), whereas our normalized `TubeDocument` engine uses `+X` (`ADR-001`). Implementation must map UI labels/axes deterministically with unit tests covering placement, array offsets, and cut-side polarity.
