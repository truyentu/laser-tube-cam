# PC-08 — recognized H/I profile successful branch

Date: 2026-11-17, Asia/Bangkok. Scope: TubeKit Part correction behavior survey only.

## Source and transport

- Manual `docs/raytools/TubeKit.pdf`, physical/printed pages 57 and 14, text and full PNGs opened. PDF SHA256 remains `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
- Page 57 states that Break up the curve divides cutoff toolpaths for angle/channel/I steel and similar profiles into independent paths, which can then be edited with Curve segment and Merge connecting line.
- Page 14 lists I steel among standard profiles. TubeKit's Draw part UI exposes the corresponding profile label as `H steel`; equivalence to the manual's I-steel wording is recorded as `INFERRED`, not assumed as an implementation fact.
- User-owned `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID 19852. Native screenshot transport timed out; exact-app Pillow/Win32 fallback was used. Every PNG below was opened before the next action. Native Computer Use screenshot parity remains `UNVERIFIED`.
- Raw run: `debug_output/part-correction-pc08-i-r01/`, captures `04`–`20` and guarded action sidecars. No source/build/test/LaserTubeCam mutation.

## Controlled sequence

1. `04` baseline: original Circle Result; Add menu closed. `05` opens Add menu.
2. `popup-click` Draw part (X) from `05`; inventory found a new `Draw part` window. `06` shows the resource tree with `Part1` and the Draw part design ribbon.
3. Main tube menu `07` lists Circle, Rectangle, Angle steel, U steel, Flat steel, **H steel**, C steel and T steel. Selecting H steel gives `08`: Width 100 mm, Height 100 mm, Corner radius 5 mm, Thickness d1/d2 8.
4. Apply in `08` → `09` creates `Extrusion base--H steel`; selecting that node in `10`/`11`/`12` shows the H profile preview and parameters. Confirm returns to the main app. `13` visibly identifies the created part as `H steel Width100 X Height100 X R5 Flange thickness8 X Web thickness8 X Web height74 X Length100`.
5. Clicking the near end contour (`14`) selects the end path. Curve tool menu `15` → Break up the curve produces `16`: the original near end is decomposed; visible independent start labels include 2, 3 and 4, while the untouched far path is renumbered from 2 to 5. The three-number renumber delta plus visible labels establish **four independent near paths** (`OBSERVED`); one start label is obscured by this camera.
6. Background clear `17` keeps the four-path result. Clicking one output span `18` highlights only that output, establishing independent selection (`OBSERVED`).
7. One Undo `19` restores the original single H end path and far start 2; the log reads `Undo: Break up the curve`. A second Undo `20` removes the scratch H part and restores the original Circle Result. No save/export was performed.

## Behavior classification

| Assertion | Class | Result |
|---|---|---|
| Native H steel profile can be created in Draw part | `OBSERVED` | Default H steel parameters applied; main view and part row identify H steel. |
| H/I profile selected end is eligible for Break | `OBSERVED` | Direct command succeeds with no parameter form or staged Confirm. |
| Selected end splits into independent paths | `OBSERVED` | Four near paths inferred from visible labels and far-start renumber 2→5. |
| Output path can be selected independently | `OBSERVED` | One output span highlights alone in `18`. |
| Other end remains one path | `OBSERVED` | Far path remains one start, renumbered to 5. |
| Undo transaction | `OBSERVED` | One Undo reverses Break; second removes scratch Draw part. |
| Manual I steel ↔ UI H steel naming | `INFERRED` | Supported by manual profile list and native Draw part nomenclature; exact vendor taxonomy not verified. |

## Still open

Exact H/I nomenclature mapping, endpoint/junction trim or offset, continuity and direction, rounded/oblique profiles, selected scope and mixed selection, source-span IDs, layer/process/intersection ownership, Result/CAM invalidation, Redo and Save/Open persistence remain `OPEN`. The four-path count is bounded to the default sharp H fixture and this camera; it is not a universal formula for every H/I profile.

## Cleanup and boundary

All scratch H steel and Break changes were undone. Final `20` shows the original Circle Result with no active modal or geometry edit. TubeKit PID 19852 and existing LaserTubeCam R51 remain user-owned/open. No production source, build, CTest, capability status, approval registry or immutable package changed.

