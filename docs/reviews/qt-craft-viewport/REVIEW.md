# Qt R46 — Craft / Layer Viewport V1 implementation

**M4 GREEN within approved current-part V1; implementation ready for review.**
R02 is the selected design target,18 states/8contracts. Final R46 fixes serials
that disappeared when a closed contour's first node faced away from the camera.
This affects presentation only; committed Path Start/CAM/project data stay fixed.

[Actual Qt ↔ approved R02](REVIEW.html) · [Results](T05-RESULTS.md) ·
[Evidence](EVIDENCE.json) · [Desktop](DESKTOP.md).

- Final all-target build succeeds; **663/663 regression tests PASS**.
- **18 same-source/state image pairs inspected** at1366×768/DPR1.
- Final Pillow/GDI verifies Apply/revision, selection, Rendering, no-op, Cancel,
  invalid count rejection and prior-scene retention;23 desktop PNGs inspected.
- Both agent QA apps closed and exit verified; user TubeKit left untouched.

Font/equivalent icons accepted. R02 declares SVG/OCCT projection/shading and
review metadata differences. Result is verified for source-overlay clearing,
not physical placed CAM. Picked tools, physical Result CAM/timing, untested
full-workspace contexts, native OEM/Machine/hardware parity remain OPEN.
User Qt implementation acceptance is separate from the recorded R02 design
approval. No new unrelated milestone has been started.

## Historical R45 partial delivery

Actual current-part Craft paths now appear in the Qt viewport after explicit
Apply. Start, separate leads, raw compensation reference, beam-off gaps and layer
colors use the committed typed geometry; selection/view changes preserve the
project and camera. Missing/stale/foreign source context clears the old overlay.
Result keeps its existing boundary presentation and does not receive source CAM.

[Open actual↔approved review](REVIEW.html) · [Final results](T05-RESULTS.md) ·
[Visual gates](VISUAL-QA.md) · [Desktop](DESKTOP.md) · [Evidence](EVIDENCE.json).

**T04/M3 GREEN; T05/T06 review artifacts prepared; M4 PARTIAL.** Final CTest660/660,
viewer8/8 and controller8/8 PASS. Missing Rendering mode and incorrect Display
popup layout were corrected through RED→GREEN and final recapture.

Full-state acceptance remains open: F02/F04 differ from the approved illustrative
fixtures, and the controller error diagnostic does not demonstrate the exact
viewport error notice. The recommended next gate is a concrete supported-source
target revision, preserving the approved shell and current workflow. A composite
source producer is a separate scope choice. No silent target/approval change.

Font/equivalent icons are ACCEPTED_COSMETIC. Native Computer Use remains
UNVERIFIED/os error3; exact-app Pillow/GDI is the working QA route. No native
numeric solver, picked tools, physical Result path/timing or Machine acceptance.

Final review viewer:7 browser checks PASS, no errors/broken images; rendered screenshot opened. Browser/QA processes exited.
