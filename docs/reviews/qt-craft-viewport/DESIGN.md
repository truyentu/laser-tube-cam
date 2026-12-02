# Craft/Layer Viewport V1 — design for Plan28

2026-11-14, Asia/Bangkok. **PROPOSED detailed contract / planning only.** User
agreed to the next milestone and preparation of Plan28. This document does not
record approval of a new visual package, R44 implementation acceptance, or a
product release. Execute source/review work first; exact UI delta review precedes
new UI binding. [Plan28](../../plans/qt-cam/28-craft-layer-viewport.md).

## Problem and outcome

R44 computes committed typed CAM paths and exports validated machine-neutral
jobs. Its current-part viewer still chooses legacy `ToolpathSet` or raw feature
boundaries. A successful Craft Apply therefore need not display its actual
geometry. Layer colors already exist for some boundary scenes; this is not yet
an actual Craft path presentation.

V1 displays the current part's **committed, current typed paths**. A visible
start, lead, compensated path or beam-off joint must correspond to those paths,
not an illustrative fixed marker or a new invocation of the legacy pipeline.

## Alternatives and selected approach

| Approach | Benefit | Cost / disposition |
| --- | --- | --- |
| A. Shared checked source sampler + read-only scene adapter | Uses existing chart/surface laws; keeps roles, normals, qualified IDs and segment breaks; same sampling semantics as Export consumer | Small extraction from the current consumer; requires unchanged G4 regression. **Recommended** |
| B. Make a synthetic Result/stock/job to call `evaluateCamJob` for a source | Reuses the job API without extracting its sampler | Invents result/stock context and can apply irrelevant bounds/repeats; rejected |
| C. Convert typed paths back to legacy `ToolpathSet` | Reuses much of the current viewer | Risks losing qualified identity, role breaks and chart provenance; rejected |

## Bounded scope

Required: current-part source geometry, all enabled supported contours, existing
selection/highlight, view-only layer swatches, existing Display toggles, serial
numbers and camera controls. Show raw and crafted geometry separately when
compensation changes a path. Supported Circle/sharp Square/Rectangle and accepted
G3 STEP/DXF reconstruction remain bounded by G4 capabilities. No new geometry
producer or implicit recipe is introduced.

The Result viewport remains the existing result-owned source-boundary scene.
It must not display a current-part overlay. Physical placed CAM paths, machining
timing/head motion, picked tools, advanced authoring and unsupported profiles
remain separately OPEN. Result stale rejection and Export guards remain intact.

## Data flow and ownership

1. `DocumentController::camPaths(partId)` already rejects a stale/missing cache
   using `matchesCamInputs`. Add a presentation accessor that returns raw and
   crafted immutable pointers **only from that same validated cache**.
2. A pure scene adapter validates PartId, epoch, enabled contour coverage, layer
   IDs, source/input stamp and profile. Raw reuse can retain earlier demand and
   Craft revision; follow `CamGeneration.cpp::stampsMatch` by normalizing only
   those two raw stamp fields in a detached comparison. Geometry/epoch/profile/
   contour/layer/source identity must match; crafted stamp must match exactly.
   It samples raw/crafted segments into
   detached local XYZ values using the existing surface law and a shared checked
   sampler extracted from `cam_job_consumer.cpp`.
3. `MainWindow` selects source vs Result presentation. Source overlay refresh is
   keyed to generation, PartId/epoch, input stamp, layer revision and validated
   cache identity. Selection/view-only changes do not regenerate geometry or
   repeatedly reset the camera.
4. `TubeViewerWidget` renders that detached scene with OCCT, preserving separate
   segment objects and stable ContourRef-to-feature mappings. One redraw publishes
   a complete scene, including captured layer styles; on failure clear the previous Craft objects and show the
   existing scoped status/reason. Never retain a partial or foreign scene.

The adapter and renderer cannot call Generate, compile, Craft Apply, Nest, Sort,
Save or Export. Missing cache shows source boundaries plus an unavailable reason.
The existing explicit Craft Apply (including its validated no-op path) may build
cache; Export's existing preparation may build it independently. On a later
presentation refresh, a valid cache may be displayed without further mutation.

`layerPreviewBlocked_` currently fences legacy playback/toolpaths after edits.
A valid typed geometry overlay must not be rejected merely by that flag or by
missing feed/power/pierce suggestions. It does not enable playback or imply a
machining recipe. Invalidate typed presentation using its actual cache inputs.

## Geometry and style contracts — proposed target adaptation

