# R31 — bounded shared-section stock implemented

2026-11-13. **IMPLEMENTED / BEHAVIOR_VERIFIED / REGIONAL_UI_VERIFIED**.
Full workspace and result 3D remain **CONTEXT_MISMATCH / DEPENDENCY_OPEN**.

The user authorized finalizing the shared-section contract and editing the actual
Qt project. The implementation follows [contract20](../../plans/qt-cam/20-shared-section-stock.md)
and the [native source study](../../ui-reference/tubekit/shared-stock-20261113/SOURCE-STUDY.md).
This is an implementation receipt, not a new design approval or OEM solver acceptance.

Executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r31.exe`.
SHA256: `dc176d5ac289d28c5dc31f9e8c765d09194cca22732fa86a6db72e3e1671a97f`.
Configuration: windows-cam Debug, machine mode OFF. R30 and approved bytes retained.

## Resulting behavior

- Compatible source parts share a section policy, stock availability and mixed
  Auto patterns. Section identity excludes axial length and PartId; source demand,
  contour ownership and placement identity stay independent.
- Round radius/wall and conservative rectangular dimensions define the key.
  Invalid/unknown profiles are isolated. Material and universal OEM compatibility
  are not established. Shared availability includes retained locked repeats;
  conflicting lengths/policies and insufficient pool fail atomically.
- Fresh locked stock permits compatible manual insertion, move and remove while
  retaining its lock. Auto retains the locked row; stale/busy/fit/demand guards
  still apply. Sort's lock restriction is unchanged.
- Auto/manual dialogs have one row/Section option per compatibility key, with the
  existing B04 groups, columns and Confirm/Cancel staging. Checked scope still
  selects individual sources, including a non-representative member of a group.
- Snapshot restore validates source-profile/key agreement and result membership.
  Failed operations and Cancel preserve state; explicit successful mutations use
  the existing single revision transaction.

## Verification

Full CTest **246/246**, zero failures, independently completed again after resume
(`debug_output/shared-r31-ctest.log`, exit0). The prior final accepted run also
passed246/246. Desktop helper policy suite **42/42** is recorded in
`debug_output/shared-r31-helper-tests.log`. RED receipts precede implementation
for the two real-Circle UI regressions and idle stock-input selection regression.
Core/UI regressions cover mixed patterns, pool conflicts/shortage, retained repeats,
per-source demand, OD/wall separation, locked manual edits, empty anchors,
stale/busy/context rejection, snapshot corruption, checks and revision atomicity.

Five final normalized captures, all individually opened, are in
`debug_output/qt-workspace-r02/r31-qa-{nest-dialog,manual-stock,shared-dialog,shared-auto,shared-placement-menu}/`.
All five diagnostic children exited0; capture receipt pins the same executable
hash. All five independent shell geometry/controls checks PASS at client1366×768,
DPR1. Two native-size dialog comparisons were opened at
`debug_output/r31-comparisons/{nest-dialog,manual-stock}.png`.

Authority is the selected B04 R02 baseline
`74c220f4c9876a5f86a7d2df4a70370df3df22b91d34092e766d3c5c0d19cb77`,
with B07/R02 shell authority. Auto/manual groups, table columns/editors, title,
header, footer and buttons retain their reviewed geometry. The Placement menu
retains the three actions and Close. Fonts and equivalent icons are
**ACCEPTED_COSMETIC**. No clipping was found in the changed dialog/menu controls.

The historical three-profile capture uses Rectangle for the Stadium-named source;
its wrapped section label is readable but the fixture differs. Advanced geometric
options are present and disabled, not implemented. The shared fixture's numeric
accounting matches the surveyed example (locked mixed3/span404/remnant5596;
remaining D100auto2/span302/remnant5698; D80auto1/remnant5800), but its viewport
still shows the active source, not result-owned stock geometry. These facts
prevent a whole-state or full-workspace fidelity PASS.

## Final-binary desktop smoke

The existing agent-created R31 PID15452 was reused, not relaunched. All33 successful
Pillow/GDI PNGs under `debug_output/r31-desktop/` were individually opened.

| Branch | Observed outcome | PNG |
| --- | --- | --- |
| Real wizard fixture | D100/t2 sources L100 and L200, Requested1 each | 06,13–17 |
| Shared Auto / Cancel | One section row; Cancel leaves no results | 19–20 |
| Auto Confirm | One mixed row:2 placements, span302, remnant5698,5.033%; each unplaced0 | 21–23 |
| Locked move | P2 Move earlier enabled; strip's longer placement moves first; lock and metrics retained | 24–27 |
| Locked remove | Remove first now restores L200 unplaced1; L100 stays0; span100/remnant5900; lock retained | 28 |
| Checked-source insertion | Unchecking L100 enables Place for L200; insertion restores mixed span302/remnant5698 and unplaced0; Place then disabled | 29–30 |
| Auto retention | Confirm keeps the one mixed locked row and both source demands | 31–32 |
| Manual grouping / Cancel | One Section option for both sources; Escape closes dropdown; Cancel preserves result | 33–36 |

Desktop frame1382×744, rect[-8,-8,1374,736]; desktop client/DPI not independently
measured. Do not merge these dimensions with normalized client1366×768 evidence.
Revision/identity assertions come from tests; desktop screenshots alone cannot
establish internal revisions or byte-for-byte row equality.

Four after-capture attempts used a mismatched destination title (one before this
resume, three after). Fresh inventories/captures recovered each transition without
replaying input; failed receipts remain. Native accessibility exposed only Qt
panes, so GDI images established field focus; native Ctrl+A/type_text entered200,
then a fresh GDI frame verified it. Native screenshot was not retested or repaired.

After the final frame the exact main received native Alt+F4. Immediate list was
transient; subsequent GDI list[] plus absence of PID15452 and a fresh native
inventory confirm main and console exited. No QA process/job remains. The user's
TubeKit remains open and received no input during this implementation QA.

## Remaining work

This closes contract20's bounded shared-stock slice. Open gates include
result-owned3D, geometric Nest/Y/face Sort, rotation UI, production engine,
material/universal compatibility, multiple retained stock lengths, disk LTCP/G0
and fullV1. Native locked move/remove/rotation remain unobserved; the target's
move/remove behavior follows the existing B04 approval. No machine operation,
serializer, user-file save/export, artifact deletion, commit or merge performed.

Evidence and exact file hashes: [EVIDENCE.json](EVIDENCE.json).
Inline code review: [CODE-REVIEW.md](CODE-REVIEW.md).
