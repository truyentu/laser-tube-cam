# B05 Sort / Simulation R02 — actual TubeKit and manual

2026-11-10. 28 native PNGs actually opened, plus full manual images/text physical PDF71,72,77 (printed labels match). Original manual SHA256 25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8. Current app is retained unsaved in-memory session; no source file saved/exported.

## OBSERVED
- Fresh main image01: retained CircleD100/t2/L100, demand3. Locked row:1part/6000/5900/1.667%; current unlocked row:2parts/6000/5798/3.367%. Four numbered contours, two middle end contours nearly coincident.
- Compact Sort ribbon expands to Sort/Simulate/arrows/slider. Strategy dropdown shows Sort along Y Axis, Sort by face, Manual sort. Y command logs Sort along Y Axis (04). No established change from already natural order.
- Face opens titled Set sort by face, Fractional length100mm, Confirm/Cancel (08). Confirm closes/logs Sort by face (09), retains demand/result metrics. Initial after-title capture used wrong expected title; input was sent once and dialog was recovered by fresh list/capture. No replay.
- Manual start13 removes solid rendering and disables editing; contours initially white. Click14 changes colors and numbering. Geometry/cardinality of a full custom sequence was not established.
- Native Computer Use indexed right-click failed before observed mutation;15/16 remain in manual mode. Guarded fallback right-click17 opens Back / checked Set starting point / End sort / Zoom. End sort18 restores solid rendering/editing and logs Command: End manual sort. Filename17 is not proof of finish:18 establishes it.
- Blank viewport click19 clears selection and refreshes part group header to un-nested0. All/current Simulation21 shows virtual red head at front contour;22 shows progress/head further along, Stop simulation and disabled editing.
- Single-forward speed button23 accepted, but no multiplier label/timing verification. Slider click-back24 moves thumb back and head returns toward first contour. Stop25 removes head and re-enables editing; counts/metrics preserved.
- Contour4 selection26 has purple number and dotted boundary. Selected Simulation28 begins at that far contour while earlier contours remain green. Later29 returns to editing with selection retained after short playback; full trajectory/time isolation was not audited.

## MANUAL
- PDF71-72: Y is tube extension direction, increasing from start toward other end; equal-Y starts sorted clockwise, spring-like ordering.
- PDF72: Face grouping applies within specified tube-length segments, Y/clockwise within each face; face changes optimize travel in an S shape. This is documentation, not an implemented target optimizer.
- PDF72: Manual mode disables rendering, unpicked contours gray, picked green; right-click ends. Current app additionally exposes End sort in its context menu.
- PDF77: no selection simulates all current part/result; selection restricts contours. Arrows adjust speed while playing and static order when stopped; draggable progress and Stop. Static reorder and special-profile interference deferred.

## PROPOSED / OPEN
- Manual edition/build match UNKNOWN. The retained source session was previously identified as 2.0.0.53437; About was not rechecked.
- Y and Face100mm commands were observed in the log on a simple Circle result. Geometric Y/clockwise correctness, face grouping/S-shaped travel, multi-profile behavior and arbitrary contour optimization remain OPEN. Target auto sorting uses natural fixture IDs only.
- Native Manual mode, contour color/number changes and right-click → End sort were observed. Full custom order, Back, Set starting point and native cancellation semantics remain OPEN. Explicit target Finish/Cancel, duplicate suppression and appending remaining natural IDs are PROPOSED.
- All/current and selected-contour4 simulation, moving virtual head, disabled editing, speed-button input, seek-back response and Stop were observed. Exact speed multipliers/timing, slider drag, full selected path isolation and arbitrary CAD trajectories remain OPEN. Target1/2/4× and timer/marker are schematic proposals.
- Native Stop restored editing and retained demand/result metrics. A later controls capture showed progress at the left. Target retains stopped percentage; this is a deliberate PROPOSED difference. Static target seek shows an ordinal marker only, not computed geometry.
- Positive finite face-segment validation, stale blocking and manual/playback edit locks are target proposals. Native numeric editing/errors and broad input limits were not tested.
- No Qt/CAM implementation, solver, path/time/collision/interference acceptance, disk persistence, machine connection or machine operation. B06 remains separate pending scope. B04 approved baseline remains immutable.
- Native Computer Use coordinate/right-click failed with coordinate input geometry unavailable. Authorized TubeKit-only Win32/Pillow fallback supports guarded right-click;16 pure helper tests PASS. This does not repair native capture.

## Control provenance
Exact EXE/PID/window, PNG hashes, timestamps and single-attempt input receipts are retained with each capture. Fallback right-click uses Microsoft MOUSEINPUT flags, same foreground/hit/root/held-key/freshness/hash guards as left click. API reference read: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-mouseinput (2026-11-10). Two missing-feature tests failed first;16 tests then PASS, including matching-button release after partial SendInput. No OS/security settings changed.

