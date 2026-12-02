# View completeness — clarification after user feedback

Historical **R47** audit below. Current per-command work is tracked in
[FUNCTION-MATRIX-R02](FUNCTION-MATRIX-R02.md) and Plan30. Similar, Section,
raw entries, Travel and placed paths have candidate R48 implementations;
their final executable/test/visual status must come from the R48 evidence.
Pseudo remains OPEN. Do not read the R47 missing-producer list as current code.

2026-11-15. User challenged moving to Part correction before completing all
functions in Select / Display / View / Measure. **The entire View group is not
complete.** Plan29/R47 closed the supported implementation slice, with explicit
missing producers; it did not close full group completeness (QT-G10).

| Area | R47 verified supported behavior | Remaining |
| --- | --- | --- |
| Select / Advanced | All/reverse/clear, available types/planar faces/8layers, staged path-length filters, atomic selection/Cancel/context guards | Pseudo and Similar disabled; pseudo type also disabled in Advanced. Real producers and source semantics remain needed. |
| Display | Rendering/serial/starts/axes, committed current-part normals/cut arrows/leads, closure/layout information, Light/Dark | Section and Travel path disabled. Physical placed Result CAM unavailable; dependent overlay data cannot be synthesized from source paths. |
| View camera | Seven presets, Full/fit, MMB/Ctrl/Shift gestures | Implementation verified within recorded supported fixtures; full native behavior/full-workspace acceptance not established. |
| Measure | Real OCCT point picking in mm,3D distance/signed components, transient line/tooltip/log and Cancel | Supported fixtures verified; arbitrary CAD/full OEM parity not established. |
| Language | English | Other languages disabled; translations excluded from approved English target. This is a declared scope exclusion, not an implemented capability. |

Evidence: [R47 review](REVIEW.md), [mapping](MAPPING.md),
`src/ui/MainWindowView.cpp` refreshViewTools explicitly disables select-pseudo,
select-similar,display-travel,display-section; `ViewTools.cpp` disables Advanced
pseudo type. Existing final tests/captures belong to R47 recorded hash; no new
app/test run in this audit.

Fresh process inventory during this clarification shows user preview
`laser-tube-cam-ui-r46.exe` PID16104 and TubeKitPID19852. R47 is not currently
running. User-provided cropped image alone does not establish executable, project
context or why an action is disabled. In R47, geometry actions are also disabled
when the current context has no usable contours or is busy; that differs from
the four permanently unavailable producer actions above.

Current priority returns to View completeness: identify/source each missing
function, distinguish required producer work from context-only disablement and
English-only exclusion, then plan/implement/verify the remaining authorized scope.
Do not describe supported-slice completion or a present disabled menu entry as
completion of that function. Do not present Part correction as the next active
implementation while this gap remains unresolved. PC-R01-P1 stays immutable,
REVIEW_READY/NOT_REVIEWED; no approval is withdrawn or fabricated.

No source edit/build/CTest/GUI input/process change in this clarification.