| ID | Required behavior | Authority / limit |
| --- | --- | --- |
| CV-01 | Only a complete, current source cache is shown as CAM geometry; stale/missing/invalid cache clears old overlay | G4 identity/revision rules; source boundaries remain distinguishable |
| CV-02 | White start marker at first committed motion node; if LeadIn exists this is the lead entry, otherwise first cutting/engraving node. Show only under existing Path Starts toggle | Manual34 white start + G4 ordered segments. This precise lead-entry interpretation is PROPOSED and requires T02 review |
| CV-03 | LeadIn/LeadOut follow actual separate segments; distinguish in/out by solid/dashed red treatment inherited from B03 | B03 illustrative colors/styles; real points from G4, exact OEM trajectory not claimed |
| CV-04 | Raw compensation reference white, actual Cut/Engrave path assigned-layer color. Do not draw an extra coincident raw wire when offset is zero | Manual38, B03 compensation, SL catalogue. Different raw/crafted start/order alone does not mean geometric offset |
| CV-05 | MicrojointGap is beam-off; do not connect it as a cutting wire. Draw a separate orange dashed gap indication at actual endpoints; start movement follows committed order | Manual40/41, B03 marker meaning, G4 real gaps. Orange dashed full-gap indicator is PROPOSED |
| CV-06 | Layer color comes from each contour's assigned LayerId. Selected dotted highlight remains legible. Single swatch click remains view-only and does not reassign/filter geometry | SL-02/04, B07; historical swatch assumptions must be checked against selected functions |
| CV-07 | Display/selection/camera/Cancel cannot change dirty, content/Craft revision, demand, order, placement, source bytes or exported geometry | Existing explicit-stage contracts |
| CV-08 | Part switch/New/Open/Result switch and failed Apply cannot leave a foreign or stale overlay; valid unchanged Apply does not bump revisions | G4 atomic Apply and current context |

No fixed schematic marker may substitute for a missing path. Raw boundary
traversal markers must not be labeled as committed Craft starts. In a no-cache
scene, keep the existing boundary meaning explicit in its tooltip/status.
Selection styling must not recolor all Lead/Gap segments into indistinguishable
Cut wires. Reference/gap/lead decoration must not add extra selectable contours.

Sampling preserves analytic DTOs; only display points are tessellated. Reuse
G4 tolerances (`chordCut=0.01mm`, `chordEngrave=0.05mm`, `maxSegment=2mm`) and
surface normals/incident rectangular faces. Bound complete source presentation
to 1,000,000 samples **including raw and crafted**; count before allocation,
reject overflow/invalid primitives with qualified error. No joining end-to-start
across separate segments, gap roles, seam windings, contours or parts. Scene
construction does not duplicate offsets/seams or modify serialized curves.

## Same-context fidelity and fixture policy

B07 is the shell authority, SL-R02 its layer integration, and B03 the Craft
semantics/style reference. B03's older left inspector does not replace B07's
Library/current-context hierarchy. Read [source coverage](SOURCE-COVERAGE.md)
for exact manifests and the images actually inspected in planning.

T02 defines a new review delta on the inherited shell, with matching data and
state manifests. Use a D50/t2/L200 current part for the four physical effects and
a B07 Circle D100/t2/L100/demand3 shell fixture separately. Do not compare those
fixtures as if identical. A same-fixture target includes library contents,
demand, Results/repeats/checks/lock, active source/result, selected ContourRefs,
Craft inputs/revision, layer catalogue, toggles, client1366x768 and DPR1.

Exact approved images remain unchanged. A new target may illustrate paths by an
explicitly documented projection; its geometry is a review illustration, not
TubeKit numeric evidence. Actual Qt geometry must be checked independently
against typed DTO/surface samples. Real OCCT solid/shading differences are
reviewed and bounded to the viewport, never used to exempt shell/control drift.
QT-G08 only changes for the exact same-context states actually inspected.

## Picked-tool assessment

Manual34/40 describes click-on-contour placement and Escape/right-click exit.
Historical B03 did not execute these native tools; approved HTML maps clicks to
fixed illustrative points. Current `StartIntent` / `MicrojointIntent` do not
provide a reviewed exact picked parameter contract. Coordinate-to-curve hit,
seam/face ambiguity, persistence, multiple joints and atomic edit semantics would
require a separate contract and tests. **Picked Start/Microjoint stay OPEN and
outside the required Plan28 V1 exit.** T01 may collect read-only/native evidence
when useful, but must not activate these product commands by inference.

## Verification and review gates

- T01: retain historical vs newly observed source evidence separately; live
  changes only on an identified disposable TubeKit fixture. Preserve user data.
- T02: present exact overlay states and CV-01..08 contracts in a new review
  package; approval is required for the new representation choices before UI
  binding. Existing B03/B07/SL approvals stay effective.
- T03: TDD on shared sampler/adapter with independent numeric oracles; retain
  all G4 consumer/codec/atomic export behavior.
- T04: TDD controller/UI integration; actual final-binary render and desktop
  verification using supported Computer Use or authorized exact-app GDI.
- Build/behavior, selected-baseline integrity, numeric geometry and visual
  fidelity are distinct receipts. Font/equivalent icons ACCEPTED_COSMETIC;
  missing controls, clipping, layout or workflow changes must be fixed.

No hardware, Machine output or downstream compatibility is claimed. Plan28
source/review execution can proceed from the user's milestone agreement; new
visual-contract approval and implementation release must be recorded explicitly.
