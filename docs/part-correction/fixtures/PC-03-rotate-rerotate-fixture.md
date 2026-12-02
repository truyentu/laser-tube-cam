# PC-03 fixture — pentagonal irregular hollow tube

Date: 2026-11-16, Asia/Bangkok  
Purpose: controlled TubeKit behavior survey only; not a production fixture.

## Source and identity

- STEP: `debug_output/tubekit-b02/fixtures/pc03-pentagonal-irregular.step`
- SHA256: `32A4AB5360E6AE43EA11E6B486B0132767D2E45F523D0E5E79E000B8A8CB0187`
- Generator source: `debug_output/part-correction-behavior-pc03-20261116/fixture-tool/pentagonal_fixture.cpp`
- Generator executable: `debug_output/pc03b/Release/pc03_fixture.exe`
- Generator verification: OCCT STEP write/read round-trip and `BRepCheck_Analyzer` validity passed; no TubeKit geometry claim is derived from that check.

## Geometry

- Hollow free-shaped section extruded along X for `200 mm`.
- Intended outer profile: five straight edges, nominal `80 mm` width × `45 mm` height.
- Inner profile leaves an approximately `2 mm` wall; TubeKit measured thickness `1.273 mm` on import.
- TubeKit accepted the fixture only with **Profile** checked and explicit **X** tube extension. Auto showed `Section identification error`; X showed `Free-shaped tube1 Width80 X Height45` with a magenta preview.
- TubeKit imported the part as `pc03-pentagonal-irregular`, displayed `80 mm X 45 mm X 200 mm`, and made it the current part.

## Native import evidence

- Open dialog and fixture list: `debug_output/part-correction-behavior-pc03-20261116/09-open-dialog.png`.
- Profile checkbox and filename: `.../11-profile-checked.png`.
- Auto rejection: `.../12-file-selected.png` (`Section identification error`).
- Explicit X recognition and preview: `.../13-axis-x.png`.
- Imported current part: `.../14-imported-irregular.png`.

The fixture is suitable for the successful PC-03 branch because the native app
recognized it as a free-shaped section and exposed the Section rotation dialog.
