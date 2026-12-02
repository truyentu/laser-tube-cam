# Circle source study — TubeKit 2.0.0.53437

2026-11-09 Asia/Bangkok. English running app, exact TubeKit executable. Images listed in OBSERVATIONS.json were actually opened. Original screenshots/sidecars and action receipts remain in debug_output/tubekit-circle-r02. Manual PDF13 / printed 13 was opened at full page: Standard Part quickly draws limited standard parts; it illustrates the five-profile chooser. It does not document the following parameter pages. Manual edition/build match remains unknown.

| State | Source image | Observed information / transition |
| --- | --- | --- |
| Chooser | 01-chooser.png | Circle, Square, Rectangle, Ellipse, Stadium shape; Cancel. Single click Circle. |
| Diameter | 02-diameter.png | Circular tube dia., 100 mm; Back, Next, Cancel. |
| Parameters | 06-cutting.png | Tube length 100 mm, tube thickness 2 mm; independent left/right end surface groups with X and Z; Z checked and 0 degrees on each side. Next creates part, not a third confirmation page. |
| Loaded/current | 09-main-loaded.png | Circle D100 automatically named; Circle D100 Thickness2 group; 100mm X 100mm X 100mm bounding-size text. Library checkboxes unchecked. Two green end contours with 1/2 labels; no filled tube body in this observed display mode. Results empty; log Complete. |
| Contour clicked | 11-contour-settled.png | First contour becomes dotted green/yellow, sequence 1 becomes magenta. This is the observed selection response; exact click-again toggle is untested. |
| Background clicked | 12-clear-selection.png | First contour returns to solid green; sequence 1 white. Library checkbox remains unchecked. |
| Add menu | 21-pinned-menu.png | Plus opens seven-entry menu; selecting Add standard part opens a fresh chooser. |
| Back | 30-back-diameter.png | Parameters Back returns to diameter, displaying 100 mm. Preservation after editing is untested. |
| Cancel | 31-cancel-main.png | Diameter Cancel closes wizard; original one part remains. Log reports Cancel; no second part created. |
| Numeric popup | 24-keypad.png | Calculator-style keypad, clipped at right by source dialog bounds. Attempted 0 click was refused before input. No OEM validation result. |

100/100/2 and the zero angles are current observations, not proven factory defaults or ranges. There is no part-name field in the two observed Circle pages. No numeric field was successfully edited; no other profile, X/Z change, nonzero end angle, import, nesting, sort, export, saving/reopening or real machine behavior was exercised.

Native source popup is 511 x 348. Main screenshot is 1382 x 744 for maximized bounds (-8,-8,1374,736), with off-screen border padding. HTML target remains 1366 x 768. Do not treat them as identical viewport captures. 09/11/12 are the clean comparison images; 18 onward may include native automation cursor glow. Screenshot 05/07/28 contained incomplete repaint and must not be used to conclude missing UI.

## Capture/control findings

Original strict click refused the Add menu because its hit root is a separate untitled HWND. Read-only probe: main HWND5244588, menu HWND1705978, both PID11636 and exact TubeKit.exe; GA_ROOTOWNER of the menu returned itself. Therefore an owner link must not be invented. The revised helper pins same-process untitled input surfaces in a fresh source capture, wholly inside the source bounds; popup-click verifies exact live identity/bounds and main foreground. Live popup-click successfully opened a fresh chooser. A keypad extends outside these bounds and remains excluded. 12 pure tests passed (including unpinned/foreign/changed popup rejection); no arbitrary typing was added.

Native plugin screenshot remains unfixed; native click again reported coordinate geometry unavailable. A keyboard menu probe did not establish Add activation. Native calls changed window placement; accessibility-confirmed Alt+Space/system Maximize then x restored the maximized source. No security, drivers, configuration or installed skills changed. Documentation consulted for root/owner semantics: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getancestor .

Protocol limitation: several source PNGs were emitted and an input was attempted in the same tool script before a model observation pause (listed in OBSERVATIONS.json). Raw --reviewed attestations for those attempts cannot independently prove pre-input visual inspection. Resulting states and all selected PNGs were inspected afterward. Back and final Cancel used separate, fresh observation steps. Subsequent source work must keep capture/view and the next input in separate tool turns.

## R02 adaptations requiring review

Native HTML numeric fields replace the OEM calculator popup. Positivity, wall less than half diameter, angle (-90,90), quantity 1–9999, staged-value preservation/reset, Escape and close behavior are target proposals. Basic non-mutating Cancel and Back transitions follow the observed paths; edited values are not OEM verified. Final Next generates a local one-part fixture. Names are derived from diameter in this draft; collision/naming rules remain open. Contour SVG is a fixed schematic and does not calculate geometry from dimensions/angles. Broad end-contour hit targets, toggle/all/clear, ribbon enablement, view presets, layer status, review log and New confirmation are target proposals. A current part, a library checkbox and contour selection are separate states. Existing single-part fixture is preserved if another final Next is attempted. None of this constitutes UI/function approval or product CAM validation.
