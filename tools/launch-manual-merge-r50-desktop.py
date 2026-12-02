"""Launch one saved, ungrouped actual fixture for guarded Manual Merge desktop QA."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
attempt = sys.argv[1]
assert attempt.isalnum(), 'Use a new alphanumeric attempt'
out = root / f'debug_output/manual-merge-r50-desktop-{attempt}'
exe = root / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r50.exe'
spec = importlib.util.spec_from_file_location('desktop', root / 'tools/qt_desktop.py')
desktop = importlib.util.module_from_spec(spec)
spec.loader.exec_module(desktop)
desktop.select_build('r50')
before = desktop.backend.Windows().windows()
assert not any(desktop.backend.allowed(w['exe']) for w in before), 'Reuse the existing R50 QA instance'
out.mkdir(exist_ok=False)
env = dict(os.environ, QT_SCALE_FACTOR='1', LTC_UI_REVIEW_STATE='mm-workspace',
           LTC_UI_MM_DESKTOP_DIR=str(out))
with (out / 'process.log').open('x', encoding='utf-8') as log:
    child = subprocess.Popen([str(exe)], cwd=root, env=env, stdout=log,
                             stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW)
record = {'pid': child.pid, 'executable': str(exe), 'fixture': 'mm-workspace',
          'binarySha256': hashlib.sha256(exe.read_bytes()).hexdigest().upper(),
          'preexistingWindows': before,
          'purpose': 'Saved ungrouped Circle fixture; ordinary body/chip Merge, View, history and disk QA'}
(out / 'LAUNCH.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
print(json.dumps(record, indent=2))
