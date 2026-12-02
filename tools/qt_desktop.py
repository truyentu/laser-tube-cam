"""Exact Qt review-build desktop fallback: list/capture/guarded click/popup/Escape.

No launch, arbitrary keys/typing, filename entry, resize, close-process or hardware API.
Keeps the original TubeKit helper unchanged and loads its guards in an isolated module.
"""
import argparse
import hashlib
import importlib.util
import json
from pathlib import Path
import time

ROOT = Path(__file__).resolve().parents[1]
EXE = ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe'
spec = importlib.util.spec_from_file_location('_qt_guard_backend', ROOT / 'tools/tubekit_desktop.py')
backend = importlib.util.module_from_spec(spec)
spec.loader.exec_module(backend)
backend.ALLOWED_EXE = str(EXE)


def select_build(build):
    """Bind this invocation to one fixed project build, never multiple executables."""
    if build not in ('r02', 'r06', 'r07', 'r08', 'r09', 'r10', 'r28', 'r29', 'r30', 'r31', 'r32', 'r33', 'r34', 'r35', 'r36', 'r37', 'r38', 'r39', 'r40', 'r41', 'r42', 'r43', 'r44', 'r45', 'r46', 'r47', 'r48', 'r49', 'r50', 'r51', 'r52', 'r53', 'r54', 'r55', 'r56'):
        raise ValueError('Only explicit fixed project review builds through r56 are supported')
    global EXE
    EXE = ROOT / f'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-{build}.exe'
    backend.ALLOWED_EXE = str(EXE)


def select_window(windows, title, hwnd=None):
    matches = [w for w in windows if backend.allowed(w['exe']) and w['title'] == title
               and w['visible'] and (hwnd is None or w['hwnd'] == hwnd)]
    if len(matches) != 1:
        raise backend.GuardError(f'Expected one exact Qt window {title!r}; found {len(matches)}')
    return matches[0]


def is_pinned_popup(main, saved, live, point):
    # Qt's real QMenu is titled Laser Tube CAM; its drop shadow is untitled.
    # Preserve full saved/live identity rather than treating every same-app window
    # as an input surface. This policy is local to the isolated Qt backend.
    keys = ('hwnd', 'pid', 'exe', 'title', 'rect', 'visible', 'iconic')
    if any(saved.get(k) != live.get(k) for k in keys):
        return False
    if (not backend.allowed(live['exe']) or live['pid'] != main['pid']
            or live['title'] not in ('', 'Laser Tube CAM')
            or not live['visible'] or live['iconic'] or live['hwnd'] == main['hwnd']):
        return False
    l, t, r, b = live['rect']
    ml, mt, mr, mb = main['rect']
    x, y = point
    return ml <= l < r <= mr and mt <= t < b <= mb and l <= x < r and t <= y < b


backend.is_pinned_popup = is_pinned_popup


def capture(api, title, output, method='screen', hwnd=None):
    from PIL import ImageGrab, ImageStat
    if method != 'screen':
        raise backend.GuardError('Qt fallback supports foreground screen capture only')
    destination = backend.debug_path(output)
    sidecar = Path(str(destination) + '.json')
    if destination.suffix.lower() != '.png' or destination.exists() or sidecar.exists():
        raise backend.GuardError('Use a new PNG output under debug_output')
    target = select_window(api.windows(), title, hwnd=hwnd)
    before = api.activate(target)
    time.sleep(0.2)
    if api.identity(before['hwnd']) != before:
        raise backend.GuardError('Window changed after activation')
    left, top, right, bottom = before['rect']
    if right-left < 32 or bottom-top < 32:
        raise backend.GuardError('Unexpected small target')
    points = [(left+12, top+12), (right-12, top+12), (left+12, bottom-12),
              (right-12, bottom-12), ((left+right)//2, (top+bottom)//2)]
    if any(api.hit(point) != before['hwnd'] for point in points):
        raise backend.GuardError('Target appears occluded; capture refused')
    started = time.monotonic()
    image = ImageGrab.grab(bbox=tuple(before['rect']), all_screens=True, include_layered_windows=True)
    elapsed = round((time.monotonic()-started)*1000)
    if api.identity(before['hwnd']) != before or api.foreground() != before['hwnd']:
        raise backend.GuardError('Identity/geometry/foreground changed during capture')
    if any(api.hit(point) != before['hwnd'] for point in points):
        raise backend.GuardError('Occlusion changed during capture')
    if image.size != (right-left, bottom-top):
        raise backend.GuardError('Native-window/image size mismatch')
    variance = ImageStat.Stat(image).var
    if max(variance) < 1:
        raise backend.GuardError('Blank/uniform capture')
    destination.parent.mkdir(parents=True, exist_ok=True)
    with destination.open('xb') as stream:
        image.save(stream, format='PNG')
    result = dict(schema_version=1, captured_at=time.time(), window=before,
                  image=destination.relative_to(ROOT).as_posix(), image_size=list(image.size),
                  method='Pillow.ImageGrab.screen', capture_elapsed_ms=elapsed,
                  sha256=hashlib.sha256(destination.read_bytes()).hexdigest(),
                  executable_sha256=hashlib.sha256(EXE.read_bytes()).hexdigest(),
                  variance=variance, model_visual_inspection='NOT_RECORDED',
                  purpose='User-authorized exact Qt review-build desktop QA; not design approval',
                  occlusion_check='Five sampled hit tests before/after; not per-pixel proof',
                  input_surfaces=[w for w in api.windows(include_untitled=True)
                                  if backend.is_pinned_popup(before, w, w,
                                      (w['rect'][0], w['rect'][1]))])
    with sidecar.open('x', encoding='utf-8') as stream:
        json.dump(result, stream, indent=2)
    return result


# Existing act() retains hash/freshness/identity/foreground/hit/modifier guards,
# one-attempt receipt, matching key release and a mandatory after-capture.
backend.capture = capture


def parser():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--review-build', choices=['r02', 'r06', 'r07', 'r08', 'r09', 'r10', 'r28', 'r29', 'r30', 'r31', 'r32', 'r33', 'r34', 'r35', 'r36', 'r37', 'r38', 'r39', 'r40', 'r41', 'r42', 'r43', 'r44', 'r45', 'r46', 'r47', 'r48', 'r49', 'r50', 'r51', 'r52', 'r53', 'r54', 'r55', 'r56'], default='r02',
                   help='Select one fixed build path; snapshots from the other build are rejected')
    commands = p.add_subparsers(dest='command', required=True)
    commands.add_parser('list')
    c = commands.add_parser('capture')
    c.add_argument('--title', required=True)
    c.add_argument('--hwnd', type=int, help='Optional exact handle from a fresh list; all scope guards still apply')
    c.add_argument('--out', required=True)
    for command in ('click', 'popup-click', 'escape'):
        c = commands.add_parser(command)
        c.add_argument('--snapshot', required=True)
        c.add_argument('--reviewed', action='store_true', required=True)
        c.add_argument('--after-title')
        c.add_argument('--after-out', required=True)
        if command in ('click', 'popup-click'):
            c.add_argument('--x', type=int, required=True)
            c.add_argument('--y', type=int, required=True)
            c.add_argument('--button', choices=['left', 'right'], default='left')
    return p


def main():
    args = parser().parse_args()
    select_build(args.review_build)
    api = backend.Windows()
    if args.command == 'list':
        result = api.windows()
    elif args.command == 'capture':
        result = capture(api, args.title, args.out, hwnd=args.hwnd)
    else:
        result = backend.act(api, args)
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
