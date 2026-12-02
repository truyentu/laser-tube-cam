# T08 — shared stock/result viewport, R39C

2026-11-13. Behavior desktop QA observed; normalized regional review and final
candidate repetition remain T12. Binary/hash inherited from T07-VALIDATION.json.
Agent PID10900 reused. No injected result. User TubeKit untouched.

Raw: `debug_output/qt-workflow-v1-20261113/t08-r39c-desktop`. All successful PNGs
were opened. Failed captures03/04/07 preserved; foreground recovery did not replay
unknown input. Native runtime reported user input once; reobserved before input.

- Real source A D100/t2/L100, source B D100/t2/L200, demand1 each.
- Auto All displays one compatible-section row; Confirm produces2placements,
  span302, remnant5698, utilization5.033%, zero unplaced for both.
- Result switch displays result-owned bodies/source boundaries. P1 menu Close
  is no-op; Move later changes bodies while preserving counts/span/remnant.
- Remove B leaves span100/remnant5900 and only B unplaced1.
- Lock result; check only B; Place inserts B despite lock, preserves lock and
  source demand, restores302/5698. Exhausted Place is disabled.
- Manual stock Cancel retains the row. Remove B again, then manual Confirm
  appends empty current stock:0placements/remnant6000; prior locked row retained.
- Explicit Place inserts B into current stock:1placement/span200/remnant5800.
- Real body click opens Placement1; Close preserves result. Both Pn and body
  hit paths were observed. Final two results: locked A100, unlocked manual B200.

Fresh scoped CTest22/22 in `t08-focused-complete.log` covers shared section
non-representative Checked scope, mismatch/fit/busy/stale/context guards, lock
retention, stable placement IDs, result source geometry and repeats. F-B/F-D are
test evidence, not newly created desktop fixtures. Native screenshot remains
UNVERIFIED; GDI main window1382×744 is not normalized1366×768 client evidence.

Finding carried to T09: playback remains disabled on fresh real results because
MainWindow uses layerPreviewBlocked (geometric producer gate) for ordinal review.
T08 behavior does not close that T09 branch or production engine acceptance.
