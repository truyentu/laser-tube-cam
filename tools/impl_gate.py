#!/usr/bin/env python3
"""Deterministic C++/CMake/CTest milestone, supervisor-inbox & anti-loop gatekeeper."""

from __future__ import annotations

import argparse
import datetime as dt
import hashlib
import json
import os
import pathlib
import re
import subprocess
import sys
from typing import Any


PLACEHOLDER_RE = re.compile(r"\b(TODO|TBD)\b")
FINISHED_STATUSES = {"DONE"}


def utc_now_iso() -> str:
    return dt.datetime.now(dt.timezone.utc).isoformat(timespec="seconds")


def sha256_file(path: pathlib.Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest().upper()


def load_state(state_path: pathlib.Path) -> dict[str, Any]:
    if not state_path.exists():
        raise SystemExit(f"STATE_NOT_FOUND: {state_path}")
    return json.loads(state_path.read_text(encoding="utf-8"))


def save_state(state_path: pathlib.Path, state: dict[str, Any]) -> None:
    state["updated_at"] = utc_now_iso()
    tmp_path = state_path.with_suffix(".json.tmp")
    tmp_path.write_text(json.dumps(state, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    tmp_path.replace(state_path)


def load_supervisor_inbox(project_root: pathlib.Path, state: dict[str, Any]) -> dict[str, Any]:
    rel = state.get("supervisor_inbox", "docs/plans/qt-cam/SUPERVISOR-INBOX.json")
    p = project_root / str(rel)
    if not p.exists():
        return {"hard_pause": False, "pause_reason": "", "blocked_milestones": {}, "advisories": []}
    try:
        return json.loads(p.read_text(encoding="utf-8"))
    except json.JSONDecodeError:
        return {"hard_pause": False, "pause_reason": "", "blocked_milestones": {}, "advisories": []}


def active_advisories_for(inbox: dict[str, Any], ms_id: str | None) -> list[dict[str, Any]]:
    out: list[dict[str, Any]] = []
    for item in inbox.get("advisories", []):
        if item.get("resolved", False):
            continue
        target = item.get("milestone", "*")
        if target in ("*", ms_id) or ms_id is None:
            out.append(item)
    return out


def emit_advisories_stderr(advisories: list[dict[str, Any]]) -> None:
    for adv in advisories:
        aid = adv.get("id", "ADV")
        msg = adv.get("message", "")
        print(f"[SUPERVISOR_ADVISORY {aid}]: {msg}", file=sys.stderr)


def check_hard_pause(inbox: dict[str, Any]) -> str | None:
    if inbox.get("hard_pause"):
        reason = inbox.get("pause_reason") or "Supervisor requested an immediate hold."
        return f"SUPERVISOR_HARD_PAUSE: {reason}"
    return None


def append_audit_event(
    project_root: pathlib.Path,
    state: dict[str, Any],
    cmd: str,
    ms_id: str | None,
    rc: int,
    detail: str = "",
) -> None:
    rel = state.get("audit_log_path", "debug_output/wave2b-baseline/gate-events.jsonl")
    log_path = project_root / str(rel)
    try:
        log_path.parent.mkdir(parents=True, exist_ok=True)
        entry = {"at": utc_now_iso(), "cmd": cmd, "milestone": ms_id, "rc": rc, "detail": detail[:400]}
        with log_path.open("a", encoding="utf-8") as fh:
            fh.write(json.dumps(entry, ensure_ascii=False) + "\n")
    except OSError:
        pass


def check_clean_docs(project_root: pathlib.Path, max_lines: int) -> list[str]:
    violations: list[str] = []
    for rel in ("docs/PROJECT_STATUS.md", "docs/QT_CAPABILITY_STATUS.md"):
        p = project_root / rel
        if p.exists():
            line_count = len(p.read_text(encoding="utf-8").splitlines())
            if line_count > max_lines:
                violations.append(
                    f"STATUS_FILE_BLOATED: {rel} has {line_count} lines (limit {max_lines}). "
                    "Do NOT prepend per-task micro-logs to status files."
                )
    return violations


def check_pinned_binaries(project_root: pathlib.Path, pinned: dict[str, str]) -> list[str]:
    violations: list[str] = []
    for rel, expected_sha in pinned.items():
        p = project_root / rel
        if not p.exists():
            continue
        actual_sha = sha256_file(p)
        if actual_sha.upper() != expected_sha.upper():
            violations.append(
                f"PINNED_BINARY_MODIFIED: {rel} SHA256 is {actual_sha}, expected {expected_sha}. "
                "Use side-by-side LTC_UI_OUTPUT_NAME instead of overwriting historical binaries."
            )
    return violations


def build_runtime_env(project_root: pathlib.Path, build_dir: str, config: str) -> dict[str, str]:
    env = dict(os.environ)
    env.setdefault("PYTHONUTF8", "1")
    extra_dirs: list[str] = []
    candidates = [
        project_root / build_dir / "bin" / config,
        project_root / "out" / "sdk" / "qt" / "bin",
        project_root / "out" / "sdk" / "occt-7.9.3-vc14-64" / "win64" / "vc14" / "bin",
    ]
    sdk_root = project_root / "out" / "sdk"
    if sdk_root.exists():
        for sub in sorted(sdk_root.glob("3rdparty*/*/bin")):
            if sub.is_dir():
                candidates.append(sub)
        for sub in sorted(sdk_root.glob("3rdparty*/*/bin/win64")):
            if sub.is_dir():
                candidates.append(sub)
    for c in candidates:
        if c.exists():
            extra_dirs.append(str(c))
    if extra_dirs:
        env["PATH"] = os.pathsep.join(extra_dirs + [env.get("PATH", "")])
    return env


def resolve_tool_cmd(state: dict[str, Any], list_key: str, exe_key: str) -> list[str]:
    if list_key in state and isinstance(state[list_key], list):
        return [str(x) for x in state[list_key]]
    return [str(state[exe_key])]


def tail_text(text: str, max_lines: int = 35) -> str:
    lines = text.strip().splitlines()
    if len(lines) <= max_lines:
        return "\n".join(lines)
    return "\n".join(["... (truncated) ..."] + lines[-max_lines:])


def run_checked(argv: list[str], cwd: pathlib.Path, env: dict[str, str], timeout_sec: int = 1800) -> tuple[int, str]:
    proc = subprocess.run(
        argv,
        cwd=str(cwd),
        env=env,
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=timeout_sec,
        check=False,
    )
    combined = (proc.stdout or "") + ("\n" + proc.stderr if proc.stderr else "")
    return proc.returncode, tail_text(combined)


def get_or_promote_active(state: dict[str, Any]) -> tuple[dict[str, Any] | None, bool]:
    milestones = state.get("milestones", [])
    for ms in milestones:
        if ms.get("status") == "IN_PROGRESS":
            return ms, False
    for ms in milestones:
        if ms.get("status") == "PENDING":
            ms["status"] = "IN_PROGRESS"
            ms.setdefault("debug_attempts", 0)
            ms["started_at"] = utc_now_iso()
            return ms, True
    return None, False


def validate_closure_evidence(project_root: pathlib.Path, ms: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    md_rel = ms.get("evidence_markdown")
    if md_rel:
        md_path = project_root / md_rel
        if not md_path.exists():
            errors.append(f"EVIDENCE_MISSING: {md_rel}")
        else:
            text = md_path.read_text(encoding="utf-8")
            if len(text.strip()) < 60:
                errors.append(f"EVIDENCE_TOO_SHORT: {md_rel}")
            m = PLACEHOLDER_RE.search(text)
            if m:
                errors.append(f"PLACEHOLDER_FORBIDDEN: Found '{m.group(1)}' in {md_rel}")
    json_rel = ms.get("evidence_json")
    if json_rel:
        json_path = project_root / json_rel
        if not json_path.exists():
            errors.append(f"EVIDENCE_MISSING: {json_rel}")
        else:
            try:
                payload = json.loads(json_path.read_text(encoding="utf-8"))
                if not isinstance(payload, dict) or not payload:
                    errors.append(f"EVIDENCE_JSON_EMPTY: {json_rel}")
            except json.JSONDecodeError as exc:
                errors.append(f"EVIDENCE_JSON_INVALID: {json_rel}: {exc}")
    return errors


def verify_milestone(
    project_root: pathlib.Path,
    state: dict[str, Any],
    ms: dict[str, Any],
) -> tuple[bool, list[str], list[dict[str, Any]]]:
    errors: list[str] = []
    step_logs: list[dict[str, Any]] = []

    errors.extend(check_clean_docs(project_root, int(state.get("max_status_lines", 150))))
    errors.extend(check_pinned_binaries(project_root, state.get("pinned_binaries", {})))

    for rel in ms.get("required_files", []):
        p = project_root / rel
        if not p.exists() or p.stat().st_size == 0:
            errors.append(f"REQUIRED_FILE_MISSING: {rel}")

    for rel, needles in ms.get("required_file_substrings", {}).items():
        p = project_root / rel
        if not p.exists():
            errors.append(f"REQUIRED_FILE_MISSING: {rel}")
            continue
        text = p.read_text(encoding="utf-8", errors="replace")
        for needle in needles:
            if needle not in text:
                errors.append(f"REQUIRED_DELIVERABLE_MISSING: '{needle}' not found in {rel}")

    errors.extend(validate_closure_evidence(project_root, ms))
    if errors:
        return False, errors, step_logs

    build_dir = str(state.get("build_dir", "out/build/windows-cam"))
    core_build_dir = str(state.get("core_build_dir", "out/build/windows-core"))
    config = str(state.get("configuration", "Debug"))
    env = build_runtime_env(project_root, build_dir, config)
    cmake_prefix = resolve_tool_cmd(state, "cmake_cmd", "cmake_exe")
    ctest_prefix = resolve_tool_cmd(state, "ctest_cmd", "ctest_exe")

    for target in ms.get("build_targets", []):
        argv = [*cmake_prefix, "--build", build_dir, "--config", config]
        if target and target != "ALL_BUILD":
            argv.extend(["--target", target])
        rc, out = run_checked(argv, project_root, env)
        step_logs.append({"step": f"build:{target}", "rc": rc, "tail": out})
        if rc != 0:
            errors.append(f"BUILD_FAILED ({target}, exit {rc}):\n{out}")
            return False, errors, step_logs

    if ms.get("require_full_regression") and (project_root / core_build_dir / "CMakeCache.txt").exists():
        argv = [*cmake_prefix, "--build", core_build_dir, "--config", config]
        rc, out = run_checked(argv, project_root, env)
        step_logs.append({"step": "build:windows-core", "rc": rc, "tail": out})
        if rc != 0:
            errors.append(f"BUILD_FAILED (windows-core, exit {rc}):\n{out}")
            return False, errors, step_logs

    for cmd in ms.get("test_commands", []):
        name = cmd.get("name", "unnamed_test")
        kind = cmd.get("kind")
        if kind == "exe":
            exe_path = project_root / cmd["path"]
            if not exe_path.exists():
                errors.append(f"TEST_FAILED ({name}): executable missing at {cmd['path']}")
                return False, errors, step_logs
            argv = [str(exe_path), *cmd.get("args", [])]
        elif kind == "ctest_regex":
            tdir = str(cmd.get("build_dir", build_dir))
            argv = [*ctest_prefix, "--test-dir", tdir, "-C", config, "-R", str(cmd["regex"]), "--output-on-failure"]
        elif kind == "ctest_all":
            tdir = str(cmd.get("build_dir", build_dir))
            if tdir == core_build_dir and not (project_root / tdir / "CTestTestfile.cmake").exists():
                if "ctest_cmd" not in state:
                    errors.append(f"TEST_FAILED ({name}): missing {tdir}/CTestTestfile.cmake")
                    return False, errors, step_logs
            argv = [*ctest_prefix, "--test-dir", tdir, "-C", config, "--output-on-failure"]
        elif kind == "python_unittest":
            py_exe = str(state.get("python_exe", sys.executable))
            argv = [py_exe, "-m", "unittest", "discover", "-s", "tools/tests", "-p", "test_*.py", "-v"]
        elif kind == "cmd":
            argv = [str(x) for x in cmd["argv"]]
        else:
            errors.append(f"UNKNOWN_TEST_KIND: {kind} in {name}")
            return False, errors, step_logs

        rc, out = run_checked(argv, project_root, env)
        step_logs.append({"step": f"test:{name}", "rc": rc, "tail": out})
        if rc != 0:
            errors.append(f"TEST_FAILED ({name}, exit {rc}):\n{out}")
            return False, errors, step_logs

    if ms.get("require_baseline_verify"):
        if "baseline_verify_cmd" in state:
            b_argv = [str(x) for x in state["baseline_verify_cmd"]]
        else:
            node_exe = str(state.get("node_exe", "node"))
            b_argv = [node_exe, "docs/skills/inspire/scripts/inspire.mjs", "verify", "--project", "."]
        rc, out = run_checked(b_argv, project_root, env)
        step_logs.append({"step": "baseline_verify", "rc": rc, "tail": out})
        if rc != 0:
            errors.append(f"BASELINE_VERIFY_FAILED (exit {rc}):\n{out}")
            return False, errors, step_logs

    return True, [], step_logs


def build_briefing(
    state: dict[str, Any],
    ms: dict[str, Any] | None,
    advisories: list[dict[str, Any]],
) -> dict[str, Any]:
    if ms is None:
        return {
            "status": "ALL_MILESTONES_COMPLETE",
            "wave_id": state.get("wave_id"),
            "active_milestone": None,
            "supervisor_advisories": advisories,
        }
    return {
        "status": "ACTIVE",
        "wave_id": state.get("wave_id"),
        "spec_path": state.get("spec_path"),
        "plan_path": state.get("plan_path"),
        "active_milestone": ms,
        "supervisor_advisories": advisories,
        "max_debug_attempts": int(state.get("max_debug_attempts", 4)),
        "hard_constraints": state.get("hard_constraints", []),
        "workflow_protocol": [
            "1. Read spec_path and the active milestone section in plan_path; obey any supervisor_advisories.",
            "2. Follow strict TDD: write/extend failing tests first (RED), build target to confirm expected failure.",
            "3. Implement minimal clean C++20 code satisfying the spec (GREEN).",
            "4. Run 'impl_gate.py verify --id <ID>' while iterating; if a bug fails repeatedly, log hypothesis with 'impl_gate.py attempt --id <ID> --note ...'.",
            "5. Run 'impl_gate.py complete --id <ID> --summary ...' to execute real build+tests and automatically promote the next milestone.",
        ],
    }


def cmd_status(project_root: pathlib.Path, state_path: pathlib.Path) -> int:
    state = load_state(state_path)
    inbox = load_supervisor_inbox(project_root, state)
    milestones = state.get("milestones", [])
    active_id = next((m["id"] for m in milestones if m.get("status") == "IN_PROGRESS"), None)
    advisories = active_advisories_for(inbox, active_id)
    doc_issues = check_clean_docs(project_root, int(state.get("max_status_lines", 150)))
    bin_issues = check_pinned_binaries(project_root, state.get("pinned_binaries", {}))
    out = {
        "wave_id": state.get("wave_id"),
        "active_milestone_id": active_id,
        "total_milestones": len(milestones),
        "completed_milestones": sum(1 for m in milestones if m.get("status") in FINISHED_STATUSES),
        "supervisor_hard_pause": bool(inbox.get("hard_pause", False)),
        "supervisor_blocked_milestones": inbox.get("blocked_milestones", {}),
        "supervisor_advisories": advisories,
        "milestones": [
            {
                "id": m["id"],
                "title": m["title"],
                "status": m["status"],
                "debug_attempts": m.get("debug_attempts", 0),
                "summary": m.get("summary"),
            }
            for m in milestones
        ],
        "doc_cleanliness": "PASS" if not doc_issues else doc_issues,
        "immutable_binaries": "PASS" if not bin_issues else bin_issues,
    }
    print(json.dumps(out, indent=2, ensure_ascii=False))
    return 0


def cmd_next(project_root: pathlib.Path, state_path: pathlib.Path) -> int:
    state = load_state(state_path)
    inbox = load_supervisor_inbox(project_root, state)
    pause_msg = check_hard_pause(inbox)
    if pause_msg:
        print(pause_msg, file=sys.stderr)
        append_audit_event(project_root, state, "next", None, 2, pause_msg)
        return 2

    ms, mutated = get_or_promote_active(state)
    if mutated:
        save_state(state_path, state)
    ms_id = ms["id"] if ms else None
    advisories = active_advisories_for(inbox, ms_id)
    emit_advisories_stderr(advisories)
    append_audit_event(project_root, state, "next", ms_id, 0, "promoted" if mutated else "resumed")
    print(json.dumps(build_briefing(state, ms, advisories), indent=2, ensure_ascii=False))
    return 0


def cmd_attempt(project_root: pathlib.Path, state_path: pathlib.Path, ms_id: str, note: str) -> int:
    state = load_state(state_path)
    inbox = load_supervisor_inbox(project_root, state)
    pause_msg = check_hard_pause(inbox)
    if pause_msg:
        print(pause_msg, file=sys.stderr)
        append_audit_event(project_root, state, "attempt", ms_id, 2, pause_msg)
        return 2

    max_attempts = int(state.get("max_debug_attempts", 4))
    ms, _ = get_or_promote_active(state)
    active_label = ms["id"] if ms else "NONE"
    advisories = active_advisories_for(inbox, ms["id"] if ms else ms_id)
    emit_advisories_stderr(advisories)
    if ms is None or ms["id"] != ms_id:
        msg = f"WRONG_ACTIVE_MILESTONE: Requested {ms_id}, active is {active_label}"
        print(msg, file=sys.stderr)
        append_audit_event(project_root, state, "attempt", ms_id, 1, msg)
        return 1

    used = int(ms.get("debug_attempts", 0))
    if used >= max_attempts:
        msg = (
            f"MAX_DEBUG_ATTEMPTS_EXCEEDED: {ms_id} reached {used}/{max_attempts} failed fix attempts. "
            "STOP blind edits. Write a systematic root-cause trace in debug_output/ before changing code again."
        )
        print(msg, file=sys.stderr)
        append_audit_event(project_root, state, "attempt", ms_id, 1, msg)
        return 1

    used += 1
    ms["debug_attempts"] = used
    ms.setdefault("attempt_notes", []).append({"attempt": used, "at": utc_now_iso(), "note": note})
    save_state(state_path, state)
    append_audit_event(project_root, state, "attempt", ms_id, 0, note)
    print(
        json.dumps(
            {
                "id": ms_id,
                "debug_attempts": used,
                "max_debug_attempts": max_attempts,
                "supervisor_advisories": advisories,
            },
            indent=2,
            ensure_ascii=False,
        )
    )
    return 0


def cmd_verify(project_root: pathlib.Path, state_path: pathlib.Path, ms_id: str) -> int:
    state = load_state(state_path)
    inbox = load_supervisor_inbox(project_root, state)
    pause_msg = check_hard_pause(inbox)
    if pause_msg:
        print(pause_msg, file=sys.stderr)
        append_audit_event(project_root, state, "verify", ms_id, 2, pause_msg)
        return 2

    ms, mutated = get_or_promote_active(state)
    if mutated:
        save_state(state_path, state)
    active_label = ms["id"] if ms else "NONE"
    advisories = active_advisories_for(inbox, ms["id"] if ms else ms_id)
    emit_advisories_stderr(advisories)
    if ms is None or ms["id"] != ms_id:
        msg = f"WRONG_ACTIVE_MILESTONE: Cannot verify {ms_id}; active is {active_label}"
        print(msg, file=sys.stderr)
        append_audit_event(project_root, state, "verify", ms_id, 1, msg)
        return 1

    ok, errors, step_logs = verify_milestone(project_root, state, ms)
    if not ok:
        for err in errors:
            print(err, file=sys.stderr)
        append_audit_event(project_root, state, "verify", ms_id, 1, errors[0] if errors else "failed")
        return 1

    block_reason = inbox.get("blocked_milestones", {}).get(ms_id)
    if block_reason:
        print(f"[SUPERVISOR_BLOCK_ACTIVE {ms_id}]: {block_reason}", file=sys.stderr)

    append_audit_event(project_root, state, "verify", ms_id, 0, "VERIFIED_PASS")
    print(
        json.dumps(
            {
                "status": "VERIFIED_PASS",
                "id": ms_id,
                "supervisor_advisories": advisories,
                "supervisor_block_pending": block_reason,
                "steps": step_logs,
            },
            indent=2,
            ensure_ascii=False,
        )
    )
    return 0


def cmd_complete(project_root: pathlib.Path, state_path: pathlib.Path, ms_id: str, summary: str) -> int:
    state = load_state(state_path)
    inbox = load_supervisor_inbox(project_root, state)
    pause_msg = check_hard_pause(inbox)
    if pause_msg:
        print(pause_msg, file=sys.stderr)
        append_audit_event(project_root, state, "complete", ms_id, 2, pause_msg)
        return 2

    ms, _ = get_or_promote_active(state)
    active_label = ms["id"] if ms else "NONE"
    advisories = active_advisories_for(inbox, ms["id"] if ms else ms_id)
    emit_advisories_stderr(advisories)
    if ms is None or ms["id"] != ms_id:
        msg = f"WRONG_ACTIVE_MILESTONE: Cannot complete {ms_id}; active is {active_label}"
        print(msg, file=sys.stderr)
        append_audit_event(project_root, state, "complete", ms_id, 1, msg)
        return 1

    block_reason = inbox.get("blocked_milestones", {}).get(ms_id)
    if block_reason:
        msg = f"SUPERVISOR_BLOCK [{ms_id}]: {block_reason}"
        print(msg, file=sys.stderr)
        append_audit_event(project_root, state, "complete", ms_id, 1, msg)
        return 1

    ok, errors, step_logs = verify_milestone(project_root, state, ms)
    if not ok:
        for err in errors:
            print(err, file=sys.stderr)
        append_audit_event(project_root, state, "complete", ms_id, 1, errors[0] if errors else "failed")
        return 1

    # Re-check supervisor inbox after long-running verify_milestone to avoid TOCTOU window
    inbox = load_supervisor_inbox(project_root, state)
    pause_msg = check_hard_pause(inbox)
    if pause_msg:
        print(pause_msg, file=sys.stderr)
        append_audit_event(project_root, state, "complete", ms_id, 2, pause_msg)
        return 2
    block_reason = inbox.get("blocked_milestones", {}).get(ms_id)
    if block_reason:
        msg = f"SUPERVISOR_BLOCK [{ms_id}]: {block_reason}"
        print(msg, file=sys.stderr)
        append_audit_event(project_root, state, "complete", ms_id, 1, msg)
        return 1

    ms["status"] = "DONE"
    ms["summary"] = summary.strip()
    ms["completed_at"] = utc_now_iso()
    ms["verification_steps"] = [{"step": s["step"], "rc": s["rc"]} for s in step_logs]

    next_ms, _ = get_or_promote_active(state)
    save_state(state_path, state)
    next_advisories = active_advisories_for(inbox, next_ms["id"] if next_ms else None)
    append_audit_event(project_root, state, "complete", ms_id, 0, summary.strip())
    print(
        json.dumps(
            {
                "completed_id": ms_id,
                "final_status": "DONE",
                "next_milestone": next_ms,
                "supervisor_advisories": next_advisories,
                "wave_complete": next_ms is None,
            },
            indent=2,
            ensure_ascii=False,
        )
    )
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="LaserTubeCam C++/CTest Milestone & Supervisor Gatekeeper")
    default_root = pathlib.Path(__file__).resolve().parents[1]
    parser.add_argument("--project-root", type=pathlib.Path, default=default_root)
    parser.add_argument("--state", type=pathlib.Path, default=None)

    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("status", help="Show wave, supervisor inbox, and milestone progress")
    sub.add_parser("next", help="Get or promote the single active C++ milestone")

    p_att = sub.add_parser("attempt", help="Log a debugging hypothesis (capped at max_debug_attempts)")
    p_att.add_argument("--id", required=True)
    p_att.add_argument("--note", required=True)

    p_ver = sub.add_parser("verify", help="Build and run active milestone verification without advancing")
    p_ver.add_argument("--id", required=True)

    p_done = sub.add_parser("complete", help="Build, run tests, check supervisor gate, and advance")
    p_done.add_argument("--id", required=True)
    p_done.add_argument("--summary", required=True)

    args = parser.parse_args()
    project_root = args.project_root.resolve()
    state_path = (args.state or (project_root / "docs" / "plans" / "qt-cam" / "WAVE2B-STATE.json")).resolve()

    if args.command == "status":
        return cmd_status(project_root, state_path)
    if args.command == "next":
        return cmd_next(project_root, state_path)
    if args.command == "attempt":
        return cmd_attempt(project_root, state_path, args.id, args.note)
    if args.command == "verify":
        return cmd_verify(project_root, state_path, args.id)
    if args.command == "complete":
        return cmd_complete(project_root, state_path, args.id, args.summary)
    return 1


if __name__ == "__main__":
    sys.exit(main())
