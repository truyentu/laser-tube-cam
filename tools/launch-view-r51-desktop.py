"""Run bounded View desktop QA on the fixed R51 binary using guarded GDI capture."""
import argparse
import ctypes
import hashlib
import importlib.util
import json
import os
import subprocess
import time
from pathlib import Path
from PIL import ImageGrab, ImageStat

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r51.exe'
PY = Path(r'C:\Users\admin\.agents\skills\inspire\.runtime\python\python.exe')
spec = importlib.util.spec_from_file_location('qt_desktop', ROOT / 'tools/qt_desktop.py')
desktop = importlib.util.module_from_spec(spec)
spec.loader.exec_module(desktop)
desktop.select_build('r51')

STATES = {'vw-workspace', 'vw-result-paths', 'vw-measure-result', 'vw-pseudo-advanced'}


def capture_exact(api, target, destination):
    destination = Path(destination)
    sidecar = Path(str(destination) + '.json')
    if destination.exists() or sidecar.exists():
        raise RuntimeError(f'capture output already exists: {destination}')
    before = api.activate(target)
    if api.identity(before['hwnd']) != before:
        raise RuntimeError('Window changed after activation')
    left, top, right, bottom = before['rect']
    points = [(left + 12, top + 12), (right - 12, top + 12),
              (left + 12, bottom - 12), (right - 12, bottom - 12),
              ((left + right) // 2, (top + bottom) // 2)]
    if any(api.hit(point) != before['hwnd'] for point in points):
        raise RuntimeError('Target appears occluded; capture refused')
    started = time.monotonic()
    image = ImageGrab.grab(bbox=tuple(before['rect']), all_screens=True,
                           include_layered_windows=True)
    elapsed = round((time.monotonic() - started) * 1000)
    if api.identity(before['hwnd']) != before or api.foreground() != before['hwnd']:
        raise RuntimeError('Identity/geometry/foreground changed during capture')
    if any(api.hit(point) != before['hwnd'] for point in points):
        raise RuntimeError('Occlusion changed during capture')
    if image.size != (right - left, bottom - top):
        raise RuntimeError(f'Native-window/image size mismatch: {image.size}')
    variance = ImageStat.Stat(image).var
    if max(variance) < 1:
        raise RuntimeError('Blank/uniform capture')
    destination.parent.mkdir(parents=True, exist_ok=True)
    with destination.open('xb') as stream:
        image.save(stream, format='PNG')
    result = dict(schema_version=1, captured_at=time.time(), window=before,
                  image=destination.relative_to(ROOT).as_posix(), image_size=list(image.size),
                  method='Pillow.ImageGrab.screen', capture_elapsed_ms=elapsed,
                  sha256=hashlib.sha256(destination.read_bytes()).hexdigest().upper(),
                  executable_sha256=hashlib.sha256(EXE.read_bytes()).hexdigest().upper(),
                  variance=variance, model_visual_inspection='NOT_RECORDED',
                  purpose='User-authorized exact Qt review-build desktop QA; not design approval',
                  occlusion_check='Five sampled hit tests before/after; not per-pixel proof')
    with sidecar.open('x', encoding='utf-8') as stream:
        json.dump(result, stream, indent=2)
    return result


def close_owned(api, window, pid):
    user32 = ctypes.WinDLL('user32', use_last_error=True)
    user32.PostMessageW.argtypes = [ctypes.c_void_p, ctypes.c_uint, ctypes.c_size_t, ctypes.c_ssize_t]
    user32.PostMessageW.restype = ctypes.c_int
    if not user32.PostMessageW(window['hwnd'], 0x0010, 0, 0):
        raise OSError(ctypes.get_last_error(), 'WM_CLOSE failed')
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        if not any(w['pid'] == pid for w in api.windows(include_untitled=True)):
            return True
        time.sleep(0.1)
    return False


def run_state(state, root_out):
    out = root_out / state
    out.mkdir(parents=True, exist_ok=False)
    api = desktop.backend.Windows()
    before = api.windows()
    if any(desktop.backend.allowed(w['exe']) for w in before):
        raise RuntimeError('An R51 Qt window already exists; refusing duplicate launch')
    env = dict(os.environ, QT_SCALE_FACTOR='1', LTC_UI_REVIEW_STATE=state,
               LTC_UI_VIEW_DESKTOP_DIR=str(out))
    log_path = out / 'process.log'
    with log_path.open('x', encoding='utf-8') as log:
        child = subprocess.Popen([str(EXE)], cwd=ROOT, env=env, stdout=log,
                                 stderr=subprocess.STDOUT,
                                 creationflags=subprocess.CREATE_NO_WINDOW)
    record = {'state': state, 'executable': str(EXE), 'pid': child.pid,
              'binarySha256': hashlib.sha256(EXE.read_bytes()).hexdigest().upper(),
              'transport': 'Authorized Pillow/GDI Win32 fallback; native CUA remains UNVERIFIED',
              'fixture': 'ViewDiagnostics exact real Qt/controller fixture',
              'preexistingWindows': before}
    (out / 'LAUNCH.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
    deadline = time.monotonic() + 15
    target = None
    while time.monotonic() < deadline:
        windows = api.windows()
        matches = [w for w in windows if desktop.backend.allowed(w['exe']) and w['pid'] == child.pid
                   and w['visible']]
        if len(matches) == 1:
            target = matches[0]
            break
        if child.poll() is not None:
            raise RuntimeError(f'R51 child exited early with code {child.returncode}')
        time.sleep(0.1)
    if target is None:
        raise RuntimeError('No unique visible R51 Qt window')
    record['window'] = target
    time.sleep(1.0)
    capture = capture_exact(api, target, out / 'workspace.png')
    record['capture'] = capture
    view_json = out / 'view.json'
    record['viewJson'] = str(view_json.relative_to(ROOT)) if view_json.is_file() else None
    record['closed'] = close_owned(api, target, child.pid)
    try:
        child.wait(timeout=5)
    except subprocess.TimeoutExpired:
        record['closed'] = False
    record['processAbsent'] = not any(w['pid'] == child.pid for w in api.windows(include_untitled=True))
    (out / 'DESKTOP.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf-8')
    if not record['closed'] or not record['processAbsent']:
        raise RuntimeError(f'R51 process cleanup failed for {state}')
    return record


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('attempt')
    parser.add_argument('states', nargs='*', default=sorted(STATES))
    args = parser.parse_args()
    if not args.attempt.isalnum() and '-' not in args.attempt:
        raise SystemExit('attempt must be a safe folder name')
    if not EXE.is_file():
        raise SystemExit(f'missing fixed R51 binary: {EXE}')
    states = args.states or sorted(STATES)
    if any(s not in STATES for s in states):
        raise SystemExit(f'unknown state; choose from {sorted(STATES)}')
    root_out = ROOT / f'debug_output/view-r51-desktop-{args.attempt}'
    root_out.mkdir(exist_ok=False)
    reports = [run_state(s, root_out) for s in states]
    summary = {'status': 'PASS', 'binarySha256': reports[0]['binarySha256'],
               'states': reports, 'nativeComputerUse': 'UNVERIFIED_OS_ERROR_3'}
    (root_out / 'QA.json').write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(summary, indent=2))


if __name__ == '__main__':
    main()
