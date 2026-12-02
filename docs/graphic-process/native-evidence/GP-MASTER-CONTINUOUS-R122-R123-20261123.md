# GP continuous R122–R123 — native file routes and post-Clear EEDF

23-Nov-2026. **RECORDED_BOUNDED; surveyPARTIAL; QtUNCHANGED.**

## R122 — MANUAL and native route audit

Manual physical/printed73–75 text and full original PNGs reopened. EPF exports machining packages for TubeHMI; EEDF drawing is reopened by TubeKit. Native File003 exposes Export/Nesting report. Add006→AddFromFile007→types008/009: All files/step/iges/TubeKitPartFile(.eedf)/modelpart, no EPF task type. DropdownEscape010 and Cancel011 return without importing. No EPF submitted; arbitrary AllFiles compatibility untested; no TubeHMI action. Old plan assumption of a TubeKit EPF editable-task roundtrip is unsupported. [Route notes](../../../debug_output/gp-master-continuous-r122-20261123/ROUTE-RESULT.md).

## R123 — Clear result survives EEDF roundtrip

Original Square source gp08-square-array-r0-20261119, rectangular80×80/R0/t2/L200; demand6/remaining2. Source activation002 only highlights;003 actually activates but enters name editor, Escape004 exits unchanged. TopMenu→nativeBottomView006. Selectedhole5; ordinaryComp2/Selected/Auto90/bothrolesON/extendedOFF confirmed010. Expected after-title Compensate was wrong008; inventory found Cutting seam compensation, fresh009 without replay. A nativeAX Lead click was refused before dispatch due element-not-in-cache; no claimed native command. Fresh011 then guardedLead012 used.

Lead initially Line+arc90/6/r3 with outLine90/3. In changed to Line014, outN/A016; Confirm017 creates ownLead. Zoom018 shows compensation inset. ClearComp020 restores outer boundary and retainsLead at this same contour. Unselectedhole4/6 controls unchanged. ExportSinglePart021–027 to new EEDF with separately verified actual file and native Saved successfully log.

File: debug_output/tubekit-b06-live-r02/files/gp-post-clearcomp-lead-r123-20261123.eedf; **16765bytes**, SHA256 **a9c8ca6b7a37337a421fb4f4d50f48ce6ff4b805a79e2eadc2a0a656acf31159**. Opaque native file, no parsing/schema assumption or overwrite.

AddFromFile029; explicit ProfileOFF030 disables import auto-lead insertion. GuardedFilename031 and oneOpen032 imports separate source, demand6/remaining6 (source demand persisted; existing nest membership not restored as a task). Same nativeBottomView034/detail035 shows original-looking hole5 boundary and its Lead root inside. Selecthole5 at036; ClearComp038 logs Delete compensation + Cancel with no visible change. ClearLeadin040 removes the Lead and moves start marker/label back to right edge. UndoClear041 restores importedLead. Thus absentComp and retained editableLead are distinguished after saved postClear state; no full function/file-model parity.

Five owned units individually undone041–045: importedClearLead, ownAddFromFile, sourceClearComp, sourceLead, sourceComp. OriginalSquare boundary restored, two old locked Results402/600 unchanged/unchecked, all librarychecksOFF. No further protectedUndo. Lead memory now inLine90/6,outN/A,rolesHoleON/CutoffOFF (prior inLine+arc90/6/r3,outLine90/3 not yet restored); importProfileOFF retained (priorON). Earlier Nest600/count1 and demand memories remain as R121 checkpoint.

All44 existing R123 PNGs individually opened;008 PNG absent after wrong after-title. OBSERVATIONS.json hash-audits every existing PNG. Nativecapture inheritedUNVERIFIED, exact-appPillow/guardedinput/CUAkeys/scroll usable; indexedAX stale-cache refusal recorded, no successful indexed input. Same retained responsive TubeKit18940/main16779300/exactTubeKit.exe. No launch/close/kill/product/helper/security/approved changes or product tests. App remains for authorized continuous C5.

This resolves bounded GP-12-DISK for postClearComp retainingLead. Other Clear-family disk behaviors remain unclaimed. Next: Batch startingpoint EEDF marker control; importedGrid explicit-path clear versus fresh nativeGrid positive; then finite metrology/C6. [RawR123](../../../debug_output/gp-master-continuous-r123-20261123/).
