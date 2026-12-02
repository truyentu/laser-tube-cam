# R5 persistence — implementation mapping

Authority: G0/Plan25 engineering approval permits editable disk Save/Open.
Frozen B06 remains a session-memory review target and is unchanged. This map
records the bounded engineering delta, not a replacement UI approval.

Selected baseline: `TK-FILES-006-B06-R02-P1`, manifest SHA256
`FD79874B950F5F11096D21EB416D91B4FA06D05F496777E7A65228877216F539`.
B07 remains the shell authority from registry.

Before layout changes, opened the exact selected B06 `screens/save.png`,
`screens/dirty-save.png` and `screens/open.png` on 2026-11-14.

| Region/control | Selected target | Qt seam / retained geometry | Engineering delta |
| --- | --- | --- | --- |
| Save dialog | save, dirty-save | ProjectSessionFlow; 620×382; header 0–95; input x15/y166/w590/h31; summary x15/y215/w590/h102; footer bottom48 | Editable `.ltcp` filename/path and atomic Save replace tab-only wording |
| Dirty boundary | dirty, dirty-save | dirtyProjectDialog430×266; body-wide Discard, footer Save/Cancel and close control as B06 | Save means disk project Save; canceled/failed Save cannot advance New/Open; a04 inherited modern554×234 layout corrected |
| Open dialog | open | 620×292, header95; path y126; summary y169/h64; footer bottom48 | Staged `.ltcp` source replaces static HTML fixture/retained snapshot choice; observed a04 excess height328 corrected before final capture |
| File menu | B06/B07 + Reports file-menu | WorkspaceMenu Files; centered250px with39px rows and close header; action order retained | Replace snapshot labels with editable project labels; remove one redundant disabled Save placeholder; enable Save As; keep existing Import/Reports/legacy entries. Extra rows change total height; a04 anchor-popup regression corrected using existing approved menu surface |
| Error state | save-invalid | save error height424; existing error/footer placement | Display file/codec/reconstruction errors without replacing live state |
| Export preview | export-current, export-preview | ResultExportDialog; form620×400, preview820×488; scope/name/Build/Cancel/Done unchanged | Bind detached typed provenance to the existing read-only summary; show missing G4 capabilities; no production writer; a04 excess preview height524 corrected |

Exact selected export-current/export-preview PNGs were opened before this binding.
No export layout or new export action is introduced by the engineering delta.

Capture matrix: populated Save, invalid filename/path, failed write, dirty New
Save/Cancel/Discard, Open Cancel/invalid/missing asset/unsupported producer,
valid fresh and stale project Open; stopped/current result and empty project.
T07 must pin exact binary/reference PNG hashes and inspect actual Qt comparisons.
No visual PASS is claimed from this mapping. Fonts/equivalent icons are
ACCEPTED_COSMETIC under the user's current policy.
