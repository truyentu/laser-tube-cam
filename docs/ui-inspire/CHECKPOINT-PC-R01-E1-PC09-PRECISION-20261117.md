# Part correction checkpoint — PC-09 precision behavior return-pass

Updated:2026-11-17, Asia/Bangkok; final app frame about00:17:15.
Scope: TK-PART-CORRECTION-013 / PC-09, E1 behavior survey only.
User steering: understand manual/app behavior before algorithms; continue the
ordered PC-13 → PC-09 → PC-12 return-pass. No producer/TDD/code phase started.

## Result and evidence

- Importing the existing Z-long fixture with Tube extension **Z** recognizes
  Rectangular tube80×80/R0/t2/L200. Auto preview was Flat steel Width200.
- H120 / Equal60 / tolerance0.1: two fragments, independent lower/upper
  selection, one-step Undo, Redo and Undo observed.
- H125 / Equal60 / tolerance4.9,5.0,5.1: two near-equal fragments in all three.
- H125 / Max60: three fragments at4.9; two at5.0/5.1. Nominal remainder5 mm
  therefore shows an inclusive-looking threshold. Exact native lengths and
  internal comparator remain OPEN; manual says remainder *smaller than* tolerance.
- 2D developed paths/direction arrows and fragment selection inspected. A
  point-picked65.2424 mm measure had an unsnapped endpoint; excluded from exact
  geometry assertions. C-edge ownership/order/process was not read back.
- Prior Flat-steel9.9/9.8 is not axial120/125 mm remainder proof. Flat steel
  classification alone is not a demonstrated cause of all historical no-ops.

[Native evidence](../part-correction/native-evidence/PC-09-split-long-hole-precision-20261117.md),
[behavior card](../part-correction/behavior-survey/PC-09-split-long-hole.md),
[fixture](../part-correction/fixtures/PC-09-split-long-hole-fixture.md),
[evidence index](../../debug_output/part-correction-pc09-precision-r01/EVIDENCE-INDEX.json).
Raw run: `debug_output/part-correction-pc09-precision-r01/`.
75 PNGs exist;74 opened. `05-open-path-z-long-bottom.png` is an uninspected
derived crop and is excluded.61 fallback action receipts:60 captured after-frames,
one sent click whose after-capture failed. AX-only parameter edits counted separately.
Artifact hash/identity validation reported zero errors; this is documentation QA,
not a build/test or native parity result.

Fixture STEP SHA256:
`C046000D4B862D1F03A4768287822271448F97F7A9DF9A430A1D71CBE2085F80`.
H120 success16 SHA256:
`BB46AEB255F86755A7CB468CE10E9667C0BDA1FCC136580BC20409132CC54708`.

## Current app, recovery and cleanup

User-owned TubeKit `C:/RayToolSoftWare/TubeKit/TubeKit.exe`, PID19852,
main HWND134390, title `EmpowerTubekit`, bounds `[6,0,1370,726]`, image1364×726.
Native CUA screenshot failed initial/retry/reset+fresh attempt and remains
UNVERIFIED. CUA AX worked; authorized exact-app Pillow/GDI captured actual frames.
No screenshot retries beyond that recovery ladder.

One stale source action was refused before input; fresh02 used. The 2D-edit
click from57 was sent, then main-window capture was refused as occluded.
Fresh inventory identified `2D editing`; fresh59 captured it, without replay.
No helper guards, UAC/security/privacy/provider/credentials/installed skills changed.

All splits and the scratch import were undone. Form values were returned to
actual entry Equal9.8/0.1 before Cancel, without a final reopen/disk-persistence test.
Final75 displays initial `Circle D100 Thickness2_Nest_Nest1`, Circle D100 L302 X1,
second Result row active, no modal/menu/measurement mode. **No input after75.**
Final75 SHA256:
`C88EDF14D1A62F525FF4B313B4D84DFE0DB5958D1B75889C03B5AA7FFB2913AE`.
Log/library focus/history changed; identical internal state was not established.
Do not Undo further into the preceding user `Contour vector edit` history.

Final read-only inventory confirmed only the TubeKit main window and retained
user LaserTubeCam R51 PID22856/HWND43519580, `laser_asking *`, untouched.
No GUI process was launched/closed; no agent-created QA process remains.
Both user-owned apps stay open for ongoing user work/reference.

## Sources and mutable artifacts

Manual TubeKit.pdf hash remains
`25C583815B1FCC7BFF2D60958C7F692840798890147762F30DF7A6C9CA606EF8`.
Physical/printed57–58 text and full PNGs were inspected again; edition match unknown.
Filename11 says top-view, but native log says **Bottom view**; use the log.

Updated: PC-09 card/fixture, FUNCTION-MATRIX, STATUS, ROADMAP, PROJECT_STATUS,
QT_CAPABILITY_STATUS/QT-G07, CURRENT and the survey template's separate gates.
Old source evidence, prepared snapshots, approved packages and registry preserved.
No production source/build/CTest/producer, LaserTubeCam QA, machine/hardware action,
native save/export/reimport or Qt capability upgrade. Historical test counts are
not a fresh run. The evidence utilities only validated/synchronized documents.

## Resume / remaining work

1. Read CURRENT + latest status/capability + this evidence; fresh app inventory
   and inspected capture before any input. Do not reuse handles/coordinates.
2. Next ordered behavior task: **PC-12 successful Auto anti-collision correction**.
   Existing [return-pass](../part-correction/native-evidence/PC-12-auto-anti-collision-returnpass-20261116.md)
   proves an allowance50 failure branch, not successful correction. Seek a
   controlled qualifying vector/head fixture; preserve the current user Result.
3. Keep PC-09 general Equal count/rounding, exact endpoint/frame/C-edge ownership,
   other scopes, preassigned-process remap/provenance/CAM and Save/Open OPEN.
   This bounded return-pass is recorded, not full PC-09 survey closure.
4. Afterwards return to nonzero-R PC-01 and remaining behavior branches, including
   PC-13 modifier gestures. Survey and later producer acceptance have separate gates.
5. Do not select an OCCT algorithm or start producer/TDD from this checkpoint.
   No permission question is pending; current survey work is authorized.
