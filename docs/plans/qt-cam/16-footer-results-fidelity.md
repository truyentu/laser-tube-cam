# Footer / Results fidelity correction

Execute inline using the existing UI Inspire workflow; user authorized sequential
correction of remaining R04 findings. No agents, commits/worktrees, system changes
or new design approval. Authority: TK-LAYERS-008-SL-R02-P1, BASELINE SHA256
2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010.

Goal: correct footer menu arrows/overlap first, then Results text/checkbox/column
edges and nearby status presentation where supported by exact source measurements.
Preserve native menu actions, result selection, model revisions, disabled capability
guards, other shell regions and approved/prepared bytes. No engine adapter work.

Root cause before edits: footer QToolButtons with setMenu/InstantPopup inherit menu
indicator rendering but stylesheet reserves no space. R02 footer is live text
"☷ Select　 Sort ▾". Results uses explicit Qt blue text and native table indicators,
while R02 uses inherited #222 body text and browser checkboxes; Fresh is a 9px span.

- [x] Inspect exact R02/actual crops and browser geometry/fonts/checkbox metrics.
  Record region/control → MainWindow footer, NestingResultsWidget table, PartsList
  checkboxes and status labels. Decide minimal local fixes from the measurements.
- [x] Preserve a298 executable and changed source files; fresh-observe/close only
  the agent QA app with supported controls, verify process absent before relink.
- [x] Correct footer native indicator/text spacing; capture workspace and inspect
  before continuing. Prefer suppressed native indicator plus exact live glyph over
  extra menu chrome. Keep menu/click/keyboard behavior.
- [x] Correct Results colors/tag text/checkbox geometry and measured column edges
  in the existing widgets/delegate. Preserve table items/roles/flags and selection.
  Visual before/after checks cover pure style changes; add behavior test first only
  if behavior logic must change. Do not test style constants with mirrored tests.
- [x] Build Debug/Machine OFF, relevant CTests, final same-hash captures for 5 dialogs,
  part/result workspace and separate OCCT contexts; open every selected image.
- [x] Final-hash desktop smoke: footer menus/selection, editor Cancel, Assign/revision
  and Cancel. Preserve any failed input/capture receipts; never blind replay.
- [x] Create R05 review/findings/manifests, browser/link/hash/approval checks; update
  CURRENT/status. Explicitly retain unresolved visual/capability/engine limitations.

Build/test/capture route: existing tools and build-and-capture pattern, with unique
new output names under debug_output/qt-shell-r05 and debug_output/qt-workspace-r02.
Do not replay old one-shot writers. New hashes require a fresh verification cycle.

R05 recorded: BUILD02 hash8212,60/60tests,9captures,26desktopPNGs/23receipts,3browserpages/41images. Strict visual residuals remain FAIL; see docs/reviews/qt-shell-r05/FINDINGS.md. Plan execution recorded, not full UI/engine acceptance.
