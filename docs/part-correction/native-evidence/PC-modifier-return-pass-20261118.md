# Part correction — Shift/Ctrl return-pass and natural-collision probes

2026-11-18, Asia/Bangkok. **BASELINE_RECORDED / PARTIAL_GATED**.
PC-05 Shift routing and PC-13 node add/delete are **RECORDED_BOUNDED**.
PC-06 Ctrl semantics and PC-12-G05 Deviation remain **OPEN**. This report
records TubeKit behavior; it does not specify a geometry algorithm.

## Authorization, sources and transport

User explicitly approved the [bounded helper design](../behavior-survey/MODIFIER-INPUT-DESIGN-20261118.md):
“Duyệt thiết kế mở rộng helper (khuyên dùng)” and “Duyệt helper Shift/Ctrl để tự khảo sát tiếp”.
The existing helper now exposes one `modifier-click`, exactly Shift or Ctrl,
left or right, on the exact TubeKit main/vector editor. Existing freshness,
image hash, process/window, foreground/hit, held-input and single-attempt
guards remain. Partial packet cleanup tracks all injected held inputs.
No arbitrary key, hold-duration, repeated click, drag or other app was added.

Raw run: [pc-modifier-helper-20261118](../../../debug_output/pc-modifier-helper-20261118/).
`RED-unique.txt`: missing behavior fails31-test suite; `RED-cleanup-exception.txt`:
cleanup exception fails32-test suite. `GREEN.txt` and fresh `GREEN-RESUME.txt`:
**32 tests OK**, latest0.185s. Initial `RED.txt` included duplicated inherited
tests (54 total); it is retained but is not the unique coverage count.
Tests establish helper policy, not delivery to a particular TubeKit handler.
Source files: `tools/tubekit_desktop.py`, `tools/tests/test_tubekit_desktop.py`;
no LaserTubeCam source changes. Official SendInput/KEYBDINPUT/MOUSEINPUT HTML
references are retained alongside the TDD logs.

Manual `docs/raytools/TubeKit.pdf`, SHA256
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Physical/printed55 (wrapping/splitting),60 (Auto),61 (manual vector) text and
full PNG reopened in this continuation. Manual55 does not define Ctrl semantics;
the Ctrl wording comes from the native prompt. Edition/build match UNKNOWN.

