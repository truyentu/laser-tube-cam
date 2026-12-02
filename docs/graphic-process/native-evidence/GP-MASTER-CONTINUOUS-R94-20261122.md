# GP master R94 — Square Segment0 and changed-recipe reapply

22-Nov-2026. **RECORDED_BOUNDED / B1 W25/W26/W27; full survey PARTIAL; Qt UNCHANGED.**

## Context and source

Retained responsive TubeKit PID18940/main16779300, exact C:/RayToolSoftWare/TubeKit/TubeKit.exe. Fresh inventory013; bounds[2,42,1366,768], Pillow PNG1364×726. Native capture inherits R88 UNVERIFIED, not retried. No launch/close/kill/helper/product/security changes. Client/DPI/monitor unverified.

Manual physical/printed44–46 text read, full pages45/46 opened. Original PDF SHA25625c583815b1fcc7bff2d60958c7f692840798890147762f30df7a6c9ca606ef8. MANUAL describes segment reducing long travel; does not specify zero behavior.

Existing fixture debug_output/tubekit-b02/fixtures/gp08-square-array-r0-20261119.step, SHA256f194fc388d1bd7ac35ce2c9f9d3bfef5112098f5514a7e508ac3ea81c6437aa3. Imported once001–006 with explicitZ: native Rectangular80×80/R0/t2/L200,8 sharp rectangular12×20 holes+2ends. Prior two imports preserved; all3 imports protected. Dimensions inherited fixture qualification, not newly measured. Results empty, source checksOFF.

## OBSERVED

|Case|Result|PNG locator|
|---|---|---|
|Positive control, Deviation0.1/X/SegmentOFF60/SurfaceON; all8holes selected|One Flycut group+2ends, header3; own Undo returns10contours|010–013|
|SegmentON, input0, explicitTab|0mm retained; no clamp|015–020|
|Confirm exactly once|Successful Square hole flycut log, no warning/Cancel;8holes become4visible two-hole groups, header6 incl2ends|021|
|Reopen|SegmentON0/SurfaceON/X/Deviation0.1 retained|023|
|Owned Undo then Redo|10 separate contours then fourgroups/header6 restored; native logs Undo/RedoSquare|025–026|
|Select lower two-hole group, changed recipe SegmentOFF60, Confirm|Square hole fly-cutting requirements not satisfied + Cancel; fourgroups retained|027–035|
|One Undo after refused reapply|Directly returns original10contours, proving no additional retained Undo unit from this refused reapply|036|
|Final readback|Deviation0.1/X/SegmentOFF60/SurfaceON restored|038;Cancel039|

The selected lower group is dotted with magenta main label in027. This bounds changed-recipe reapply on one existing two-hole group only; arbitrary multi-group reprocessing is OPEN. Segment0 grouping does not identify anchor, representative point, interval metric, or general zero topology. No NC execution/export.

## History and boundary

Positive control+Undo:0. Segment0+Undo+Redo:1. Refused changed-reapply:0 extra retained unit; Undo036:0 owned process. Imports3 protected; next Undo Add from file DO NOT RUN. Final039 native10contours/no Flycut connectors/modal; holes2–9 dotted/white after Undo, ends1/10 solid; current square source, Results empty/checksOFF. Form memory verified restored038. Retain responsive agent-created18940 for immediate next authorized batch.

All existing app PNGs001–039 were individually displayed across the pre-compaction continuation and this continuation. Exact count/hash receipts verified separately in QA manifest. Keyboard Ctrl+A/type/Tab observed focused field; no indexed-value retry. Full GP08 and master remain PARTIAL.
