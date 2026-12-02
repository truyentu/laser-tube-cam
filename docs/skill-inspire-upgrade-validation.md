# Inspire upgrade — installation and validation

Date: 2026-11-09, Asia/Bangkok. This supersedes the earlier six-file package report in skill-inspire-validation.md.

## Installed result

The maintained portable package is docs/skills/inspire/; 16 portable files are installed at C:/Users/admin/.agents/skills/inspire/. The package now includes executable PDF, project/approval and native browser-capture helpers, a JSON-driven interactive review viewer, schemas, SPEC/project guide and the earlier simple comparison template.

A private Python runtime was installed under the skill's .runtime/python/ (822 files verified). Doctor detects Python 3.13.9, PyMuPDF 1.28.2, Pillow 13.0.0 and the installed Chrome. No global Python/PATH, Codex settings, credentials or other skills were changed. The portable package does not contain the runtime, manual, trial controller IDs or machine-specific paths.

The existing skill was backed up before mutation, with another backup immediately before installation. Installer copies only package/runtime files, preserves unlisted user files, deletes nothing and compares every copied SHA-256. Evidence: debug_output/inspire-upgrade/installation.json, backup HASHES.json and final-verification.json.

Codex app-server skills/list with forceReload returned exactly one inspire entry, scope user, enabled true, expected metadata and no parsing errors. This was a read-only protocol query; no model conversation or subagent was started. The personal location and invocation method follow [official OpenAI skill documentation](https://learn.chatgpt.com/docs/build-skills).

## Validation

- Official skill-creator quick_validate.py passed for staged and installed skill. Windows default text encoding initially failed; invoking Python with -X utf8 resolved this without modifying the validator.
- Package authoring checks passed for all 16 files: metadata, local references, UTF-8, portability and simple-template contract.
- Node tests: 27/27 PASS, none skipped in the final run with INSPIRE_BROWSER_TEST=1. Includes 21 project tests and 6 capture tests (2 use native Chrome).
- Python PDF/image tests: 7/7 PASS. Total helper tests: 34/34.
- Approval fixtures verify explicit decision/confirmation, layout-only and partial function approvals, unchanged-scope inheritance, refusal of changed approved functions, pinned-source drift, immutable old baselines/snapshots, protected output paths, and approved viewers independent of mutable drafts. Synthetic decisions are labeled test fixtures and do not apply to the real trial.
- Browser tests verified exact viewport/native PNG dimensions at 1280 × 800 and 390 × 844, actual local input/open/close behavior, failed assertions and browser-error reporting. Browser sandbox remains enabled; execution required the authorized escalation mechanism.

## Real source-to-HTML trial

Entry: debug_output/inspire-upgrade/trial/OPEN-REVIEW.html. Final prepared snapshot: docs/drafts/TEACH01/review/B02/ inside that isolated trial project. It remains NOT_REVIEWED, with no approved baseline or fabricated user decision.

The manual's physical PDF84/printed 85/97 and a new crop were actually opened. A fresh HTML/CSS Teach popup was built from that evidence, with proposed saved/closed/error demo states. No existing pressbrake draft or draft screenshot was reused. The original pressbrake project and production CAM source were not edited.

All three final native trial screenshots were opened and visually inspected after correcting a clipped note. Native size and actual viewport are 1024 × 680, with no overflow. Twelve interaction actions/assertions passed: valid Teach, saved value, close without undo, invalid input and retention of the previous value.

The prepared viewer was captured and opened at 1366 × 1000 and 390 × 844 desktop viewports. Full-page PNG heights reflect the scrollable document, not a different viewport. Fifteen viewer actions/assertions passed: hotspot/function detail, all dossier tabs, live iframe mode and state selector. A small hotspot-label overflow was corrected in a new snapshot B02; B01 was preserved. Source and proposed-state evidence are explicitly distinguished.

## Limits

These checks validate the implemented helpers and one popup workflow. They do not prove that every manual, complex screen, touch device or controller can be reconstructed accurately. No independent agent A/B evaluation, product implementation, calculation validation or hardware test was run. Source-search guidance is provided; a live multi-manufacturer reference-selection task was not part of this trial.

The capture helper supports a deliberately small action set. It does not inspect nested-frame controls or emulate a mobile device. Snapshot dependency checking handles common static links, not every dynamic JavaScript/CSS dependency. Prefer self-contained HTML and inspect the prepared package before approval. Integrity verifies pinned bytes; the agent must still confirm that the recorded decision came from the user.

## Use

Invoke `$inspire` with the actual project and manual/reference requirement. The skill can be selected implicitly when the task matches. If the running IDE has not refreshed, restart Codex. The forced disk scan already confirms the installed package is discoverable.

Reproduce helper tests with `node --test tests/inspire-helpers.test.mjs tests/inspire-capture.test.mjs` (set INSPIRE_BROWSER_TEST=1 for native cases) and the isolated Python running tests/inspire_pdf_test.py. Verify installed bytes and the pending real trial with `node tools/verify-inspire-upgrade.cjs`.
