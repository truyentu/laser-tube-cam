import json
import pathlib
import subprocess
import sys
import tempfile
import unittest


REPO_ROOT = pathlib.Path(__file__).resolve().parents[2]
SCRIPT_PATH = REPO_ROOT / "tools" / "survey_gate.py"


VALID_CARD_CONTENT = """# SP-01 — Intersect hole

## 1. UI Entry & Controls
Observed on Graphic process ribbon -> Intersect hole -> Common / Vertical / Horizontal.

## 2. Inputs, Units & Defaults
Direct command / mode selection, units in mm where applicable.

## 3. Eligibility & Scope
Applies to qualified branch holes on round/rectangular tube.

## 4. Core Behavior (Before -> After)
Changes cutting normal vectors on hole contour; logged in RichEdit log.

## 5. Cancel & Validation
Ineligible target logs warning / no-op without adding history unit.

## 6. Undo/Redo & Engineering Open Items
Single Ctrl+Z restores original normal vectors; exact 3D solver deferred to OCCT phase.
"""


def make_sample_state(root: pathlib.Path) -> pathlib.Path:
    state_path = root / "docs" / "full-survey" / "SURVEY-STATE.json"
    state_path.parent.mkdir(parents=True, exist_ok=True)
    (root / "docs" / "PROJECT_STATUS.md").write_text("# Short status\nLine 2\n", encoding="utf-8")
    (root / "docs" / "QT_CAPABILITY_STATUS.md").write_text("# Short Qt\nLine 2\n", encoding="utf-8")
    state = {
        "schema_version": 1,
        "max_extra_probes": 2,
        "max_status_lines": 200,
        "locked_done_groups": ["GP-01..GP-13", "PC-01..PC-13", "B01..B07"],
        "hidden_ax_exclusions": ["坡口识别", "一键打样", "Auto process", "NC"],
        "packages": [
            {
                "id": "SP-01",
                "milestone": "M1",
                "priority": "P0",
                "title": "Intersect hole (Common / Vertical / Horizontal)",
                "manual_pages": "48-49",
                "ui_entry": "Graphic process -> Intersect hole",
                "card_path": "docs/full-survey/cards/SP-01.md",
                "status": "PENDING",
                "probes_used": 0,
            },
            {
                "id": "SP-02",
                "milestone": "M1",
                "priority": "P0",
                "title": "Inner contour cutting",
                "manual_pages": "49",
                "ui_entry": "Graphic process -> Inner contour",
                "card_path": "docs/full-survey/cards/SP-02.md",
                "status": "PENDING",
                "probes_used": 0,
            },
            {
                "id": "AP-01",
                "milestone": "M2",
                "priority": "P0",
                "title": "Draw part (Smart Draw)",
                "manual_pages": "14-18",
                "ui_entry": "Left panel -> Draw part",
                "card_path": "docs/full-survey/cards/AP-01.md",
                "status": "PENDING",
                "probes_used": 0,
            },
        ],
    }
    state_path.write_text(json.dumps(state, indent=2, ensure_ascii=False), encoding="utf-8")
    return state_path


