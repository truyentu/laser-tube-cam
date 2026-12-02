from __future__ import annotations

import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile
import textwrap
import unittest


REPO_ROOT = pathlib.Path(__file__).resolve().parents[2]
GATE_SCRIPT = REPO_ROOT / "tools" / "impl_gate.py"
PYTHON_EXE = pathlib.Path(sys.executable)


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest().upper()


class ImplGateCliTests(unittest.TestCase):
    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = pathlib.Path(self._tmp.name)
        (self.root / "docs").mkdir(parents=True, exist_ok=True)
        (self.root / "docs" / "PROJECT_STATUS.md").write_text("# Status\nClean.\n", encoding="utf-8")
        (self.root / "docs" / "QT_CAPABILITY_STATUS.md").write_text("# Qt\nClean.\n", encoding="utf-8")

        # Create fake cmake, ctest, test binary, and baseline verifier scripts
        self.tools_dir = self.root / "fake_tools"
        self.tools_dir.mkdir(parents=True, exist_ok=True)

        self.fake_cmake = self.tools_dir / "fake_cmake.py"
        self.fake_cmake.write_text(
            textwrap.dedent(
                """\
                import pathlib, sys
                marker = pathlib.Path(sys.argv[0]).parent / "build_fail.flag"
                if marker.exists():
                    print("BUILD_ERROR: simulated compiler failure", file=sys.stderr)
                    sys.exit(2)
                print("Build succeeded:", " ".join(sys.argv[1:]))
                sys.exit(0)
                """
            ),
            encoding="utf-8",
        )

        self.fake_ctest = self.tools_dir / "fake_ctest.py"
        self.fake_ctest.write_text(
            textwrap.dedent(
                """\
                import pathlib, sys
                marker = pathlib.Path(sys.argv[0]).parent / "ctest_fail.flag"
                if marker.exists():
                    print("99% tests passed, 1 tests failed out of 739", file=sys.stderr)
                    sys.exit(8)
                print("100% tests passed, 0 tests failed out of 745")
                sys.exit(0)
                """
            ),
            encoding="utf-8",
        )

        self.fake_test_runner = self.tools_dir / "fake_gtest.py"
        self.fake_test_runner.write_text(
            textwrap.dedent(
                """\
                import pathlib, sys
                marker = pathlib.Path(sys.argv[0]).parent / "gtest_fail.flag"
                if marker.exists():
                    print("[  FAILED  ] CamSurfaceTest.Ellipse", file=sys.stderr)
                    sys.exit(1)
                print("[  PASSED  ] 42 tests.")
                sys.exit(0)
                """
            ),
            encoding="utf-8",
        )

        self.fake_inspire = self.tools_dir / "fake_inspire.py"
        self.fake_inspire.write_text(
            textwrap.dedent(
                """\
                import pathlib, sys
                marker = pathlib.Path(sys.argv[0]).parent / "baseline_fail.flag"
                if marker.exists():
                    print("BASELINE_MISMATCH", file=sys.stderr)
                    sys.exit(1)
                print("15/15 PASS")
                sys.exit(0)
                """
            ),
            encoding="utf-8",
        )

        # Create required dummy source/test files
        (self.root / "src").mkdir(parents=True, exist_ok=True)
        (self.root / "src" / "m1.cpp").write_text("int m1 = 1;\n", encoding="utf-8")
        (self.root / "src" / "m2.cpp").write_text("int m2 = 2;\n", encoding="utf-8")

        # Create pinned immutable binary to test overwrite protection
        bin_dir = self.root / "out" / "build" / "windows-cam" / "bin" / "Debug"
        bin_dir.mkdir(parents=True, exist_ok=True)
        r51_bytes = b"PINNED-R51-BINARY"
        (bin_dir / "laser-tube-cam-ui-r51.exe").write_bytes(r51_bytes)
        self.r51_sha = sha256_bytes(r51_bytes)

        self.state_path = self.root / "docs" / "WAVE1A-STATE.json"
        state = {
            "wave_id": "WAVE-1A-TEST",
            "title": "Test Wave",
            "spec_path": "docs/spec.md",
            "plan_path": "docs/plan.md",
            "cmake_cmd": [str(PYTHON_EXE), str(self.fake_cmake)],
            "ctest_cmd": [str(PYTHON_EXE), str(self.fake_ctest)],
            "baseline_verify_cmd": [str(PYTHON_EXE), str(self.fake_inspire)],
            "python_exe": str(PYTHON_EXE),
            "build_dir": "out/build/windows-cam",
            "core_build_dir": "out/build/windows-core",
            "configuration": "Debug",
            "max_status_lines": 20,
            "max_debug_attempts": 3,
            "pinned_binaries": {
                "out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r51.exe": self.r51_sha
            },
            "hard_constraints": ["4-AXIS ONLY"],
            "milestones": [
                {
                    "id": "W1A-M1",
                    "title": "Core Math",
                    "status": "PENDING",
                    "build_targets": ["core_tests"],
                    "test_commands": [
                        {
                            "name": "core_tests_direct",
                            "kind": "cmd",
                            "argv": [str(PYTHON_EXE), str(self.fake_test_runner)],
                        }
                    ],
                    "required_files": ["src/m1.cpp"],
                    "require_full_regression": False,
                    "require_baseline_verify": False,
                },
                {
                    "id": "W1A-M2",
                    "title": "Final Closure",
                    "status": "PENDING",
                    "build_targets": ["ALL_BUILD"],
                    "test_commands": [
                        {
                            "name": "full_ctest",
                            "kind": "ctest_all",
                            "build_dir": "out/build/windows-cam",
                        }
                    ],
                    "required_files": [
                        "src/m2.cpp",
                        "docs/reviews/R01-VERIFICATION.md",
                        "docs/reviews/R01-EVIDENCE.json",
                    ],
                    "evidence_markdown": "docs/reviews/R01-VERIFICATION.md",
                    "evidence_json": "docs/reviews/R01-EVIDENCE.json",
                    "require_full_regression": True,
                    "require_baseline_verify": True,
                },
            ],
        }
        self.state_path.write_text(json.dumps(state, indent=2), encoding="utf-8")

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def run_gate(self, *args: str) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [str(PYTHON_EXE), str(GATE_SCRIPT), "--project-root", str(self.root), "--state", str(self.state_path), *args],
            capture_output=True,
            text=True,
            check=False,
        )

    def test_next_promotes_first_milestone_and_status_reports_progress(self) -> None:
        res = self.run_gate("next")
        self.assertEqual(res.returncode, 0, res.stderr)
        payload = json.loads(res.stdout)
        self.assertEqual(payload["status"], "ACTIVE")
        self.assertEqual(payload["active_milestone"]["id"], "W1A-M1")

        st = self.run_gate("status")
        self.assertEqual(st.returncode, 0, st.stderr)
        st_data = json.loads(st.stdout)
        self.assertEqual(st_data["active_milestone_id"], "W1A-M1")
        self.assertEqual(st_data["completed_milestones"], 0)
        self.assertEqual(st_data["immutable_binaries"], "PASS")

    def test_complete_blocks_when_build_or_tests_fail(self) -> None:
        self.run_gate("next")
        (self.tools_dir / "build_fail.flag").write_text("1", encoding="utf-8")
        res = self.run_gate("complete", "--id", "W1A-M1", "--summary", "Try complete with broken build")
        self.assertNotEqual(res.returncode, 0)
        self.assertIn("BUILD_FAILED", res.stderr)

        (self.tools_dir / "build_fail.flag").unlink()
        (self.tools_dir / "gtest_fail.flag").write_text("1", encoding="utf-8")
        res2 = self.run_gate("complete", "--id", "W1A-M1", "--summary", "Try complete with failing test")
        self.assertNotEqual(res2.returncode, 0)
        self.assertIn("TEST_FAILED", res2.stderr)

    def test_complete_blocks_when_status_doc_bloated_or_pinned_binary_tampered(self) -> None:
        self.run_gate("next")
        bloated = "\n".join(f"line {i}" for i in range(30))
        (self.root / "docs" / "PROJECT_STATUS.md").write_text(bloated, encoding="utf-8")
        res = self.run_gate("complete", "--id", "W1A-M1", "--summary", "Bloated docs")
        self.assertNotEqual(res.returncode, 0)
        self.assertIn("STATUS_FILE_BLOATED", res.stderr)

        # Restore clean doc, tamper pinned r51 binary
        (self.root / "docs" / "PROJECT_STATUS.md").write_text("# Clean\n", encoding="utf-8")
        (self.root / "out" / "build" / "windows-cam" / "bin" / "Debug" / "laser-tube-cam-ui-r51.exe").write_bytes(b"OVERWRITTEN")
        res2 = self.run_gate("complete", "--id", "W1A-M1", "--summary", "Tampered binary")
        self.assertNotEqual(res2.returncode, 0)
        self.assertIn("PINNED_BINARY_MODIFIED", res2.stderr)

    def test_attempt_counter_caps_blind_retries(self) -> None:
        self.run_gate("next")
        for i in range(3):
            r = self.run_gate("attempt", "--id", "W1A-M1", "--note", f"Hypothesis {i + 1}")
            self.assertEqual(r.returncode, 0, r.stderr)
        r4 = self.run_gate("attempt", "--id", "W1A-M1", "--note", "Hypothesis 4")
        self.assertNotEqual(r4.returncode, 0)
        self.assertIn("MAX_DEBUG_ATTEMPTS_EXCEEDED", r4.stderr)

    def test_full_wave_progression_and_closure_evidence_validation(self) -> None:
        self.run_gate("next")
        c1 = self.run_gate("complete", "--id", "W1A-M1", "--summary", "Core math green")
        self.assertEqual(c1.returncode, 0, c1.stderr)
        c1_data = json.loads(c1.stdout)
        self.assertEqual(c1_data["completed_id"], "W1A-M1")
        self.assertEqual(c1_data["next_milestone"]["id"], "W1A-M2")
        self.assertFalse(c1_data["wave_complete"])

        # M2 requires evidence markdown + json + baseline verify
        c2_missing = self.run_gate("complete", "--id", "W1A-M2", "--summary", "Missing evidence")
        self.assertNotEqual(c2_missing.returncode, 0)
        self.assertIn("REQUIRED_FILE_MISSING", c2_missing.stderr)

        rev_dir = self.root / "docs" / "reviews"
        rev_dir.mkdir(parents=True, exist_ok=True)
        (rev_dir / "R01-VERIFICATION.md").write_text(
            "# Wave 1A Verification\n\nAll CTests passed (745/745), baselines 15/15 PASS, zero leftover processes.\n",
            encoding="utf-8",
        )
        (rev_dir / "R01-EVIDENCE.json").write_text(
            json.dumps({"binary_sha256": "ABC123", "ctest_passed": 745, "ctest_total": 745}),
            encoding="utf-8",
        )

        # Baseline failure blocks closure
        (self.tools_dir / "baseline_fail.flag").write_text("1", encoding="utf-8")
        c2_base_fail = self.run_gate("complete", "--id", "W1A-M2", "--summary", "Baseline broken")
        self.assertNotEqual(c2_base_fail.returncode, 0)
        self.assertIn("BASELINE_VERIFY_FAILED", c2_base_fail.stderr)
        (self.tools_dir / "baseline_fail.flag").unlink()

        c2_ok = self.run_gate("complete", "--id", "W1A-M2", "--summary", "Wave 1A closed cleanly")
        self.assertEqual(c2_ok.returncode, 0, c2_ok.stderr)
        c2_data = json.loads(c2_ok.stdout)
        self.assertTrue(c2_data["wave_complete"])
        self.assertIsNone(c2_data["next_milestone"])

    def test_supervisor_inbox_advisory_block_and_hard_pause(self) -> None:
        inbox_path = self.root / "docs" / "SUPERVISOR-INBOX.json"
        state = json.loads(self.state_path.read_text(encoding="utf-8"))
        state["supervisor_inbox"] = "docs/SUPERVISOR-INBOX.json"
        state["audit_log_path"] = "debug_output/wave1a-baseline/gate-events.jsonl"
        self.state_path.write_text(json.dumps(state, indent=2), encoding="utf-8")

        inbox_path.write_text(
            json.dumps(
                {
                    "schema_version": 1,
                    "hard_pause": False,
                    "pause_reason": "",
                    "blocked_milestones": {
                        "W1A-M1": "Fix Ellipse normal vector formula in src/core/cam_surface.cpp before advancing."
                    },
                    "advisories": [
                        {
                            "id": "ADV-01",
                            "milestone": "W1A-M1",
                            "resolved": False,
                            "message": "Remember 4-axis vertical head law: |normalLocal.x| == 0.",
                        }
                    ],
                },
                indent=2,
            ),
            encoding="utf-8",
        )

        # 1. next surfaces advisory
        n_res = self.run_gate("next")
        self.assertEqual(n_res.returncode, 0, n_res.stderr)
        n_data = json.loads(n_res.stdout)
        self.assertEqual(len(n_data["supervisor_advisories"]), 1)
        self.assertIn("ADV-01", n_res.stderr)

        # 2. complete is blocked by supervisor even though build+tests pass
        b_res = self.run_gate("complete", "--id", "W1A-M1", "--summary", "Attempt complete while blocked")
        self.assertNotEqual(b_res.returncode, 0)
        self.assertIn("SUPERVISOR_BLOCK", b_res.stderr)
        self.assertIn("Ellipse normal vector", b_res.stderr)

        # 3. hard_pause stops next/verify/complete immediately
        inbox_data = json.loads(inbox_path.read_text(encoding="utf-8"))
        inbox_data["hard_pause"] = True
        inbox_data["pause_reason"] = "Hold while reviewing OCCT Boolean cut."
        inbox_path.write_text(json.dumps(inbox_data, indent=2), encoding="utf-8")

        p_res = self.run_gate("verify", "--id", "W1A-M1")
        self.assertEqual(p_res.returncode, 2)
        self.assertIn("SUPERVISOR_HARD_PAUSE", p_res.stderr)

        # 4. audit log exists and recorded events
        audit_file = self.root / "debug_output" / "wave1a-baseline" / "gate-events.jsonl"
        self.assertTrue(audit_file.exists())
        events = [json.loads(line) for line in audit_file.read_text(encoding="utf-8").splitlines() if line.strip()]
        self.assertGreaterEqual(len(events), 3)

    def test_supervisor_diff_snapshot_and_ram_diff(self) -> None:
        diff_script = REPO_ROOT / "tools" / "supervisor_diff.py"
        zip_path = self.root / "debug_output" / "wave1a-baseline" / "baseline-text.zip"
        snap = subprocess.run(
            [str(PYTHON_EXE), str(diff_script), "--project-root", str(self.root), "--zip", str(zip_path), "snapshot"],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(snap.returncode, 0, snap.stderr)
        self.assertTrue(zip_path.exists())

        # Modify src/m1.cpp and add src/new_file.h
        (self.root / "src" / "m1.cpp").write_text("int m1 = 999;\n", encoding="utf-8")
        (self.root / "src" / "new_file.h").write_text("#pragma once\n", encoding="utf-8")

        diff = subprocess.run(
            [str(PYTHON_EXE), str(diff_script), "--project-root", str(self.root), "--zip", str(zip_path), "diff"],
            capture_output=True,
            text=True,
            check=False,
        )
        self.assertEqual(diff.returncode, 0, diff.stderr)
        self.assertIn("src/m1.cpp", diff.stdout)
        self.assertIn("+int m1 = 999;", diff.stdout)
        self.assertIn("ADDED: src/new_file.h", diff.stdout)


if __name__ == "__main__":
    unittest.main()
