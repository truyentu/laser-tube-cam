# Plan29 — selected target and Qt mapping

2026-11-15. Authority: `TK-VIEW-012/VW-R01-P1` in `docs/APPROVALS.md`;
decision `docs/approval-decisions/2026-11-15-view-r01.json`. All fourteen states
and VW-01…06 are APPROVED/FROZEN. Historical pending labels inside immutable
SPEC are not the current approval state. Prepared manifest SHA256:
`F075DF4398F540EC2B52FB5B0385746030CCE5F9AD08C2899BDAEE2B0C116DDF`.

| Approved region / client pixels | Qt binding | Contract / state |
| --- | --- | --- |
| View group x3–201, y27–132; four large buttons | `RibbonToolbar::setupViewGroup`, existing shell | inherited B07 / SL-R02 / CV-R02 |
| Select x8,y108,w206; thirteen 24px rows | `tool-select` / `selectMenu`; `MainWindowView.cpp` | VW-01 / select |
| Layer submenu x214,y348,w126; eight rows and project-color swatches | `select-layer` / eight stable LayerIds | VW-01 / layer |
| Advanced x527,y67,w312,h635 | `AdvancedSelectionDialog` / `viewAdvancedDialog` | VW-02 / advanced, invalid |
| Type, Layer, Size range, Other; Confirm/Cancel/× | staged `ViewFilter`, detached `ViewInventory`, atomic commit | VW-02; no document writes |
| Display x56,y108,w254; fourteen 24px rows | `displayMenu`; existing four view preferences plus available overlays | VW-03 / display, empty |
| Theme two-row submenu, language two-row submenu | `theme-light`, `theme-dark`; English + unavailable entry | VW-06 / theme, language |
| View x103,y108,w144; seven 24px rows | `viewMenu`; `TubeViewerWidget::setViewPreset` | VW-04 / view, front |
| Viewport tooltip / transient line; existing log | `viewMeasureTooltip`, actual OCCT `PickedPoint` | VW-05 / ready, first, result |
| Library296px, Layers27px, playback, Results columns and height | existing `MainWindow` shell | unchanged hierarchy / workspace |

## Approved deltas and producer boundaries

Compact Select/View and expanded Display are explicit approved deltas. Advanced
uses eight layers and target path-length semantics, not a claimed OEM metric.
Camera tube axis is +X; native Y-axis gesture is adapted to X. Font and equivalent
icons are ACCEPTED_COSMETIC under the user's 2026-11-12 instruction. Geometry
rendering uses actual OCCT, separately checked from the HTML SVG fixture.

Pseudo/similar, Section, travel and non-English localization have no supported
producer in this scope and stay visibly disabled with a reason. Result contour
selection/measurement uses the real placed source scene, transformed once;
physical placed Result CAM paths remain unavailable. This is not a new native,
Machine or hardware acceptance.

## Source / API inspection this session

Opened selected workspace/select/layer/advanced/invalid/display/theme/language/
view/measure-result/empty PNGs, plus manual physical/printed9 and10 full images;
manual9 text checked. Existing source dossier remains authoritative for the
native app observations; no new TubeKit input was needed after approval.
Before implementation verification inspected installed OCCT7.9 headers:
`V3d_TypeOfOrientation.hxx` explicitly defines enum direction toward the eye
(Xneg means camera look +X); `V3d_View.hxx` documents SetProj's Z-up flag;
`SelectMgr_ViewerSelector.hxx` documents `PickedPoint(rank)` as a world-space
intersection nearest the eye; `Graphic3d_Camera.hxx` exposes the gp_Trsf transform.

## QA gate

Build/test, behavior, selected-baseline integrity, actual visual fidelity and
engine acceptance are separate. Candidate r47 is not final until inspected
same-context images and final tests are recorded in this directory. The retained
user R46 and TubeKit instances must remain untouched. Diagnostics are opt-in and
write only owned evidence/fixtures under `debug_output`.
