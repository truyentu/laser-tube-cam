# Qt R51 — View mismatch closure

Date: 2026-11-15. Authority: `TK-VIEW-012/VW-R01-P1`, `MP-R01` and
`MM-R02-P2`. The final R51 executable is
`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r51.exe`, SHA256
`C07C9F45B4C61289CFA91C4C0ABDD097DC7F047DA86586A4C61049113B169947`.

## Verification result

- All-target Windows CAM Debug build exited `0`; the final serial CTest rerun is
  **726/726 PASS** (336.75s, receipt `debug_output/view-r51-ctest.log`).
- Focused View/Merge/CamViewer suite is **52/52 PASS**; producer/export focused
  suite is **57/57 PASS**; the combined focused command rerun is **74/74 PASS**;
  desktop policy suite is **38/38 PASS**.
- The R51 app-owned matrix contains **29/29** View diagnostic states at
  client `1366x768`, DPR1. Every state emitted a successful `view.json` receipt,
  and every owned diagnostic child exited. The manifest has 14 exact approved
  target pairs and 15 supplementary actual-only states.
- The review helper reports **PASS** for all state hashes, selected baseline
  integrity, ledger placeholders, six VW contracts, the MM-01…06 dependency and
  **35 top-level entries**.
- The rendered R51 review page passes **29/29 states** and local-link/image
  checks in the browser helper; supplementary actual-only states hide the target
  panel explicitly. Representative rendered review PNGs were opened.

## Visual findings

The approved target PNGs and R51 actual PNGs were opened at native size for
representative `workspace`, `display`, `measure-first`, `measure-result`,
`select`, `advanced` and `pseudo-advanced` states. The approved/actual contact
sheets for all 14 approved states and all 15 supplementary states were also
opened. Ribbon groups, control order, panel hierarchy, menu/dialog structure,
state meaning, Measure readout and Pseudo/Advanced affordances remain readable;
no new clipping or blocking overlap was found.

The remaining visual difference is scene context: the R51 product renders an
OCCT/controller fixture, while the approved VW target uses a schematic SVG
fixture. The native TubeKit source frame has a different Circle D100/result
placement context. These pairs are therefore `CONTEXT_MISMATCH`; no geometry,
camera transform, image mask or tolerance was changed to force parity. Font
rasterization and equivalent icons remain `ACCEPTED_COSMETIC` under the user
decision.

## Desktop and transport boundary

The authorized Pillow/GDI fallback captured an R51 workspace frame under
`debug_output/view-r51-desktop-a05/vw-workspace/workspace.png` with the exact
agent-owned process identity recorded in `DESKTOP.json`. During normal close,
that instance exposed a Microsoft Visual C++ Runtime Library abort dialog. The
dialog was captured and opened, the exact returned HWND/PID was selected after a
fresh inventory, one normal `WM_CLOSE` was sent, and PID `24692` was verified
absent. Recovery is recorded in
`debug_output/view-r51-desktop-a05/RECOVERY.json`. This is capture evidence only;
native Computer Use remains `UNVERIFIED` after OS error 3 and no native/OEM
parity claim is made.

## Scope boundary

The supported View scope is ready to freeze: UI/layout/state/workflow, supported
Section/Travel/ViewPathScene behavior, Pseudo consumers backed by validated
Merge groups, Measure, and grouped-Result export rejection are covered by the
current tests and R51 matrix.

The following remain explicit gates: exact native TubeKit geometry/placement
fixture (`R51-SCENE-01`), the OEM Similar algorithm (`R51-PROD-01`), Nest/Y-Face
Sort and other OEM geometry producers (`R51-PROD-04`), native transport
(`R51-NATIVE-01`), and OEM/full-workspace/Machine/hardware acceptance
(`R51-NATIVE-02`). Auto Merge and optional layer override are excluded. Export
presentation integration and user implementation acceptance remain open. Part
correction remains deferred and was not started.

Evidence: [R51-EVIDENCE.json](R51-EVIDENCE.json),
[R51-PAIRS.json](R51-PAIRS.json), [R51-REVIEW.html](R51-REVIEW.html),
[R51 mismatch ledger](R51-MISMATCH-LEDGER.md),
[TubeKit R51 source study](../../ui-reference/tubekit/VIEW-R51-source/SOURCE-STUDY.md).
