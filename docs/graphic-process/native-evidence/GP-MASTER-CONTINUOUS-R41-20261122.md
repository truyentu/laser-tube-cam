# GP master R41 — Gap/Overcut source and placement locality

2026-11-22 Asia/Bangkok. RECORDED_BOUNDED; full survey PARTIAL; Qt unchanged.
Raw: `debug_output/gp-master-continuous-r41-20261122`, hypothesis before trials.
Continuation reconciles existing001–045 evidence; new046–048 reobserve and restore
onlyArcFcheck. Critical014/015/017/021/022/029/030/035/043 reopened in this resume;
do not count the reconciliation as new geometry trials.

## Observations

SourceA: rectangular80×80/R0/t2/L200/eight12×20holes, baseline Lead7, demand4.
OnlyA checked during nesting,stock450. Actual009/014 Result is **one row** with
Count2/Part number2/Total length450/Remnant48, viewport L402 X2. Count2 is not
evidence of two independent Result rows. OtherResult scope remains OPEN.

| Trial | Bounded result | Evidence |
|---|---|---|
| Gap5 on placement1 hole2 | Gap visible; corresponding sibling hole12 intact; original sourceA hole2 intact |010–017|
| Overcut5 on sourceA hole5 | Source gets red end marker; existingResult hole5 shows no red marker, placement1 hole2 Gap retained |018–024|
| Gap5 replacing source Overcut on hole5 | Source gap visible; existingResult hole5 remains closed, placement1 hole2 gap retained |025–032|
| Rollback | Undo sourceGap, sourceOvercut, placementGap, AutoNest separately; source baseline and emptyResults restored |033–037|
| Session settings | Stock6000 submit/Undo own nest, reopen readback6000, Cancel; A unchecked, then ArcF rechecked in resume |038–048|

These are visible source/placement locality and lack of visible propagation to
the inspected existing Result. Internal freshness/cache, later regeneration,
every offscreen placement and separate Result remain unverified. No coordinate
or precise Gap/Overcut path measurement is inferred from screenshots.

## Boundary and provenance

048: sourceA original/unselected/Lead7, Results empty, onlyArcFchecked; own operation
depth0, protected nextUndo Add from file (AX048). Stock6000 independently reopened043.
Responsive userTubeKit30412/main17238856, exact exe
`C:/RayToolSoftWare/TubeKit/TubeKit.exe`, visible/notminimized,
rect[-8,-8,1374,736],PNG1382×744.048 SHA256
`73d0c2b97b673a56ebd6b4b4d35f2d8d6a1dae8a944561ec5680a75a3e3001ac`.
Native screenshot recovery was already exhausted in the persistent runtime;
native capture UNVERIFIED, scopedPillow/nativeAX usable, client/DPI/monitor
independently unverified. AX document text truncates at32767characters; do not
use its old tail as current log. Visible PNG log/controls and own ledger govern.

PID24212 restart permission was consumedR09; no new restart/launch/close here.
User app retained for continuous survey. No new CAD/Save/Export/product/helper/
algorithm/approved/security changes or product tests. Manual identity/closure
intent inherited from R39/R40; no new manual reading claimed by this R41 report.
Next qualified family-specific W24/W28 case proceeds without per-GP approval.
