"""Scoped diagnostic Undo reproduction with opt-in symbolized crash trace."""
from pathlib import Path
import os
import subprocess
import sys

root=Path(__file__).resolve().parents[1]
attempt=sys.argv[1]
assert attempt.isalnum()
env=dict(os.environ,LTC_UI_MM_CRASH_TRACE='1')
result=subprocess.run([sys.executable,str(root/'tools/capture-qt-workspace.py'),
    f'mm-r50-debug-{attempt}','--state','mm-undo','--review-build','r50'],cwd=root,env=env)
raise SystemExit(result.returncode)
