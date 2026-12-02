# B06 R02 authoring verification

2026-11-10. **161 action/assertion steps PASS** across9 meaningful browser flows;16 state captures +9 flow-result captures, all25 PNGs actually opened. Report: debug_output/tubekit-b06-r02-qa-20261110T070645368Z/SUMMARY.json. Exact1366×768, no document overflow/broken images/reported page errors.

- selected-regression: 5steps PASS
- scope-read-only: 31steps PASS
- dirty-cancel-clears-pending: 26steps PASS
- save-new-open-retained: 24steps PASS
- dirty-discard-fixture: 12steps PASS
- snapshot-keeps-stale: 18steps PASS
- invalid-and-unchecked: 21steps PASS
- empty-and-no-current: 14steps PASS
- open-cancel-does-not-restore: 10steps PASS

RED reproduced copied fixture index2 bug: debug_output/tubekit-b06-r02-qa-20261110T070554651Z/selected-regression.png, actually opened. Expected selected preview was absent; scope validation failed because source-derived fixture has rows0/1. Corrected mutable B06 uses checkedrow0 while row1 stays current; selected regression and independent current/checked/all flow now PASS. Shared previous baselines/prepared packages untouched.

Checks exercise dirty Cancel, invalid Save, cancel Save clearing pending destination, Save→New→Open retained, discard→fixture, retained custom order/demand/metrics, stale retained snapshot, current/checked/all counts/summary, basename errors and empty/no-checked guards. Export summary preserves document/dirty state and writes no file. DOM/browser checks do not prove physical Escape/keyboard/drag/accessibility, actual file parser/serializer or machine acceptance.

Independent native source study:44 images opened, physical manual73–75 text/full images opened. Current and All task-package EPF actual files/path/hash/native log verified. Checked package Save As canceled; selected-none silent no-op. Part EEDF generation/reimport, native project New/Open/Save dirty, proprietary payload/membership/round-trip remain OPEN. Initial modern Save As WM_SETTEXT defect/outside Documents file preserved and disclosed in source dossier; guarded physical Unicode typing verified later scratch saves. Fresh22 helper policy tests PASS. No Qt/CAM build required for HTML/docs/tooling-only scope; no hardware operation.

Inline review: selected/current separation, snapshot deep copy, cancellation clearing pending destination, stale carryover, scope result set and no external write checked against contracts. Preview mm arithmetic is length-fixture intent only, not validated CAD/CAM geometry. Approval remains NOT_REVIEWED.
