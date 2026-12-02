# GP master W10 — Arc Max interval discrimination

2026-11-21. **THRESHOLD_MEMBERSHIP_RECORDED / EXACT_METRIC_EQUALITY_OPEN**.
Native behavior survey, no product/helper/algorithm change.

## Source and qualified context

Manual physical/printed45 text and full PNG opened. It states start-point
distance must be smaller than Max interval. This remains MANUAL wording,
not a recovered comparator from the app.
[F02 fixture](../fixtures/GP-08-arc-array-r0.md): existing STEP, SHA256
`5e921f889526867dff40afb9d89164c99f1b644a7ad0a2d012af3b057f02898b`.
Native explicit tubeZ recognition007/010:80x80/R0/t2/L200, eight circles,
two columns/four rows. Source pitch40 and diameter12 are fixture dimensions.
Main TubeKit PID23776/HWND8064638, exact existing executable,1364x726 screen
capture/rect[20,0,1384,726]; client/DPI/monitor not separately established.
Source checksOFF, scratch Result1 two placements retained/unmodified.

Raw `debug_output/gp-master-w10-20261121/`. 012 actual log Bottom view.
Measure014 near original hole3 start marker gives(-20.0952,34.0008,-40),
015 near hole4 start gives(-20.1021,74.001,-40), interval40.0002mm.
These are **curve picks near markers**, not independently verified exact
start snaps. They constrain context but cannot define an equality test.

## Four bounded probes

Accuracy0.001mm/X/SegmentOFF(length200)/SurfaceOFF in every form.
Select all hole018 selects all eight, ends excluded. First three trials
retain that selection; after successful third trial033 Undo restores eight
separate circles.036 deselect/037–038 fresh Select all hole before trial4.

| Max interval input | Form / result | Observable result | History |
|---|---|---|---|
|1mm|023 /024|Eight separate selected circles; `Arc fly-cut requirements not met`, `Cancel`|No Undo used|
|30mm|027 /028|Same no-match/Cancel|No Undo used|
|39.9mm|031 /032|Only original lower-left pair7/8 connected; six separate circles retained, end10→9|033 `Undo: Arc flycut`, eight restored|
|39.999mm|041 /042–043|All eight in one cyan U-route group2; end10→3|044 `Undo: Arc flycut`, eight restored|

Thus **Max interval changes native membership**. For this fixed fixture and
controls, first observed connection transitions between input30 and39.9;
full-eight grouping transitions between39.9 and39.999. These are observed
brackets, not proof of monotonicity or an exact geometric metric. Earlier
39.999/40/40.001 evidence is compatible, but by itself did not locate a
transition. The28mm source edge gap hypothesis was not supported by max30.
Selection colors after Undo can retain dotted/white display until a fresh
deselect/select;035 versus038 records that display distinction.

Do not infer center distance, perimeter distance, fitting tolerance, `<`/`<=`,
or per-pair start policy from these data. Native exact start snaps and the
actual effective pair metric/equality remain BLOCKED_EVIDENCE; no extra sweep
beyond four probes was run. A new exact per-pair metrology discriminator is
needed to close that contract. Recorded threshold coverage is usable now.

## Recovery and ledger

Filename attempt003→004 returned WM_SETTEXT failure; fresh005 still empty.
Selected the existing visible fixture row006, setZ007, then one Open input.
Its receipt contains requested2/inserted2/SENT_NOT_YET_VERIFIED **despite**
generic error text saying foreground/no input sent. Fresh inventory found
no Open dialog, fresh010 main header/log confirms one successful Add from file.
No Open retry/duplicate import occurred. Preserve this receipt discrepancy.
First native numeric attempt returned user-input-detected before any change;
fresh AX then successful set_value1/30/39.9/39.999, each captured/viewed.
Native capture remains prior UNVERIFIED/not retried; guarded Pillow and AX used.

Own ledger: Import1; two successful Flycut edits each independently undone;
two no-match trials not undone. Last044 eight separate circles, no modal or
Measure; source Arc selected, checksOFF, form remembers max39.999/SurfaceOFF.
Only own Import remains above prior W09 boundary. Do not Undo older Draw edits.
TubeKit23776 kept for continued W11; R51PID22856 untouched; no GUI process
launch/close, Save/Export/Delete or product build/tests. Qt capability unchanged.
