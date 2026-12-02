# Source Study — TubeKit Add Part & Draw Part (Smart Draw Extrusion & Cutting)

- **Date:** 2026-11-25 Asia/Bangkok
- **Reference Application:** `EmpowerTubekit` (`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, `PID 13132`, English `en-US`, maximized `1382×744` on `1366×768` DPR `1.0` display)
- **Manual Reference:** `docs/raytools/TubeKit.pdf` (SHA-256 `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`), physical PDF pages `11–25` rendered at 150 DPI and visually opened under `docs/ui-reference/tubekit/ADD-DRAW-R01-source/manual/`
- **Live Computer Use Captures Opened:**
  - Fresh Computer Use session (`debug_output/inspire-add-draw-audit-20261125/tubekit/`): `00`..`28` (all 28 PNGs visually inspected)
  - Prior live `PID 13132` captures visually inspected in this session: `AP-01` (`04, 05, 06, 12, 14, 16, 18, 20, 22, 24, 36`), `AP-02` (`06, 07, 08, 09, 13, 21, 22, 25, 27, 29, 31, 32, 33, 35`), `AP-03` (`02, 03, 04, 09, 15, 21`), `AP-05` (`03, 04, 13`)

## 1. Entry Architecture: Empty-State Panel & `+` Split/Dropdown Popup

1. **Empty-State Parts Sidebar (`01-tubekit-main.png`, `page-011.png`, `page-018.png`) — `OBSERVED` + `MANUAL`:**
   - Displayed inside the left parts library pane whenever `0` parts exist in the project.
   - Heading: `No parts added. Please select:`
   - **7 full-width icon + text buttons** (`height ~ 37px` each, white/light fill, `1px` border, left `24×24` color icon):
     1. `Add from file` (orange 3D I-beam icon)
     2. `Add standard part` (4-profile green/blue/red/orange icon)
     3. `Add wrapping part` (grey cylinder with green helical wrap curve)
     4. `Draw part` (yellow angled pencil icon)
     5. `Add railing part` (blue railing fence icon)
     6. `Quick create part` (red lightning bolt icon)
     7. `Dismantling of stair railings` (blue 3D stair railing icon; added in newer `EmpowerTubekit` beyond the 6-item manual p.11 screenshot)
2. **`+ ▾` Top-Left Add Button Popup (`02-tubekit-add-popup.png`, `page-011.png`) — `OBSERVED` + `MANUAL`:**
   - Top-left mini-toolbar button is `[+ ▾]` (green plus with small right chevron).
   - Clicking `[+ ▾]` opens an **anchored native dropdown menu** (`x=2..163, y=163..408`) directly underneath `[+ ▾]` — **never** a centered modal dialog.
   - Exact 7 entries with identical icons and mnemonics on the first 4 entries:
     1. `Add from file(U)`
     2. `Add standard part(V)`
     3. `Add wrapping part(W)`
     4. `Draw part (X)`
     5. `Add railing part`
     6. `Quick create part`
     7. `Dismantling of stair railings`
   - **Critical observation:** Native `TubeKit` has **no** separate `"Add profile steel..."` or `"Other authoring tools..."` entry. Open structural steel profiles (`Angle`, `U`, `Hot-rolled angle`, `Hot-rolled U`, `Flat`, `H`, `C`, `T`) are authored inside `Draw part (X) -> Main tube` (or imported via `Add from file(U)` with `Profile` checked).

## 2. `Add standard part(V)` & `Add wrapping part(W)` Wizards

### 2.1 `Add standard part(V)` (`AP-03 02..21`, `page-013.png`) — `OBSERVED` + `MANUAL`
- Window size: **`511×348`** across **all 5 profiles**; title `Standard part`, header `Standard part`, subtitle `Add standard parts, standard cutting`.
- **Page 0 (Chooser):** 1 single horizontal row of **5 borderless colored section outlines**: `Circle` (orange), `Square` (green), `Rectangle` (blue), `Ellipse` (purple), `Stadium shape` (red). Clicking any icon advances immediately to Page 1; footer has **only `[Cancel]`**.
- **Page 1 (Section Dimensions):** Left white box with colored 2D section outline; right dimension inputs (`Circle diameter`, `Side (including chamfer)` + `Chamfer r`, `Long side (including chamfer)` + `Short side (including chamfer)` + `Chamfer r`, `Elliptical tube long axis` + `Elliptical tube short axis`, `Width (including chamfer)` + `Dia./height` + readonly `R = height/2`). Footer: `[Back]` left, `[Next]` + `[Cancel]` right.
- **Page 2 (Tube & End Surfaces):** Left grey box with 3D blue/red tube end sketch; right `Tube length`, `Tube thickness`, and two side-by-side group boxes `Left end surface` & `Right end surface`, each with exclusive `X` / `Z` radio buttons and angle spin/combo (`°`). Clicking `Next` creates the part.

### 2.2 `Add wrapping part(W)` (`03-tubekit-draw-empty.png`, `AP-05 03, 04, 13`, `page-014.png`) — `OBSERVED` + `MANUAL`
- Window size: **`511×369`**; title `Standard part`, bold header `Wrap`, subtitle `Select wrapping para and graphic`.
- **Page 0 (Chooser):** Identical 1-row 5-icon borderless chooser (`Circle`, `Square`, `Rectangle`, `Ellipse`, `Stadium shape`) + `[Cancel]`.
- **Page 1 (Section Dimensions):** Outer cross-section dimensions only (**`Tube thickness` is NOT on Page 1**).
- **Page 2 (DXF & Wrap Parameters):**
  - Row 1: `[Select dxf file]` button + readonly file path field.
  - Row 2: `Dxf size: W x H` on left; `Rotate angle` (`Rotate angel` typo in OEM UI) + numeric field on right.
  - Row 3 (3 columns):
    - Group box **`Wrap para`**: `Wrap starting` (`0 mm`), `Left section distance` (`10 mm`), `Right section distance` (`10 mm`), checkbox `Nested hole recognition`.
    - Group box **`Part para`**: `Tube thickness` (`2 mm`).
    - Right panel: white square with colored 2D outline + caption `Section preview`.
  - Footer: `[Back]` left, `[Next]` (commits wrapped part) + `[Cancel]` right.

## 3. `Draw part (X)` (`Smart Draw`) — Full Sub-Window & Extrusion Feature Study

### 3.1 Window Shell, Quick Access Toolbar, Ribbon & Dock Proportions (`04-tubekit-draw-window.png`, `page-015.png`) — `OBSERVED` + `MANUAL`
- Opens as a **full-window / maximized CAD editor** (`1382×744` on `1366×768`).
- **Top Navy Title Bar (`~28px`):**
  - Left **Quick Access Toolbar (5 icon buttons):** `New` `(27,16)`, `Open` `(51,16)`, `Save` `(75,16)`, `Undo` `(99,16)`, `Redo` `(123,16)`.
  - Center title: `Draw part`.
  - Right window controls: `Minimize`, `Restore`, `Close` (`×` cancels uncommitted session changes and returns to main window). **No `[Cancel]` button on the ribbon.**
- **Ribbon Bar (`~96px`):** 3 named groups with bottom group labels:
  1. **`Design` (`x=0..211`):** `Main tube ▾`, `Branch ▾`, `Sharp V-groove ▾`, `Cut ▾`
  2. **`Generate part` (`x=211..309`):** `Confirm` (green checkmark `✓`)
  3. **`Display` (`x=309..360`):** `View ▾` (cyan 3D cube with orbit arrows)
  - **Enablement law (`OBSERVED`):** Before a base profile is committed via `Apply`, `Main tube` and `View` are enabled while `Branch`, `Sharp V-groove`, `Cut`, and `Confirm` are disabled. After `Apply` creates `Extrusion base--<Profile>`, `Main tube` becomes disabled and `Branch`, `Sharp V-groove`, `Cut`, `Confirm` become enabled.
- **2-Column Workspace Split:**
  - **Left Dock Stack (`width ~ 256px`):**
    1. **`Resource tree`** (`y=128..300`): Root `Part1` -> `Extrusion base--<Profile>` -> `Extrusion cut--<Feature>...`. Right-clicking any non-base feature opens **`Copy feature` / `Delete feature` / `Hidden feature`** (`13-feature.png`). Right-clicking `Part1` or `Extrusion base` opens no menu.
    2. **`Para`** (`y=306..530`): **2-column CAD PropertyGrid** (`Property | Value` cells with `1px` gridlines, top row `Type | [ComboBox]`, collapsible bold category headers `▾ Section`, `▾ Extrusion cut`, etc.) + right-aligned `[Apply]` button below the grid (`(214, 511)`).
    3. **`Preview`** (`y=536..726`): 2D engineering schematic with dimension callout arrows (`D`, `w`, `h`, `r`, `d`, `d1`, `d2`, `b`, `r1`, `r2`, `fs`, `A`, `B`, `x`, `L`, `Y`, `Z`).
  - **Right 3D CAD Viewport (`x=264..1366`, full remaining height):**
    - Black background, central + bottom-left `X/Y/Z` triads.
    - **Committed solid** rendered in **shaded purple/violet** with dark feature edges; **unapplied active cutter/extrusion** rendered in **bounded translucent green** intersecting the purple solid. Clicking `Confirm` ignores any unapplied green preview and imports only committed `Resource tree` nodes (`AP-02 36-confirm.png`).

### 3.2 `Main tube ▾` — All 12 Profiles (`06-tubekit-main-tube-click.png`, `12..15`, `AP-01 05..24`) — `OBSERVED`
| # | Menu Label | `Para` `Type` | `Section` Rows & Defaults | `Extrusion base` |
|---|---|---|---|---|
| 1 | `Circle` | `Circle` | `Dia(D)=60 mm`, `Thickness (d)=2 mm` | `Length=100 mm` |
| 2 | `Rectangle` | `Rectangle` | `Width(w)=60 mm`, `Height (H)=40 mm`, `Corner radius (r)=3 mm`, `Thickness (d)=2 mm` | `Length=100 mm` |
| 3 | `Waist shape` | `Oblate` | `Width(w)=40 mm`, `Height (H)=20 mm`, `Thickness (d)=2 mm` | `Length=100 mm` |
| 4 | `Ellipse` | `Ellipse` | `Height(h)=20 mm`, `Width(w)=40 mm`, `Thickness (d)=2 mm` | `Length=100 mm` |
| 5 | `Angle steel` | `Angle steel` | `Width(w)=50 mm`, `Height (H)=50 mm`, `Thickness (d)=5 mm` | `Length=100 mm` |
| 6 | `U steel` | `U steel` | `Width(w)=80 mm`, `Height (H)=40 mm`, `Thickness (d)=5 mm` | `Length=100 mm` |
| 7 | `Hot-rolled angle steel` | `Hot-rolled angle steel` | `Width(w)=50 mm`, `Height (H)=50 mm`, `Thickness (d)=5 mm`, `Radius r1=10 mm`, `Radius r2=2 mm` | `Length=100 mm` |
| 8 | `Hot-rolled U steel` | `Hot-rolled U steel` | `Width(w)=80 mm`, `Height (H)=40 mm`, `Web thickness (d1)=5 mm`, `Flange thickness (d2)=5 mm`, `Radius r1=10 mm`, `Radius r2=2 mm`, `Flange slope (fs)=0.1` | `Length=100 mm` |
| 9 | `Flat steel` | `Flat steel` | `Width(w)=100 mm`, `Height (H)=5 mm` | `Length=100 mm` |
| 10 | `H steel` | `H steel` | `Width(w)=100 mm`, `Height (H)=100 mm`, `Corner radius (r)=5 mm`, `Thickness (d1)=8`, `Thickness (d2)=8` | `Length=100 mm` |
| 11 | `C steel` | `C steel` | `Width(w)=100 mm`, `Height (H)=50 mm`, `Corner radius (r)=5 mm`, `Thickness (d)=2 mm`, `Flange length (b)=45` | `Length=100 mm` |
| 12 | `T steel` | `T steel` | `Width(w)=400 mm`, `Height (H)=200 mm`, `Corner radius (r)=1 mm`, `Thickness (d1)=18`, `Thickness (d2)=28` | `Length=100 mm` |

### 3.3 `Branch ▾` — All 5 Items & Extrusion Cut Controls (`18..24`, `AP-02 06..20`) — `OBSERVED` + `MANUAL`
- **Dropdown entries (5):**
  1. `Circle` (`Section`: `Dia = 10 mm`)
  2. `Rectangle` (`Section`: `Radius(r) = 2 mm`, `Width(w) = 20 mm`, `Height(h) = 20 mm`)
  3. `Waist shape` (`Section`: `Width(w) = 20 mm`, `Height(h) = 10 mm`)
  4. `Ellipse` (`Section`: `Height(h) = 10 mm`, `Width(w) = 20 mm`)
  5. **`Nested hole`** -> Opens modal sub-editor **`Create nested holes`** (`19, 20`):
     - Ribbon groups: `New` (`New`), `Draw hole` (`Circular hole`, `Square hole`, `Elliptical hole`, `Stadium shape`), `View` (`Adapt to the window`), `Create` (`Confirm`).
     - Left dock: `List` + `Para` (`Size`: `Dia = 100 mm`, etc.).
     - Right canvas: 2D millimeter grid with top/left rulers and cyan preview contours.
- **Standard `Branch` (`1–4`) `Para` PropertyGrid Categories:**
  1. `Type`: `Circle` / `Rectangle` / `Oblate` / `Ellipse`
  2. `▾ Extrusion cut`: `Mark` `[ ]`, `Through completely` `[ ]`, `Extrusion length` `50 mm`, `Reverse extrusion` `[ ]`, **`Reverse cut` `[ ]`**
  3. `▾ Translation position`: `Translation position X` `0 mm`, `Translation position Y` `0 mm`, `Translation position Z` `0 mm`
  4. `▾ Rotate`: `X rotate` `0 °`, `Y rotate` `0 °`, `Z rotate` `0 °`
  5. `▾ Array`: `Enable` `[ ]`, **`Arrange by X/Y branch` `[ ]`**; when `Enable` is checked (`24-branch-array-enabled.png`), reveals **`Offset(X) = 30 mm`**, **`Array count(X) = 1`**, **`Offset(Y) = 30 mm`**, **`Array count(Y) = 2`**.
  6. `▾ Section`: profile dimensions (`Dia` or `Radius(r)/Width(w)/Height(h)`), matched by 2D cross-section diagram in `Preview`.

### 3.4 `Sharp V-groove ▾` — All 6 V-Groove Extrusion Cuts (`25..27`, `AP-02 21..31`, `page-016..017.png`) — `OBSERVED` + `MANUAL`
- Split/dropdown button with **6 entries**:
  1. **`Sharp V-groove`**: `Shape para` (`Mark`, `V groove angle=90°`, `Offset cut`, `F/M joint`), `Position para` (`Bottom distance (Z)=1 mm`, `Distance to the starting of main tube Y=0 mm`, `Distance from near to start=-39 mm`, `V-groove Y rotate=0`), `Array` (`Enable`, `Offset(Y)=30 mm`, `Array count(Y)=1`).
  2. **`Round V-groove`**: `Shape para` (`Mark`, `Bend r=1 mm`, `V groove angle=90°`, `Bend k-factor=0.62`, `Use default k-factor`, `Offset cut`, `F/M joint`), + `Position para` + `Array`.
  3. **`Left 90 °V groove`**: `Shape para` (`Mark`, `Bend k-factor=0.62`, `Use default k-factor`, `Offset cut`), + `Position para` + `Array`.
  4. **`Right 90 °V groove`**: `Shape para` (`Mark`, `Bend k-factor=0.62`, `Use default k-factor`, `Offset cut`), + `Position para` + `Array`.
  5. **`Cut bottom V-groove`**: `Shape para` (`Mark`, `Bottom cut [✓]`, `Left angle (A)=45`, `Right angle (B)=45`, `Bottom inner hole width(X)=0.1 mm`, `Bottom inner hole length(Y)=0.1 mm`, `Bottom side hole width(W)=0.1 mm`), + `Position para` + `Array`.
  6. **`Bottom release hole`**: `Shape para` (`Mark`, `Bottom cut`, `Left angle (A)=45`, `Right angle (B)=45`, `Arc release hole`, `Release hole width(W)=1 mm`, `Release hole height(H)=1 mm`, `Chamfer (r)=0.5 mm`), + `Position para` + `Array`.

### 3.5 `Cut ▾` — Both End-Cut Features (`AP-02 32..35`, `page-017.png`) — `OBSERVED` + `MANUAL`
1. **`Arc tube top`** (first item): `Type=Arc tube top`; `▾ Tube top`: `Center position (x)=5 mm`, `Interval between center and tube top L=30 mm`, `Radius (r)=20 mm`, `Tube top Y rotate=0 °`, `Reverse [ ]`.
2. **`Cut`** (second item): `Type=Cut`; `▾ Translate`: `X=0 mm`, `Y=0 mm`, `Z=0 mm`; `▾ Rotate`: `X rotate=0 °`, `Y rotate=0 °`, `Z rotate=0 °`; `Left cutting surface [ ]`.

### 3.6 `View ▾` Inside `Draw part` & Re-Edit Entry (`10-tubekit-after-335-73.png`, `36-circle-main.png`, `page-018.png`) — `OBSERVED` + `MANUAL`
- **`View ▾` (8 entries with green/white 3D cube icons):** `Front view`, `Rear view`, `Bottom view`, `Top view`, `Left view`, `Right view`, `Full view`, `Adapt to the window`.
- **Main Library Part Card (`36-circle-main.png`):** Parts created in `Draw part` display a blue pencil button (`✎`) on their part card; clicking `✎` reopens `Draw part` with the full `Resource tree` and feature parameters intact.
