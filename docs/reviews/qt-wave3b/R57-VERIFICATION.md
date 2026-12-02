# Wave 3B (`r57`) Verification — 100% `TubeKit` Alignment for `Add part`, `Draw part` & `Add wrapping part` (`TK-ADD-DRAW-015` / `AD-R01-P1`)

- **Date:** `2026-11-26` (`Asia/Bangkok`)
- **Executable:** `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r57.exe`
  - **Size:** `11,408,896` bytes
  - **SHA-256:** `D8D238467EBD703FD897550EFEC998D4E211B060B95A95379B65F3C58BBCA1C8`
  - **Side-by-side preservation:** Historical executables `r49..r56` preserved byte-for-byte (`laser-tube-cam-ui-r56.exe` = `11,060,224` bytes, SHA-256 `596B26F719CC61DC4C62BEDE9AD89B4871262D9E4BDB7DAFD9824F0F124C2F5A`).
- **Approved Baseline Authority:** `TK-ADD-DRAW-015` / `AD-R01-P1` frozen in [APPROVALS.md](../../APPROVALS.md) via [2026-11-25-add-draw-r01.json](../../approval-decisions/2026-11-25-add-draw-r01.json) and [BASELINE.json](../../approved/TK-ADD-DRAW-015/AD-R01-P1/BASELINE.json).

---

## 1. Gate Summary (Separated per `UI-FIDELITY.md` & `AGENTS.md`)

| Gate | Verdict | Evidence |
| --- | --- | --- |
| **Baseline Integrity** | **`PASS` (`16/16`)** | `node inspire.mjs verify --project .` verified all 16 frozen baselines (`B01–B07`, `SL-R02-P1`, `RP-R01-P1`, `G4-EXPORT-R01-P3`, `CV-R02-P1`, `VW-R01-P1`, `MM-R02-P2`, `AD-R01-P1`) with `0` byte/hash mutations. |
| **Engine & Behavior QA** | **`PASS` (`865/865`)** | Full `windows-cam` CTest suite **`865/865 PASS`** (`0` failures) + post-polish UI & G3/G4 integration suite **`7/7 PASS`** (`WorkflowWave3A`, `SmartDrawUi.*`, `WrappingPartUi.*`). |
| **4-Axis Mechanical Safety (`ADR-001`)** | **`PASS`** | `BUILD_MACHINE_MODE=OFF`; all 12 profiles, 5 `Branch` features, 6 `V-groove` types, `Arc tube top`, `Cut`, and DXF `Wrapping` produce strictly 4-axis `XYZA` toolpaths (`|normalLocal.x| < 1e-9`). 5-axis bevel options (`Offset cut`, `F/M joint`) appear in `V-groove` UI for parity and fail closed inline without mutating `committedSpec`. |
| **Visual Fidelity (Live Computer Use)** | **`PASS`** *(with documented cosmetic scope)* | 26 live PNG screenshots captured at `1366×768` (`DPR 1.0`) in `debug_output/wave3b-r57/computer-use-live/` and inspected alongside `docs/approved/TK-ADD-DRAW-015/AD-R01-P1/screens-r2/01..22.png`. Font rasterization and vector icon rendering follow the user's 2026-11-12 cosmetic rule; 2 live layout issues (`availableGeometry` taskbar overlap at `y > 728` and `▾` spacing on `Sharp V-groove`) were caught, fixed in C++, rebuilt, and verified clean in `08c/11b/17b/20b`. |
| **Process & Desktop Hygiene** | **`PASS`** | QA instances (`PID 6644`, `PID 17484`) closed cleanly via `Alt+F4` (`0` `laser-tube-cam*` processes left); user's `EmpowerTubekit` (`TubeKit.exe`, `PID 13132`) untouched; `ControlStatus(release=true)` returned `state: "ready"`. |

---

## 2. Resolution Matrix for All 24 Audited Mismatches (`M-01..M-24`)

