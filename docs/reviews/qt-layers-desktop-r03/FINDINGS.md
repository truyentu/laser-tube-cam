# Qt desktop QA — detail-r04 binary

2026-11-11, Asia/Bangkok. [Capture viewer](REVIEW.html) ·
[Provenance/actions](EVIDENCE.json) · [Normalized comparison](../qt-layers-details-r03/REVIEW.html).

This QA uses detail-r04 executable SHA256
**5bed457bfe32d1d9868454665e2e9694aa6c59e88906b9336bebd32df942eb3c**.
The first capture01 belongs to the old control-r02 binary and records the state
before closing it. All later successful captures belong to the final detail-r04
binary; the manifest keeps those provenance differences explicit.

## Observed behavior

- Open Project layers, eight rows; L8 stays protected Mark/Engrave, pierce disabled.
  Clicking disabled intent leaves the same image hash (07/08); Cancel closes editor.
- File→Import legacy DXF imports the existing137-byte triangle fixture as one
  source contourL1, no selection, Craft revision0. No source file was overwritten.
- Assign Selected gives0/0/None; All withL1 gives1matched/0changes/BeforeL1.
  TargetL2 gives1/1/BeforeL1/Ready. Apply changes binding toL2 and Craft0→1.
- Reopen Selected remains0/0; All displays BeforeL2. ChoosingL2 yields1/0/no-op;
  Apply is disabled. Disabled click leaves identical image hashes (29/30).
  Final Cancel leavesL2/Craft1; no second commit.

Validation text/state is covered by final CTests and the normalized invalid capture;
this run did not perform a new desktop invalid-name edit. No persistence, real Nest,
generated paths, solver/export or machine behavior was tested.

## Recovery and limits

Close of the old QA app succeeded; after-capture found no window, and a fresh list
confirmed no Qt process. No repeated Close. First capture of the new app was blocked
by foreground; native returned-window activation followed by a fresh capture worked.
DXF modal did not appear as a separate native Window; reading the actual returned
main Window exposed its modal accessibility. Native element click returned geometry
unavailable. Fresh GDI focus and literal native typing supplied the filename, which
was inspected before Open. No fabricated modal Window or guard change.

Process popup height28px was refused by the minimum32px capture guard after the
menu-opening input. Fresh list and full-main GDI capture showed the menu and pinned
its input surface, allowing one guarded popup selection. One later popup snapshot
expired before input; fresh capture28 supplied a new observation before selection.
Keep those failed receipts; do not count them as successful behavior scenarios.

Pillow/GDI images include native frame, and maximized bounds extend beyond the
desktop. These are behavior observations, not measured1366×768/DPR1 fidelity proof.
Use normalized captures for that comparison. Native screenshot timeout NOT_FIXED.

Observed state at [31-final-main](../../../debug_output/qt-layers-desktop-r03/31-final-main.png):
dirty unsaved QA fixture, one checked part/demand1, one contourL2,0selected,
active viewL1, Craft revision1,0results, no modal, no pending job.
Later32 freshly captured the same state; one Close input then exited the app.
After-capture found no window and a fresh process check found none. Source then
changed only the “Fixed in V1” summary-label alignment; detail-r05 is separately
built/captured. Do not attribute this run's exact-binary observations to its hash.

Approved/prepared bytes unchanged. No agents, hardware/TubeKit input, deletion/move,
global/provider/credential/security/UAC changes or persistence writes.
