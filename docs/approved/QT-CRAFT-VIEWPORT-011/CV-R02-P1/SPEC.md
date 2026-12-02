# Craft / Layer Viewport V1 · CV-R02-P1

NOT_REVIEWED. Proposed replacement target for QT-CRAFT-VIEWPORT-011:18 states,
eight CV-01..08 contracts. [Delta](UI-DELTA.md), [fixtures](FIXTURES.json).
Inherits the frozen CV-R01-P1/B07/SL shell. This revision corrects unsupported
fixture assumptions; it does not reduce Cut/Lead/Compensation/Microjoint or
layer/selection/context behavior. No product code or composite adapter is added.

F02-B uses two real imported contours. F04 uses the actual analytic DXF loops.
Solid tube end silhouettes are contextual geometry, never extra CAM contours.
F01 retains the independent end-cutoff/L1 checks; all18 states use1366x768/DPR1.
The inherited SVG projection/shading is an illustration. Geometric correctness
requires independent typed sample/consumer tests; full-workspace/native equality
is not inferred. Font/equivalent icons are ACCEPTED_COSMETIC.

Error is the existing Microjoint dialog with rejected count1.5 and inline error,
Apply and Cancel retained. The error screenshot is a local mockup of that form;
the actual final-binary form capture is supplied separately as Qt evidence, not
TubeKit source. A prior-valid-scene retention test and exact same-context dialog
capture are still required after approval; the form screenshot alone cannot
prove retention. Error-dismissed illustrates Cancel revealing the retained scene.
Demo form fields are illustrative; only rejection/Cancel/close are simulated.

Review identity/log labels are harness metadata. Existing non-overlay dialog
workflows stay under their B03/B07/SL contracts. View-only changes do not assign,
generate, save/export or affect authoring revisions. Picked tools, physical
placed Result CAM and timing, native solver parity and Machine remain OPEN.

Approval of R02 selects a design target only. Final actual Qt comparison and
workflow QA follow; M4 cannot be marked complete by preparing this package.
