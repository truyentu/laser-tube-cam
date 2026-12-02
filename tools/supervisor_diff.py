#!/usr/bin/env python3
"""Compact (~300KB) in-memory zip snapshot & unified diff inspector for Supervisor review."""

from __future__ import annotations

import argparse
import difflib
import json
import pathlib
import sys
import zipfile


TEXT_SUFFIXES = {".h", ".hpp", ".cpp", ".c", ".cc", ".cmake", ".qrc", ".py", ".mjs", ".ps1"}
EXACT_NAMES = {"CMakeLists.txt", "CMakePresets.json"}
SCAN_DIRS = ("src", "tests", "tools", "cmake")
ROOT_FILES = ("CMakeLists.txt", "CMakePresets.json", "build_project.ps1", "run_tests.ps1")


def iter_tracked_files(project_root: pathlib.Path) -> dict[str, pathlib.Path]:
    found: dict[str, pathlib.Path] = {}
    for rel_name in ROOT_FILES:
        p = project_root / rel_name
        if p.is_file():
            found[rel_name] = p
    for dname in SCAN_DIRS:
        base = project_root / dname
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file():
                continue
            if "__pycache__" in p.parts:
                continue
            if p.suffix.lower() in TEXT_SUFFIXES or p.name in EXACT_NAMES:
                rel = p.relative_to(project_root).as_posix()
                found[rel] = p
    return found


def cmd_snapshot(project_root: pathlib.Path, zip_path: pathlib.Path) -> int:
    files = iter_tracked_files(project_root)
    zip_path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as zf:
        for rel, path in sorted(files.items()):
            zf.writestr(rel, path.read_bytes())
    size_kb = round(zip_path.stat().st_size / 1024.0, 1)
    print(
        json.dumps(
            {
                "status": "SNAPSHOT_CREATED",
                "zip_path": zip_path.as_posix(),
                "file_count": len(files),
                "compressed_kb": size_kb,
            },
            indent=2,
        )
    )
    return 0


def cmd_diff(project_root: pathlib.Path, zip_path: pathlib.Path, summary_only: bool, target_file: str | None) -> int:
    if not zip_path.exists():
        print(f"BASELINE_ZIP_NOT_FOUND: {zip_path}", file=sys.stderr)
        return 1

    current_files = iter_tracked_files(project_root)
    modified: list[str] = []
    added: list[str] = []
    missing: list[str] = []
    patches: list[str] = []

    with zipfile.ZipFile(zip_path, "r") as zf:
        baseline_names = set(zf.namelist())
        for rel in sorted(baseline_names | set(current_files.keys())):
            if target_file and rel != target_file:
                continue
            if rel not in baseline_names:
                added.append(rel)
                if not summary_only:
                    new_lines = current_files[rel].read_text(encoding="utf-8", errors="replace").splitlines(keepends=True)
                    patch = difflib.unified_diff([], new_lines, fromfile=f"a/{rel}", tofile=f"b/{rel}")
                    patches.append(f"ADDED: {rel}\n" + "".join(patch))
            elif rel not in current_files:
                missing.append(rel)
                if not summary_only:
                    patches.append(f"MISSING: {rel}")
            else:
                old_bytes = zf.read(rel)
                new_bytes = current_files[rel].read_bytes()
                if old_bytes != new_bytes:
                    modified.append(rel)
                    if not summary_only:
                        old_lines = old_bytes.decode("utf-8", errors="replace").splitlines(keepends=True)
                        new_lines = new_bytes.decode("utf-8", errors="replace").splitlines(keepends=True)
                        patch = difflib.unified_diff(old_lines, new_lines, fromfile=f"a/{rel}", tofile=f"b/{rel}")
                        patches.append("".join(patch))

    if summary_only:
        print(
            json.dumps(
                {
                    "modified": modified,
                    "added": added,
                    "missing": missing,
                },
                indent=2,
            )
        )
    else:
        header = f"Summary: {len(modified)} modified, {len(added)} added, {len(missing)} missing"
        print(header)
        for p_text in patches:
            print(p_text)
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description="In-memory compressed baseline diff inspector")
    default_root = pathlib.Path(__file__).resolve().parents[1]
    parser.add_argument("--project-root", type=pathlib.Path, default=default_root)
    parser.add_argument("--zip", type=pathlib.Path, default=None)

    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("snapshot", help="Create compressed baseline-text.zip of C++/script text files")
    p_diff = sub.add_parser("diff", help="Compare current source tree in RAM against baseline-text.zip")
    p_diff.add_argument("--summary", action="store_true", help="Print JSON file list only")
    p_diff.add_argument("--file", default=None, help="Inspect unified diff of a single relative path")

    args = parser.parse_args()
    project_root = args.project_root.resolve()
    zip_path = (args.zip or (project_root / "debug_output" / "wave2b-baseline" / "baseline-text.zip")).resolve()

    if args.command == "snapshot":
        return cmd_snapshot(project_root, zip_path)
    if args.command == "diff":
        return cmd_diff(project_root, zip_path, args.summary, args.file)
    return 1


if __name__ == "__main__":
    sys.exit(main())