| ID | Audited Gap in `r56` | `r57` Implementation & Live Evidence | Status |
| --- | --- | --- | --- |
| `M-01` | Empty library hid the 7 native quick-action buttons | `PartsListWidget` empty state renders `"No parts added. Please select:"` + 7 color-icon buttons (`01-empty-sidebar.png`) | `PASS` |
| `M-02` | Clicking `+ ▾` opened centered modal dialog instead of anchored popup | `MainWindow::onAddPartRequested` opens `#addPartMenu` directly below `+ ▾` (`02-add-popup.png`) | `PASS` |
| `M-03` | `Add part` menu had 6 items (missing `Dismantling of stair railings`) | Both empty sidebar and `#addPartMenu` expose all 7 native items in exact order (`01`, `02`, `08-draw-empty.png` scope notice) | `PASS` |
| `M-04` | `Add part` menu lacked colored icons & mnemonics `(U)/(V)/(W)/(X)` | All 7 actions render dedicated colored icons and native mnemonics (`02-add-popup.png`) | `PASS` |
| `M-05` | `DrawPartDialog` opened as `1120×700` custom modal instead of full workspace | Full-workspace `#drawPartDialog` (`1366×768` standalone; clamped cleanly to `availableGeometry` `1366×728` when modal over `MainWindow`, `08c-draw-empty-fixed.png`) | `PASS` |
| `M-06` | QAT lacked `New`, `Open (.eedf)`, `Save (.eedf)` | 5-button QAT (`New`, `Open`, `Save`, `Undo`, `Redo`) wired to deterministic `LTC_EEDF_V1` `.eedf` codec (`08c-draw-empty-fixed.png`) | `PASS` |
| `M-07` | Left dock used custom dark tree + 1-col form instead of `Resource tree -> Para -> Preview` | `262px` 3-card left dock (`Resource tree`, 2-column `Para` PropertyGrid with `Type` combo & `[Apply]`, 2D callout `Preview`, `10-draw-main-rect.png`) | `PASS` |
| `M-08` | `Main tube` had 8 items instead of 12 native profiles + icons | 12-item `#drawMainTubeMenu` with green section icons (`Circle`, `Rectangle`, `Waist shape`, `Ellipse`, `Angle steel`, `U steel`, `Hot-rolled angle steel`, `Hot-rolled U steel`, `Flat steel`, `H steel`, `C steel`, `T steel` — `09`, `11b`) | `PASS` |
| `M-09` | `Main tube` stayed enabled after base commit | `Main tube` disables once `Extrusion base--*` is committed; base edits flow via `Resource tree` click (`12-draw-branch-menu.png`) | `PASS` |
| `M-10` | `Branch` lacked `Nested hole` & `Create nested holes` sub-editor | 5-item `#drawBranchMenu` launches `#createNestedHolesDialog` (`980×640` 2D grid editor with `Circular/Square/Elliptical/Stadium`, `List` + `Delete`, `Para`, `12`, `14-draw-nested-holes.png`) | `PASS` |
| `M-11` | `Branch` lacked `Reverse cut` (keep interior / cut exterior) | `SmartBranchHole::reverseCut` implemented in UI, `.ltcp`/`.eedf` codecs, and `OcctPartBuilder` boolean intersection (`20-draw-cut-plane.png`) | `PASS` |
| `M-12` | `Branch` lacked `Through all` + `Reverse extrude` pairing | `Through all`, `Extrude len`, `Reverse extrude`, and `Reverse cut` exposed in `Extrusion cut` category (`20-draw-cut-plane.png`) | `PASS` |
| `M-13` | `Branch` `Array` lacked planar `Arrange X/Y` (`Offset(X/Y)`, `Count(X/Y)`) | `Arrange X/Y` toggles planar `Offset(X)/Count(X)/Offset(Y)/Count(Y)` alongside axial/rotary array (`13-draw-branch-cut-array.png`) | `PASS` |
| `M-14` | `Waist shape` lacked auto `r = h/2` read-only rule | `Waist shape` locks `Corner R = Height / 2` automatically in both `Main tube` and `Branch` | `PASS` |
| `M-15` | `Resource tree` right-click lacked `Hidden feature` | Context menu exposes `Copy feature / Delete feature / Hidden feature` (`feat.hidden` skips boolean cut while preserving feature in `.ltcp`/`.eedf`, `20-draw-cut-plane.png`) | `PASS` |
| `M-16` | `Sharp V-groove` was a single button instead of 6-item dropdown | 6-item `#drawVGrooveMenu`: `Sharp`, `Round`, `Left 90 °V`, `Right 90 °V`, `Cut bottom`, `Bottom release hole` (`15`, `16`, `17b`) | `PASS` |
| `M-17` | `V-groove` lacked `Bend r`, `Bend k-factor`, `Bottom cut`, `Inner width/len`, `Arc release`, `Offset cut`, `F/M joint` | Full `Shape para` PropertyGrid + 2D callout diagrams; `Offset cut` & `F/M joint` fail closed inline under 4-axis rule (`16`, `17b`) | `PASS` |
| `M-18` | `Cut` menu order was reversed (`Plane cut` before `Arc tube top`) | Exact native order: `1. Arc tube top`, `2. Cut` (`18-draw-cut-menu.png`) | `PASS` |
| `M-19` | `Arc tube top` lacked `Center pos(x)`, `Interval(L)`, `Top rotate`, `Reverse` | Full `Tube top` PropertyGrid + pipe-cope 3D preview & `r / x / L` schematic (`19-draw-cut-arc.png`) | `PASS` |
| `M-20` | `View` was 3 flat text buttons (`Iso/Front/Right`) instead of 8-preset menu | `#drawViewMenu` with 8 cube/frame icons (`Front`, `Rear`, `Bottom`, `Top`, `Left`, `Right`, `Full`, `Adapt to the window`, `21-draw-view-menu.png`) | `PASS` |
| `M-21` | `StandardPartDialog` resized across pages & used `3+2` grid | Fixed `511×348` unified wizard with 1-row 5-tile chooser, 2D/3D sketches, and `X/Z` end-bevel radios (`03`, `03b`, `04`) | `PASS` |
| `M-22` | `WrappingPartDialog` used `3+2` grid and put `Wall thickness` on Page 1 | Fixed `511×369` unified wizard (`Standard part` / `Wrap`) with 1-row 5-tile chooser & outer section dims on Page 1 (`05`, `06`) | `PASS` |
| `M-23` | `WrappingPartDialog` Page 2 lacked `Wrap para` (`Nested hole recognition`) & `Part para` (`Tube thickness`) | Page 2 matches native layout with `Select dxf file`, `Dxf size`, `Rotate angle`, `Wrap para` (`Nested hole recognition`), `Part para` (`Tube thickness`), and `Section preview` (`07-wrap-params.png`) | `PASS` |
| `M-24` | `Add railing`, `Quick create`, `Dismantling of stair railings` missing/inconsistent | Present in exact native slots in both empty sidebar and `+ ▾` popup; open bounded `Review scope` notice (`08-draw-empty.png`) without mutating document | `PASS` |

