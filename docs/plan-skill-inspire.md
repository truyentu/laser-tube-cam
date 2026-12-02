# Inspire skill — design and implementation plan

Date: 2026-11-09, Asia/Bangkok.

## Intended result

Create and install the user's personal `$inspire` skill for Codex. The requested design is the manual → actual image inspection → HTML review → scoped user approval → immutable baseline → implementation handoff workflow already discussed and demonstrated in pressbrake.

The reusable skill must not contain pressbrake manuals, screenshots, machine choices, screen IDs or historical absolute paths. It supports controller/HMI and other reference-driven UI projects. It keeps the host application's actual tools and permissions authoritative.

## Approach

Use one workflow skill, two focused references and two output templates. A short instruction-only skill would omit the reusable review artifacts; a full automation framework would add dependencies and approval machinery that the user did not request. The selected package is small enough to inspect and can reuse each project's existing verifier and registry.

Package source: `docs/skills/inspire/`.
Personal installation: `C:/Users/admin/.agents/skills/inspire/`, alongside the user's already-discovered personal skills. Create only that new directory; do not edit Codex configuration, credentials or other skills.

## Files

- `SKILL.md`: selection boundary, operating modes, essential visual evidence and approval rules.
- `agents/openai.yaml`: name, short description and example `$inspire` invocation; automatic selection remains enabled.
- `references/visual-workflow.md`: source inventory, real image inspection, function/data contracts and browser verification.
- `references/approval-and-handoff.md`: scoped approvals, immutable artifacts, hashes, active registry and handoff.
- `assets/PROJECT_GUIDE.md`: adaptable project entry document.
- `assets/REVIEW.html`: responsive source/rendered-draft image comparison with links to the interactive draft and function map.

## Execution and verification

- [x] Read skill-authoring guidance and the pressbrake project entry, registry, current status, visual handoff and representative comparison image.
- [x] Define scope and preserve the user's existing workflow; no product UI or machine implementation is requested.
- [x] Write authoring validation and scenarios before the package; observe the package-missing failure.
- [x] Author the package and inspect links, metadata, source boundaries and unresolved tool behavior.
- [x] Validate structure with available tooling. No Python/PyYAML was available through the inspected command paths; local Node structural checks and the installed Codex skill parser passed.
- [x] Render the comparison template with local fixture images; verify local links, image loading and panel geometry; inspect desktop and narrow screenshots. Actual CSS widths: 1784 and 784. No phone viewport claim.
- [x] Install only the validated six-file package using the sandbox escalation mechanism for the external personal-skill directory.
- [x] Compare all six installed file hashes with the staged package; query skills/list and confirm exactly one enabled user-scope inspire skill and no inspire parser errors.

No subagents or separate model sessions are authorized. Scenario walkthroughs and structural/browser checks must be reported as such, never described as independent agent behavioral evaluations. No existing project acceptance tests or hardware behavior are implied.
