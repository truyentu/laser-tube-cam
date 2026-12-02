# PC-06 / PC-12 — held Ctrl and Deviation return-pass

2026-11-18, Asia/Bangkok. **BOUNDED_RESULTS_RECORDED / TWO_QUESTIONS_OPEN**.
Scope: TubeKit Part correction behavior survey; no LaserTubeCam implementation.

## Result

1. **PC-06:** fixed held Ctrl is now exercised autonomously. Ctrl was observed
   down through GetAsyncKeyState immediately before each click and up after
   release. On the tested 90×50/R5/t2/L200 end: ordinary click splits; held Ctrl
   on that exact boundary has no visible effect; held Ctrl on an unsplit point
   and on a fragment interior also creates splits. No reverse/merge behavior
   was observed. This rules out merely failing to keep Ctrl down as the sole
   explanation for these trials; it does not prove what the app handler read
   or that the feature is broken. Meaning of the native prompt stays OPEN.
2. **PC-12:** effective Deviation1 and20 mm both repair manually distorted
   vectors and fresh native detection reports No interference. No discriminating
   swing/onset difference is established. A pristine slanted-end fixture, left
   Z45°/right Z0°, also reports No interference and received zero Auto calls.
   G05 natural R-corner/early-swing behavior remains FIXTURE_GATED.

Thus there are still two unresolved behavior questions. This is not a claim
that the requested two gaps, full branch survey, or native parity are finished.

## Identity, manual and evidence boundary

- Reused user TubeKit `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID22932,
  main HWND528096, title EmpowerTubekit. File/ProductVersion readback:
  **2.0.0.53437** (file metadata, not a new About-dialog check).
- Manual `docs/raytools/TubeKit.pdf`, SHA256
  `25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
  Physical/printed55 and60 text plus full PNG reopened in this continuation.
  Page55 describes subdivision/separate editing/exit; it does **not** define
  Ctrl. The Ctrl wording is native UI evidence. Page60 says Deviation makes
  the head swing earlier near R corners; it gives no formula or fixture.
- Raw: `debug_output/pc-final-two-gaps-20261118/`. Frames001–054 are inherited;
  this continuation starts100. Reopened039/044/045/048 for the earlier baseline,
  effective1 mm and result; no claim to reopening all inherited frames.
- Every new PNG100–165, except nonexistent102, was opened with view_image.
  See [observations and integrity checks](../../../debug_output/pc-final-two-gaps-20261118/DOC-QA.json).
  DPI/client mapping and exact vector/model coordinates remain unmeasured.

## PC-12 sequence and the intervening action gap

Inherited039 shows a committed manual distortion with fresh Interference;
044 effective Current/headBC.BM03E.1002/Follow1/allowance1/Deviation1;045 logs
Auto;048 fresh No interference and a regular-looking vector boundary.
049–054 describe a second distortion and editing Deviation20. The two drags
were not identical. No controlled paired-baseline inference is made from them.

At fresh100 the form was already closed and the log showed an additional Auto
at22:27:42. There is **no matching raw Apply receipt/after-frame** after054.
Do not attribute that action to this continuation or use it as a controlled
20 mm submission.103/104 freshly read regular vectors/No interference.

109/110/111 Undo the latest Auto, second manual edit, and earlier Auto1,
respectively; each logs Contour vector edit.113/114 freshly show the retained
first distortion/Interference. Undo renders sparse vectors, so this is not a
byte-identical/vector-sampling-identical baseline claim versus039.

