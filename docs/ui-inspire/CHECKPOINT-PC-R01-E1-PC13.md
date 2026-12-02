# UI Inspire checkpoint — Part correction E1 / PC-13 Manual modify contour vector

Updated: 2026-11-16, Asia/Bangkok.  
Scope: TK-PART-CORRECTION-013 / E1 / Manual modify contour vector.  
Phase: bounded editor/form/detection behavior recorded; node editing and
qualifying collision remain OPEN.

## Current steering and results

User approved continuing the ordered Part correction behavior survey before
algorithms/producers. PC-09 and the PC-12 qualifying correction remain OPEN.

- Manual physical/printed page61 text and full PNG opened. It states that this
  function is used when automatic correction fails or is unsatisfactory;
  left-drag adjusts a node, Shift+left adds one, Shift+right deletes one,
  Interference detection checks the result, and Restore default resets the
  contour vector.
- Fresh exact-app fallback baseline opened: retained purple `pc10-narrow-wide`,
  rectangular 80×80×200 mm, R0, thickness2, mm.
- Manual editor opened from **Part correction → Toolpath anti-collision ▼ →
  Manual modify contour vector**. Canvas, green nodes, blue/green vector lines,
  head `BC.BM03E.1002`, Follow1 mm, allowance1 mm, detection, Restore, Confirm
  and Cancel observed.
- Detection on the retained R0 fixture returns `No interference`. Follow5 mm
  and allowance2 mm were tested; values persisted across Cancel/reopen in
  session. Restore clears the detection label and resets displayed default
  geometry but did not reset Follow5 in the tested case.
- Values were restored to Follow1/allowance1 before final Confirm. Confirm logs
  `Command: Contour vector edit` and `Complete`; no visible contour delta was
  established because no node was edited.

## Evidence and limits

Raw run: `debug_output/part-correction-pc13-20261116/`. 21 PNGs were opened and
16 fallback action receipts were recorded, plus AX-only field edits. One
menu/modal capture was refused for occlusion;
fresh modal inventory/capture recovered the actual `Edit contour vector` window
without replay. Native CUA screenshot timed out on initial/retry/reset attempts;
native screenshot is **UNVERIFIED**. The authorized fallback has no guarded
drag or held-modifier input, so drag/add/delete node behavior was not exercised.

Final main context: TubeKit user PID19852/HWND134390 open with no modal; no GUI
process launched or closed. LaserTubeCam R51 was untouched. No source/build/test,
LaserTubeCam QA, machine/controller action, capability/approval or
approved/prepared package change.

## Status and resume

- Bounded PC-13 form/configuration slice: `EVIDENCE_READY`.
- PC-13 node geometry, actual collision correction, scope, solver/head sweep,
  metadata/Result/CAM, Undo/Redo and Save/Open: `OPEN`.
- Cursor: return-pass PC-13 node/collision case, then PC-09 successful split,
  PC-12 qualifying correction, PC-01 nonzero-R and remaining behavior branches.
- Do not select OCCT operations or write a producer contract from this card;
  algorithm phase remains after behavior evidence.

## Resume checklist

1. Read CURRENT/latest PROJECT_STATUS/QT_CAPABILITY_STATUS and this checkpoint.
2. Before any input, inventory/capture fresh exact windows; never reuse saved
   handles, coordinates or screenshot IDs.
3. If a documented guarded drag/modifier transport becomes available, test one
   node move, Shift+left add and Shift+right delete on a disposable supported
   fixture; otherwise record those branches as blocked/OPEN.
4. Preserve the final state and process lifetime; do not launch/close user apps
   or touch LaserTubeCam without a separate requested scope.

