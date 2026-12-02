#!/usr/bin/env python3
"""Deterministic milestone & anti-loop state gate for full TubeKit survey."""

from __future__ import annotations

import argparse
import datetime as dt
import json
import pathlib
import re
import sys
from typing import Any


REQUIRED_SECTION_PREFIXES = [
    "## 1. UI Entry & Controls",
    "## 2. Inputs, Units & Defaults",
    "## 3. Eligibility & Scope",
    "## 4. Core Behavior",
    "## 5. Cancel & Validation",
    "## 6. Undo/Redo",
]

PLACEHOLDER_RE = re.compile(r"\b(TODO|TBD)\b")
FINISHED_STATUSES = {"DONE_BOUNDED", "DEFERRED_BOUNDED"}


def utc_now_iso() -> str:
    return dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds")


def load_state(state_path: pathlib.Path) -> dict[str, Any]:
    if not state_path.exists():
        raise SystemExit(f"STATE_NOT_FOUND: {state_path}")
    return json.loads(state_path.read_text(encoding="utf-8"))


def save_state(state_path: pathlib.Path, state: dict[str, Any]) -> None:
    state["updated_at"] = utc_now_iso()
    tmp_path = state_path.with_suffix(".json.tmp")
    tmp_path.write_text(json.dumps(state, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    tmp_path.replace(state_path)


def check_clean_docs(project_root: pathlib.Path, max_lines: int) -> list[str]:
    violations: list[str] = []
    for rel in ("docs/PROJECT_STATUS.md", "docs/QT_CAPABILITY_STATUS.md"):
        p = project_root / rel
        if p.exists():
            line_count = len(p.read_text(encoding="utf-8").splitlines())
            if line_count > max_lines:
                violations.append(
                    f"STATUS_FILE_BLOATED: {rel} has {line_count} lines (limit {max_lines}). "
                    "Do NOT prepend micro-logs to status files."
                )
    return violations


def validate_card(card_file: pathlib.Path) -> list[str]:
    errors: list[str] = []
    if not card_file.exists():
        return [f"CARD_MISSING: Expected survey card at {card_file.as_posix()}"]
    text = card_file.read_text(encoding="utf-8")
    if len(text.strip()) < 120:
        errors.append(f"CARD_TOO_SHORT: {card_file.as_posix()} must contain substantive findings.")
    for prefix in REQUIRED_SECTION_PREFIXES:
        if prefix not in text:
            errors.append(f"MISSING_SECTION: Card is missing heading '{prefix}'")
    match = PLACEHOLDER_RE.search(text)
    if match:
        errors.append(f"PLACEHOLDER_FORBIDDEN: Found '{match.group(1)}' in {card_file.as_posix()}")
    return errors


def get_or_promote_active(state: dict[str, Any]) -> tuple[dict[str, Any] | None, bool]:
    packages = state.get("packages", [])
    for pkg in packages:
        if pkg.get("status") == "IN_PROGRESS":
            return pkg, False
    for pkg in packages:
        if pkg.get("status") == "PENDING":
            pkg["status"] = "IN_PROGRESS"
            pkg.setdefault("probes_used", 0)
            pkg["started_at"] = utc_now_iso()
            return pkg, True
    return None, False


def build_briefing(state: dict[str, Any], pkg: dict[str, Any] | None) -> dict[str, Any]:
    if pkg is None:
        return {
            "status": "ALL_MILESTONES_COMPLETE",
            "active_package": None,
            "locked_done_groups": state.get("locked_done_groups", []),
        }
    return {
        "status": "ACTIVE",
        "active_package": pkg,
        "required_card_sections": REQUIRED_SECTION_PREFIXES,
        "max_extra_probes": state.get("max_extra_probes", 2),
        "locked_done_groups": state.get("locked_done_groups", []),
        "hidden_ax_exclusions": state.get("hidden_ax_exclusions", []),
        "anti_loop_rules": [
            "Do NOT re-run any ID in locked_done_groups (GP-01..13, PC-01..13, B01..B07).",
            "Do NOT click any label in hidden_ax_exclusions (hidden DevExpress items overlap visible buttons).",
            "Do NOT prepend per-package logs into PROJECT_STATUS.md or QT_CAPABILITY_STATUS.md.",
            "Write findings ONLY to active_package.card_path and raw captures to debug_output/.",
            "Stop extra edge-case probing once max_extra_probes is reached; record Open for Engineering and advance.",
        ],
    }


def cmd_status(project_root: pathlib.Path, state_path: pathlib.Path) -> int:
    state = load_state(state_path)
    packages = state.get("packages", [])
    milestones: dict[str, dict[str, int]] = {}
    active_id = None
    for pkg in packages:
        ms = pkg["milestone"]
        st = pkg["status"]
        milestones.setdefault(ms, {"total": 0, "done": 0, "in_progress": 0, "pending": 0})
        milestones[ms]["total"] += 1
        if st in FINISHED_STATUSES:
            milestones[ms]["done"] += 1
        elif st == "IN_PROGRESS":
            milestones[ms]["in_progress"] += 1
            active_id = pkg["id"]
        else:
            milestones[ms]["pending"] += 1

    doc_issues = check_clean_docs(project_root, int(state.get("max_status_lines", 200)))
    out = {
        "active_package_id": active_id,
        "total_packages": len(packages),
        "finished_packages": sum(1 for p in packages if p["status"] in FINISHED_STATUSES),
        "milestones": milestones,
        "doc_cleanliness": "PASS" if not doc_issues else doc_issues,
    }
    print(json.dumps(out, indent=2, ensure_ascii=False))
    return 0


def cmd_next(state_path: pathlib.Path) -> int:
    state = load_state(state_path)
    pkg, mutated = get_or_promote_active(state)
    if mutated:
        save_state(state_path, state)
    print(json.dumps(build_briefing(state, pkg), indent=2, ensure_ascii=False))
    return 0


def cmd_probe(state_path: pathlib.Path, pkg_id: str, note: str) -> int:
    state = load_state(state_path)
    max_probes = int(state.get("max_extra_probes", 2))
    pkg, _ = get_or_promote_active(state)
    if pkg is None or pkg["id"] != pkg_id:
        active_label = pkg["id"] if pkg else "NONE"
        print(f"WRONG_ACTIVE_PACKAGE: Requested {pkg_id}, but active package is {active_label}", file=sys.stderr)
        return 1

    used = int(pkg.get("probes_used", 0))
    if used >= max_probes:
        print(
            f"MAX_EXTRA_PROBES_EXCEEDED: {pkg_id} already used {used}/{max_probes} extra probes. "
            "Finalize the card now and run 'complete'.",
            file=sys.stderr,
        )
        return 1

    used += 1
    pkg["probes_used"] = used
    notes = pkg.setdefault("probe_notes", [])
    notes.append({"probe": used, "at": utc_now_iso(), "note": note})
    save_state(state_path, state)

    resp: dict[str, Any] = {
        "id": pkg_id,
        "probes_used": used,
        "max_extra_probes": max_probes,
    }
    if used >= max_probes:
        resp["warning"] = (
            "HARD_STOP_REACHED: Maximum extra probes used for this package. "
            "Record remaining opaque details under 'Open for Engineering' and complete this package now."
        )
    print(json.dumps(resp, indent=2, ensure_ascii=False))
    return 0


def cmd_complete(
    project_root: pathlib.Path,
    state_path: pathlib.Path,
    pkg_id: str,
    summary: str,
    defer_reason: str | None,
) -> int:
    state = load_state(state_path)
    doc_issues = check_clean_docs(project_root, int(state.get("max_status_lines", 200)))
    if doc_issues:
        for issue in doc_issues:
            print(issue, file=sys.stderr)
        return 1

    pkg, _ = get_or_promote_active(state)
    if pkg is None or pkg["id"] != pkg_id:
        active_label = pkg["id"] if pkg else "NONE"
        print(f"WRONG_ACTIVE_PACKAGE: Cannot complete {pkg_id}; active package is {active_label}", file=sys.stderr)
        return 1

    card_file = project_root / pkg["card_path"]
    card_errors = validate_card(card_file)
    if card_errors:
        for err in card_errors:
            print(err, file=sys.stderr)
        return 1

    pkg["status"] = "DEFERRED_BOUNDED" if defer_reason else "DONE_BOUNDED"
    pkg["summary"] = summary.strip()
    if defer_reason:
        pkg["defer_reason"] = defer_reason.strip()
    pkg["completed_at"] = utc_now_iso()

    current_ms = pkg["milestone"]
    ms_pkgs = [p for p in state.get("packages", []) if p["milestone"] == current_ms]
    ms_done = all(p["status"] in FINISHED_STATUSES for p in ms_pkgs)

    next_pkg, _ = get_or_promote_active(state)
    save_state(state_path, state)

    result = {
        "completed_id": pkg_id,
        "final_status": pkg["status"],
        "completed_milestone": current_ms if ms_done else None,
        "milestone_completed": ms_done,
        "next_package": next_pkg,
        "survey_complete": next_pkg is None,
    }
    print(json.dumps(result, indent=2, ensure_ascii=False))
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="Full TubeKit Survey Milestone & Anti-Loop Gate")
    default_root = pathlib.Path(__file__).resolve().parents[1]
    parser.add_argument("--project-root", type=pathlib.Path, default=default_root)
    parser.add_argument("--state", type=pathlib.Path, default=None)

    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("status", help="Show milestone and package progress")
    sub.add_parser("next", help="Get or promote the single active survey package")
    sub.add_parser("check-clean-docs", help="Verify status files are not bloated")

    p_probe = sub.add_parser("probe", help="Record an extra branch probe (capped at max_extra_probes)")
    p_probe.add_argument("--id", required=True)
    p_probe.add_argument("--note", required=True)

    p_done = sub.add_parser("complete", help="Validate card and advance to next package")
    p_done.add_argument("--id", required=True)
    p_done.add_argument("--summary", required=True)
    p_done.add_argument("--defer-reason", default=None)

    args = parser.parse_args()
    project_root = args.project_root.resolve()
    state_path = (args.state or (project_root / "docs" / "full-survey" / "SURVEY-STATE.json")).resolve()

    if args.command == "status":
        return cmd_status(project_root, state_path)
    if args.command == "next":
        return cmd_next(state_path)
    if args.command == "check-clean-docs":
        issues = check_clean_docs(project_root, int(load_state(state_path).get("max_status_lines", 200)))
        if issues:
            for issue in issues:
                print(issue, file=sys.stderr)
            return 1
        print(json.dumps({"status": "PASS"}, indent=2))
        return 0
    if args.command == "probe":
        return cmd_probe(state_path, args.id, args.note)
    if args.command == "complete":
        return cmd_complete(project_root, state_path, args.id, args.summary, args.defer_reason)
    return 1


if __name__ == "__main__":
    sys.exit(main())
