# Final R47 A09 — actual desktop QA

Binary SHA256 `816378FA6DA28E4EF6330D4475B311893BEF3D588C704C4AAC86B6E0A6686CFA`; exact owned PID25492. Evidence:
[FINAL.json](../../../debug_output/view-r47-desktop-a09/FINAL.json). Ten original PNGs were opened;
nine guarded input receipts. Existing freshness/hash/foreground/identity/hit/
one-attempt guards were unchanged. Native screenshot remains UNVERIFIED; native
inventory/Close and existing exact-app Pillow/GDI worked.

| Images | Observed on final A09 |
| --- | --- |
| 01 | Actual Dark startup; bright readable demand summary; complete footer; saved real Circle fixture |
| 02→03 | Select13entries, missing dependencies disabled; Select all selects2 while Library check stays off |
| 04→05 | Display14entries in Dark; Rendering off clears body shading |
| 06→07→08 | Pick prompts and two actual OCCT points;200mm, signed ΔX200/ΔY0/ΔZ0; tooltip above selected serial after repaint and completion log |
| 09→10 | Restart clears old tooltip; right-click cancels mode without opening a context menu or editing geometry |

Actual picked start/end: `[0, 24.646775462955897, 4.18765558261841]` / `[200, 24.646775462955897, 4.18765558261841]` mm.
All recorded states retain contentRevision2, Craft1 and dirty=false. Serialized
and saved disk project SHA256 before/after is `F52D787C752680E85275E42ADBF7CF90BE4E459D1922CF8945269A66D252CB6D`. The only file
saved is the owned opt-in editable QA fixture under debug_output; View causes
no subsequent file/CAM/project change.

Outer desktop PNG1382×744 includes native frame/off-desktop bounds and is not
claimed as1366×768 client evidence. Same-context fidelity uses the separate
normalized actual Qt captures. A08 Advanced staging/Cancel, background miss
and Front remain [A08 evidence](DESKTOP-A08.md), not relabeled as final desktop;
the final681-test suite also covers those branches.

After clean inspected frame10, one native Alt+F4 closed PID25492. Immediate
native inventory was stale; no input was replayed. Fresh process and exact-app
window checks confirmed exit, zeroR47windows. User R46PID16104 (retained preview)
and TubeKit19852 remain untouched. Capture/browser QA children are closed;
no pending input or job remains.
