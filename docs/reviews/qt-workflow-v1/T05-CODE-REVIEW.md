# T05 — inline review

Reviewed the final source paths ImportDialog, StandardPartDialog,
DocumentController::importStep/prepareDxf/commitImport/appendSource and capture
composition. No agents or commits. Desktop acceptance is recorded separately.

- File text edits clear cached recognition before a new path can be committed.
  Return stages/navigates only; Open validates the current path. Invalid, empty,
  unsupported and section-without-cuts states stay open with a reason. The real
  controller re-reads/validates STEP on commit, and appendSource validates a
  complete target vector before replacing project state.
- STEP option controls remain visible but unavailable adapters are disabled.
  The controller independently rejects unsupported options. Busy commit returns
  no successful import receipt. Preview toggles are view-only and retain staging.
  R37 native-surface leakage is preserved as a failed capture; R38's explicit
  opaque native blank must also be tested on desktop, not just QWidget grabs.
- DXF preparation retains real entity layer keys. A layer named MARK does not
  establish verified engraving semantics. Explicit mapping has priority; OFF
  maps L1, structural mixed-segment/unknown-target validation is always applied.
  Unknown-key acknowledgment is verified with controlled model evidence; any
  arbitrary supported DXF layer name is not falsely called unsupported.
- Circle Confirm calls the real geometry producer once, preserving earlier
  sources/IDs, demand1 and L1 default independent from the view swatch. Back,
  errors and Cancel do not call the controller. Non-Circle pages retain staged
  dimensions/axis inputs but have no geometry producer; final Next reports the
  dependency and never creates a substitute solid.
- New diagnostics are opt-in only. Mapping capture is preview-only and limited
  to existing DXF files under debug_output. Capture RUN records pin binary and
  source hashes. Desktop selector R38 remains one exact fixed executable and
  rejects prior/foreign binaries; helper isolation RED→GREEN is retained.

No unresolved source-level atomicity/identity defect was found in these supported
paths. Exact B02 straight-STEP recognition, proprietary adapters, profile/hole/
lead import options, nonzero angled Circle ends and non-Circle solid producers
remain engine dependencies. This review does not accept those capabilities.
