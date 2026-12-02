# Local helpers and schemas

Use these helpers for a new Inspire review project or a compatible registry. Preserve an established project's native tools and approval format. Paths below are illustrative and relative to the selected project; replace IDs and paths with actual values.

## Runtime

Node >=22 is required for native browser capture (WebSocket); project helpers have no npm dependencies. PDF helpers need Python + PyMuPDF + Pillow from `scripts/requirements.txt`. `doctor` reports availability; it cannot check actual image viewing.

```text
node <skill-dir>/scripts/inspire.mjs doctor
node <skill-dir>/scripts/inspire.mjs doctor --python <python-executable> --browser <chrome-or-edge>
```

Python discovery: explicit `--python`, INSPIRE_PYTHON, optional skill-local `.runtime/python/python.exe` or `.runtime/bin/python3`, then PATH Python/py. Browser discovery: explicit `--browser`, INSPIRE_BROWSER, standard install locations and PATH. Report a missing runtime; do not silently install or change global settings. Use an existing browser/image tool when suitable.

## Source images

```text
node <skill-dir>/scripts/inspire.mjs pdf inspect docs/references/manuals/R01.pdf --project <root> --out docs/ui-reference/R01-inspect.json
node <skill-dir>/scripts/inspire.mjs pdf render docs/references/manuals/R01.pdf --project <root> --pages 12,14-16 --dpi 150 --source-id R01 --out docs/ui-reference/R01-pages
node <skill-dir>/scripts/inspire.mjs pdf crop docs/ui-reference/R01-pages/R01-pdf-012.png --project <root> --box 30,80,900,600 --out docs/ui-reference/R01-crop.png
node <skill-dir>/scripts/inspire.mjs pdf contact <image1> <image2> --project <root> --columns 2 --out docs/ui-reference/contact.png
```

`pdf --python <exe>` can precede the PDF subcommand. Page selectors are 1-based physical PDF pages; `pdf_index` is explicitly zero-based. Printed labels are unknown unless recorded separately via `--printed-labels` (JSON object keyed by physical page) or observation notes. When a shell strips JSON quotes, use a structured process API or call `render_pages(..., printed={12:'13/97'})` directly; verify the output mapping.

Crop coordinates are integer `x,y,width,height`, top-left origin in the original image pixels. Sidecar JSON pins the input image and parent provenance. Outputs are new files/directories; existing output, approved packages and prepared snapshots are protected. The metadata always leaves model visual inspection NOT_RECORDED. Record actual image openings in the source notes.

## Drafts and viewer data

```text
node <skill-dir>/scripts/inspire.mjs init --project <root>
node <skill-dir>/scripts/inspire.mjs review --project <root> --data docs/drafts/UI01/REVIEW.json --out docs/drafts/UI01/REVIEW.html --track
node <skill-dir>/scripts/inspire.mjs index --project <root>
```

All project commands accept `--registry <project-relative-path>` (default docs/APPROVALS.md). `init` creates only missing guide/status/source index files. `--track` updates the compatible registry with a pending draft link and refreshes the index; it does not grant approval. Omit it for native project registries.

Review JSON paths resolve beside the JSON file. Use local relative URLs, including query/hash state selectors. The generated viewer embeds its data and scripts; it needs no server or JSON fetch.

```json
{
  "schema_version": 1,
  "screen_id": "UI01",
  "title": "Sample screen",
  "viewport": {"width": 1280, "height": 800},
  "variants": [{
    "id": "ready-vi", "page": "Settings", "state": "ready", "language": "vi", "profile": "sample",
    "source": {"image": "../../ui-reference/screen.png", "page": "../../ui-reference/full-page.png", "label": "R01 / PDF12 / printed 13/97", "note": "Observed state; other branches proposed", "occlusions": []},
    "draft": {"html": "draft.html?state=ready", "image": "ready.png"},
    "hotspots": [{"function_id": "F01", "rect": [0.1, 0.2, 0.3, 0.1]}]
  }],
  "functions": [{"id": "F01", "title": "Choose value", "trigger": "tap", "input": "selection", "condition": "available", "result": "proposed transition", "cancel": "retain old selection", "data_effect": "demo only", "evidence": "PROPOSED", "source": "R01 / PDF12"}],
  "data": [{"key": "selection", "origin": "fixture", "unit": "enum", "ownership": "OPEN"}],
  "navigation": [{"from": "UI01", "to": "UI02", "status": "NOT_REVIEWED"}],
  "open_items": ["Persistence remains OPEN"]
}
```

The viewer has page/state/language/profile selectors, screenshot/live HTML modes, clickable hotspots and four dossier tabs. `function_ids` on a variant filters its function list. Hotspots and source `occlusions` use normalized `[x,y,width,height]`; mask entries may include `note`. A missing source image needs an honest note. A screenshot is required for each variant included in a layout approval. Keep low-resolution originals accessible; enlarging them does not add evidence.

