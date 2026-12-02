# GP master W07 — Microjoint closure return pass

2026-11-21, Asia/Bangkok. **IN_PROGRESS / CLOSURE_GEOMETRY_GATE_OPEN**.
[Queue](../behavior-survey/MASTER-QUEUE.md). Native survey only; no product/helper changes.

## Context and sources

Resume found Batch set microjoint open, before any W07 Apply. Existing TubeKit
PID23776/executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`; existing R51PID22856
untouched. SourceA `gp12-clear-square-r0-20261120`, recognized rectangular80x80/R0/t2/L200,
hole5/12x20/perimeter64mm. Source checksOFF, Result1/two placements retained.
Selected graphic/All size/min0/max999/Cutoff+SurfaceON/PseudoOFF. Entry session
Interval10/hiddenCount5/width1/autoON. Manual physical/printed41 text and full PNG
opened in this continuation; manual hash remains the master-plan pinned hash.
Inherited Count/Interval OFF/ON reports remain the distribution evidence.

## New observations

Raw directory: `debug_output/gp-master-w07-20261121/`; numeric prefixes below.

| Recipe | Result and 2D observation | Measurement | Undo |
|---|---|---|---|
| Count4/width2/autoOFF | form016; commit017; unselected018: four visible gaps. Measurement-only2D024–036 also shows four gaps; closure at old marker remains continuous | top-gap cursor probes034–035: (95.1476,89.9838)→(97.2131,89.9838),2.0655mm; no Endpoint tooltip at these artificial gap borders |038, native log `Undo: Batch set microjoint` |
| Count4/width2/autoON | form042; commit043; solid044: three visible gaps. Measurement-only2D045–053 also shows three; left closure remains a continuous green edge |051 shows explicit **Endpoint** at start (94,82);052 second point(94,80),native Length2/ΔX0/ΔY−2. Second-point snap type not independently captured |055, native log `Undo: Batch set microjoint` |

Developed2D coordinates must not be equated with main native3D axes. The precise
2mm measured displacement is evidence of start relocation, **not** a measured
uncut closure interval. Visible process gaps can be seen in2D, but Endpoint snap
did not identify the probed artificial gap borders. No NC/manufacturing count or
recovered algorithm follows. A new path/metadata inspection route is required to
distinguish a hidden closure gap from a marker-only change. Repeating the inherited
Interval16 pair without that new discriminator would not close this gate.

## Transport and boundary

Snapshot012 freshly confirmed the inherited011 form byte hash. Fallback scoped
PNG/input worked. Native AX had stale title/log bindings (2D returned old Draw part)
until one node kernel reset; fresh AX then correctly reported Edit2DForm. Main log
can still truncate; actual fresh PNG log used for command/Undo claims. One native
2D capture timed out. Indexed Maximize refused coordinate geometry before input.
2D screen captures021/022/023 were refused for occlusion, without replaying the
open command. Exact-window system menu Alt+Space, observed Maximize, then x
maximized2D;024 captured successfully. Later045/046 normal/maximized2D worked.
Adsorption-button click028 sent input but after-capture029 was occluded by the
new owned modal; fresh030 captured Automatic adsorption setting, Cancel031.
No helper/security/Windows settings changed. Snap settings inspected and canceled.

Two2D windows closed by X without Complete/Save; no2D geometry edits. Two own
Batch commits each undone. Boundary055: sourceA/hole5 full continuous rectangle,
old main marker restored visually; no selection/modal/Measure. Current session
Count4/width2/autoON persists; entry Interval10/Count5/width1 not yet restored.
No W07 data edit remains applied. **Do not Undo for cleanup**: prior own DrawU/
DrawAngle/imports/nest and preexisting user Manual microjoint remain below boundary.
No SaveAs/Export/Delete/app launch/process close/product tests. Qt unchanged.

Next eligible package W08: fresh wholepart view, clean end-contour baseline,
one Batch edit then separate Undo/Redo/Undo, with geometry/start/control comparison.
