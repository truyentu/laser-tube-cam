# GP master W20 — accumulated Move, Clear, frame and Lead

2026-11-21, Asia/Bangkok. **DONE_BOUNDED / full GP-09 and survey PARTIAL**.
Native TubeKit only; Qt/product/helper/approved bytes unchanged. Master execution
continues directly to W21; residuals remain in W22–30/W34.

## Source and current identity

MANUAL: TubeKit.pdf §2.3.9 physical/printed46 describes selected graphics moving
in X/Y, without defining the 3D/global/source frame. Text and full-page
`behavior-survey/manual/TK-MANUAL-pdf-046.png` inspected again in this resume.
Manual SHA256 remains the master plan identity.

OBSERVED: reused user-opened `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID24212,
main HWND48369402, visible/not minimized, bounds[2,42,1366,768], PNG1364×726.
Exact-app Pillow captures and guarded input; native AX/value/scroll used.
Native screenshot previously UNVERIFIED, not retested here. Independent
client/monitor/DPI mapping remains unverified. No app launched/closed/killed.
Free C: space at resume approximately4.5GB.

Raw evidence: `debug_output/gp-master-w20-20261121/` (project root), indexed in
`INDEX.json`. Images001–020 are inherited from the preceding partial W20 run;
021 onward were opened during this resume. 051/069 were not produced after
input/after-capture failures; actual outcomes were recovered without replay.

Fixture is **F04**, gp06-corner-manual-r0-20261119, rectangular80×80/R0/t2/L200:
flat F40 hole serial3 and corner-wrapping C60 serial2. The first library row
can remain highlighted while title/current viewport is F04; row highlight is
not evidence of active source. All checksOFF/Results empty.

## Accumulation and Clear — measured native 3D coordinates

Coordinates are TubeKit Measure readouts on vertices, in mm; they are not source
STEP coordinates or 2D editing coordinates. No recovered internal transform claimed.

| Stage on F40 | First corner | Opposite corner | Measured diagonal / quantities | Images |
|---|---|---|---|---|
| Original | (−25,80,−40) | (−5,120,−40) |44.7214; X20/Y40/Z0 |007–008, AX log |
| Move X+3/Y0 | (−28,80,−40) | (−8,120,−40) |44.7214; X20/Y40/Z0 |014–015 |
| Then X0/Y+6 | (−28,86,−40) | (−8,126,−40) |44.7214; X20/Y40/Z0 |022–023 |
| Clear move | (−25,80,−40) | (−5,120,−40) |44.7214; X20/Y40/Z0 |026–029 |
| Undo Clear | (−28,86,−40) | (−8,126,−40) |44.7214; X20/Y40/Z0 |030–033 |
| Undo second Move | (−28,80,−40) | (−8,120,−40) |44.7214; X20/Y40/Z0 |034–037 |
| Undo first Move | Original visible position | — | No additional endpoint measurement at038 |038 |

Clear removes the accumulated Move effect, not only the latest delta. Each Move
and Clear has its own Undo unit. Redo firstMove039, secondMove040, Clear041
visibly restores their respective states/logs. Undo042–044 returns the baseline.
Do not report additional coordinates for the Redo images: these were visual
and history checks, not independent new measurements. Unselected C60 retains
its visible position throughout this F40 series.

## Same input on another face and across an R0 corner

C60 is one contour spanning the native X=40 and Z=−40 faces. Input MoveX+3/Y+6
was applied once, with both fields visually verified054.

| Sample | Original / restored | Moved | Evidence |
|---|---|---|---|
| C60 edge on X=40 | (40,70,−25) → (40,130,−25), length60 | (40,76,−28) → (40,136,−28), length60 |048–049 /057–058 |
| C60 edge on Z=−40 | (25,70,−40) → (25,130,−40), length60, measured after Undo | (22,76,−40) → (22,136,−40), length60 |062–063 /066–067 |

OBSERVED: formX+3 maps to decreasing nativeX on the bottom face and decreasing
nativeZ on the right face; formY+6 increases nativeY on both. Both samples stay
on their respective tube faces. This distinguishes the tested behavior from
one rigid translation in global XYZ. It is consistent with a surface/developed
offset; the complete wrap/seam/curved mapping and source-STEP transform remain
OPEN. No full developed path-length measurement made.

View selection059–060 resulted in native log **Top view**, despite the menu
coordinate intended as Bottom. Report the sampled Z=−40 plane and actual log,
not a camera-name assumption. Undo064 removed the only corner Move.

## Lead coexistence control

F40 selected068. Lead071: Line90°/6mm in, Line90°/3mm out, selected graphic,
both hole/cutoff rolesON, change-startOFF. Apply072; native scroll073 enlarged
the control. Values are inputs/session memory, not measured output lengths.

MoveX3/Y6 074–077 translates the contour and orange Lead/start marker together.
Clear move078–079 returns the contour to its original position and retains the
visible orange Lead and its displaced free-end marker. UndoClear080 restores
the moved contour plus Lead; UndoMove081 leaves Lead at original contour;
UndoSetLead082 removes Lead. Thus bounded **Lead retention** is discriminated
for this ordering. Exact lead metrics, reverse ordering and other recipes remain
W22/W34; no metadata claim from pixels.

## Input recovery and own-edits ledger

- Click050→Move opened the dialog, but omitted after-title caused main capture
  occlusion refusal. Fresh inventory and modal capture052 recovered; no replay.
- A REPL closure used already-consumed050 instead of054 for one Confirm attempt;
  the guard refused it before input. Correct054 was used once for Apply055.
  Existing action sidecar for050 may reflect the later refusal; do not infer
  the first successful input was never sent from that overwritten receipt.
- Click068→expected Lead actually invoked **Outer/Inner cut** at the adjacent
  icon. No Lead modal existed; fresh capture070 and AX/log established outcome.
  Own Outer/Inner command was undone083 after the three subsequent edits.
  The initially unchanged Undo tooltip did not establish no history: after
  UndoSetLead it exposed UndoOuter/Inner. No unrelated user edit was undone.
- A tool-output forwarding error after031 did not affect app state;031 was
  opened separately and the Measure click was not repeated.

Eight distinct own edits: firstMove, secondMove, ClearMove, cornerMove,
Outer/Inner, SetLead, Move-with-Lead, Clear-with-Lead. All undone. First three
were also Redone/Undone as independent units. F04 import retained; next Undo
is **Add from file — DO NOT RUN**. Final084: original F04, no selection/modal/
Measure, checksOFF, Results empty, pathON/HighlightLeadON/RenderingOFF.
Form Move reopened0/0; Lead form remembers the displayed6/3 recipe.
User TubeKit retained for continuous W21 work. No Save/Export or disk claim.

## Disposition

W20 bounded accumulated Clear/history and two-face frame questions answered;
Lead coexistence positive recorded. GP-09 validation/scope/sharing/freshness/
persistence/open/end/seam/curved cases and other processes remain explicitly
queued. No algorithm/OCCT/producer/build/product tests performed.