Native user TubeKit executable `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID22932,
main HWND528096. Main rect[2,42,1366,768], PNG1364×726; Draw part rect
[-8,-8,1374,736], PNG1382×744. DPI/client mapping/other monitors not measured.
Native capture timed out twice and once again after one kernel reset; marked
UNVERIFIED, no further native screenshot retries. Sky list/AX/numeric/key calls
and the authorized exact-app Pillow helper worked. No security settings changed.

## PC-13 — Shift node add/delete

Scratch native rectangle90×50/R5/t2/L200, no checked library rows;
headBC.BM03E.1002, Follow1/allowance1. Editor baseline11 has **8 visible green
control nodes**. Shift-left12 at(248,234) adds a ninth node on the upper span;
Shift-right13 removes it, returning8. A same-point add attempt14/15 does not
visibly add a node; no unconditional same-coordinate re-add rule is claimed.
An offset Shift-left16 at(180,234) adds the ninth node.

| Branch | Actual readback | Frames |
|---|---|---|
| Confirm addition | Ninth node persists after closing/reopening editor |16–19|
| Delete then Cancel | Tentative deletion disappears; reopen still has9 nodes |20–23|
| Delete then Confirm | Deletion committed, editor closes |24–25|
| Undo committed deletion | Reopen has9 nodes; sparse vector sampling differs from dense earlier raster |26–28|
| Reverse addition | Cancel readback, one Undo addition; later scratch Add undone |29–30,73|

Each modified gesture has a receipt with inserted4/4 and KEY_AND_BUTTON_UP.
Visible controls, Confirm/Cancel persistence and Undo are OBSERVED; exact
native node storage, interpolation, coordinates, mesh sampling, collision
algorithm, metadata/CAM/disk remain OPEN. Undo28 is not exact raster restoration.

## PC-05 — Shift changes wrapping route

Same scratch90×50/R5, fixed viewport, matched surface picks: start(760,330),
end(850,430), each in screenshot pixels (not measured model coordinates).
Ordinary end click49→50 yields the short visible route crossing the upper/right
surfaces. Exit51 retains it; Undo52 reverses it. Restore the same baseline,
start55 at the same point, **Shift-left end click** produces56: the visible
line travels towards the rear edge on top and approaches the endpoint from
below on the right face. The ordinary middle span is absent. Exit57 retains
this alternate route. Undo72 reverses it after the temporary split controls.

**OBSERVED:** Shift on the final pick changes the created surface route for
this pair. It is more than reversing displayed arrows on the same visible
locus. **OPEN:** exact hidden path, winding count, shortest/complement rule,
surface coordinates, seam policy, Shift key-only toggle semantics and general
profiles. No exact long-route geometry was exported/measured.
Earlier key-only attempts with ambiguous log focus remain historical; they
do not negate this native matched-pair result or establish key-only delivery.

## PC-06 — Ctrl gesture attempted, meaning remains unresolved

Ordinary end split32→33 and matched Ctrl-left38→39 both yield another start
ordinal (far end2→3), retained after Escape34/40. A Ctrl-left on the existing
split boundary43→44 adds no visible restoration. Temporary wrapping-path
control: ordinary61→62/63 and Ctrl66→67/68 both yield ordinal4; displayed
arrows/fragment locus show no discriminating reverse behavior. Independent
fragment selection69 and a Ctrl selection control70 do not establish what
the Curve segment prompt means by “reverse it”.

Receipts38/43/66 prove the bounded Ctrl packet was injected4/4 and released;
they do **not** prove which modifier state the proprietary handler consumed.
No claim that Ctrl is broken, that it reverses direction, or that it merges
segments is justified. The former TOOL_GATED state is superseded by
**ATTEMPTED / SEMANTICS_UNRESOLVED**. Identified split Undo36/46/64/71 and
wrapping Undo52/72 restore the scratch, followed by Undo Add73.

Next discriminating question: does a human-held Ctrl remove an existing split,
alter one fragment's direction, or do something else? First obtain an explicit
native example or a witnessed gesture on a prepared scratch with before/after
selection and arrows. Do not expand helper hold-duration behavior or repeatedly
replay equivalent packets under the current bounded design.

## PC-12-G05 — additional natural fixtures do not qualify

No manual vector drag, Restore default, vector-editor Confirm or Auto was used
in these suitability probes. Fixed headBC.BM03E.1002/Follow1/allowance1.

| Native fixture | Qualification observation | Frames |
|---|---|---|
| Hot-rolled U, defaults | Unedited vector; fresh detector No interference; Cancel |77–83|
| C steel100×50/R5/t2/L100, flange input20 | Generated header says 卷边长15; unedited vector; fresh detector No interference |88–95|
| Same C geometry edited with flange input45 | Effective45 after Tab; header says 卷边长40; narrower opening visible; unedited vector; fresh detector No interference |97–108|

Input flange and generated name differ by5 in these two cases; no naming or
radius-subtraction formula is claimed. This is native fixture construction,
not vector editing. All three are negative qualification results. Together
with earlier R5/R2 probes, they leave **Deviation-dependent early swing OPEN /
FIXTURE_GATED**. They do not prove Deviation ineffective. No extra Auto submitted
and no parameter/radius sweep. A future trial needs an unedited qualified
interfering corner and independently reproducible baselines, then a fixed-head
Deviation1/20 comparison with actual onset/orientation observations.

## Cleanup, evidence accounting and final scene

U creation Undo84; C edit Undo109, C creation Undo110. Log confirms Edit part
then Draw part reversed. Original R0/R5 retained; never Undo the older Add.
Display processing path enabled59 for arrows, restoredOFF113 (native log
Cancel:Display processing path). Wizard90/50 returned80/80, R5 unchanged;
Next119 verifies L200/t2/bothZ0, Back120 reads80/80/R5, Cancel121. Auto
Current/head1/1/20 and Merge0.1/selected/path-only inherited, not reopened here.
Draw part Confirm logs internal `Save`; no explicit file Save/Export was invoked,
and disk persistence or side-effect absence was not audited.

Final [122](../../../debug_output/pc-modifier-helper-20261118/122-final-workspace.png),
21:44:43.604+07:00, SHA256
`D79E3A093CD3D2307318CBF0C8162CEBC45C369247E5F1BC59B30CFC06D2F4A5`:
R5 current80×80/R5/t2/L200, two original unchecked Parts, no dotted selection,
Results rows, modal/menu/editor or picking mode. No input after121.
**Next Undo older Add standard part: DO NOT UNDO.**
Fresh process/window inventory confirms user TubeKit22932 and R51 PID22856
retained for ongoing work; R51 untouched. No GUI process launched/closed.
Earlier phase02–88 evidence is inherited; key15 earlier frames reopened in
this continuation, plus every new frame89–122 (34). Inspection set is recorded
in OBSERVATIONS-RESUME.json; do not claim all121 raw images were reopened now.
The complete raw run has121 PNG/sidecar pairs and108 fallback receipts, each
with an immediate after-image. This continuation reopened49 unique raw frames.
The failed numeric call before100 failed on an undefined JS binding before
any app API; refreshed AX then one successful set_value101. New native inputs:
flange set_value/Tab, wizard long/short set_value; fallback receipts cover the
other actions. No unknown mutation was replayed.

[DOC-QA](../../../debug_output/pc-modifier-helper-20261118/DOC-QA.json) validates
available image hashes/sidecars/receipts, current links and selected baseline
integrity. It does not upgrade native screenshots, full branch completion,
LaserTubeCam engine/Qt acceptance or approval. No CAM build/CTest/Qt QA,
algorithm/OCCT/producer or hardware action occurred. Two behavior questions
remain in the [current queue](../behavior-survey/REMAINING-BRANCHES-20261118-R02.md).
Fresh final AX readback confirms UndoAdd standard part, Can't Redo and no owned
editor; FINAL-NATIVE-READBACK.json and FINAL-PROCESSES.json retain the inventory.
