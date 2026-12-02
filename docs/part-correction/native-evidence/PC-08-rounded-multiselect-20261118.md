# PC-08 — rounded profile / multiple selected ends

2026-11-18. **RECORDED_BOUNDED**. Manual57 text/full PNG reopened. User-owned
TubeKit22932/main528096; library checks OFF, no Results. Existing exact-app
fallback; native screenshots inherited UNVERIFIED.

Draw part104–110 creates Hot-rolled angle steel with Width50/Height50/t5,
Radius r1=10/r2=2 mm (109), extrusion default length100 as confirmed in main111.
Plain Angle steel107 had no radius fields; changed to Hot-rolled before Apply.
Only one extrusion was committed. Main classifies this as Angle steel50×50/t5;
rounded root and toes remain visible. Main labels omit radii; do not infer that
the radii were discarded. Draw part returns Save/Complete log; no explicit
project Save, file path, export or persistence verification was performed.

| Action | Native result | Image |
|---|---|---|
| Select all cutting line | Both original end paths selected, starts1/2 with child labels |113|
| Break up the curve once | Immediate mutation, no dialog; starts1/2 near and3/4 far |115–116|
| Click near vertical output | Only that leg/start1 selected; near base/start2 and far ends unselected |117|
| One Undo | Both ends return to original grouped paths1/2 and child labels; Undo Break log |118|
| One Redo | Four outputs return; Redo Break log |119|
| Cleanup Undo Break, Undo Draw part | Two original R0/R5 Parts restored, R5 current |120–121|

**OBSERVED:** rounded native Angle fixture is eligible; selecting both ends
processes both in a single reversible command, with two independent outputs
per end. The visible rounded solid remains. Exact toolpath junction location,
arc ownership/trim and numerical shape preservation are unmeasured. This is
not a universal rounded-profile rule. Oblique/stepped cutoff is a later
qualified geometry extension; it was not constructed or tested in this slice.

All existing images104–121 in [raw sequence](../../../debug_output/pc-sequential-closure-20261118/)
opened, with immediate inspected after-images for each input. Draw part is an
owned editor within the existing TubeKit process and closed through Confirm;
no GUI process launched/terminated. No production source/build/tests/Qt QA or
hardware. Next Undo is older Add standard part: do not Undo further.
