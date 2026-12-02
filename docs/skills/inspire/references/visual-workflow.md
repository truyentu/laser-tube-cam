# Visual evidence and HTML review

Use this reference for source inspection and draft authoring. Work on the requested screen group; an entire manual need not be loaded into one turn.

## 1. Establish the source

Prefer user-supplied local sources and the project's source index. Record enough to find the same evidence later:

| Record | What to preserve |
| --- | --- |
| Source identity | Source ID, filename, manufacturer/model and manual edition where known |
| Page | Physical PDF page, starting at 1; printed page label separately |
| Image | Relative file path, native dimensions, full page/crop, extraction or rendering method |
| Context | Screen/state, surrounding explanatory text, availability/profile conditions |
| Integrity | Original source SHA-256 when fixing a baseline or distinguishing source versions |

Convert between physical pages and zero-based tool indices explicitly. Do not assume the printed label equals the PDF page number. Keep original manuals unchanged.

For PDF, use a working renderer such as an installed PDF tool, Poppler or PyMuPDF. Inspect the full page when vector annotations or surrounding text matter; extract embedded raster images when they preserve useful native detail. A larger raster cannot recover missing original detail.

Use contact sheets to locate screens, then open individual pages/crops through an image-returning tool. Record the images actually opened. A renderer's successful exit or a list of paths does not establish that the model inspected their content.

## 2. Preserve evidence levels

Use these labels in a source map or review notes when the distinction affects a decision:

- **OBSERVED:** visible in the image, with the image/page identified.
- **MANUAL:** explicitly described by the source text, with the section/page.
- **INFERRED:** a plausible interpretation awaiting evidence or a user decision.
- **PROPOSED:** an adaptation for the target product, including a deliberate difference from the source.
- **APPROVED:** a recorded user decision about a defined target scope.
- **OPEN / DEFERRED / EXCLUDED:** unresolved, postponed or intentionally outside the target scope.

An approval does not upgrade an inference into a verified manufacturer fact. A source screenshot for a nearby state must be labeled context only when the exact target state is absent.

Do not infer hold duration, animation, autosave, motion, permission, limit or calculation formula from a static screenshot. Ambiguous icons/colors need contextual evidence. Keep source example values distinct from actual target configuration.

## 3. Define the target screen

Keep a small dossier beside the draft or in the existing screen spec:

```text
Screen/state ID and review status
User-selected target viewport, language and applicable profiles
Source pages and images actually inspected
Layout and intentional source-to-target differences
Function contracts and data meanings
Open decisions/dependencies and excluded/deferred behavior
Verification evidence and remaining checks
```

For each meaningful action, capture:

| Field | Meaning |
| --- | --- |
| Action ID / element | Stable identifier for feedback and implementation |
| Trigger | Tap, hold, entry or another documented/proposed interaction |
| Input | Value, unit, allowed range and origin; unknown rules stay unknown |
| Preconditions | Selected item, stopped state, available capability or permission, if established |
| Success | UI transition and intended result |
| Cancel/error | What closes, what remains and whether anything is committed |
| Data effect | Read/write ownership and scope, with dependencies left explicit |
| Source/decision | Evidence, proposed adaptation, approval scope and open items |

Keep input, nominal target, measured value, correction, calculated value, override and simulated state distinct where relevant. A plausible-looking fixture number is not a solver result or actual machine feedback.

## 4. Build the draft at the agreed size

Use HTML/CSS for the layout and JavaScript only for the requested demo behavior. Preserve visual hierarchy from the source instead of replacing a controller screen with a generic marketing/dashboard layout. Use placeholder symbols only when clearly identified; inspect source icons before deciding they are interchangeable.

Use fixture data marked as sample/simulation. The review toolbar can select language, profile and state but should be visually distinguishable from the target controller screen. Avoid loading third-party assets or persisting data merely to make a review viewer run.

Add relevant confirm/cancel/error and unsaved-change branches. Test that cancel/failure preserves the specified context, and that a nested dialog does not accidentally execute a pending action. Do not represent source gestures as implemented merely because a screenshot is clickable.

## 5. Render, compare and correct

Use the browser/screenshot tools available in the session. An installed extension or a skill name does not prove those tools are available. If a suitable browser automation tool is configured, it can inspect DOM geometry as well as capture screenshots. Geometry checks supplement actual image inspection.

For each requested state:

1. Set the agreed viewport and fixture context.
2. Navigate to the state and capture its real rendered screenshot.
3. Open that screenshot and the matching source image; inspect layout, hierarchy, labels, icons, colors in context, spacing and clipping.
4. Exercise the actions being reviewed and inspect the resulting state/data effect.
5. Save concise findings, paths and any checks not run.

Use responsive HTML for the review wrapper. The target screen's native-size screenshot should remain available separately; wrapper scaling does not change the target's required viewport.

### Comparison template contract

Copy `assets/REVIEW.html` from the skill into the project's review directory and replace all tokens:

| Token | Value |
| --- | --- |
| `{{SCREEN_TITLE}}` | Reviewed screen/state title |
| `{{STATUS}}` | Registry-derived status for this scope |
| `{{SOURCE_LABEL}}` | Manual/source ID, page and state |
| `{{SOURCE_IMAGE_URL}}` | Relative URL to the actual source image |
| `{{SOURCE_PAGE_URL}}` | Relative URL to the full source page or original document |
| `{{DRAFT_IMAGE_URL}}` | Relative URL to the actual rendered draft screenshot |
| `{{DRAFT_URL}}` | Relative URL to the interactive HTML draft |
| `{{FUNCTION_MAP_URL}}` | Relative URL to its function/spec document |
| `{{REVIEW_NOTE}}` | Intentional adaptations, evidence limitations and review focus |

Escape text and attribute values for HTML and URL-encode local filenames as needed. Use trusted project-local relative URLs. Never insert raw source text or a `javascript:` URL into attributes. If no exact source screenshot or no rendered draft screenshot exists, replace that image slot with a truthful missing-evidence message; do not populate it with a fabricated substitute.

## 6. Deliver a concrete review

Provide the review entry path, the screen/state/action IDs in scope, meaningful differences and unresolved decisions. Report separately:

- Sources/images inspected.
- Draft states rendered and screenshots visually inspected.
- Interactions exercised and results.
- Product acceptance/calculations/hardware checks not run, if relevant to the request.

Avoid claiming exhaustive coverage or pixel identity from a few screenshots. If the user only asked to inspect/explain a source, deliver that explanation without automatically creating an approval workflow.
