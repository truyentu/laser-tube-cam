# Inspire upgrade implementation plan

Approved by the user on 2026-11-09: implement the consolidated manual → actual image inspection → interactive HTML review → scoped approval → immutable baseline → implementation handoff design directly for the current Codex.

## Ownership and locations

Maintain the portable package in `docs/skills/inspire/`; install to the existing personal `C:/Users/admin/.agents/skills/inspire/`. Back up the installed package before changing it. Keep test projects, runtime preparation and evidence under `debug_output/inspire-upgrade/`. Do not modify pressbrake or production CAM source. No agents or model sessions are authorized.

## Package design

- `scripts/pdf.py`: inspect, render selected 1-based physical pages, crop pixel rectangles and create contact sheets; preserve PDF hashes, page labels, coordinate systems and image provenance. Outputs do not claim that a model viewed them.
- `scripts/inspire.mjs` and `scripts/project.mjs`: CLI and dependency-free project helpers for initialization, JSON-driven review generation, snapshot preparation, explicit scoped freeze, read-only hash verification, pending/approved indexes and approved viewers. Preserve existing registry formats; support the compatible embedded registry rather than forcing migration.
- `scripts/capture.mjs`: local preview capture and simple interaction checks using an installed Chrome/Edge and the Chrome DevTools Protocol. Use a dedicated profile, measure the real viewport, and report missing browser capability. Never operate a machine application.
- `assets/VIEWER.html`, `assets/viewer.css`, `assets/viewer.js`: shared review shell, variant controls, actual HTML/screenshot modes, function hotspots and Function/Data/Navigation/Open tabs. Approved mode uses verified package artifacts and displays approval scope/baseline.
- `assets/SPEC.md`, project guide and focused references: source discovery/selection, schema and CLI usage, evidence levels, review and approval rules. Preserve the existing simple REVIEW.html as an available fallback.

## Helper contracts

Review JSON owns the draft's function inventory. Preparing a snapshot copies explicitly listed artifacts, rewrites review-data paths before user review and generates a self-contained viewer plus FUNCTIONS.json. The snapshot manifest pins all bytes. Approval takes that exact snapshot plus a separate user-decision record and an explicit confirmation flag. Hash drift or an existing baseline is an error, never an automatic repair.

Registry paths are relative to the registry's parent (normally docs). Artifact paths are relative to the package. Config/source/output paths resolve within the selected project; reject traversal, symlink escapes and writes into an existing approved package. The original PDF is read-only. Project progress, design approval, implementation tests and hardware authorization remain separate.

## Tasks

- [x] Back up installed skill and record its hashes.
- [x] Provision isolated Python/PyMuPDF/Pillow when unavailable; check official API documentation.
- [x] Write meaningful helper tests; record the initial missing-helper failure.
- [x] Implement PDF extraction/render/crop/contact-sheet and run tests.
- [x] Implement registry, snapshot/freeze, integrity, index and viewer helpers; run tests including partial approval, drift, immutable history, path escapes and view data consistency.
- [x] Implement browser capture using detected/explicit executable paths and verify its real viewport and interactions.
- [x] Update skill instructions, preserve valid metadata, templates and command/schema references.
- [x] Follow the skill on one source screen without reusing an existing draft: open rendered source, create a fresh HTML draft, capture and inspect it, exercise interactions, and deliver a pending review. Trial TEACH01-B02 remains NOT_REVIEWED.
- [x] Validate package structure, official skill metadata and discovered capabilities.
- [x] Back up and update the installed skill, add its isolated local runtime, compare file hashes and confirm one enabled user-scope skill through Codex skills/list.

Final results: 27 Node + 7 Python helper tests PASS, 12 real-trial actions/assertions PASS, 15 viewer actions/assertions PASS. Official validator and installed doctor/discovery PASS. See [upgrade validation](skill-inspire-upgrade-validation.md) for evidence and limitations.

## Validation boundaries

Synthetic approval decisions are permitted only inside clearly labeled test fixtures. They are not product approvals. The real manual trial stays NOT_REVIEWED until the user reviews it. No independent agent A/B test or industrial/hardware validation will be claimed.

API references consulted: PyMuPDF Images (`https://pymupdf.readthedocs.io/en/latest/recipes-images.html`), Pillow Image (`https://pillow.readthedocs.io/en/stable/reference/Image.html`), official Python 3.13.9 distribution (`https://www.python.org/ftp/python/3.13.9/`). Browser protocol references will be checked before its implementation.
