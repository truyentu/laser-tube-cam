# Visual QA Report — AD-R01-P1 (`docs/drafts/tubekit-add-draw/R01`)

- **Date:** 2026-11-25 Asia/Bangkok
- **Viewport / DPR:** `1366×768` at DPR `1.0` (`en-US`)
- **Automated Browser Checks (`QA-REPORT-r2.json` + `workflow-checks-r2.png`):**
  - `22/22` static variant captures: `0` console errors, `0` page errors, `0` broken images.
  - `12-step` live interactive action chain (`#tool-add -> Draw part (X) -> Main tube -> Rectangle -> Apply -> Branch -> Rectangle -> Apply -> Confirm -> #ad-reedit-drawn`): **PASS**.

## Fix -> Recapture Log (`screens-r1` -> `screens-r2`)

1. **`03-std-chooser.png` & `05-wrap-chooser.png` (`r1` -> `r2`):**
   - *R1 Finding:* The 5 section shapes lacked an outer `<svg viewBox="0 0 84 68">` element inside `.ad-shape-tile`, leaving blank space above labels.
   - *R2 Fix:* Wrapped each shape element in `<svg viewBox="0 0 84 68">`; verified in `screens-r2/03-std-chooser.png` and `screens-r2/05-wrap-chooser.png`.
2. **`07-wrap-params.png` (`r1` -> `r2`):**
   - *R1 Finding:* Inherited `prototype.css` rule `fieldset label > input` stretched the `Nested hole recognition` checkbox to `29px` tall.
   - *R2 Fix:* Scoped `.ad-wizard fieldset label.ad-gb-check > input[type="checkbox"]` to `13×13px` inline flex; verified in `screens-r2/07-wrap-params.png`.
3. **`11-draw-main-csteel.png` (`r1` -> `r2`):**
   - *R1 Finding:* Inner bottom lip polygon of the 3D C-steel protruded past the front lip opening.
   - *R2 Fix:* Corrected isometric inner-floor vertices; verified in `screens-r2/11-draw-main-csteel.png`.
4. **`18-draw-cut-menu.png` & `22-confirmed-part-card.png` (`r1` -> `r2`):**
   - *R2 Addition & Polish:* Added explicit `Cut ▾` 2-item dropdown capture (`18-draw-cut-menu.png`), synchronized `#viewport-title` / `#viewport-spec` (`Circle D60`), and updated `.preview-tag` to `ADD-DRAW R01 · INSPIRE TARGET`.
5. **Cosmetic Equivalence Note (2026-11-12 User Rule):**
   - Font rendering (`Segoe UI` vs native WinForms/DevExpress GDI ClearType) and semantically equivalent SVG icons are recorded as `ACCEPTED_COSMETIC`. All menus, counts, labels, columns, hierarchy, and workflow states match native `TubeKit` 100%.
