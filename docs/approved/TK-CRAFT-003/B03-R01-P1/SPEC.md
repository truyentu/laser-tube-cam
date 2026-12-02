# TK-CRAFT-003 — B03 Craft R01

UI / functions: NOT_REVIEWED. English en-US,1366×768. Four basic operations: Starting Point, Lead, Compensation, Microjoint. Continues the approved B02 context without broadening its approval. Source: manual PDF34–38/40–42, printed same numbers, edition/build match unknown; actual TubeKit2.0.0.53437 in-memory straight D50/t2/L200 fixture.

Retain ribbon/parts/viewport/layers/results/log frame from earlier review; dialog labels normalized for English fit. Batch dialog fields follow current app where observed. HTML number entry replaces clipped OEM calculator. Apply commits only staged per-contour craft metadata in this page; Cancel/close/Escape discard current form and preserve committed values/selection. Selected scope and All graphics in current part are explicit; never all library parts. This scope/reset/exit contract and validation are target proposals unless source dossier states otherwise.

Fixture: straight round tube D50/t2/L200 with two cutoff contours. An optional clearly labeled demonstration adds one surface hole to exercise hole filtering; that hole is not from the imported STEP. Geometry is schematic and independent of numbers. Before/after markers illustrate changes, not calculated toolpaths. Current part demand and Results remain unchanged. No Nest/Sort, file write/parser, .ltcp serialization, G-code or hardware operation. CAM/Machine separation and deliberate steps remain per ADR-002/003.

Starting Point: direct placement mode plus batch near/far/long-side/max-Z priority and section angle/accuracy. Priority ordering is metadata only; no solver. Preserve distinction between view coordinates and source Y=0 near/far definition. A finite0≤angle≤360 and positive accuracy are proposed form limits, not OEM limits.

Lead: independent None/Straight/Straight+Arc lead-in/out, conditional radius, length/angle, optional section start angle and hole position, scope and cutoff/hole filters. Length0 allowed (omit that lead), radius>0 for arc, angles finite0..360 are target envelope checks. No interference checking or outside-sheet lead implementation; those entries deferred. No actual trajectory from chosen angle/radius.

Compensation: Inward/Outward/Automatic, offset distance in mm, selected/current-part scope. Auto assigns inward for holes, outward for cutoffs per manual. Nonnegative finite value proposed; target does not choose half kerf automatically. Extended max/min cutting, Boolean operations and overlap checks deferred. Recommend setting before Nest per manual; no automatic Nest.

Microjoint: manual placement mode and batch count/interval, width, optional start-at-joint, selected/all current graphics, cutoff/pseudo-cutoff/hole filters and contour-path-length size range. Count positive integer, interval/width positive finite and ordered nonnegative range are target checks. Range endpoint inclusivity and spacing distribution are proposals; interval is stored without claiming calculated joint count. Pseudo-cutoff absent in fixture. Actual widths/positions must be computed/validated by later CAM implementation.

No-selection/invalid/no matching filter failures keep dialog open and commit nothing. Tool mode Escape/right-click ends mode; previously placed edits stay (target proposal). Reset demo is a separate review-only action, never a product Clear-all command. Advanced Reverse/Overcut/Clear/Flycut/Bridge and other screens remain deferred; visible entries do not establish completed destination coverage.

See SOURCE-STUDY.md, FUNCTIONS.json, REVIEW_DATA.json and verification evidence in the prepared package. Approval accepts only listed visual states/contracts and acknowledged dependencies; no OEM defaults, numerical validation, solver or hardware acceptance implied.