class SurveyGateCliTests(unittest.TestCase):
    def run_cli(self, root: pathlib.Path, *args: str) -> subprocess.CompletedProcess:
        state_path = root / "docs" / "full-survey" / "SURVEY-STATE.json"
        return subprocess.run(
            [sys.executable, str(SCRIPT_PATH), "--project-root", str(root), "--state", str(state_path), *args],
            capture_output=True,
            text=True,
            encoding="utf-8",
        )

    def test_next_promotes_first_pending_package_and_is_idempotent(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            make_sample_state(root)

            res1 = self.run_cli(root, "next")
            self.assertEqual(res1.returncode, 0, msg=res1.stderr)
            payload1 = json.loads(res1.stdout)
            self.assertEqual(payload1["active_package"]["id"], "SP-01")
            self.assertEqual(payload1["active_package"]["status"], "IN_PROGRESS")
            self.assertIn("坡口识别", payload1["hidden_ax_exclusions"])

            res2 = self.run_cli(root, "next")
            self.assertEqual(res2.returncode, 0, msg=res2.stderr)
            payload2 = json.loads(res2.stdout)
            self.assertEqual(payload2["active_package"]["id"], "SP-01")

    def test_probe_enforces_hard_stop_at_max_extra_probes(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            make_sample_state(root)
            self.run_cli(root, "next")

            p1 = self.run_cli(root, "probe", "--id", "SP-01", "--note", "Try round tube hole")
            self.assertEqual(p1.returncode, 0, msg=p1.stderr)

            p2 = self.run_cli(root, "probe", "--id", "SP-01", "--note", "Try rect tube hole")
            self.assertEqual(p2.returncode, 0, msg=p2.stderr)
            self.assertIn("HARD_STOP_REACHED", p2.stdout)

            p3 = self.run_cli(root, "probe", "--id", "SP-01", "--note", "Third extra loop")
            self.assertNotEqual(p3.returncode, 0)
            self.assertIn("MAX_EXTRA_PROBES_EXCEEDED", p3.stdout + p3.stderr)

    def test_complete_rejects_missing_or_incomplete_card_and_placeholder(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            make_sample_state(root)
            self.run_cli(root, "next")

            missing = self.run_cli(root, "complete", "--id", "SP-01", "--summary", "Done")
            self.assertNotEqual(missing.returncode, 0)

            card_file = root / "docs" / "full-survey" / "cards" / "SP-01.md"
            card_file.parent.mkdir(parents=True, exist_ok=True)
            card_file.write_text(VALID_CARD_CONTENT + "\nTODO: check later\n", encoding="utf-8")
            with_todo = self.run_cli(root, "complete", "--id", "SP-01", "--summary", "Done")
            self.assertNotEqual(with_todo.returncode, 0)
            self.assertIn("PLACEHOLDER", with_todo.stdout + with_todo.stderr)

    def test_complete_advances_to_next_and_reports_milestone_boundary(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            make_sample_state(root)
            self.run_cli(root, "next")

            c1 = root / "docs" / "full-survey" / "cards" / "SP-01.md"
            c1.parent.mkdir(parents=True, exist_ok=True)
            c1.write_text(VALID_CARD_CONTENT, encoding="utf-8")

            r1 = self.run_cli(root, "complete", "--id", "SP-01", "--summary", "3 modes verified")
            self.assertEqual(r1.returncode, 0, msg=r1.stderr)
            out1 = json.loads(r1.stdout)
            self.assertFalse(out1["milestone_completed"])
            self.assertEqual(out1["next_package"]["id"], "SP-02")

            c2 = root / "docs" / "full-survey" / "cards" / "SP-02.md"
            c2.write_text(VALID_CARD_CONTENT.replace("SP-01", "SP-02"), encoding="utf-8")

            r2 = self.run_cli(root, "complete", "--id", "SP-02", "--summary", "Inner contour verified")
            self.assertEqual(r2.returncode, 0, msg=r2.stderr)
            out2 = json.loads(r2.stdout)
            self.assertTrue(out2["milestone_completed"])
            self.assertEqual(out2["completed_milestone"], "M1")
            self.assertEqual(out2["next_package"]["id"], "AP-01")

    def test_check_clean_docs_rejects_bloated_status_files(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            make_sample_state(root)
            bloated = "\n".join(f"line {i}" for i in range(250))
            (root / "docs" / "PROJECT_STATUS.md").write_text(bloated, encoding="utf-8")

            res = self.run_cli(root, "check-clean-docs")
            self.assertNotEqual(res.returncode, 0)
            self.assertIn("STATUS_FILE_BLOATED", res.stdout + res.stderr)


if __name__ == "__main__":
    unittest.main()
