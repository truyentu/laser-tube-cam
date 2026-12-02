# G4 Export R01 — rendered draft inspection

2026-11-14. Layout/functions **NOT_REVIEWED**. HTML review evidence only.
Browser viewport1366×768, DPR1, installed Chrome via isolated headless CDP capture.

## Images actually inspected

All nine final `screens-v3` PNGs were opened at native resolution, alongside the
selected B06 form/preview/error references and B07/SL context. Earlier form,
preview and All were inspected before the checkpoint; the remaining six were
opened after resume. Five `qa-v2` endpoint images were also opened after resume.

| Region / state | Finding |
| --- | --- |
| Form | B06 centered620×400; fields and footer remain readable. No missing controls. |
| Current preview | Centered820×488; Export added left of Done/Cancel, without moving retained buttons. |
| All | Both independent result summaries present; scroll contained within summary; footer unclipped. |
| Error / receipt | Summary reduces within body;48px status does not overlap footer; success removes no-write notice. |
| Context changed | Export visibly disabled; reopen notice visible; Done/Cancel available. |
| Unsupported | Qualified two-line error fits expanded620×456 form; buttons clear of error. |
| Busy | Writing label and disabled Export/Done/Cancel/Close visible. No active cancel during atomic write. |
| Unchecked | Checked-none error wraps cleanly; result/check distinction retained. |
| Shell | Exact static B07 bytes plus selected SL eight-layer crop; no new hierarchy/layout proposed. |
| Fonts / icons | ACCEPTED_COSMETIC under user2026-11-12 rule; no font tuning. |

No accidental modal clipping, missing footer controls or unexplained modal
layout drift found in these rendered images. New write/status behavior is a
proposed adaptation, not previously approved/native functionality. Not a Qt PASS.

## Browser checks and limits

- Final nine layout captures:16/16 checks PASS (`CAPTURE-REPORT-v3.json`).
- Five interaction scenarios:34/34 action/assertion checks PASS from `CAPTURE-REPORT.json`:
  destination Cancel8, confirmation7, invalid+Cancel7, failure+retry9, Done3.
- Together50 action/assertion checks across nine states/five scenarios. Repeated
  state captures are not additional coverage. No browser errors, broken images,
  or outer-page overflow in the selected reports.
- qa-v2 uses the superseded ten-layer B07 backdrop. Its modal/JS flow was unchanged;
  retain it only as interaction evidence. Final layout authority is screens-v3
  with the eight-layer composite. Never use qa-v2 as the selected layout target.
- Initial assertion failure is preserved in debug logs: audit output was hidden.
  Fixed by explicit `?audit=1` QA instrumentation; no guard/tolerance changes.
- Disabled controls were visually inspected. Helper refuses clicking disabled
  targets; those rejected clicks are not counted as successful behavior tests.
- Demo audit values, receipt path/bytes and writes counters are simulations.
  Native chooser, overwrite Cancel, positive Checked, active-project alias guard,
  real async lifetime/context/dirty/file behavior remain T11/T12 obligations.

T10 disk tests are historical separate evidence. No Qt edit/build/launch, native
TubeKit input, actual file output or hardware operation occurred in T02 review.