117 visibly verifies Current/headBC.BM03E.1002/Follow1/allowance1/**Deviation20**.
118 submits once and records Command Auto anti-collision + Complete.120 reads
regular vectors;121 explicitly runs detection → **No interference**. No Restore
default was clicked. This known submission is independent of the22:27 log gap.

**OBSERVED:**1 and20 both repair the tested manual-error cases. **OPEN:** causal
Deviation effect, exact early-swing distance, exact sampling and native solver.
Never infer “Deviation is ignored” from these nondiscriminating fixtures.

## PC-06 controlled held-Ctrl probes

Tooling [design/plan](../behavior-survey/HELD-CTRL-DESIGN-PLAN-20261118.md)
implements the prepared gesture the user directed the agent to perform:
fixed Ctrl-down →1 second→one left click→1 second→Ctrl-up in finally.
Dedicated main-canvas command; no configurable duration/keys/button/popup.
Snapshot/hash/identity/freshness/foreground/hit/visibility/cursor/pre-held-key
guards retained, with recheck during hold.32 previous +7 new tests =39/39 OK;
new tests first failed because held gesture was missing. Pure tests are tooling
evidence, not TubeKit algorithm validation.

| Input on native end contour | Actual after-state | Evidence |
|---|---|---|
| Ordinary click(719,515), initially unsplit | Near split marker, far ordinal2→3 |124→125 |
| Held Ctrl at the exact new boundary(719,515) | No visible change;125/126 PNG SHA256 identical |125→126 + receipt |
| Escape, pick the two portions separately | Different dotted fragment selections; split remains |127–129 |
| One Undo | Curve segment log; near split removed, far ordinal2 |130 |
| Held Ctrl on same initially unsplit point(719,515) | Creates split, far ordinal3, arrows resemble ordinary result |132→133 |
| Held Ctrl inside the short fragment(675,445) | Adds another split; after exit near ordinals1/2/3, far4 |133→134→135 |
| Two Undos | Each logs Curve segment;4→3→2 far ordinal |136/137 |

The third held gesture targets a fragment interior, distinct from an existing
boundary or an unsplit baseline. It checks the contour-pick interpretation of
“reverse it”; it is not a replay of an equivalent packet. Each receipt records
1/1 key-down,2/2 mouse,1/1 key-up, Ctrl DOWN before click, KEY_AND_BUTTON_UP
after release. Handler modifier-state and intended reverse meaning stay OPEN.
Do not continue a timing sweep or label the prompt a confirmed application bug.

## PC-12 pristine slanted-end qualification

143 section90×50/R5;144 L200/t2;145 enters leftZ45°,146 Tab/readback confirms
45° and rightZ0°.147 creates a new scratch part with visibly slanted near end.
148 selects only that end.150 opens unedited default vectors;151 explicitly
runs detection at same head/Follow1/allowance1 → **No interference**.

Zero Auto, vector drag, Restore default or vector Confirm on this fixture.
It is a negative qualification case, not evidence of a Deviation no-op.
No unbounded angle/profile/radius sweep was started.

## Recovery, cleanup and final state

- One fresh Sky screenshot attempt timed out; prior bounded recovery already
  established native screenshot UNVERIFIED. Sky list/AX/set_value/Tab and
  existing exact-app guarded fallback worked. CUA documentation confirms Windows
  mouse key/duration options are unsupported; CUA issued no UI input.
- 101 popup action opened editor, but requested after-title was incorrect;
  receipt101 records failure after input. Fresh inventory found Edit contour
  vector;103 captured it without replay.107 has a transient taskbar preview;
  main activation +108 fresh unobstructed capture preceded further input.
- 130 undoes ordinary split;136/137 undo both held-Ctrl splits.138/139/140 undo
  the known20 Auto, first manual distortion, and its scratch Add.153 undoes
  pristine slanted scratch Add. No Undo went below the original two Parts.
- Display processing path OFF155. Wizard80/80/R5 readback164; L200/t2/leftZ0/
  rightZ0 readback163; Cancel165. AutoCurrent/head1/1/20 verified117.
- **Final165**,23:30:04.256+07, SHA256
  `478F340FCEFB7C9B3859CB59A44D35A1E20869C000A4C9F8BF7293F9199A282C`:
  main rect[6,0,1370,726], PNG1364×726; original two unsaved R0/R5 Parts,
  R5 current, checksOFF, no dotted selection/Result/modal/menu/editor/picking.
  No input after165. **Next Undo is older Add standard part — DO NOT UNDO.**
- Final inventory only TubeKit main; user R51 PID22856 untouched and retained.
  No GUI process launched/closed or created by this continuation. User-owned
  apps stay open for continuing work/unsaved data. No explicit Save/Export,
  CAM source/build/CTest/Qt QA/hardware or approval change.

## Next evidence needed

[Current queue R03](../behavior-survey/REMAINING-BRANCHES-20261118-R03.md).
Ctrl needs a version-matched reference/example or a different, justified native
context showing intended reverse behavior. Deviation needs a qualified unedited
interfering R-corner or a directly observable native swing trace. The known
square-end/manual-distortion/slanted45 cases are nondiscriminating. Preserve
these negative results; do not repeat them, invent an algorithm or claim PASS.
