---
name: inspire
description: "Use when the user wants to study a manual, screenshot, reference application or controller/HMI UI and recreate or adapt its screens as HTML drafts for visual review, scoped approval and implementation handoff. Also use to resume that review workflow. Standalone image generation and ordinary UI changes without a reference do not need this skill."
---

# Inspire

Turn visual references into a reviewable UI design and a trustworthy implementation handoff. Preserve the chain **source → inspected image → proposed UI/behavior → user decision → selected baseline**.

This skill supplies a workflow, local helpers and templates. Vision still depends on the model and an image-returning host tool. Check actual capabilities with `node <skill-dir>/scripts/inspire.mjs doctor`; helper success never proves that the model viewed an image.

## Choose the requested operation

| User intent | Work to perform |
| --- | --- |
| Understand a reference | Inspect the relevant source and explain it. Create a dossier only when useful or requested. |
| Recreate/adapt a screen | Inspect the source, author the draft and its function/data contracts, then prepare visual review. |
| Continue reviewing | Read current decisions; work on the next pending scope without reopening settled decisions. |
| Approve a presented scope | Record that explicit decision and freeze only the reviewed scope. |
| Hand off for implementation | Assemble the selected baselines, open dependencies and verification status. |

Do not interpret a request to draft, inspect or hand off as approval of the design. Apply existing user authorization without asking for it again. A product implementation request remains subject to the project's current constraints; this skill does not itself authorize implementation.

## Start from the actual project

1. Resolve the user-selected accessible project root. Read its `AGENTS.md` and project entry guide. If a registry exists, read it before selecting a baseline; then read current status and the relevant active plan/decisions. A historical drive/path in a document does not override a user's current path. Report conflicts instead of recreating old locations or synchronizing copies.
2. Identify the screen/component/state IDs and requested scope. Keep the project's existing IDs, structure, registry format and tooling. Do not start a second active workspace or migrate an established project merely to match this skill.
3. Check access to the source, PDF/text extraction, actual image viewing, HTML authoring and browser/screenshot tools. Use existing suitable tools. Request installation or a missing integration only when necessary and within the current permissions.
4. If a product choice materially affects the result and cannot be read from the sources or decisions, ask a focused question while continuing independent source inspection.

For a new review project, the following layout is a useful default, not a required migration:

```text
AGENTS.md                         entry and authority order
OPEN-REVIEW.html                  local review entry, if useful
docs/PROJECT_GUIDE.md             workflow and links
docs/APPROVALS.md                 single active approval registry
docs/PROJECT_STATUS.md            progress and current task
docs/references/manuals/          original sources
docs/ui-reference/                source map, images and observation notes
docs/drafts/                      pending index and current working drafts
docs/approved/<ID>/<baseline>/    immutable approved packages
```

Adapt [the project guide template](assets/PROJECT_GUIDE.md) only when a new guide is needed. Use relative project links; keep project-specific values out of the installed skill. `init` creates missing guides/registry without replacing existing files. Read [helper commands and schemas](references/helpers.md) when using the bundled tools; reuse native approval tooling in an established project.

## Inspect before reproducing

Read [the visual workflow](references/visual-workflow.md) when inspecting sources or producing/reviewing a draft.

- Accept the user's PDF/link/model, or research reference candidates when asked. Prefer manufacturer/OEM manuals, inspect sample UI pages and compare candidates before choosing the primary reference; label supplementary references separately. Record URL, model, edition, retrieval date and original file hash. A missing link or unknown revision remains explicit.
- Read the relevant manual text **and actually open the corresponding image**. For PDF sources, render/extract the page or screenshot first if necessary. Reading OCR, Markdown or a path does not mean the image has been viewed.
- Record source identity, physical PDF page, printed page label, image path and the state inspected. A contact sheet locates evidence; use a readable page/crop for detailed decisions.
- Distinguish what the image shows, what the manual states, what is inferred, what is proposed and what the user approved. Preserve ambiguous/missing details rather than completing them from habit.
- Adapt the source to the user's product decisions. Source machine options, example values, hydraulic controls and vendor-specific functions are not automatically requirements for the target.
- If images cannot be inspected, continue useful text inventory and state the visual limitation. Do not claim visual fidelity or invent a screenshot. If rendering is impossible with available tools, identify the smallest missing input/capability.

## Author a reviewable draft

Use the project's current draft for the requested scope. Keep source evidence, target behavior and demo behavior distinguishable.

