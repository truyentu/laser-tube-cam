# TK-NEST-004 — B04 Nest R02

English en-US1366×768. **UI/functions NOT_REVIEWED.**11states: loaded, nest, nest-selected, nest-invalid, nest-insufficient, nested, manual-stock, manual-empty, manual-placed, lock-rebuild, placement-menu.6contracts TK-N01…N06. This revises only pending B04; B05/B06 and all approved baselines remain separate.

## Source and scope
Manual PDF62–65 text and full page images inspected;36 actual native images viewed, including fresh resume40. Source is a new one-Circle session; default target retains the earlier explicitly schematic three-profile review fixture. The lock-rebuild state uses one Circle to reproduce the native observed counts. Build historically2.0.0.53437; current About and manual-edition match UNKNOWN. Source details/hashes are in source/OBSERVATIONS.json and SOURCE-STUDY.md.

## Changes from R01
- Utilization now uses **used span including inter-part spacing / stock length**, following observed2×100+gap2=202, remnant5798, utilization3.367% on6000 stock. Empty utilization0. No trailing gap or reserved tail is counted as used span. General CAD/common-line/rotation accounting is unverified.
- Confirm help accurately warns that the proposed demo policy replaces **all unlocked results, including manual stock and results outside checked scope**, retaining locked rows. Single-profile source lock retention/manual replacement is observed; the broader policy is PROPOSED.
- Add lock-rebuild and placement-menu visual states; update scope/quantity/manual stock/insertion evidence. No claim that native Remove succeeded.

## Target rules and adaptations
Part demand integer0..9999; checked library IDs define checked scope. Positive stock length, availability integer0..9999, finite gap/tail≥0 and tail<stock are PROPOSED validation. Target Auto Nest is length-only capacity arithmetic, not geometric optimization. Full identical fixture patterns share repeats; partial stock gets a separate row. Locked assigned demand is subtracted. Invalid/insufficient inputs commit nothing; Cancel preserves demand/results. Stale blocking after demand edits is a target safeguard, not native parity.

Manual stock Confirm appends one empty repeat and preserves prior rows, as observed for native Tube count1. The target retains Available as capacity, not a native Tube count control. Place requires exactly one checked same-profile part, remaining demand, free space and non-stale state. Source activates its part card before insert; target uses explicit checkbox+Place. Target Pn menu swaps neighboring fixture placements or removes; source six-button popup is observed but its move/remove/rotation outcomes remain OPEN. Locked rows are retained by Auto rebuild; manual editing of a locked target row is not blocked. Rotation/common-line/merge/tail strategies remain deferred.

Remnant=stock-used span and includes reserved tail. Counts/repeats and requested demand are distinct. Rendering is schematic, source solid graphics are only reference evidence. Shared Sort/Files navigation does not approve those batches. CAM/Machine separate, explicit user stages, .ltcp primary per ADR-002/003; no Qt/CAM implementation, export bytes or hardware operation.

## OPEN / proposed dependencies
- Manual edition/current-build match UNKNOWN. Native quantity 1→3 was observed; general numeric bounds/errors and stock-field editing remain OPEN.
- Native Manual stock Confirm, insertion and six-button placement popup were observed. Remove click did not establish a mutation; move/rotation outcomes remain OPEN. Target move/remove fixture behavior is PROPOSED.
- One checked Circle example established lock retention and replacement of its unlocked manual result. Outside-checked-scope/multi-profile replacement and general optimizer behavior remain PROPOSED or OPEN.
- Source two-part example uses span202 including gap2: remnant5798, utilization3.367%. The target now uses this length-span convention; this does not validate arbitrary CAD/common-line/rotation accounting.
- Insufficient-stock, fit errors, demand range0..9999, stale blocking and manual one-repeat availability rule are target proposals. Native manual Tube count>1 and general result repeats remain OPEN.
- Geometry is schematic. No Qt/CAM solver, disk persistence, machine connection or hardware acceptance. B05/B06 functions remain separate pending scopes.

## Verification
Read VERIFICATION.md, VISUAL-QA.md and CAPTURE-REPORT.json when prepared. Browser fixture checks do not establish OEM solver or machine acceptance. Explicit user approval is required before freezing any baseline.