## Native capture and interactions

```text
node <skill-dir>/scripts/inspire.mjs capture --project <root> --url docs/drafts/UI01/draft.html --width 1280 --height 800 --out docs/drafts/UI01/ready.png --actions docs/drafts/UI01/checks.json
```

The browser runs headless with a separate project-local profile, localhost debugging and its sandbox enabled. Only project-local files or localhost preview URLs are navigation targets. Review local HTML before executing it. `--full` captures scrollable content; default output is exactly the requested viewport at DPR1. Narrow desktop viewport checks do not emulate a mobile device. Logs/profiles remain under debug_output/inspire-browser; no automatic deletion.

Actions are a JSON array, executed in order. Supported types: `click`, `fill` (input/textarea/select), `assertText` (substring), `assertValue` (exact string), `assertHidden`, `waitFor` (visible, optional timeout_ms capped at 15000). Each has `selector`; fill/assertValue use `value`, assertText uses `text`. No arbitrary eval-file is accepted. `assertHidden` requires an existing hidden element; a missing selector is a failure. Tests stop at the first failed action and preserve a screenshot/report.

The `.png.json` report contains actual viewport/image sizes, scroll dimensions, broken-image and browser errors, action results, and NOT_RECORDED visual inspection. PASS means those automated checks passed; open the PNG and assess visual fidelity yourself. Nested iframes, native dialogs, complex gestures and hardware behavior need suitable tools/separate verification.

## Prepare, review, freeze

Create a plan JSON listing all bytes to preserve. Review-data links must map to listed artifacts. Source paths are relative to the registry's parent (usually docs); artifact source/review_data paths are relative to project root; destination paths are package-relative.

```json
{
  "screen_id": "UI01", "baseline_id": "UI01-B01", "name": "Sample screen",
  "review_data": "docs/drafts/UI01/REVIEW.json",
  "sources": [{"id": "R01", "path": "references/manuals/R01.pdf", "model": "actual model", "revision": "actual edition"}],
  "artifacts": [
    {"source": "docs/drafts/UI01/SPEC.md", "path": "SPEC.md"},
    {"source": "docs/ui-reference/screen.png", "path": "source/screen.png"},
    {"source": "docs/ui-reference/full-page.png", "path": "source/full-page.png"},
    {"source": "docs/drafts/UI01/ready.png", "path": "ui/ready.png"},
    {"source": "docs/drafts/UI01/draft.html", "path": "draft.html"}
  ]
}
```

```text
node <skill-dir>/scripts/inspire.mjs prepare --project <root> --plan docs/drafts/UI01/PLAN.json --out docs/drafts/UI01/review/B01
```

This produces REVIEW.html, REVIEW_DATA.json, FUNCTIONS.json and REVIEW_SNAPSHOT.json with hashes, plus the listed artifacts. SPEC.md is required; add other documents when relevant. Supply every local dependency with a consistent destination tree. The helper checks common HTML/CSS links; it is not a complete dependency parser for dynamic JavaScript imports/fetch or CSS import/srcset. Prefer self-contained HTML, inspect it and exercise the packaged viewer before asking for approval.

Present the prepared snapshot, not the earlier mutable draft. If feedback changes it, create a new revision/snapshot. Never edit a pinned snapshot in place. For partial state/screen review, prepare a snapshot containing that exact scope. A function's `id` does not alone establish its approved meaning; its contract is pinned too.

Only after a real matching user decision, write its screen_id, baseline_id, actor `user`, date `YYYY-MM-DD`, faithful `quote`, precise `scope`, and approved aspects. `layout: true` approves included layout variants. `function_ids: ["F01"]` approves identified functions; `function_map: true` approves the entire included map. Omitted aspects remain unreviewed. Do not copy an invented decision from a template.

```text
node <skill-dir>/scripts/inspire.mjs freeze --project <root> --snapshot docs/drafts/UI01/review/B01/REVIEW_SNAPSHOT.json --decision docs/drafts/UI01/USER_DECISION.json --confirm-user-approval
node <skill-dir>/scripts/inspire.mjs verify --project <root>
node <skill-dir>/scripts/inspire.mjs approved --project <root> --screen UI01 --out docs/approved-view/UI01.html
```

Freeze only manages registries marked `baseline_format: inspire-1` with generated table markers. Read/verify can inspect a compatible embedded registry; do not migrate another format silently. The registry pins BASELINE.json, which pins artifacts and source hashes. Registry history is preserved. Hash drift is an error; verify is read-only. Unchanged previously approved function contracts/layout images may retain their recorded status; changed approved scopes require a matching decision for the new revision.

Approved viewers read only verified package images/spec/functions and display their separate approval states. Live execution is disabled there: approval of layout is not proof that arbitrary demo behavior is accepted. A menu's destination/child layout remains separately unreviewed. Integrity checks establish bytes against recorded hashes; they cannot authenticate a human decision or validate a controller algorithm.