- Build the target UI in HTML/CSS/JavaScript when HTML review is requested. Use AI image generation only for separately requested assets; an AI-generated image cannot be source evidence or substitute for a functional HTML draft.
- Include the requested layout, language, viewport, machine/profile variants and relevant states. Do not import a framework, panel model or hardware configuration from a different project.
- Give important controls stable IDs and function contracts: trigger, input/unit, condition, result, cancel/error behavior, data effect and source. Identify unresolved rules and proposed adaptations explicitly.
- Cover the applicable branches: default/selected/unavailable, menu/popup/input, confirm/cancel, unsaved changes and errors. Do not add every possible branch to a simple explanatory task.
- Label fixture data and simulation. Keep demo state local to the page unless persistence/integration is requested. Never connect to a controller, run a vendor sample or load a motion DLL merely to inspect a manual or review UI.

## Inspect the rendered result

1. If browser tools are available, open the actual draft, use the agreed viewport/state, exercise the relevant interactions and capture a native screenshot.
2. Open that screenshot and the matching source image. Compare hierarchy, geometry, labels/icons, spacing and state meaning. Record intentional differences and correct accidental ones.
3. Prepare a review entry with source on one side and the actual rendered draft on the other. The JSON-driven `review` helper builds the interactive [viewer shell](assets/VIEWER.html): page/state/language/profile selectors, live HTML or screenshots, function hotspots, and Function/Data/Navigation/Open tabs. Supply only variants that exist. The simpler [comparison template](assets/REVIEW.html) is an alternative.
4. Check links/images, text overflow and the requested confirm/cancel/error paths. Keep native-size images accessible. A thumbnail alone cannot establish fine detail or pixel accuracy.
5. Report precisely what was inspected and tested. If browser execution/capture is unavailable, deliver the draft with those checks marked unverified. Do not claim it rendered correctly from HTML source inspection alone.

Ask for feedback against the concrete screen/state/action IDs. Give the user a working entry point and the material differences or open decisions. Existing approvals remain effective within their stated scope.

For repeatable local capture, `capture` uses installed Chrome/Edge with an isolated profile and exact CDP viewport. It accepts local files/localhost and a small action list; it records native image dimensions, browser errors and action results. Open the resulting PNG yourself. A narrow desktop viewport is not proof of mobile-device behavior. Use a suitable existing browser tool when available; do not hardcode another machine's browser or Python path.

## Approvals and implementation handoff

Read [approval and handoff rules](references/approval-and-handoff.md) before recording approval, freezing a package or selecting implementation references.

- One active registry chooses the baseline for each scope. Newest filenames and directory membership do not confer approval.
- Preserve separate status for UI, functions and unresolved technical dependencies. Approval of a menu entry does not approve its destination, dialogs or every interaction.
- Before final review, `prepare` copies the explicitly listed artifacts into a new relocatable snapshot, rebases references, generates its viewer/function map and pins hashes. Use [SPEC](assets/SPEC.md) for the scope. Present this exact snapshot to the user; subset its variants/functions for a narrower approval.
- On explicit approval, `freeze` requires the matching decision record and `--confirm-user-approval`. Freeze only the reviewed scope in a new baseline; previous baselines remain unchanged. The helper checks bytes and structured scope, while the agent must verify that the user actually gave that decision. Never fabricate it or regenerate hashes to conceal drift.
- Refresh the pending index from the registry. Approved companions may remain in drafts for reference; do not delete or move user files merely to make the directory look clean.
- Use `approved` to generate a viewer from the verified selected baseline; its images/function map come from that frozen package. `review --track` registers a pending draft without granting approval. Keep a new draft's pending state separate from still-effective earlier approval.
- Hand off `AGENTS.md`/project guide → registry → selected package SPEC/images/functions → current status/open dependencies and acceptance criteria. Verify only the claims supported by actual checks.

Design approval, demo tests, product acceptance, calculation validation and authorization to operate real hardware are separate facts. Preserve those boundaries without forcing repeat approvals for decisions already recorded.

## Example invocation

> `$inspire` Đọc manual và ảnh nguồn của màn đang chờ duyệt. Dựng HTML trong draft hiện hành, có ảnh nguồn cạnh ảnh render, function map và các nhánh Hủy/Lưu/lỗi liên quan. Ghi rõ phần thích nghi hoặc chưa rõ, kiểm tra những gì công cụ phiên cho phép và đưa bản cụ thể để tôi duyệt.
