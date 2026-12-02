"""Capture actual Qt View states and prepare unscaled pairs; never grant approval."""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
from PIL import Image, ImageDraw

p = argparse.ArgumentParser()
p.add_argument('--attempt', required=True)
p.add_argument('--build', choices=['r47','r48','r49'], default='r47')
p.add_argument('--states', nargs='+', help='Capture only explicit supported states into a new unique attempt')
args = p.parse_args()
if not args.attempt.isalnum():
    p.error('Use a unique alphanumeric attempt')
root = Path(__file__).resolve().parents[1]
baseline = root / 'docs/approved/TK-VIEW-012/VW-R01-P1'
exe = root / f'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-{args.build}.exe'
sha = lambda f: hashlib.sha256(f.read_bytes()).hexdigest().upper()
binary_sha = sha(exe)
data = json.loads((baseline / 'REVIEW_DATA.json').read_text(encoding='utf-8'))
assert len(data['variants']) == 14 and len(data['functions']) == 6
out = root / 'docs/reviews/qt-view' / ('comparisons-' + args.attempt)
out.mkdir(exist_ok=False)
spec = importlib.util.spec_from_file_location('view_qt_desktop', root / 'tools/qt_desktop.py')
desktop = importlib.util.module_from_spec(spec)
spec.loader.exec_module(desktop)
desktop.select_build(args.build)
api = desktop.backend.Windows()
relevant = lambda: [w for w in api.windows() if desktop.backend.allowed(w['exe']) or
    Path(w['exe']).name.lower() in ('tubekit.exe', 'laser-tube-cam-ui-r46.exe')]
before_windows = relevant()
assert not any(desktop.backend.allowed(w['exe']) for w in before_windows), 'Reuse/close the existing review build before closed diagnostic capture'
report = {'status': 'RUNNING', 'binary': str(exe), 'binarySha256': binary_sha,
          'baseline': 'TK-VIEW-012/VW-R01-P1', 'baselineManifestSha256': sha(baseline / 'BASELINE.json'),
          'preexistingWindows': before_windows,
          'instancePolicy': 'Each state requires its own closed deterministic diagnostic; no user app is reused or closed',
          'states': []}
variants = {v['state']: v for v in data['variants']}
states = list(variants) + ['raw', 'result', 'stale', 'overlays', 'dark']
if args.build in ('r48','r49'):
    states += ['similar','section','travel','result-paths','mixed','raw-mixed','rect-result']
if args.build == 'r49':
    states += ['pseudo-selected','pseudo-select','pseudo-advanced']
if args.states:
    if len(set(args.states)) != len(args.states) or any(state not in states for state in args.states):
        p.error('States must be unique members of the fixed-build supported set')
    states = args.states
for state in states:
    assert sha(exe) == binary_sha, 'Executable changed during capture'
    name = 'vw' + args.build[1:] + '-' + state + '-' + args.attempt
    capture = root / 'debug_output/qt-workspace-r02' / name
    log = out / (state + '.log')
    with log.open('x', encoding='utf-8') as stream:
        result = subprocess.run([sys.executable, str(root / 'tools/capture-qt-workspace.py'), name,
                                 '--state', 'vw-' + state, '--review-build', args.build], cwd=root,
                                stdout=stream, stderr=subprocess.STDOUT)
    if result.returncode:
        raise RuntimeError('Capture failed: ' + state + '; ' + str(log))
    run = json.loads((capture / 'RUN.json').read_text(encoding='utf-8'))
    layout = json.loads((capture / 'layout.json').read_text(encoding='utf-8'))
    view = run['viewDiagnostic']
    assert run['exit_code'] == 0 and run['sha256'].upper() == binary_sha and view['success']
    assert run['client'] == [1366, 768] and run['DPR'] == 1 and layout['capture']['devicePixelRatio'] == 1
    assert layout['resultsHeaders'] == ['Name', 'Repeats', 'Parts / stock', 'Stock mm', 'Remnant mm', 'Utilization', 'Lock']
    assert view['projectSha256'] == view['beforeViewProjectSha256'], 'View action changed serialized project'
    assert not any(w['pid'] == run['pid'] for w in api.windows()), 'Diagnostic left a window alive'
    if state in ('empty', 'stale'):
        assert not view['view']['available'] and view['contours'] == 0
    else:
        expected_contours = 6 if state.startswith('pseudo-') else 4 if state in ('result','result-paths','rect-result') else 2
        assert view['view']['available'] and view['contours'] == expected_contours
    if state.startswith('pseudo-'):
        # `selected` records source-feature IDs only. Result selection belongs
        # to MainWindow, and its visible scope is recorded independently.
        assert len(view['pseudoRefs']) == 2 and view['selectionScope'].startswith('Selected 2 / 6')
        assert 'real Merge' in view['fixture']
    if state in ('section','result-paths'):
        assert view['view']['sectionEdgeCount'] > 0
    if state in ('travel','result-paths'):
        assert view['view']['travelLinkCount'] == (3 if state == 'result-paths' else 1)
    if state == 'result-paths':
        assert view['cam']['placedPathCount'] == 4
    if state == 'similar':
        assert len(view['selected']) == 2
    if state == 'overlays':
        assert view['view']['overlayCount'] > 0
    if state == 'measure-result':
        assert view['view']['distanceMm'] == 200 and view['view']['delta'] == [200, 0, 0]
    if state in ('advanced', 'invalid'):
        dialog = next(d for d in layout['dialogs'] if d['name'] == 'viewAdvancedDialog')
        assert dialog['rect']['width'] == 312 and dialog['rect']['height'] == 635
    actual = capture / 'client.png'
    row = {'state': state, 'run': (capture / 'RUN.json').relative_to(root).as_posix(), 'pid': run['pid'],
           'actual': actual.relative_to(root).as_posix(), 'actualSha256': sha(actual),
           'visualStatus': 'UNVERIFIED', 'imageViewed': False, 'projectInvariant': True, 'processExited': True}
    if state in variants:
        variant = variants[state]
        target = baseline / variant['draft']['image']
        left, right = Image.open(target).convert('RGB'), Image.open(actual).convert('RGB')
        assert left.size == right.size == (1366, 768)
        pair = Image.new('RGB', (2732, 792), '#e8edf2')
        pair.paste(left, (0, 24)); pair.paste(right, (1366, 24))
        draw = ImageDraw.Draw(pair)
        draw.text((8, 5), 'APPROVED VW-R01-P1 / ' + state, fill='black')
        draw.text((1374, 5), 'ACTUAL Qt ' + args.build.upper() + ' / ' + state + ' / 1366x768 DPR1', fill='black')
        dest = out / (state + '.png'); pair.save(dest)
        row.update(variant=variant['id'], target=target.relative_to(root).as_posix(), targetSha256=sha(target),
                   pair=dest.relative_to(root).as_posix(), pairSha256=sha(dest))
    report['states'].append(row)
    (out / 'PAIRS.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(state + ': capture/context/invariance PASS; visual inspection pending', flush=True)
report['status'] = 'CAPTURED_VISUAL_INSPECTION_REQUIRED'
report['finalWindows'] = relevant()
(out / 'PAIRS.json').write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
print(str(out / 'PAIRS.json'), flush=True)
