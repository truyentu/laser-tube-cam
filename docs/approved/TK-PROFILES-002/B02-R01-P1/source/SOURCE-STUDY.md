# B02 source study — TubeKit Import and standard profiles

Build 2.0.0.53437. Manual PDF12/13, printed12/13, rendered and actually opened. Edition/build match unknown. Images and fixtures are hash-pinned in OBSERVATIONS.json. Every listed source PNG was viewed. Native popup511×348, Open1032×706, main1382×744 includes border; target1366×768.

## Observed Import

- Open has file list left, preview right; filename/type and Open/Cancel. Preview checked, Auto/X/Y/Z; Manual appears after selection. Only All files appeared in the type dropdown. STEP/STP and eedf support is stated by manual, not established by that dropdown.
- Profile unchecked initially; checking it enables lead-in/out showing3mm. The option remained checked after returning/reopening; reset policy in target is a proposal. It means section/profile steel per manual, not selection of round/square tube. Nested-hole, outer-wall-only and marking-layer controls visible. Actual geometry/process consequences not tested.
- Original copied ong25_segments4.step: Auto says extrusion direction not recognized; X/Z say Section identification error. Open with Profile checked returned main with Cancel in log; no added part observed. Do not infer general failure/parse behavior from one file.
- Synthetic straight-D50-t2-L200-X.step: locally generated using installed OCCT7.9, X-axis hollow cylinder D50/t2/L200 mm, STEP unit MM; readback shape validity and volume checked. Auto recognized Circle D50 and preview showed two magenta end contours on white. Open appended a third library group, current name from filename, dimensions50×50×200mm. Original Circle D100 and Stadium groups retained.
- Reopen then Cancel retained all three groups/current imported part. No eedf import, arbitrary models, Manual-axis dialog, disabled-preview branch, nested-hole or marking-layer semantics, model unit conversion or numerical ranges were tested.

## Observed standard profiles

| Profile | Section page observed values | Tube/end page | Creation |
| --- | --- | --- | --- |
| Square | Side (including chamfer)80mm; Chamfer r5mm | L100/t2, both Z0 | Not executed |
| Rectangle | Long side90mm; Short side50mm; Chamfer r5mm | L100/t2, both Z0 | Not executed |
| Ellipse | Long axis40mm; short axis20mm | L100/t2, both Z0 | Not executed |
| Stadium shape | Width including chamfer80mm; dia./height40mm; R20mm disabled | L100/t2, both Z0 | Final Next appended Oblate Width80 X R20; viewport80×40×100 |

Values are current-session observations, not factory defaults. Square/Rectangle/Ellipse Back from ends to section and section to chooser observed. Numeric editing/ranges, changed-value retention, nonzero ends and effect on geometry remain unverified. Source only establishes the visible disabled R20 at height40, not the formula for changed height.

## Target proposals / limits

English normalization: Side length, Corner radius, Major/Minor axis, Stadium, Profile / section steel. HTML native numeric fields replace OEM calculator. Staged-value retention, validation bounds/messages, Enter/Escape/close policy, duplicate naming, successful creation for the three uncreated profiles and R=height/2 recomputation are proposed target behavior. Appending multiple parts follows observed Stadium and Import results; exact library grouping/collapse is simplified. SVG remains fixed schematic geometry, not CAD/solver output; no actual file reading, process assignment, Nest or machine commands.

Capture/control used the user-authorized TubeKit-only fallback, not fixed native plugin capture. Filename entry pins the observed Open Edit/class/id/bounds/process, accepts only existing workspace B02 CAD fixtures/directory, sends bounded WM_SETTEXT and checks readback; no automatic Open. 14 policy tests pass after two new expected failures. All debug snapshots/receipts remain under debug_output/tubekit-b02. No source part was saved and no existing user file was overwritten. App left with three unsaved in-memory parts.
