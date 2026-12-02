# Inspire — installation and validation

Historical report for the initial six-file version. Current upgraded installation and evidence: [upgrade validation](skill-inspire-upgrade-validation.md).

Date: 2026-11-09, Asia/Bangkok.

## Result

The six-file reusable skill is installed at `C:/Users/admin/.agents/skills/inspire/`.
Its maintained source for this task is `docs/skills/inspire/`.

Codex's actual app-server `skills/list` response returned one `inspire` entry, scope `user`, `enabled: true`, the expected display/default-prompt metadata, and no inspire parsing errors. No model call or chat was created by this discovery query.

## Checks performed

- Authoring structural check was written before the package and failed with the expected missing `SKILL.md` assertion. This is a structural RED check, not a controlled agent-behavior baseline.
- Staged and installed package checks passed: required files, scalar frontmatter, name/description limits, UI metadata, local reference resolution, UTF-8 text, portable instructions and the comparison-template token contract.
- All six installed SHA-256 hashes matched the staged package. Installation refused existing destinations and did not change other skills or Codex settings.
- A generated comparison fixture used existing pressbrake source/PB01 images. Those images are authoring fixtures only; none were installed in the skill, and no pressbrake file was changed.
- Chrome headless loaded both fixture images and all local link targets were checked. The wide layout placed panels side by side; the narrow layout stacked them. No horizontal overflow was found at the measured CSS widths of 1784 and 784 pixels. Desktop and narrow screenshots were opened for visual inspection.
- Node syntax checks for the authoring check tools passed.

## Limits and corrections

- The Python `quick_validate.py` helper was not run: Python/PyYAML was unavailable through the inspected command paths. The installed Codex parser successfully loaded the actual skill and metadata, in addition to the local structural checks.
- Chrome could not start its renderer inside the execution sandbox. The same local fixture check succeeded through the authorized escalation mechanism with a dedicated workspace profile.
- An initial requested 390px capture did not have a matching CSS viewport; that screenshot is not valid evidence of mobile layout. A later overly strict outer-window/viewport equality assertion exposed Chrome's window border difference. The final test records actual CSS size, checks that the capture is not narrower than the viewport, and verifies panel geometry. Only the final PASS result is authoritative; phone-width emulation was not tested.
- No subagent or independent agent A/B evaluation was run. Scenario review, structural checks, browser-template checks and discovery are the validation scope. The skill's future end-to-end behavior should be refined from real use; these checks do not prove all manuals or UI states can be reconstructed accurately.

## Evidence and commands

Machine-readable artifacts live under `debug_output/inspire-validation/`: `installation.json`, `discovery.json`, `result.json`, `desktop.png` and `narrow.png`. Historical failed capture/log files are retained, not silently deleted.

```powershell
node tools/validate-inspire.cjs
node tools/validate-inspire.cjs 'C:\Users\admin\.agents\skills\inspire'
```

The authoring plan and scenarios are `docs/plan-skill-inspire.md` and `docs/skill-inspire-scenarios.md`. Browser and discovery check scripts are authoring utilities under `tools/`, not dependencies of the installed skill.

## Use

Invoke `$inspire` in a Codex chat. If an existing IDE session has not refreshed its skill catalogue, start a new Codex chat or reload the extension/window. The installed entry has already been confirmed by a forced disk scan.
