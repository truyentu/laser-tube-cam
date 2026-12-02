# Part correction R01 — LaserTubeCam source audit

Updated: 2026-11-15, Asia/Bangkok.

Scope: explain why the Part correction functions are visible in the R01 UI but
do not perform a correction. This is a read-only source audit; no source code,
approved package, prepared snapshot, or user-owned process was changed.

## Root cause

The current implementation is an intentional UI/transaction scaffold. It has
the TubeKit action map and destination surfaces, but it has no operation
producer registry and no operation-specific candidate builder. Every correction
entry is initially disabled, and `PartCorrectionFlow::availability()` always
returns `{false, reasonFor(operation_)}`. Consequently `Confirm` is disabled
for every dialog and `PartCorrectionFlow::commit()` returns `false` without
calling `DocumentController::commitPartCorrection()`.

`DocumentController::commitPartCorrection()` is only a generic PC-14 atomic
boundary. It can accept a producer-prepared `TubeDocument` candidate and has
stale/busy/result/locked/no-op guards, but no Part correction operation creates
that candidate. The passing commit tests construct candidates manually, so they
verify the guard rather than a working correction.

## Source trace

| Layer | Evidence | Consequence |
|---|---|---|
| Ribbon menu | `src/ui/RibbonToolbar.cpp:266-312` creates all 4/8/2 entries, calls `setEnabled(false)`, and assigns explicit missing-producer tooltips | Menu surface exists; actions are capability-gated |
| Source/context gate | `src/ui/MainWindow.cpp:423-438` enables the group only when workspace is not busy/result context and `workspace.partId` matches a `LayerProject::parts` entry | A source-only app with no active layer part keeps all three top-level buttons disabled |
| Action gate | `src/ui/RibbonToolbar.cpp:417-432` copies the source-part availability to every `pc-*` action | A valid source Part only opens the destination UI; it does not imply a producer exists |
| Flow availability | `src/ui/PartCorrectionFlow.cpp:52-56` hard-codes `enabled=false` for all operations | No operation can reach an enabled Confirm path |
| Flow commit | `src/ui/PartCorrectionFlow.cpp:58-70` rejects the unavailable state and ends with `return false` | No candidate is built and no document mutation occurs |
| Dialogs | `src/ui/dialogs/PartCorrectionDialogs.cpp:116-142` labels the preview as “no geometry producer”; `Confirm` follows `availability().enabled` | Forms are destination/UI evidence only |
| Manual vector controls | `PartCorrectionDialogs.cpp:102-114` creates Detection/Restore buttons without signal connections | Buttons have no behavior even inside the dialog |
| Rotate palette | `PartCorrectionDialogs.cpp:157-188` creates every rotate/delete button with `setEnabled(false)` and no handlers | Palette is a visual destination surface only |
| Selection mode | `src/ui/MainWindow.cpp:384-399` calls `flow_->commit()` on Finish and closes the strip regardless of the result | Finish cannot commit; an unavailable error is not surfaced by this path |
| Atomic boundary | `src/ui/DocumentController.cpp:242-309` validates context and commits only a supplied candidate | Correct guard exists, but there is no producer caller |

## Operation-to-producer gaps

| TubeKit operation | Current source state | Missing implementation needed |
|---|---|---|
| R corner adjust | No Part correction geometry producer; `ICurveOperations` has no fillet/R-corner API | Select section, compute radius/fillet topology, update 2D/3D/source curves |
| Mirror | No mirror transform service or operation state | Coordinate-frame-safe mirror of contour geometry and provenance |
| Rotate section / Re-rotate | Palette only; no section transform or re-rotation state | Rotation around the tube/chart frame, selection semantics, preview and undo |
| Quick set special toolpath | No special toolpath producer or operation data | Generate and validate special path, then invalidate/rebuild CAM |
| Draw text | `ISurfaceMapper`/`OcctSurfaceMapper` exists, but no font outline, text-to-contour, placement, or feature insertion producer | Font outline generation, tube-surface projection, layer/bridge semantics, provenance |
| Drawing wrapping line | `DxfWrapStage` handles imported DXF alignment/tiling only; no interactive Part correction placement flow | Pick/drag line, map to surface, persist resulting contour |
| Curve segment | No split topology operation in `ICurveOperations` or feature model | Split selected curve with stable provenance and valid closed/open semantics |
| Merge connecting line | No merge topology operation | Join compatible endpoints/edges and rebuild source chain |
| Break up the curve | No break topology operation | Break edge/chain while preserving valid contour identity |
| Split long hole | Recognition classifies holes, but no long-hole segmentation producer | Detect long-hole geometry, create segments, remap layers/process and warn about lost process |
| Replace as line | No line replacement operation (and no `replace` case in `reasonFor`) | Replace selected analytic/freeform edge with a line with tolerance/provenance checks |
| Auto anti-collision | No cutting-head envelope or collision solver | Machine-head geometry, sweep/interference solver, safe correction result |
| Manual modify contour vector | No detection/interpolation/vector-edit producer; dialog buttons are inert | Fresh detection, drag/add/remove, restore, validation and candidate generation |

Existing `OcctSurfaceMapper`, `OcctCurveOperations`, `DxfWrapStage`,
`produceCamPaths()` and `applyCamCraft()` are reusable lower-level pieces, but
none of them is wired to `PartCorrectionFlow` as a correction producer. The
current `ICurveOperations` API only exposes offset, lead-in, direction,
reverse, containment and nesting; it does not expose split/merge/break/replace.

## Verification

The source-level behavior is covered by the existing tests and was re-run:

```text
ctest --test-dir out/build/windows-cam -C Debug -R PartCorrection --output-on-failure
13/13 tests passed
```

Those tests deliberately assert the current contract: menus and destination
controls exist, source context enables the menu actions, unavailable producers
keep Confirm disabled, and the standalone PC-14 boundary accepts/rejects
manually supplied candidates correctly. They do not demonstrate a working
geometry correction.

The live-app comparison remains in
[R01-DIRECT-COMPARISON-20261115.md](R01-DIRECT-COMPARISON-20261115.md). The
retained R51 process is a separate user-owned binary/context from the R01
candidate; its disabled top-level groups are explained by the source-part/result
context gate, not by the R01 candidate being overwritten.

## Classification

- **Implemented:** TubeKit-matched menu labels/order, destination UI shapes,
  source/Result/busy gates, selection Finish/Cancel shell, PC-14 transaction
  guards.
- **UI-only:** all 14 correction operations; Draw text, long-hole and manual
  vector forms; rotate palette; selection strip.
- **Missing:** every operation-specific geometry/topology/surface/font/
  long-hole/special-toolpath/collision producer and persistent correction
  serialization.
- **Open:** native OEM parity, actual source mutation, persistence, CAM rebuild,
  Machine/hardware acceptance.
