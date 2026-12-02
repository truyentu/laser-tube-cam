"""User-authorized fallback for TubeKit only. No service, installation or global settings.

Examples: list; capture --title "Standard part" --out debug_output/probe.png
          click --snapshot debug_output/probe.png.json --x 60 --y 160
          escape --snapshot debug_output/probe.png.json
Every input consumes a fresh, hash-pinned capture and rechecks the live target.
"""
import argparse
import ctypes as C
from ctypes import wintypes as W
import hashlib
import json
import math
import ntpath
from pathlib import Path
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
ALLOWED_EXE = r'C:\RayToolSoftWare\TubeKit\TubeKit.exe'
MAX_AGE = 120
SCENE_SCHEMA = 'tubekit-owned-modal-scene-v1'


class MOUSEINPUT(C.Structure):
    _fields_ = [('dx', W.LONG), ('dy', W.LONG), ('mouseData', W.DWORD),
                ('dwFlags', W.DWORD), ('time', W.DWORD), ('dwExtraInfo', C.c_size_t)]


class KEYBDINPUT(C.Structure):
    _fields_ = [('wVk', W.WORD), ('wScan', W.WORD), ('dwFlags', W.DWORD),
                ('time', W.DWORD), ('dwExtraInfo', C.c_size_t)]


class HARDWAREINPUT(C.Structure):
    _fields_ = [('uMsg', W.DWORD), ('wParamL', W.WORD), ('wParamH', W.WORD)]


class INPUT_UNION(C.Union):
    _fields_ = [('mi', MOUSEINPUT), ('ki', KEYBDINPUT), ('hi', HARDWAREINPUT)]


class INPUT(C.Structure):
    _anonymous_ = ('event',)
    _fields_ = [('type', W.DWORD), ('event', INPUT_UNION)]


class GUITHREADINFO(C.Structure):
    _fields_ = [('cbSize', W.DWORD), ('flags', W.DWORD), ('hwndActive', W.HWND),
                ('hwndFocus', W.HWND), ('hwndCapture', W.HWND), ('hwndMenuOwner', W.HWND),
                ('hwndMoveSize', W.HWND), ('hwndCaret', W.HWND), ('rcCaret', W.RECT)]


class GuardError(RuntimeError):
    pass


def mouse_click_events(button='left'):
    flags = {'left': (0x0002, 0x0004), 'right': (0x0008, 0x0010),
             'double-left': (0x0002, 0x0004, 0x0002, 0x0004)}
    if button not in flags:
        raise GuardError('Only left/right or bounded double-left clicks are supported')
    events = []
    for flag in flags[button]:
        event = INPUT()
        event.mi.dwFlags = flag
        events.append(event)
    return events


def modified_click_events(modifier, button='left'):
    if modifier not in ('shift', 'ctrl') or button not in ('left', 'right'):
        raise GuardError('Only one Shift/Ctrl with one left/right click is supported')
    down, up = INPUT(), INPUT()
    down.type = up.type = 1
    down.ki.wVk = up.ki.wVk = 0x10 if modifier == 'shift' else 0x11
    up.ki.dwFlags = 2
    return [down, *mouse_click_events(button), up]


def validate_modified_click(window, modifier, button, popup_click=False):
    modified_click_events(modifier, button)
    if (not allowed(window['exe']) or window['title'] not in ('EmpowerTubekit', 'Edit contour vector')
            or popup_click):
        raise GuardError('Modified click is limited to the observed TubeKit main/vector canvas; no popup')


def allowed(exe):
    return ntpath.normcase(ntpath.normpath(exe)) == ntpath.normcase(ALLOWED_EXE)


def select_window(windows, title):
    matches = [w for w in windows if allowed(w['exe']) and w['title'] == title and w['visible']]
    if len(matches) != 1:
        raise GuardError(f'Expected one visible TubeKit window named {title!r}; found {len(matches)}')
    return matches[0]


def is_pinned_popup(main, saved, live, screen_point):
    keys = ('hwnd', 'pid', 'exe', 'title', 'rect', 'visible', 'iconic')
    if any(saved.get(k) != live.get(k) for k in keys):
        return False
    if not allowed(live['exe']) or live['pid'] != main['pid'] or live['title']:
        return False
    if not live['visible'] or live['iconic'] or live['hwnd'] == main['hwnd']:
        return False
    l, t, r, b = live['rect']
    ml, mt, mr, mb = main['rect']
    x, y = screen_point
    return ml <= l < r <= mr and mt <= t < b <= mb and l <= x < r and t <= y < b


def validate_action(snapshot, current, now, point, foreground, hit_root, popup=None):
    validate_reference(snapshot, current, now)
    left, top, right, bottom = current['rect']
    x, y = point
    if not all(isinstance(v, (int, float)) and math.isfinite(v) for v in point):
        raise GuardError('Non-finite action point')
    if not (0 <= x < right - left and 0 <= y < bottom - top):
        raise GuardError('Point outside native image')
    screen = (left + int(x), top + int(y))
    pinned = next((w for w in snapshot.get('input_surfaces', []) if w['hwnd'] == hit_root), None)
    popup_ok = bool(popup and pinned and popup['hwnd'] == hit_root and is_pinned_popup(current, pinned, popup, screen))
    if foreground != current['hwnd'] or (hit_root != current['hwnd'] and not popup_ok):
        raise GuardError('Another window owns foreground or action point')
    return left + int(x), top + int(y)


