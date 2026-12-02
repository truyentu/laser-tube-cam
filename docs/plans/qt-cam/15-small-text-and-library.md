# Settings/Layers — small text and library shell fidelity

Continue the approved R02 correction inline. Registry SL-R02-P1 remains authority;
no approved/prepared/history edits, new engine capability, agents or system changes.

Investigate two concrete remaining regions before product edits: small context text
uses default Qt hinting/RGB while dialog captions already use scoped vertical hinting/
grayscale; library toolbar uses approximate widths/glyphs, including ASCII instead of
the approved fullwidth plus and a combined stock label instead of separate small plus.
Measure frozen source and PNGs, probe live supported Qt rendering without changing
product first, and retain only consistent improvements on several strings.

Options: retain current text, supported local font/surface correction, or change text
renderer. Prefer the minimal demonstrated local correction; no gamma LUTs, screenshot
pixels, global font/security changes or new runtime dependencies. Preserve native
controls/input and actual disabled capabilities; small layout fixes inherit R02.

- [x] Inspect exact reference/actual regions; measure toolbar DOM and text coverage.
- [x] Probe multiple small strings/hints/surfaces; record before evidence and choice.
- [x] Archive0c9/source; fresh-observe/close agent QA app and verify process absent.
- [x] Apply only demonstrated text/toolbar corrections. Existing behavior tests;
  visual before/after verification instead of unit tests mirroring style constants.
- [x] Build Debug/MachineOFF, relevant tests and final same-context captures; inspect
  exact pairs, including dialog regressions and separate OCCT scene.
- [x] Final-hash targeted desktop smoke, new review/checkpoint/hash/browser gates.

Fine raster and capability differences remain explicit; no automatic visual acceptance
threshold. Any unsuccessful probe is evidence, not a reason to change approved targets.

Final03 product candidate a2981a5c…: build exit0, 60/60 relevant CTests PASS;
9 actual full clients, 5 exact dialog pairs, 2 context triplets, 2 toolbar triplets
and 2 workspace pairs opened. Two individual OCCT framebuffers opened separately. Four final03 workspace
fixture-data checks PASS. Context vertical hint/origin and browser-proven library
fallback fonts improve diagnostic deltas; strict visual residuals remain.
Inline diff review found no additional behavior blocker. No product edit after final03.

Final-hash desktop: 20 PNGs / 18 guarded receipts / 1 literal filename input inspected.
Editor Cancel; Selected0/All1/no-opL1/8 targets/ApplyL2/Craft0→1; collapse survives
refresh; reopen BeforeL2 and pendingL1 Cancel retain L2/Craft1. App left open at23:16:25
Asia/Bangkok. Failed after-capture13 from small Process popup retained; fresh list/main14
recovered without replay/security/guard changes. Remaining desktop branches disclosed
in [R04 findings](../../reviews/qt-layers-context-r04/FINDINGS.md).

Browser 3 pages / 31 images; normalized140 hashes/29 links; desktop62 hashes/29 links;
approval10 baselines/1407 artifacts PASS. CURRENT/status updated. Strict visual FAIL /
implementation OPEN remain. Next: measure footer arrows and Results/shell residuals.
