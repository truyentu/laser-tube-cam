# Plan28 source coverage and initial audit

2026-11-14. **Planning evidence; no fresh TubeKit input or Qt launch.**
[Design](DESIGN.md), [plan](../../plans/qt-cam/28-craft-layer-viewport.md),
[machine-readable checks](PLAN-CHECKS.json).

## Authority inspected

Registry [APPROVALS](../../APPROVALS.md) selects the following existing packages.
Historical `NOT_REVIEWED` copy inside frozen SPEC/images does not override it.

| Scope | Selected baseline | Actual manifest SHA256 |
| --- | --- | --- |
| Craft | TK-CRAFT-003-B03-R01-P1 | 1119F184563C663FBFC566EFC971889743625FAF026849BD8B3ADB305C0F0957 |
| Main | TK-MAIN-001-B07-R01-P1 | AF5BE421E7949E0DB157AAD694A544551743A7B045EFC3DC4169FDB44E6E59F4 |
| Layers | TK-LAYERS-008-SL-R02-P1 | 2266DB5FA5D11F031C61AE48F4723055C0325EC06C31E42077C1BF1220C0F010 |

Read B03 SPEC/functions/manifest, B03 source dossier, G4 Craft contract, R44
current status/coverage, Plan21 and source/consumer/controller/viewer code.
R44 SHA256 rechecked:
`6E1ED6D98838CB7290AC5FB34F19553BF8E3728EF3F4E667FC571CDA0DAF9869`.
This is the already verified product, not a Plan28 candidate.

## Images opened in this planning session

Paths below are actual image-tool inspections, not file-presence checks.
Their hashes/dimensions are in PLAN-CHECKS.json. Twelve PNGs total:

- Manual physical/printed34,35,38,40,41 under
  `docs/ui-reference/tubekit/B03-manual/TK-MANUAL-pdf-NNN.png`.
  Corresponding extracted text read; page41's text has only its title/page
  number, so parameter evidence comes from the opened full image.
- Approved B03 `screens-v3/start-applied.png`, `lead-applied.png`,
  `comp-applied.png`, `micro-applied.png`.
- Approved B07 `screens/part-context.png`.
- Approved SL-R02 `qa/screens-r02/workspace.png`.
- Historical real TubeKit `B03-source/19-lead-applied.png`.

Original manual: [TubeKit.pdf](../../raytools/TubeKit.pdf), SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Edition/build match UNKNOWN. Historical B03 app version2.0.0.53437; no fresh
About/version or desktop screenshot obtained in this planning turn.

## Evidence vs missing observations

| Topic | Established source | Classification / next useful observation |
| --- | --- | --- |
| Path start display | Manual34 shows white point and describes Path Starts toggle | MANUAL; actual typed lead-entry interpretation is a target proposal |
| Lead | B03 native19 shows Set lead log and small marks; native dialogs and Cancel observed historically | HISTORICAL OBSERVED, exact trajectory not proven; T01 capture before/after on owned fixture |
| Compensation | Manual38: white original/green compensated trajectory; recommendation before Nest | MANUAL; B03 native Compensation Apply was not executed. T01 target this missing visual effect, not repeat all dialogs |
| Microjoint | Manual40 shows uncut gaps,41 count/interval controls | MANUAL; native batch Apply result/count/gap positions remain OPEN |
| Layers | SL/B07 approved assigned colors and separate view-only swatch | APPROVED target; no inference that OEM has the same eight-layer catalogue |
| Picked tools | Manual34/40 describes tool mode exits | MANUAL; native exact click result and authored-parameter contract OPEN; defer implementation |
| OEM exact numerical solver | No proprietary path extraction/algorithm evidence | OPEN; Plan28 renders G4's approved engineering semantics |
| Full workspace | Existing R44 scope has CONTEXT_MISMATCH | OPEN; a new same-data/context manifest and pair are required; no automatic global PASS |

T01 resolves bounded visual gaps using the available app/manual. If fresh live
input cannot safely preserve user state, continue with manual/approved evidence,
label the target adaptation, and record native-only gaps without inventing PASS.
An unknown OEM default/solver result never becomes a prerequisite to drawing the
already validated G4 contract. A material workflow ambiguity goes to T02 review.

## Code audit — observed reads

| Existing file / behavior | Consequence for Plan28 |
| --- | --- |
| `src/ui/MainWindow.cpp:887`, `refreshViewport` | Chooses legacy ToolpathSet or boundaries; does not render `camPaths` |
| `MainWindow.cpp:979`, layersChanged callback | Replaces paths with boundaries when legacy preview flag is blocked |
| `MainWindow.cpp:1163`, refreshLayerBindings | Boundary layer colors already exist; keep them, add typed roles rather than claiming no color support |
| `src/ui/TubeViewerWidget.cpp:675`, displayToolpath | Legacy angle mapper/point roles; avoid lossy conversion of typed chart paths |
| `TubeViewerWidget.cpp:868`, displayFeatureBoundaries | Adds boundary traversal start markers; not proof of Craft start |
| `src/ui/CamGenerationFlow.cpp:52`, camPaths | Current-cache validation already available; reuse |
| `src/ui/CamGenerationFlow.cpp:78`, commitCraft | Atomic typed cache commit already implemented; display must not reapply |
| `src/ui/DocumentController.cpp:275`, finishLayerCommit | Legacy blocked flag can be true despite valid typed cache; separate meanings |
| `src/core/cam_job_consumer.cpp` | Private subdivision/chart sampling functions can be extracted and shared; retain numeric behavior |
| `src/ui/LayerReviewScene.h` | Schematic fixture is capture-only; never install it as product overlay |

Initial environment: Node26.13.0; PyMuPDF1.28.2/Pillow13.0.0 and Chrome available
per doctor; host image tool successfully opened all12 images. Selected packages
12/12 verify PASS. CMake cache Machine OFF/OCCT ON, VS2022; about4.99GiB free on C:.
`git` unavailable in PATH and standard `C:/Program Files/Git/cmd/git.exe` absent;
no Git history/status claim, no install/worktree/commit. File hashes pin inputs.

Read-only process inventory found user TubeKit PID19852, no Qt/CMake/CTest/MSBuild
task process. Other Python processes belong to NotebookLM/another project and
were not touched. No agent desktop process was created or retained. Runtime
inventory does not prove current window context or native Computer Use health.
