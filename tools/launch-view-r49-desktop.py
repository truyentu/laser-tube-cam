"""Launch one clean, saved real-producer fixture for final R49 desktop QA."""
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
out = root / 'debug_output/view-r49-desktop-c01'
exe = root / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r49.exe'
spec = importlib.util.spec_from_file_location('desktop', root / 'tools/qt_desktop.py')
desktop = importlib.util.module_from_spec(spec)
spec.loader.exec_module(desktop)
desktop.select_build('r49')
before = desktop.backend.Windows().windows()
assert not any(desktop.backend.allowed(w['exe']) for w in before), 'Reuse or close the existing R49 QA instance first'
out.mkdir(exist_ok=False)
env = dict(os.environ, QT_SCALE_FACTOR='1', LTC_UI_REVIEW_STATE='vw-pseudo-selected',
           LTC_UI_VIEW_DESKTOP_DIR=str(out))
with (out / 'process.log').open('x', encoding='utf-8') as log:
    child = subprocess.Popen([str(exe)], cwd=root, env=env, stdout=log,
                             stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW)
record = {'pid': child.pid, 'executable': str(exe), 'fixture': 'vw-pseudo-selected',
          'binarySha256': hashlib.sha256(exe.read_bytes()).hexdigest().upper(),
          'preexistingWindows': before,
          'purpose': 'Clean real Merge producer fixture; guarded live Pseudo/Advanced QA; no new authoring UI'}
(out / 'LAUNCH.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
print(json.dumps(record, indent=2))
