# Part correction — direct TubeKit ↔ LaserTubeCam comparison

2026-11-15, Asia/Bangkok. This is a fresh direct-app comparison for the user request. It does not change the approved/prepared UI package and does not claim OEM or hardware acceptance.

## Evidence and context

- TubeKit user process: `C:\RayToolSoftWare\TubeKit\TubeKit.exe`, PID `19852`, HWND `134390`, title `EmpowerTubekit`, outer `1364×726`. Fresh baseline and Section/Curve/Collision menu captures were taken with the already authorized exact-app GDI helper and each PNG was opened.
- LaserTubeCam user process: `laser-tube-cam-ui-r51.exe`, PID `22856`, HWND `43519580`, title `laser_asking *`, outer `1382×744`, SHA256 `C07C9F45B4C61289CFA91C4C0ABDD097DC7F047DA86586A4C61049113B169947`. Fresh exact-build Qt fallback capture was opened.
- Native CUA capture timed out on the first attempt, a retry, and one runtime reset. Native transport is `UNVERIFIED`; the inspected fallback captures are app-scoped evidence.
- TubeKit’s live context has source parts and three nesting results with a selected/locked result. LaserTubeCam R51’s live context is Circle D100/t2/L100 source-only, `0 selected · 2 source contours`, `no result selected`, no nesting results, modified/unsaved. This context difference matters for enabled-state comparison.
- The separate candidate `laser-tube-cam-ui-pc-r01.exe` (SHA256 `7B50B7E49A5A91BA81213C66B1A2990C3369AFF692FE8C824AA4337551BE2317`) was previously run and closed. Its actual captures show the new 4/8/2 menus and destination surfaces; it is the implemented R01 candidate, not the retained R51 process.

Machine-readable matrix: [DIRECT-COMPARISON.json](../../../debug_output/part-correction-direct-compare-20261115/DIRECT-COMPARISON.json).

## Direct menu result

| Group | TubeKit live | LaserTubeCam R51 live | R01 candidate |
|---|---|---|---|
| Section correction | 4 entries: `R corner adjust.`, `Mirror`, `Rotate section`, `Re-rotate` | Top-level button present but disabled in current source-only/no-Result context | Exact 4 entries opened |
| Curve tool | 8 entries: `Quick set special toolpath`, `Draw text`, `Drawing wrapping line`, `Curve segment`, `Merge connecting line`, `Break up the curve`, `Split long hole`, `Replace as line` | Top-level button present but disabled in current source-only/no-Result context | Exact 8 entries opened |
| Toolpath anti-collision | 2 entries: `Auto anti-collision`, `Manual modify contour vector` | Top-level button present but disabled in current source-only/no-Result context | Exact 2 entries opened |

The direct menu capture files are [TubeKit Section](../../../debug_output/part-correction-direct-compare-20261115/tubekit-section-menu.png), [TubeKit Curve](../../../debug_output/part-correction-direct-compare-20261115/tubekit-curve-menu.png), [TubeKit Collision](../../../debug_output/part-correction-direct-compare-20261115/tubekit-collision-menu.png), and [LaserTubeCam R51](../../../debug_output/part-correction-direct-compare-20261115/laser-r51-live.png). Candidate menu evidence remains under [R01 live evidence](../../../debug_output/part-correction-r01-live-20261115/).

## What exists versus what is missing

The R01 candidate has the complete TubeKit menu surface and the destination UI shape: Draw text, long-hole segmentation, manual contour vector, rotate/re-rotate palette, and Finish/Cancel selection mode. Its flow and `DocumentController::commitPartCorrection` implement the PC-14 stale/context/busy/locked/no-op transaction boundary. These are `IMPLEMENTED_UI` and transaction guards.

The corrections are not yet real geometry operations. Confirm/Auto correct remains disabled when the producer is unavailable. The missing producers are effective R-corner geometry, mirror/rotate topology, font outlines and surface projection, wrapping projection, curve split/merge/break/replace topology, long-hole recognition/segmentation, special toolpath production, cutting-head envelope collision, manual vector interpolation/fresh detection, and persistent correction serialization. OEM/native geometry parity and Machine/hardware acceptance remain open.

For the retained user-owned R51 binary, the current live app also has a state-level gap: all three Part correction buttons are disabled in the observed source-only/no-Result context, so none of the correction menus or dialogs can be reached there. This is separate from the R01 candidate UI implementation and should not be read as evidence that the candidate binary was overwritten.

No correction was committed, no Nest/Sort/export/Craft automation was triggered, and no hardware command was sent. User TubeKit and R51 processes remain open and untouched.
