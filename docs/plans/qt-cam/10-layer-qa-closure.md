# Settings/Layers — final-binary QA closure

User authorized Assign desktop QA, five-state comparison against selected R02,
correction of remaining font/control edges and a concrete implementation handoff.
Execute inline in the existing project; no agents or approved-byte changes.

Authority: TK-LAYERS-008-SL-R02-P1, manifest SHA256
2266db5fa5d11f031c61ae48f4723055c0325ec06c31e42077c1bf1220c0f010.

- [x] Fresh inventory and binary hash44ed3a93…; clean empty app confirmed.
- [x] Final detail-r05 Assign desktop: Selected/All, eight targets, pending Cancel,
  Apply L1→L2/Craft0→1, reopenBeforeL2, no-op/disabled click, final Cancel.
- [x] Open all five native-size reference/actual pairs and inspect raw-color crops.
- [x] Fix confirmed CSS translation deltas: unit captions are11px in R02 versus
  Qt10px; invalid border should#bd5960 and guidance text#a12f35. Error stripe is
  present in both images (raw pixels confirmed), not a missing-control defect.
- [x] Build Debug/MachineOFF; relevant tests; five fresh1366×768/DPR1 captures.
- [x] Open all new actuals/pairs; record geometry/color checks separately from
  native font/edge differences. Do not grant blanket native-renderer exemptions.
- [x] Repeat Assign desktop on the new exact hash after any binary change.
- [x] Publish review/evidence/verification and update CURRENT/status.

Font diagnostics show styled labels retain PreferNoHinting/NoSubpixelAntialias,
while some input/control fonts resolve to defaults. Raster differences alone do
not justify replacing fonts, altering system rendering or changing shell. Full
workspace remains CONTEXT_MISMATCH until the approved production context exists.

Desktop r05 started empty. Only the existing137-byte host-readable QA triangle
was imported; one contour reassigned toL2. All actions/PNGs are retained. Close was
initially refused by automatic approval review before input. New evidence proved
the state was agent-created/reproducible from an empty app; the same Close was then
allowed, and process absence checked before relink. That prior binary was archived.

Final closure-r01 hash6797340e4a8bed862e4c1c34d30d41c6e7cf760fa92149d8f7abd717e7170d63:
Debug/MachineOFF build exit0;57/57CTests PASS after build. First premature test run
hit7BAD_COMMAND cases while linking; its log is retained. Five actual clients and
five native-size pairs opened. Final desktopr06:24PNGs/22receipts, Selected/All/
8targets/pendingCancel/Apply/no-op/disabledclick/finalCancel verified. App left
running at15:49:05, dirty QA fixtureL2/Craft1, no modal/job. No relink while open.

[Review](../../reviews/qt-layers-closure-r01/REVIEW.html) and
[findings](../../reviews/qt-layers-closure-r01/FINDINGS.md). Strict whole-dialog
visual FAIL remains for native glyph metrics/control coverage; full workspace
CONTEXT_MISMATCH. Checklist completion records this QA/review delivery, not acceptance.
