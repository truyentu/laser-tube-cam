# Qt R47 — View group implementation

Plan29 T01–T06 complete within approved supported View scope; implementation
ready for review. Final681/681tests,14approved pairs +5supplemental states and
10final desktop PNGs verified. Target UI and all six contracts are
APPROVED/FROZEN; user implementation acceptance remains a separate decision.

[Actual Qt ↔ exact approved target](REVIEW.html) · [Evidence](EVIDENCE.json) ·
[Desktop](DESKTOP.md) · [Visual review](VISUAL-QA.md) · [Inline review](CODE-REVIEW.md).

R47 implements the approved View group while retaining the selected B07 /
SL-R02 / CV-R02 shell. Final executable:
`out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r47.exe`, Debug / Machine OFF,
SHA256 `816378FA6DA28E4EF6330D4475B311893BEF3D588C704C4AAC86B6E0A6686CFA`.
All-target build exit0; final CTest **681/681 PASS**. Eighteen View tests are
included in that full suite; the new contrast regression also passed separately.
Guard helpers58/58 and14selected baselines PASS. No Git/merge/commit was performed.

| Contract | Implemented supported behavior |
| --- | --- |
| VW-01 |13-entry Select; all/reverse/deselect/type/planar face/8layers. Qualified Part/Result selection, no-match replacement and no document edits |
| VW-02 | Staged Advanced; Type/layer OR, groups AND; actual3D contour length; finite/range validation; matched/selected preview; atomic replace/union; Cancel and stale-context guards |
| VW-03 |14-entry Display; rendering/serials/starts/axes, actual committed normals/cut arrows/lead highlights, source closure and Result layout information; unavailable producers disabled |
| VW-04 |7View entries; tube+X Front/Rear, other orthographic views, Full=isometric+fit; Adapt/View all retain orientation; MMB orbit/Ctrl pan/Shift axial rotation |
| VW-05 | Actual OCCT model-point picking in mm, signed end−start components, Euclidean3D distance; stage prompts/transient line/tooltip/log; misses ignored; Cancel/context clearing; camera navigation excluded during picking |
| VW-06 | Session-only Light/Dark, readable summary/footer and exact Light-style restoration; English active, other languages unavailable |

New regressions were observed RED before their fixes: measurement stage prompt,
selected serial covering tooltip after repaint, and Dark-summary foreground.
The final stylesheet correction changes only the summary color declaration.
View actions preserve committed CAM, project revisions and serialized data.

Actual Qt captures use the same supported CircleD50/t2/L200+Start90 fixture,
1366×768 client/DPR1 and the exact selected target. Fourteen approved pairs and
five actual-only states cover raw/Result/stale/overlays/Dark. Controls/layout
and workflow are assessed separately from actual OCCT shading/projection/fit,
axes and SVG fixture controls. Fonts/equivalent icons are ACCEPTED_COSMETIC.
No full-workspace pixel-parity claim is made.

Pseudo/similar selection, Section/travel, non-English localization and physical
placed Result CAM remain unavailable dependencies with visible reasons. Native
Advanced metric and unobserved OEM branches remain OPEN; the approved target
uses its own stated path-length and tube+X policies. Full OEM, Machine/hardware,
arbitrary CAD and user implementation acceptance are not implied by these tests.

A03–A08 candidates and their receipts remain preserved. A08 desktop actions
belong to A08 hash, not final A09. Native screenshot transport remains
UNVERIFIED after the recorded recovery ladder; app-owned normalized captures,
exact-app Pillow/GDI, native inventory and Close have separate evidence.
