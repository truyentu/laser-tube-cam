# A05 — inspected candidate, superseded

Executable SHA256 `93A99A1406FED46BD729DAC81AEFC6B37BFC27E5A92830AB55BFA577C4AC3BAC`.
All14 approved-target pairs and5 supplemental actual images were opened.
All19 diagnostic context/project-invariance/process-exit checks passed. These
checks did not make A05 a final visual PASS.

- Select, eight-layer submenu, Advanced/invalid, fourteen-entry Display,
  theme/language menus and seven-entry View had the required controls/order and
  reviewed placement. Shell hierarchy remained intact. Missing producer controls
  were disabled explicitly, as required by the approved implementation boundary.
- Measure-ready/first were missing the top-left stage prompt. The initial
  numeric tooltip was displayed before a point had been picked; tooltip colors
  differed from the selected target. **FAIL; fix and recapture.**
- Dark ribbon contrast was corrected, but replacing the footer style dropped
  existing metrics and clipped Select. The library summary was too dim against
  the dark surface. **FAIL; retain original layout styles, override colors and
  recapture.** This is a clipping/contrast correction, not a font-tuning pass.
- Actual OCCT body, projection/fit, model axes and serial occlusion differ from
  illustrative SVG. Real geometry must remain real; no fixture pixels or fake
  pick points are added. Source names/log timestamps and unsupported-producer
  availability remain explicitly separated from scoped shell/UI fidelity.

Fixes are on the A06 candidate. New stage workflow test failed first because
`viewMeasureNote` was absent (`view-r47-prompt-red.log`). Final build, GREEN and
recaptured evidence remain required. Approved/prepared artifacts were not edited.
