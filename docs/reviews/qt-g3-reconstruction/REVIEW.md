# R43 — G3 supported-runtime reconstruction closed

Final verification: **2026-11-14 02:21 +07:00**. G3 persistence is closed for the
supported runtime matrix below. **Full R5 and G4 remain OPEN.** This records
engineering verification, not a new design approval or user implementation
acceptance. Unsupported geometry remains explicitly unavailable.

User authorized finishing G3 on2026-11-14. This continues approved G0/Plan25 and
[Plan26](../../plans/qt-cam/26-g3-runtime-reconstruction.md), on the existing Qt
project. No new UI baseline, advanced-authoring wizard, production writer or G4
acceptance is introduced.

## Supported-runtime contract

Every successful Qt Save must have a reconstructable authoring recipe matching
the actual source geometry. Open reconstructs an isolated candidate before
replacement. Source files are embedded at import acceptance; Save/Open and source
display must not depend on mutable original file paths. Result stamps/order/stale
state are retained, never refreshed to make stale results appear current.

| Source | Reconstruction scope |
| --- | --- |
| Circle | Straight hollow source, preserved end IDs1/2, nonzero round seam |
| Square/Rectangle | Existing sharp-corner parametric solid producer and exact end corners; widthZ/heightY matches mapper/viewer; angular seam0 |
| Parametric holes | Existing real through-hole builder + recognized cut contours, preserving explicit end contours and hole recipe |
| STEP | Accepted hollow round geometry with cut features; thickness established from concentric inward surfaces, Auto/X/Y/Z/preview options retained; corrupt/profile-mismatched sources rejected |
| DXF | Round/Square/Rectangle surface mapping; scale then counterclockwise2D rotation then offsets, optional axial repeated copies; round seam applied by mapper; deterministic copy-major IDs and bounded points |

Codec vocabulary exceeds the geometry engine. Ellipse/Stadium, angled ends,
rounded parametric corners, marking-hole solids, nonzero rectangular angular seam,
unsupported import adapters and arbitrary CAD recognition remain geometry/authoring
gaps. The existing UI continues to show its unavailable branches; no substitution
with Circle and no silent ignoring of recipe fields is accepted. Supporting these
is not implied by persistence closure for supported runtime sources.

## Implementation and observed findings

- `pipeline/SourceGeometry` is the common real-solid/contour producer used by Circle
  creation and portable parametric restoration. It never generates toolpaths.
- `TubeInfo`/`StepImportStage` now propagate measured thickness; axis hint is set
  after reader transfer (transfer previously reset it). STEP restore compares the
  regenerated profile before accepting saved authoring values.
- `DxfWrapStage` now actually applies rotation and tiling. Invalid or excessive
  transforms fail before generated point allocation; rectangular periodic mapping
  uses bounded-time modulus.
- `saveProject` preflights reconstruction and checks each source contour's type,
  through flag and3D points against the recipe before beginning the atomic write.
  The original token is retained across preflight and I/O; failed saves cannot
  clean dirty or overwrite an old file with an unreconstructable project.
- STEP/source-hole viewport rendering rebuilds the solid from accepted bytes/spec;
  it does not reread the old source path or replace the STEP body with a generic
  profile envelope after Open.

TDD: first5new tests failed for the intended missing behavior. The first geometry
run passed7/9: Rectangle's real solid swapped width/height, and one test compared
the neutral current Circle with the DXF instead of explicitly activating the saved
DXF PartId. The solid frame was fixed and the test context corrected. Existing
persistence33/33 passed. A new Save test then exposed silent loss of changed runtime
geometry; the recipe/geometry fence fixed it. Mixed Nest initially correctly rejected
different stock lengths in the same retained section; the QA fixture was changed
to matching stock lengths, not the product policy. Focused12/12 then passed.

The unsupported-recipe matrix subsequently exposed ignored rectangular seam;
explicit rejection was added. All14 G3 tests are included in the final422-test
regression; the intermediate counts above document the debugging sequence.

## Final verification

- Final R43: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r43.exe`, SHA256
  `C1E1F865BD8F7CBED82D6654AC689AA9B251D8A5A7C653A1D9EFE7CA0ACAD320`.
  All-target Debug build and latest persistence-test build exit0, Machine OFF.
- Full CTest **422/422**, helper **54/54**, official selected baseline integrity
  **11/11 PASS**. G3 **14/14** is an overlapping subset of CTest.
- Actual Save and separate-process Open retain **6 sources/7 results**, clean
  dirty state, layers/Craft/demand/order/locks/repeats and no toolpaths. Fresh
  semantic SHA256 on both sides:
  `8db33706f4d01adbb39be8b2c3dc271f8f8c188f4aee079fa628ad2f56e6fe02`.
- The app-owned driver calls the real controller to change demand3→4 before
  Save. Separate-process Open retains Stale, old result stamps and disabled
  playback/review; `contextExportCurrent` is disabled in the layout receipt.
  Stale Save/Open semantic SHA256:
  `2a5e4b9701b4ab215d6108edf49a1b597e3a3cc39fd91dabe204a3fbba9ab373`.
- Final R43 rejects a copied fixture with Square angular seam30, displays
  `Nonzero rectangular seam has no verified angular adapter` and leaves the
  initial empty workspace intact. Harness exit1 is **EXPECTED_REJECTION**.
  Preservation of an already populated project/selection is separately tested.
- **11 actual PNGs +2 exact selected reference PNGs +2 comparison sheets opened**,
  client1366×768/DPR1. Source bodies/contours, result and stale/error states were
  inspected. Full-workspace fidelity remains **CONTEXT_MISMATCH**; font/icons
  **ACCEPTED_COSMETIC**. See [visual findings](VISUAL-QA.md).
- Ten diagnostic child processes exited; exact PIDs were checked absent. Only
  user TubeKit PID19852 remains, untouched. No active build/test/Qt process.
  Native CUA and GDI interaction were not repeated in this run; R42 desktop
  evidence remains attributed to R42.

Logs, source/binary/fixture/reference/image hashes and per-process receipts:
[EVIDENCE.json](EVIDENCE.json). Inline review: [CODE-REVIEW.md](CODE-REVIEW.md).
No approved/prepared/R42 evidence bytes were modified.

## Remaining boundaries

The unsupported geometry listed above belongs to the geometry/advanced-authoring
track; JSON transport does not make it an accepted producer. Square/Rectangle and
hole reconstruction do not enable new authoring wizard branches. STEP evidence
covers hollow Round with cuts and the tested options; arbitrary or rectangular
STEP recognition is not declared complete.

T04-job/T06/G4 still requires accepted normal/arc/units/power/path producers,
full cam-job serialization and real consumer offset-once acceptance. The permanent
`RequiredCapabilityMissing` production fence remains. No production writer,
machine output or hardware acceptance is introduced. G4 was not started.

R42 preserved hash: `9777CF581DF55F68E8A0C24B68EB6F06C8CCFA8DC0E5C33E500AC9A8BA65B9BE`.