def validate_reference(snapshot, current, now):
    """Check source identity and freshness before even changing foreground focus."""
    reject_capture_only(snapshot)
    saved = snapshot['window']
    if not allowed(current['exe']) or not allowed(saved['exe']):
        raise GuardError('Executable outside fixed TubeKit scope')
    if any(current[k] != saved[k] for k in ('hwnd', 'pid', 'title', 'rect')):
        raise GuardError('Window/process/title/bounds changed since capture')
    if not current['visible'] or current['iconic']:
        raise GuardError('Target hidden or minimized')
    age = now - snapshot['captured_at']
    if not math.isfinite(age) or not 0 <= age <= MAX_AGE:
        raise GuardError('Source capture stale or dated in the future')


def debug_path(value):
    result = (ROOT / value).resolve()
    if not result.is_relative_to((ROOT / 'debug_output').resolve()):
        raise GuardError('Only debug_output paths are supported')
    return result


def fixture_path(value):
    if any(c in value for c in '\r\n\x00"'):
        raise GuardError('Invalid fixture path')
    target = Path(value).resolve()
    b06 = (ROOT / 'debug_output/tubekit-b06-live-r02/files').resolve()
    if target.is_relative_to(b06) and target.is_file() and target.suffix.lower() == '.eedf':
        return target
    folder = (ROOT / 'debug_output/tubekit-b02/fixtures').resolve()
    if not target.is_relative_to(folder) or not target.exists():
        raise GuardError('Only existing B02 workspace fixtures are supported')
    if not target.is_dir() and (not target.is_file() or target.suffix.lower() not in ('.step', '.stp', '.eedf')):
        raise GuardError('Only CAD fixtures or their directory are supported')
    return target


def export_path(value):
    if any(c in value for c in '\r\n\x00"'):
        raise GuardError('Invalid export path')
    target = Path(value).resolve()
    folder = (ROOT / 'debug_output/tubekit-b06-live-r02/files').resolve()
    if (not target.is_relative_to(folder) or target.exists() or not target.parent.is_dir()
            or target.suffix.lower() not in ('.epf', '.eedf')):
        raise GuardError('Only new .epf/.eedf files under B06 scratch with an existing parent are supported')
    return target


def export_filename_events(value):
    target = str(export_path(value))
    if len(target) > 1024 or any(ord(c) < 32 for c in target):
        raise GuardError('Invalid bounded export filename')
    events = []
    encoded = target.encode('utf-16-le')
    for i in range(0, len(encoded), 2):
        down, up = INPUT(), INPUT()
        down.type = up.type = 1
        down.ki.wScan = up.ki.wScan = int.from_bytes(encoded[i:i+2], 'little')
        down.ki.dwFlags, up.ki.dwFlags = 4, 6
        events.extend([down, up])
    return events


def validate_export_focus(snapshot, control, focus):
    if snapshot.get('filename_focused') is not True or focus != control['hwnd']:
        raise GuardError('Save As filename focus was not observed or changed; no typing sent')


def validate_filename_control(snapshot, current, control, now):
    _validate_filename_control(snapshot, current, control, now, 'Open')


def validate_export_control(snapshot, current, control, now):
    _validate_filename_control(snapshot, current, control, now, 'Save As')


def _validate_filename_control(snapshot, current, control, now, title):
    validate_reference(snapshot, current, now)
    saved = snapshot.get('filename_control')
    keys = ('hwnd', 'pid', 'exe', 'rect', 'visible', 'iconic', 'class_name', 'control_id', 'root', 'enabled')
    if title == 'Save As':
        keys += ('parent',)
    if not saved or any(saved.get(k) != control.get(k) for k in keys):
        raise GuardError('Filename control changed or was not pinned')
    expected_id = 1001 if title == 'Save As' else 1148
    if (current['title'] != title or control['class_name'] != 'Edit' or control['control_id'] != expected_id
            or control['root'] != current['hwnd'] or control['pid'] != current['pid']
            or not allowed(control['exe']) or not control['visible'] or not control['enabled'] or control['iconic']):
        raise GuardError('Not the observed ' + title + ' filename Edit')
    l, t, r, b = control['rect']
    ml, mt, mr, mb = current['rect']
    if not (ml <= l < r <= mr and mt <= t < b <= mb):
        raise GuardError('Filename Edit outside dialog')
    if title == 'Save As':
        parent = control.get('parent') or {}
        if (parent.get('class_name') != 'ComboBox' or parent.get('control_id') != 0
                or parent.get('root') != current['hwnd'] or parent.get('pid') != current['pid']
                or not allowed(parent.get('exe', '')) or not parent.get('visible')
                or not parent.get('enabled') or parent.get('iconic')):
            raise GuardError('Not the observed Save As filename ComboBox/Edit')
        pl, pt, pr, pb = parent['rect']
        if not (ml <= pl <= l < r <= pr <= mr and mt <= pt <= t < b <= pb <= mb):
            raise GuardError('Save As filename Edit/parent outside pinned dialog bounds')


def load_snapshot(value):
    metadata = debug_path(value)
    data = json.loads(metadata.read_text(encoding='utf-8'))
    reject_capture_only(data)
    image = debug_path(data['image'])
    if hashlib.sha256(image.read_bytes()).hexdigest() != data['sha256']:
        raise GuardError('Source PNG hash mismatch')
    return data


