# PC-01 scratch fixture — R corner adjust

Status: **Native nonzero-R and earlier imported R0 branches observed**  
Owner: Part correction E1 behavior survey

## Latest fixture — native R5, 2026-11-17

[Nonzero-R evidence](../native-evidence/PC-01-r-corner-adjust-nonzero-20261117.md)
uses Add standard part → Rectangle90×50/R5/t2/L200 mm, both end Z angles0°.
Native wizard/current header confirm these values; no imported STEP or CAD
algorithm was needed. It is an unsaved in-memory scratch fixture, now undone.
Raw wizard03/04, baseline05, applied10/25/29/33/47 and final56 are in
debug_output/part-correction-pc01-nonzero-r01.

Radius sequence:5→4;4→8 retains4 (twice);4→7→8→9; Undo/Redo9↔8;
Undo to5;5→1 retains5;5→2; input3 Cancel/reopen2; Undo2→5; Undo Add.
The drawing/name line staysR5 and effective section varies; envelope metadata
90×50/t2/L200 remains. Same-view corner rounding visibly changes; exact arcs,
source topology/process/CAM/persistence remain OPEN. All scratch mutations/Add
undone; original Circle Result restored. No file was saved/exported.

## Historical R0 fixture — 2026-11-16

The remaining sections describe the earlier imported R0 fixture, not the
native R5 scratch used in the latest return pass.

## Purpose

Provide a deterministic rectangular section for checking the dialog contract,
effective-radius metadata and the processing-only behavior of **Section
correction → R corner adjust**. This fixture is intentionally scratch-only.

## Geometry and source identity

- One hollow rectangular tube, nominal `80 × 80 × 200 mm`, wall thickness `2 mm`.
- Initial imported section metadata showed `R0`; the viewport title also showed
  `Rectangular tube Width80 X Height80 X R0 X Thickness2 X Length200`.
- The source STEP is the existing controlled fixture
  `debug_output/tubekit-b02/fixtures/pc02-asymmetric-mirror.step`, SHA256
  `AF72AFDDEA6714FE588BF8CEC2C741F8A89C0D5AD4126F51C0C879550F76CA5B`.
- The fixture contains two diagnostic top-face holes from the PC-02 survey;
  those markers are not used to claim an R-corner geometry measurement.

No new rounded STEP was produced in this run. The OCCT scratch generator is
retained under `debug_output/part-correction-behavior-pc01-20261116/fixture-tool/`
but its executable could not start because the local OCCT/debug DLL dependency
was unavailable. Reusing the already imported rectangular fixture keeps the
native evidence reproducible and avoids inventing a rounded source geometry.

## Required context

- TubeKit executable: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`.
- User-owned process: PID `19852`, main HWND `134390`, title `EmpowerTubekit`.
- The PC-02 row was the current displayed part during the R-corner runs; no
  hardware, machine or motion command was issued.
- Units are millimetres. The native OEM frame and source-to-machine mapping
  were not exported and remain `OPEN`.

## Controlled branches

1. Baseline R0 → dialog default `0 mm` → Cancel.
2. Input `1` → Confirm → displayed title R1.
3. Reopen → default `1 mm`; input `4` → Confirm → displayed title R4.
4. Reopen → commit the zero expression with Enter → Confirm → displayed title
   R0. This final branch restores the fixture for the user.

The fixture is evidence for UI/metadata behavior only. Exact edge radius,
topology, source IDs, process ownership, CAM invalidation and persistence are
separate measurements.