---

## 3. Live Computer Use Screenshot Inventory (`debug_output/wave3b-r57/computer-use-live/`)

- **Add Part & Wizards (`01..07`):** `01-empty-sidebar.png`, `02-add-popup.png`, `03-std-chooser.png`, `03b-std-section.png`, `04-std-ends.png`, `05-wrap-chooser.png`, `06-wrap-section.png`, `07-wrap-params.png`, `08-draw-empty.png` (live `Dismantling of stair railings` scope notice).
- **Full-Workspace `Draw part`, `Create nested holes` & Confirmed Card (`08b..22` + post-polish `08c/11b/17b/20b`):** `08b-draw-empty.png`, `08c-draw-empty-fixed.png`, `09-draw-main-menu.png`, `10-draw-main-rect.png`, `11-draw-main-csteel.png`, `11b-draw-main-csteel-fixed.png`, `12-draw-branch-menu.png`, `13-draw-branch-cut-array.png`, `14-draw-nested-holes.png`, `15-draw-vgroove-menu.png`, `16-draw-vgroove-round.png`, `17-draw-vgroove-cutbottom.png`, `17b-draw-vgroove-cutbottom-fixed.png`, `18-draw-cut-menu.png`, `19-draw-cut-arc.png`, `20-draw-cut-plane.png`, `20b-draw-cut-plane-fixed.png`, `21-draw-view-menu.png`, `22-confirmed-part-card.png`.