def reject_capture_only(snapshot):
    if snapshot.get('capture_only') or snapshot.get('schema_version') == SCENE_SCHEMA:
        raise GuardError('Owned-modal scene is capture-only; never an input snapshot')


class Windows:
    def __init__(self):
        if sys.platform != 'win32':
            raise GuardError('Windows only')
        self.u = C.WinDLL('user32', use_last_error=True)
        self.k = C.WinDLL('kernel32', use_last_error=True)
        self.callback = C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
        signatures = {
            'EnumWindows': ([self.callback, W.LPARAM], W.BOOL),
            'EnumChildWindows': ([W.HWND, self.callback, W.LPARAM], W.BOOL),
            'GetClassNameW': ([W.HWND, W.LPWSTR, C.c_int], C.c_int),
            'GetDlgCtrlID': ([W.HWND], C.c_int),
            'IsWindowEnabled': ([W.HWND], W.BOOL),
            'SendMessageTimeoutW': ([W.HWND, W.UINT, W.WPARAM, W.LPARAM, W.UINT, W.UINT, C.POINTER(C.c_size_t)], C.c_void_p),
            'GetWindowThreadProcessId': ([W.HWND, C.POINTER(W.DWORD)], W.DWORD),
            'IsWindow': ([W.HWND], W.BOOL),
            'IsWindowVisible': ([W.HWND], W.BOOL),
            'IsIconic': ([W.HWND], W.BOOL),
            'GetWindowRect': ([W.HWND, C.POINTER(W.RECT)], W.BOOL),
            'GetWindowTextLengthW': ([W.HWND], C.c_int),
            'GetWindowTextW': ([W.HWND, W.LPWSTR, C.c_int], C.c_int),
            'GetForegroundWindow': ([], W.HWND),
            'GetWindow': ([W.HWND, W.UINT], W.HWND),
            'GetWindowLongPtrW': ([W.HWND, C.c_int], C.c_ssize_t),
            'SetForegroundWindow': ([W.HWND], W.BOOL),
            'GetAncestor': ([W.HWND, W.UINT], W.HWND),
            'WindowFromPoint': ([W.POINT], W.HWND),
            'SetProcessDpiAwarenessContext': ([C.c_void_p], W.BOOL),
            'SetCursorPos': ([C.c_int, C.c_int], W.BOOL),
            'GetCursorPos': ([C.POINTER(W.POINT)], W.BOOL),
            'GetAsyncKeyState': ([C.c_int], C.c_short),
            'SendInput': ([W.UINT, C.POINTER(INPUT), C.c_int], W.UINT),
            'GetGUIThreadInfo': ([W.DWORD, C.POINTER(GUITHREADINFO)], W.BOOL),
        }
        for name, (args, result) in signatures.items():
            fn = getattr(self.u, name)
            fn.argtypes, fn.restype = args, result
        self.k.OpenProcess.argtypes = [W.DWORD, W.BOOL, W.DWORD]
        self.k.OpenProcess.restype = W.HANDLE
        self.k.QueryFullProcessImageNameW.argtypes = [W.HANDLE, W.DWORD, W.LPWSTR, C.POINTER(W.DWORD)]
        self.k.QueryFullProcessImageNameW.restype = W.BOOL
        self.k.CloseHandle.argtypes = [W.HANDLE]
        self.k.CloseHandle.restype = W.BOOL
        # Only this short-lived helper process; no Windows display setting changes.
        if not self.u.SetProcessDpiAwarenessContext(C.c_void_p(-4)):
            raise C.WinError(C.get_last_error())

    def identity(self, hwnd):
        if not self.u.IsWindow(hwnd):
            raise GuardError('Window no longer exists')
        pid = W.DWORD()
        self.u.GetWindowThreadProcessId(hwnd, C.byref(pid))
        process = self.k.OpenProcess(0x1000, False, pid.value)
        if not process:
            raise C.WinError(C.get_last_error())
        try:
            capacity = W.DWORD(32768)
            buf = C.create_unicode_buffer(capacity.value)
            if not self.k.QueryFullProcessImageNameW(process, 0, buf, C.byref(capacity)):
                raise C.WinError(C.get_last_error())
            exe = buf.value
        finally:
            self.k.CloseHandle(process)
        if not allowed(exe):
            raise GuardError('Window is not owned by the allowed TubeKit executable')
        title = C.create_unicode_buffer(self.u.GetWindowTextLengthW(hwnd) + 1)
        self.u.GetWindowTextW(hwnd, title, len(title))
        rect = W.RECT()
        if not self.u.GetWindowRect(hwnd, C.byref(rect)):
            raise C.WinError(C.get_last_error())
        return dict(hwnd=int(hwnd), pid=pid.value, exe=exe, title=title.value,
                    rect=[rect.left, rect.top, rect.right, rect.bottom],
                    visible=bool(self.u.IsWindowVisible(hwnd)), iconic=bool(self.u.IsIconic(hwnd)))

    def windows(self, include_untitled=False):
        found = []
        def visit(hwnd, _):
            try:
                record = self.identity(hwnd)
                if record['visible'] and (record['title'] or include_untitled):
                    found.append(record)
            except (GuardError, OSError):
                pass
            return True
        callback = self.callback(visit)
        if not self.u.EnumWindows(callback, 0):
            raise C.WinError(C.get_last_error())
        return found

    def foreground(self):
        return int(self.u.GetForegroundWindow() or 0)

    def owner(self, hwnd):
        return int(self.u.GetWindow(hwnd, 4) or 0)  # GW_OWNER; never parent/ancestor.

    def enabled(self, hwnd):
        return bool(self.u.IsWindowEnabled(hwnd))

    def chrome(self, hwnd):
        """Read class/style/owner only; never inspect a desktop parent or activate."""
        self.identity(hwnd)
        name = C.create_unicode_buffer(256)
        if not self.u.GetClassNameW(hwnd, name, len(name)):
            raise GuardError('Cannot verify scene window class')
        C.set_last_error(0)
        style = self.u.GetWindowLongPtrW(hwnd, -20)  # GWL_EXSTYLE
        if not style and C.get_last_error():
            raise C.WinError(C.get_last_error())
        return dict(class_name=name.value, exstyle=int(style), owner=self.owner(hwnd))

    def visible_surfaces(self, main):
        """Read overlapping top-level surfaces above main, in Z order.

        Background windows do not occlude main. Traverse GW_HWNDPREV with an
        explicit bound/cycle guard; foreign overlapping windows fail identity().
        No foreground or input API is used here.
        """
        found = [self.identity(main['hwnd'])]
        seen = {main['hwnd']}
        hwnd = main['hwnd']
        for _ in range(512):
            hwnd = int(self.u.GetWindow(hwnd, 3) or 0)  # GW_HWNDPREV
            if not hwnd:
                return list(reversed(found))
            if hwnd in seen or not self.u.IsWindow(hwnd):
                raise GuardError('Unstable/cyclic top-level surface inventory')
            seen.add(hwnd)
            if not self.u.IsWindowVisible(hwnd) or self.u.IsIconic(hwnd):
                continue
            rect = W.RECT()
            if not self.u.GetWindowRect(hwnd, C.byref(rect)):
                raise GuardError('Cannot verify top-level surface bounds')
            l, t, r, b = main['rect']
            if max(l, rect.left) < min(r, rect.right) and max(t, rect.top) < min(b, rect.bottom):
                found.append(self.identity(hwnd))
        raise GuardError('Top-level surface inventory exceeded bound')

    def control(self, hwnd):
        record = self.identity(hwnd)
        name = C.create_unicode_buffer(256)
        self.u.GetClassNameW(hwnd, name, len(name))
        result = dict(record, class_name=name.value, control_id=self.u.GetDlgCtrlID(hwnd),
                      root=int(self.u.GetAncestor(hwnd, 2) or 0), enabled=bool(self.u.IsWindowEnabled(hwnd)))
        parent = int(self.u.GetAncestor(hwnd, 1) or 0)
        if parent:
            parent_record = self.identity(parent)
            parent_name = C.create_unicode_buffer(256)
            self.u.GetClassNameW(parent, parent_name, len(parent_name))
            result['parent'] = dict(parent_record, class_name=parent_name.value,
                                    control_id=self.u.GetDlgCtrlID(parent),
                                    root=int(self.u.GetAncestor(parent, 2) or 0),
                                    enabled=bool(self.u.IsWindowEnabled(parent)))
        return result

    def filename_control(self, window):
        if window['title'] not in ('Open', 'Save As'):
            return None
        found = []
        def visit(hwnd, _):
            try:
                record = self.control(hwnd)
                expected_id = 1001 if window['title'] == 'Save As' else 1148
                if record['visible'] and record['class_name'] == 'Edit' and record['control_id'] == expected_id:
                    found.append(record)
            except (GuardError, OSError):
                pass
            return True
        callback = self.callback(visit)
        self.u.EnumChildWindows(window['hwnd'], callback, 0)
        return found[0] if len(found) == 1 else None

    def set_filename(self, snapshot, value, export=False):
        target = export_path(value) if export else fixture_path(value)
        saved = snapshot.get('filename_control')
        if not saved:
            raise GuardError('No observed filename control')
        live = self.identity(snapshot['window']['hwnd'])
        control = self.control(saved['hwnd'])
        validator = validate_export_control if export else validate_filename_control
        validator(snapshot, live, control, time.time())
        l, t, r, b = control['rect']
        self.input_ready(snapshot, ((l+r)//2-live['rect'][0], (t+b)//2-live['rect'][1]))
        result = C.c_size_t()
        if export:
            validate_export_focus(snapshot, control, self.focused_control())
            if not self.u.SendMessageTimeoutW(control['hwnd'], 0x00B1, 0, -1, 0x0002, 1500, C.byref(result)):
                raise GuardError('Filename selection failed; no typing sent')
            self.send(export_filename_events(str(target)))
        else:
            buffer = C.create_unicode_buffer(str(target))
            if not self.u.SendMessageTimeoutW(control['hwnd'], 0x000C, 0, C.addressof(buffer), 0x0002, 1500, C.byref(result)) or not result.value:
                raise GuardError('WM_SETTEXT failed/timed out; reobserve before retry')
        deadline = time.monotonic() + 2.0
        while True:
            readback = C.create_unicode_buffer(4096)
            if not self.u.SendMessageTimeoutW(control['hwnd'], 0x000D, len(readback), C.addressof(readback), 0x0002, 1500, C.byref(result)):
                raise GuardError('Filename readback failed')
            if readback.value == str(target) or time.monotonic() >= deadline:
                break
            time.sleep(0.05)
        if readback.value != str(target) or (export and self.focused_control() != control['hwnd']):
            raise GuardError('Filename readback mismatch; no Open/Save pressed')
        return str(target)

    def focused_control(self):
        info = GUITHREADINFO()
        info.cbSize = C.sizeof(info)
        if not self.u.GetGUIThreadInfo(0, C.byref(info)):
            raise C.WinError(C.get_last_error())
        return int(info.hwndFocus or 0)

    def hit(self, point):
        child = self.u.WindowFromPoint(W.POINT(*point))
        return int(self.u.GetAncestor(child, 2) or child or 0)

    def activate(self, window):
        live = self.identity(window['hwnd'])
        if live['iconic'] or not live['visible']:
            raise GuardError('Restore/visibility must be established before capture/input')
        self.u.SetForegroundWindow(live['hwnd'])
        deadline = time.monotonic() + 1.0
        while self.foreground() != live['hwnd'] and time.monotonic() < deadline:
            time.sleep(0.05)
        if self.foreground() != live['hwnd']:
            raise GuardError('Windows did not grant target foreground; no input sent')
        return self.identity(live['hwnd'])

    def input_ready(self, snapshot, point, popup_click=False):
        live = self.identity(snapshot['window']['hwnd'])
        screen = (live['rect'][0] + int(point[0]), live['rect'][1] + int(point[1]))
        hit = self.hit(screen)
        popup = self.identity(hit) if popup_click and hit != live['hwnd'] else None
        validate_action(snapshot, live, time.time(), point, self.foreground(), hit, popup)
        if any(self.u.GetAsyncKeyState(vk) & 0x8000 for vk in (1, 2, 0x10, 0x11, 0x12, 0x5B, 0x5C)):
            raise GuardError('A mouse button/modifier is already held; no input sent')
        return screen

    def send(self, events):
        count = len(events)
        batch = (INPUT * count)(*events)
        sent = self.u.SendInput(count, batch, C.sizeof(INPUT))
        result = dict(requested=count, inserted=sent, cleanup_requested=0, cleanup_inserted=0)
        if sent != count:
            # Track the entire inserted prefix: its last event may be mouse-up
            # while the modifier from the first event is still held.
            held = {}
            for event in events[:max(0, min(sent, count))]:
                release = INPUT()
                release.type = event.type
                if event.type == 0 and event.mi.dwFlags in (2, 4, 8, 16):
                    down = event.mi.dwFlags in (2, 8)
                    button = 'left' if event.mi.dwFlags in (2, 4) else 'right'
                    key = (0, button)
                    release.mi.dwFlags = 4 if button == 'left' else 16
                elif event.type == 1:
                    down = not event.ki.dwFlags & 2
                    key = (1, event.ki.wVk, event.ki.wScan, event.ki.dwFlags & ~2)
                    release.ki.wVk, release.ki.wScan = event.ki.wVk, event.ki.wScan
                    release.ki.dwFlags = event.ki.dwFlags | 2
                else:
                    continue
                if down:
                    held[key] = release
                else:
                    held.pop(key, None)
            releases = list(reversed(list(held.values())))
            result['cleanup_requested'] = len(releases)
            if releases:
                cleanup = (INPUT * len(releases))(*releases)
                try:
                    result['cleanup_inserted'] = self.u.SendInput(len(releases), cleanup, C.sizeof(INPUT))
                except OSError as cleanup_error:
                    result['cleanup_error'] = str(cleanup_error)
            error = GuardError(f'SendInput inserted {sent}/{count}; cleanup '
                               f"{result['cleanup_inserted']}/{len(releases)}; outcome unknown, reobserve")
            error.input_result = result
            raise error
        return result

    def click(self, snapshot, point, popup_click=False, button='left', modifier=None):
        if modifier is not None:
            validate_modified_click(snapshot['window'], modifier, button, popup_click)
        events = modified_click_events(modifier, button) if modifier is not None else mouse_click_events(button)
        screen = self.input_ready(snapshot, point, popup_click)
        if not self.u.SetCursorPos(*screen):
            raise C.WinError(C.get_last_error())
        actual = W.POINT()
        if not self.u.GetCursorPos(C.byref(actual)) or (actual.x, actual.y) != screen:
            raise GuardError('Cursor did not reach expected point')
        self.input_ready(snapshot, point, popup_click)
        result = self.send(events)
        if modifier is not None:
            keys = (0x10 if modifier == 'shift' else 0x11, 1 if button == 'left' else 2)
            deadline = time.monotonic() + 0.25
            while any(self.u.GetAsyncKeyState(vk) & 0x8000 for vk in keys):
                if time.monotonic() >= deadline:
                    result['release_check'] = 'STILL_HELD_OUTCOME_UNKNOWN'
                    error = GuardError('Modified click returned but key/button still held; stop and reobserve')
                    error.input_result = result
                    raise error
                time.sleep(0.01)
            result['release_check'] = 'KEY_AND_BUTTON_UP'
        return result

    def held_ctrl_click(self, snapshot, point):
        """One fixed user-requested held Ctrl-left gesture; no general key API."""
        validate_modified_click(snapshot['window'], 'ctrl', 'left')
        if snapshot['window']['title'] != 'EmpowerTubekit':
            raise GuardError('Held Ctrl is limited to the observed TubeKit main canvas')
        screen = self.input_ready(snapshot, point)
        if not self.u.SetCursorPos(*screen):
            raise C.WinError(C.get_last_error())
        actual = W.POINT()
        if not self.u.GetCursorPos(C.byref(actual)) or (actual.x, actual.y) != screen:
            raise GuardError('Cursor did not reach expected point')
        self.input_ready(snapshot, point)
        packet = modified_click_events('ctrl', 'left')
        result = dict(hold_before_seconds=1.0, hold_after_seconds=1.0)
        try:
            result['key_down'] = self.send(packet[:1])
            time.sleep(1.0)
            live = self.identity(snapshot['window']['hwnd'])
            validate_action(snapshot, live, time.time(), point, self.foreground(), self.hit(screen))
            if not self.u.GetCursorPos(C.byref(actual)) or (actual.x, actual.y) != screen:
                raise GuardError('Cursor changed during Ctrl hold; no click sent')
            if any(self.u.GetAsyncKeyState(vk) & 0x8000 for vk in (1, 2, 0x10, 0x12, 0x5B, 0x5C)):
                raise GuardError('Another key/button held during Ctrl hold; no click sent')
            if not self.u.GetAsyncKeyState(0x11) & 0x8000:
                raise GuardError('Injected Ctrl is not down; no click sent')
            result['ctrl_before_click'] = 'DOWN'
            result['mouse'] = self.send(packet[1:3])
            time.sleep(1.0)
        except Exception as error:
            result['failure'] = str(error)
            if hasattr(error, 'input_result'):
                result['failed_packet'] = error.input_result
            error.input_result = result
            raise
        finally:
            # Release only our Ctrl even if the foreground/target changed.
            pending_error = sys.exc_info()[0] is not None
            try:
                result['key_up'] = self.send(packet[-1:])
                deadline = time.monotonic() + 0.25
                while any(self.u.GetAsyncKeyState(vk) & 0x8000 for vk in (0x11, 1)):
                    if time.monotonic() >= deadline:
                        raise GuardError('Key/button remains held; outcome unknown, reobserve')
                    time.sleep(0.01)
                result['release_check'] = 'KEY_AND_BUTTON_UP'
            except Exception as release_error:
                result['release_check'] = 'RELEASE_UNVERIFIED'
                result['release_error'] = str(release_error)
                if not pending_error:
                    release_error.input_result = result
                    raise
        return result

    def escape(self, snapshot):
        l, t, r, b = snapshot['window']['rect']
        self.input_ready(snapshot, ((r-l)//2, (b-t)//2))
        down, up = INPUT(), INPUT()
        down.type = up.type = 1
        down.ki.wVk = up.ki.wVk = 0x1B
        up.ki.dwFlags = 0x0002
        self.send([down, up])


def owned_modal_state(api, title, modal_title, modal_hwnd=None):
    """Observe a same-app modal scene, refusing all ambiguous/occluded states."""
    windows = api.windows(include_untitled=True)
    main = api.identity(select_window(windows, title)['hwnd'])
    modal_candidates = windows if modal_hwnd is None else [w for w in windows if w['hwnd'] == modal_hwnd]
    modal = api.identity(select_window(modal_candidates, modal_title)['hwnd'])
    if main['title'] != title or modal['title'] != modal_title:
        raise GuardError('Scene title changed after inventory')
    if title != 'EmpowerTubekit' or main['hwnd'] == modal['hwnd']:
        raise GuardError('Scene requires distinct TubeKit main and modal')
    for window in (main, modal):
        if not allowed(window['exe']) or window['pid'] != main['pid']:
            raise GuardError('Modal scene executable/PID mismatch')
        if not window['visible'] or window['iconic']:
            raise GuardError('Scene window hidden/minimized')
        l, t, r, b = window['rect']
        if l >= r or t >= b:
            raise GuardError('Invalid scene bounds')
    ml, mt, mr, mb = main['rect']
    l, t, r, b = modal['rect']
    if not (ml <= l < r <= mr and mt <= t < b <= mb):
        raise GuardError('Modal is not contained within main')
    if api.enabled(main['hwnd']) or not api.enabled(modal['hwnd']):
        raise GuardError('Expected disabled main and enabled modal')
    foreground = api.foreground()
    if foreground != modal['hwnd']:
        raise GuardError('Verified modal is not foreground; no activation attempted')
    chain, seen, current = [], set(), modal
    for _ in range(16):
        if current['hwnd'] in seen:
            raise GuardError('Modal owner cycle')
        seen.add(current['hwnd'])
        if not allowed(current['exe']) or current['pid'] != main['pid']:
            raise GuardError('Foreign modal owner')
        chain.append(current)
        if current['hwnd'] == main['hwnd']:
            break
        owner = api.owner(current['hwnd'])
        if not owner:
            raise GuardError('Owner chain does not reach main')
        current = api.identity(owner)
    else:
        raise GuardError('Modal owner chain exceeded bound')
    surfaces = api.visible_surfaces(main)
    expected = {main['hwnd']: main, modal['hwnd']: modal}
    extra = [w for w in surfaces if w['hwnd'] not in expected]
    decoration, modal_chrome = None, None
    if len(extra) == 1:
        shadow = extra[0]
        sl, st, sr, sb = shadow['rect']
        if (not allowed(shadow['exe']) or shadow['pid'] != main['pid'] or shadow['title']
                or not shadow['visible'] or shadow['iconic']
                or shadow['rect'] != [l-8, t-8, r+8, b+8]
                or not (ml <= sl < sr <= mr and mt <= st < sb <= mb)):
            raise GuardError('Third surface is not a verified modal decoration')
        modal_chrome = api.chrome(modal['hwnd'])
        chrome = api.chrome(shadow['hwnd'])
        prefix = 'WindowsForms10.Window.8.app.'
        expected_class = modal_chrome['class_name'].replace('WindowsForms10.Window.8.',
                                                          'WindowsForms10.Window.0.', 1)
        if (chrome['owner'] != modal['hwnd'] or not modal_chrome['class_name'].startswith(prefix)
                or chrome['class_name'] != expected_class
                or chrome['exstyle'] & 0x08080000 != 0x08080000):
            raise GuardError('Third surface is not a verified modal decoration')
        decoration = dict(window=shadow, chrome=chrome)
        expected[shadow['hwnd']] = shadow
    if len(surfaces) != len(expected) or {w['hwnd'] for w in surfaces} != set(expected):
        raise GuardError('Third/unverified overlapping scene surface')
    if any(window != expected[window['hwnd']] for window in surfaces):
        raise GuardError('Surface identity changed')
    hits = []
    for window in (main, modal):
        wl, wt, wr, wb = window['rect']
        dx, dy = min(12, (wr-wl-1)//2), min(12, (wb-wt-1)//2)
        for point in ((wl+dx, wt+dy), (wr-1-dx, wt+dy), (wl+dx, wb-1-dy),
                      (wr-1-dx, wb-1-dy), ((wl+wr)//2, (wt+wb)//2)):
            wanted = modal['hwnd'] if l <= point[0] < r and t <= point[1] < b else main['hwnd']
            hit = api.hit(point)
            if hit != wanted:
                raise GuardError('Foreign/unexpected scene sample hit')
            hits.append(dict(point=list(point), hwnd=hit))
    return dict(main=main, modal=modal, owner_chain=chain, foreground=foreground,
                surfaces=surfaces, sampled_hits=hits, decoration=decoration, modal_chrome=modal_chrome)


def capture_owned_modal(api, title, modal_title, output, modal_hwnd=None):
    """Capture an already foreground owned-modal scene, without activation/input."""
    from PIL import ImageGrab, ImageStat
    destination = debug_path(output)
    sidecar = Path(str(destination)+'.json')
    if destination.exists() or sidecar.exists():
        raise GuardError('Capture output exists; use a new filename')
    before = owned_modal_state(api, title, modal_title, modal_hwnd)
    captured_at = time.time()
    image = ImageGrab.grab(bbox=tuple(before['main']['rect']), all_screens=True,
                           include_layered_windows=True)
    after = owned_modal_state(api, title, modal_title, modal_hwnd)
    if before != after:
        raise GuardError('Owned-modal scene changed during capture')
    l, t, r, b = before['main']['rect']
    if image.size != (r-l, b-t):
        raise GuardError('Capture/native-window size mismatch')
    variance = ImageStat.Stat(image).var
    if max(variance) < 1:
        raise GuardError('Blank/uniform capture; refusing evidence')
    destination.parent.mkdir(parents=True, exist_ok=True)
    with destination.open('xb') as stream:
        image.save(stream, format='PNG')
    result = dict(before, schema_version=SCENE_SCHEMA, capture_only=True,
                  captured_at=captured_at, image=destination.relative_to(ROOT).as_posix(),
                  image_size=list(image.size), method='Pillow.ImageGrab.screen.owned-modal',
                  sha256=hashlib.sha256(destination.read_bytes()).hexdigest(), variance=variance,
                  model_visual_inspection='NOT_RECORDED',
                  purpose='User-approved capture-only TubeKit owned-modal evidence; no input authority')
    with sidecar.open('x', encoding='utf-8') as stream:
        json.dump(result, stream, indent=2)
    return result


def capture(api, title, output, method='screen'):
    from PIL import ImageGrab, ImageStat
    target = select_window(api.windows(), title)
    if target['iconic']:
        raise GuardError('Target minimized')
    destination = debug_path(output)
    sidecar = Path(str(destination) + '.json')
    if destination.exists() or sidecar.exists():
        raise GuardError('Capture output exists; use a new filename')
    before = api.identity(target['hwnd'])
    if method == 'screen':
        before = api.activate(before)
        l, t, r, b = before['rect']
        for point in [(l + 12, t + 12), (r - 12, t + 12), (l + 12, b - 12),
                      (r - 12, b - 12), ((l+r)//2, (t+b)//2)]:
            if api.hit(point) != before['hwnd']:
                raise GuardError('Target appears occluded; screen capture refused')
        image = ImageGrab.grab(bbox=tuple(before['rect']), all_screens=True, include_layered_windows=True)
    else:
        image = ImageGrab.grab(window=before['hwnd'])
    after = api.identity(target['hwnd'])
    if before != after:
        raise GuardError('Target changed during capture')
    l, t, r, b = before['rect']
    if image.size != (r-l, b-t):
        raise GuardError(f'Capture/native-window size mismatch: {image.size} vs {(r-l,b-t)}')
    variance = ImageStat.Stat(image).var
    if max(variance) < 1:
        raise GuardError('Blank/uniform capture; refusing evidence')
    destination.parent.mkdir(parents=True, exist_ok=True)
    with destination.open('xb') as stream:
        image.save(stream, format='PNG')
    result = dict(schema_version=1, captured_at=time.time(), window=before,
                  image=destination.relative_to(ROOT).as_posix(), image_size=list(image.size),
                  method='Pillow.ImageGrab.'+method, sha256=hashlib.sha256(destination.read_bytes()).hexdigest(),
                  variance=variance, model_visual_inspection='NOT_RECORDED',
                  purpose='User-authorized TubeKit reference capture; no design approval')
    result['input_surfaces'] = [w for w in api.windows(include_untitled=True)
                                if is_pinned_popup(before, w, w, (w['rect'][0], w['rect'][1]))]
    result['filename_control'] = api.filename_control(before)
    result['filename_focused'] = bool(result['filename_control'] and before['title'] == 'Save As'
                                      and api.focused_control() == result['filename_control']['hwnd'])
    with sidecar.open('x', encoding='utf-8') as stream:
        json.dump(result, stream, indent=2)
    return result


def act(api, args):
    snapshot = load_snapshot(args.snapshot)
    validate_reference(snapshot, api.identity(snapshot['window']['hwnd']), time.time())
    destination = debug_path(args.after_out)
    if destination.exists() or Path(str(destination)+'.json').exists():
        raise GuardError('Post-action capture output already exists; no input sent')
    # Claim once before any mutation, so retries cannot replay a stale action.
    receipt = debug_path(args.snapshot + '.action.json')
    record = dict(status='PENDING', action=args.command, source=args.snapshot,
                  source_sha256=snapshot['sha256'], caller_attests_image_viewed=args.reviewed)
    with receipt.open('x', encoding='utf-8') as stream:
        json.dump(record, stream, indent=2)
    try:
        api.activate(snapshot['window'])
        if args.command in ('click', 'popup-click', 'modifier-click', 'held-ctrl-click'):
            button = getattr(args, 'button', 'left')
            record['point'] = [args.x, args.y]
            record['button'] = button
            if args.command == 'held-ctrl-click':
                record['modifier'] = 'ctrl'
                record['input_result'] = api.held_ctrl_click(snapshot, (args.x, args.y))
            elif args.command == 'modifier-click':
                record['modifier'] = args.modifier
                record['input_result'] = api.click(snapshot, (args.x, args.y), False, button, modifier=args.modifier)
            else:
                record['input_result'] = api.click(snapshot, (args.x, args.y), args.command == 'popup-click', button)
        elif args.command in ('filename', 'export-filename'):
            exporting = args.command == 'export-filename'
            record['export_path' if exporting else 'fixture_path'] = api.set_filename(snapshot, args.path, export=exporting)
        else:
            api.escape(snapshot)
        record['input_status'] = 'SENT_NOT_YET_VERIFIED'
        # Bounded render settling; the resulting PNG still requires inspection.
        time.sleep(3.0)
        record['after'] = capture(api, args.after_title or snapshot['window']['title'], args.after_out, 'screen')
        record['status'] = 'CAPTURED_AFTER_INPUT_VISUAL_CHECK_REQUIRED'
    except Exception as error:
        record.update(status='REFUSED_OR_FAILED', error=str(error))
        if hasattr(error, 'input_result'):
            record['input_result'] = error.input_result
        raise
    finally:
        receipt.write_text(json.dumps(record, indent=2), encoding='utf-8')
    return record


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    commands.add_parser('list')
    shot = commands.add_parser('capture')
    shot.add_argument('--title', required=True)
    shot.add_argument('--out', required=True)
    shot.add_argument('--method', choices=['window', 'screen'], default='screen')
    scene = commands.add_parser('capture-owned-modal')
    scene.add_argument('--title', required=True)
    scene.add_argument('--modal-title', required=True)
    scene.add_argument('--modal-hwnd', type=int, help='Capture-only modal pin from fresh native inventory; never an input target')
    scene.add_argument('--out', required=True)
    for name in ['click', 'popup-click', 'modifier-click', 'held-ctrl-click', 'escape', 'filename', 'export-filename']:
        command = commands.add_parser(name)
        command.add_argument('--snapshot', required=True)
        command.add_argument('--after-out', required=True)
        command.add_argument('--after-title', help='Expected resulting TubeKit window title, if changed')
        command.add_argument('--reviewed', action='store_true', required=True,
                             help='Caller attests actual source PNG was inspected')
        if name in ('click', 'popup-click', 'modifier-click', 'held-ctrl-click'):
            command.add_argument('--x', type=int, required=True)
            command.add_argument('--y', type=int, required=True)
        if name == 'click':
            command.add_argument('--button', choices=['left', 'right', 'double-left'], default='left')
        if name == 'modifier-click':
            command.add_argument('--modifier', choices=['shift', 'ctrl'], required=True)
            command.add_argument('--button', choices=['left', 'right'], default='left')
        if name in ('filename', 'export-filename'):
            command.add_argument('--path', required=True, help='Scoped existing Open fixture or new B06 export destination; does not press Open/Save')
    args = parser.parse_args()
    api = Windows()
    if args.command == 'list':
        result = api.windows()
    elif args.command == 'capture':
        result = capture(api, args.title, args.out, args.method)
    elif args.command == 'capture-owned-modal':
        result = capture_owned_modal(api, args.title, args.modal_title, args.out, args.modal_hwnd)
    else:
        result = act(api, args)
    print(json.dumps(result, indent=2, ensure_ascii=True))


if __name__ == '__main__':
    try:
        main()
    except (GuardError, OSError, ValueError, KeyError) as error:
        print(json.dumps(dict(status='REFUSED_OR_FAILED',error=str(error)), ensure_ascii=True))
        sys.exit(1)