## Images
- 01-ready.png · 1382×744 · 5DF42DF9D1023514BE70CF79EF1BAD031665BF01A545DCB650401F49520F3817
- 02-sort-menu.png · 1382×744 · 74949A1D5A585E50EB3B6AC1387BB0272F077EA266C5B2E9B293078AFADEDDFD
- 03-strategies.png · 1382×744 · D4EE0F2384493E9A744A9CFA969F0031089B82FC86F78CD8EEAF3B65CB534036
- 04-sort-y-result.png · 1382×744 · E29E8FCB29D2BE7BF7707A4D3A48A58683F56E498D55B9A3EAAB1814218A12DC
- 05-sort-ribbon.png · 1382×744 · 0B52D6D2261BF5D556103001FBAD0D3CB7EB0884F46DD9D02AD5F1D88BB0031B
- 06-strategies-face.png · 1382×744 · 07631510A4F20434680EFE70B01141842ADA45129AC1CB4E04BD85DA4B59A73A
- 08-face-dialog.png · 263×234 · 1458AB34714AD4109CAEB486F65179139D1104E1222E7577A15E9FCF2078FF30
- 09-face-confirmed.png · 1382×744 · 22BD086A8C432E741159BC59A7B60112AB0B91BCA793F0DB41130393A6C70928
- 10-ready-manual.png · 1382×744 · C999E0C38D4542F9858B72179DEA661A8B95EAF7DB7A8ABD2F46DA564F909E9D
- 11-sort-ribbon.png · 1382×744 · 80D99703991759796AACA074D5B7BB151880428807EA1FC642DF6473ECCE611A
- 12-strategies-manual.png · 1382×744 · BD53065FD7698C02E31AC84103FFC69CDA4ED8E619B5E184D72935415D40D36D
- 13-manual-start.png · 1382×744 · 63BACA7F37227E53A1E83C116D2DBCCC565AAF3332BE2BC6B328782F2B0C2747
- 14-manual-picked.png · 1382×744 · 78D8645C47BFC299C3F58589F6F02113B167AD0A48EC0248FF5EF797F929E667
- 15-manual-finished.png · 1382×744 · F4ED3F5FE2EBE5468841930BB5BABA81D6B2DA29386BD4868AC6E5DDC5A6677B
- 16-manual-before-finish.png · 1382×744 · AEA0BB0BFDF14EF1E874F866F16CBC8FD6004E210397A917D6DAD92FBEB96ED9
- 17-manual-right-finished.png · 1382×744 · 849C528029FEF4C53FB0A40F71B6202327814EEDDD2CAC4B60202279858B34AF
- 18-manual-end-sort.png · 1382×744 · B22D4EE7C12ED57C9995079FB21A870943081CFE72BEBABCD1DE368A570062AF
- 19-clear-contours.png · 1382×744 · 25A67E5FA627C294990420CCE6E919B1546529153EDF2E937C9B4712C08EC99E
- 20-sim-ribbon.png · 1382×744 · 4F4CE74BD3A07A47A3327FEA77F77AE9B26B44B2A8CD170E2B0D465954EAF596
- 21-simulation-all.png · 1382×744 · ACDEE5260BDFBF3DEC75721C94BFD10337C58C2585A7EA20F7FA2DE96BFC3D3E
- 22-simulation-controls.png · 1382×744 · 01A6A4554CBA85C8BE5F260734C58498E6BA8A54BFF0628F5DD6D2E22764456D
- 23-speed-forward.png · 1382×744 · D51B810C7237119791765211DDACDD8B0AC2A41FFE3953EB3FD82CE4313F05C6
- 24-seek-back.png · 1382×744 · 05BFEC974C6E667B476212EA6AF1008E37CE4BA3ECFD8A8F7A34189205DF29E7
- 25-simulation-stopped.png · 1382×744 · 51D04C057F11450C30A3CA5954BF84806B029BE4D1DE8FC676CCFD7BBC278AFA
- 26-contour-selected.png · 1382×744 · 76C160F62A55AF116A03629D2C083A44E2402C81BFD41E4CAA6035180A2FE668
- 27-selected-ribbon.png · 1382×744 · 7D03BD858065F233C6F370E2626E1B267679386D1EBE78374C18D9B34A1EC691
- 28-selected-simulation.png · 1382×744 · 24FA86BD7641422ADDD1441D497F088671B3BD39DF4C7C3AFB5C8D40C5936180
- 29-selected-progress.png · 1382×744 · 98D458A1D62ABE28A62EEB7578B1569B5245B6E1A21987F999310546240FACF0
