# R30 — final-binary desktop smoke

2026-11-13, Asia/Bangkok. Follow-up to the interrupted 2026-11-12 session.

**PASS_SCOPED_DESKTOP_SMOKE / full workspace CONTEXT_MISMATCH.** This closes
the pending stock/Place/context smoke, not all desktop branches or engine acceptance.

Exact executable: `out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r30.exe`.
SHA256 `420588a8bbd5a3332edd69f656928d179a93f2610b90ebeb6466cbf81d1a32b6`
rechecked before launch. No rebuild or source change. Previous build/CTest235/235,
policy41/41 and normalized captures remain the verification receipts for that hash.

## Actual interaction

Pillow/GDI originals and guarded receipts: `debug_output/r30-desktop-20261113/`.
All 17 successful PNGs (01,03–18) were opened individually.

| Branch | Observation | Evidence PNG |
| --- | --- | --- |
| Real fixture creation | Standard part → Circle D100 → length100/wall2, Z0/Z0 → one source, Requested1; no automatic Nest | 03–07 |
| Manual stock Cancel | Dialog dismissed; no result appended, demand unchanged | 08–09 |
| Reopen/Confirm | Appends one empty stock, makes it current: repeats1, placements0, stock/remnant6000, used span0, tail0 | 10–11 |
| Place | Requested stays1, unplaced1→0; placements1, used100, remnant5900, utilization1.667%; Order1→2 | 12 |
| Excess demand | Rejected with log `Requested demand is already placed`; preceding metrics retained | 13 |
| Placement popup/Close | Earlier/Later disabled for single placement; Remove enabled; Close preserves result | 14–15 |
| Remove | Placements1→0, used0/remnant6000; unplaced0→1, Requested1; Order empty | 16–17 |
| Reinsert | Placements1, used100/remnant5900, unplaced0/Requested1; Order1→2 restored | 18 |

Current context visibly includes Reserved tail, remnant convention, used span and
compact Order. No clipped control in these inspected regions. The desktop frame
was1382×744, window rect[-8,-8,1374,736]; this is not normalized client1366×768.
Desktop client size/DPI were not independently measured. The prior normalized
R30 captures supply client1366×768/DPR1 regional evidence. B04 exact
manual-stock/manual-empty/manual-placed PNGs were reopened this turn. Fixture,
real source geometry and capability differences prohibit a full-state PASS.
Fonts and equivalent meaningful icons are ACCEPTED_COSMETIC.

## Recovery and process lifecycle

Prelaunch native and fallback inventories contained no R30 instance. Native
`launch_app` timed out, but fresh inventories proved it had started PID8060,
main HWND1116778 and a console window in the same PID. No duplicate launch.
The first Add click succeeded; expected after-title was wrong. Fresh list found
`Add part`; capture03 recovered without replaying the click. Failed receipt retained.
Native screenshot was not retested and is not claimed fixed.

After image18, the exact freshly selected main received native Alt+F4. Immediate
native list still showed the windows; a later fallback list returned[] and
`Get-Process -Id 8060` returned no process. Final inventory again returned[].
No R30 instance retained. The generated QA fixture was disposable, agent-created,
unsaved memory; no user data or app was closed. TubeKit was then reused for the
separate source study and remains open with its documented survey fixture.

## Boundaries

- Internal revision numbers and placement IDs were not observable in this desktop
  smoke; previous model/controller regressions cover them. Do not infer revision
  equality from visually equal Cancel/error frames.
- Multiple-placement move, stale, busy, locked editing, nonzero tail and invalid
  stock were not repeated here. Same-profile sharing and locked manual editing
  remain known implementation gaps; see the new shared-stock source study.
- Real result3D, geometry engine, production output, disk LTCP/G0 and fullV1 remain OPEN.
- Manifest: [DESKTOP-EVIDENCE.json](DESKTOP-EVIDENCE.json).
