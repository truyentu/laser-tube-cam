# GP master W14 — Lead / Check lead, interrupted session

2026-11-21, Asia/Bangkok. **CHECK_SCOPE_AND_CORRECTION_HISTORY_RECORDED_BOUNDED / METROLOGY_AND_RED_STATE_OPEN**.
W14 BLOCKED_EVIDENCE; full GP-02 and full GP survey PARTIAL. Qt capability unchanged.

## Sources and context

Raw evidence: `debug_output/gp-master-w14-20261121/`.
Manual physical/printed37 text and full PNG reread/opened during checkpoint reconciliation;
text36 reread, with earlier visual inspection inherited. Manual37 describes interference
checking, red marking and automatic/manual correction; it does not supply the shortening formula.
Manual PDF identity remains the hash pinned in COVERAGE-REGISTER.

Recorded live target: TubeKit23776 / HWND8064638 / exact executable
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, window[-8,-8,1374,736], images1382x744.
Client size/DPI/monitor unverified; native capture inherited UNVERIFIED, scoped Pillow
and native AX used. Current source `gp08-square-array-r0-20261119`, rectangular
80x80/R0/t2/L200/eight12x20holes, part checksOFF, Result1/two placements retained.
Hole4 has a preexisting microjoint. Other sources and nest geometry are not this trial's scope.

## Recorded transitions

| Case | Evidence | Result and limit |
|---|---|---|
| Short valid control | Lead form004/007, Confirm008 | Hole5 Line-in90deg/6mm, outN/A, Selected/HoleON/CutoffOFF, change-positionOFF. Visible short lead; 6mm is submitted input, not measured output |
| Native free-end probe | 009–011 | Main Measure remains at Set measure starting after free-end click010; no qualified endpoint pair or actual length. No numeric length claim |
| Two crossing leads | selection014–016, form017/018, Confirm019 | Holes2 and6 Line-in90deg/20mm, outN/A; visible crossing lines. Hole5 retains its short lead |
| Check outside selected targets | hole5 selected020; menu021; invalid AX024 | “Invalid lead. Auto-adjust length?” despite the two long leads being unselected. This distinguishes current-tube checking from selected-only checking in this source context |
| Cancel | 027 | Long leads2/6 retained. Red invalid-state marking is not independently established by this image |
| Confirm auto-adjust | menu028, modalAX030, after031 | Both unselected long leads2/6 visibly shortened; hole5 retains short lead. No measured corrected length, clearance or internal policy |
| Recheck | menu032, modalAX034, after035 | “All lead checks passed!” recorded by native AX. Modal image capture was unavailable; AX text is not a viewed screenshot |
| Separate correction Undo | 036 | Both long crossing leads restored together; log “Undo: Check cross lead”; hole5 remains short |
| Separate correction Redo | 037 | Both corrected short leads restored together; log “Redo: Check cross lead”; hole5 remains short |

At interruption the last visually inspected live-state artifact is037, no modal/Measure,
hole5 selected, two corrected leads and valid short control retained. Own logical edit
depth was3: Set lead5, Set lead2/6, Check cross lead; Undo/Redo returned depth3.
No rollback after037 is evidenced. This is a historical session boundary only.

The following11 saved app PNGs were reopened during reconciliation:
004,007,008,010,018,019,020,027,031,036,037. Other available images are indexed,
without claiming a new visual review of them. All saved PNG hashes/sidecars are audited
in the offline evidence index. No new live input/capture occurred during reconciliation.

## Interruption and resume

User reported TubeKit errored and was closed. Fresh process inventory at
2026-11-21T09:56:53+07:00 found **zero TubeKit or laser-tube-cam-ui processes**.
No agent launch/close/kill or app input was performed after that report.
Crash cause, exact closing action and any disk persistence are unverified.
Do not claim the old scratch session, Result, form memory or Undo history survived.
No explicit task Save/Export or product/helper/algorithm/approved changes.

Remaining W14: native Line/arc length/radius/angle and correction coordinates;
outside-plate exact dimensions; invalid red marking/manual correction/recheck;
GP13 quantitative geometry. These remain behavior gates, not engineering deferrals.
Scope and separate Undo/Redo are recorded in bounded context, not complete W14.

Next native work: fresh runtime/process/window preflight, reuse or reopen the authorized
TubeKit executable with its documented working directory, inspect any recovery dialog,
and qualify the required fixture. Never replay old handles/coordinates/Undo depth.
Proceed to independent **W15 — Compensation geometry** in queue order; return to W14
with a new metrology/red-state discriminator, not equivalent failed point picks.
