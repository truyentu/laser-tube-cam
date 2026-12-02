"""Policy checks use data only; they never move the mouse or call Windows input."""
import importlib.util
import pathlib
import tempfile
import time
import unittest
from unittest import mock
from argparse import Namespace

MODULE_PATH = pathlib.Path(__file__).resolve().parents[1] / 'tubekit_desktop.py'
spec = importlib.util.spec_from_file_location('tubekit_desktop', MODULE_PATH)
helper = importlib.util.module_from_spec(spec) if MODULE_PATH.exists() else None
if helper is not None:
    spec.loader.exec_module(helper)


class TargetPolicyTests(unittest.TestCase):
    def setUp(self):
        self.assertIsNotNone(helper, 'TubeKit-only capture/control helper has not been implemented')
        self.now = time.time()
        self.window = dict(hwnd=12, pid=34, exe=r'C:\RayToolSoftWare\TubeKit\TubeKit.exe',
                           title='Standard part', rect=[100, 80, 612, 429], visible=True, iconic=False)
        self.snapshot = dict(window=dict(self.window), captured_at=self.now - 1)

    def test_exact_allowed_executable_and_unique_title(self):
        wrong = dict(self.window, exe=r'C:\Other\TubeKit.exe')
        self.assertEqual(helper.select_window([wrong, self.window], 'Standard part'), self.window)

    def test_ambiguous_target_is_rejected(self):
        with self.assertRaises(helper.GuardError):
            helper.select_window([self.window, dict(self.window, hwnd=13)], 'Standard part')

    def test_valid_click_maps_native_image_pixels(self):
        self.assertEqual(helper.validate_action(self.snapshot, self.window, self.now, (60, 150), 12, 12), (160, 230))

    def test_click_outside_native_image_is_rejected(self):
        for point in [(-1, 0), (512, 0), (0, 349), (float('nan'), 1)]:
            with self.subTest(point=point), self.assertRaises(helper.GuardError):
                helper.validate_action(self.snapshot, self.window, self.now, point, 12, 12)

    def test_stale_or_future_capture_is_rejected(self):
        for offset in [-121, 10]:
            with self.subTest(offset=offset), self.assertRaises(helper.GuardError):
                helper.validate_action(dict(self.snapshot, captured_at=self.now + offset), self.window, self.now, (60, 150), 12, 12)

    def test_changed_window_or_process_is_rejected(self):
        for change in [dict(hwnd=99), dict(pid=99), dict(exe=r'C:\Other\TubeKit.exe'),
                       dict(title='Other dialog'), dict(rect=[101, 80, 613, 429]),
                       dict(visible=False), dict(iconic=True)]:
            with self.subTest(change=change), self.assertRaises(helper.GuardError):
                helper.validate_action(self.snapshot, dict(self.window, **change), self.now, (60, 150), 12, 12)

    def test_foreign_foreground_or_hit_target_is_rejected(self):
        for foreground, hit in [(99, 12), (12, 99)]:
            with self.subTest(foreground=foreground, hit=hit), self.assertRaises(helper.GuardError):
                helper.validate_action(self.snapshot, self.window, self.now, (60, 150), foreground, hit)

    def test_pinned_popup_requires_same_process_identity_bounds_and_point(self):
        menu = dict(self.window, hwnd=88, title='', rect=[110, 90, 400, 350])
        self.assertTrue(helper.is_pinned_popup(self.window, menu, menu, (160, 230)))
        for changed, point in [
            (dict(menu, pid=99), (160, 230)),
            (dict(menu, exe=r'C:\Other\TubeKit.exe'), (160, 230)),
            (dict(menu, hwnd=99), (160, 230)), (menu, (401, 230)),
            (dict(menu, visible=False), (160, 230)),
            (dict(menu, iconic=True), (160, 230)),
            (dict(menu, title='Other dialog'), (160, 230)),
            (dict(menu, rect=[90, 90, 400, 350]), (160, 230)),
        ]:
            with self.subTest(menu=changed, point=point):
                self.assertFalse(helper.is_pinned_popup(self.window, menu, changed, point))

    def test_popup_click_needs_explicit_snapshot_surface_and_main_foreground(self):
        menu = dict(self.window, hwnd=88, title='', rect=[110, 90, 400, 350])
        snapshot = dict(self.snapshot, input_surfaces=[menu])
        self.assertEqual(helper.validate_action(snapshot, self.window, self.now, (60, 150), 12, 88, menu), (160, 230))
        for source, foreground, popup in [(self.snapshot, 12, menu), (snapshot, 99, menu), (snapshot, 12, None)]:
            with self.subTest(source=source, foreground=foreground), self.assertRaises(helper.GuardError):
                helper.validate_action(source, self.window, self.now, (60, 150), foreground, 88, popup)

    def test_output_outside_debug_directory_is_rejected(self):
        with self.assertRaises(helper.GuardError):
            helper.debug_path('docs/approved/unsafe.png')

    def test_input_packet_has_native_windows_layout(self):
        self.assertEqual(helper.C.sizeof(helper.INPUT), 40 if helper.C.sizeof(helper.C.c_void_p) == 8 else 28)

    def test_mouse_packets_allow_only_left_and_right_with_matching_release(self):
        self.assertTrue(callable(getattr(helper, 'mouse_click_events', None)), 'Right-click packet helper missing')
        for button, flags in [('left', (0x0002, 0x0004)), ('right', (0x0008, 0x0010))]:
            events = helper.mouse_click_events(button)
            self.assertEqual([event.type for event in events], [0, 0])
            self.assertEqual(tuple(event.mi.dwFlags for event in events), flags)
        for button in ['middle', 'double', '', None]:
            with self.subTest(button=button), self.assertRaises(helper.GuardError):
                helper.mouse_click_events(button)

    def test_partial_mouse_send_releases_the_injected_button_without_replay(self):
        self.assertTrue(callable(getattr(helper, 'mouse_click_events', None)), 'Right-click packet helper missing')
        class PartialUser32:
            def __init__(self): self.calls = []
            def SendInput(self, count, pointer, size):
                events = helper.C.cast(pointer, helper.C.POINTER(helper.INPUT))
                self.calls.append([events[i].mi.dwFlags for i in range(count)])
                return 1
        for button, release in [('left', 0x0004), ('right', 0x0010)]:
            api = object.__new__(helper.Windows)
            api.u = PartialUser32()
            with self.assertRaises(helper.GuardError): api.send(helper.mouse_click_events(button))
            self.assertEqual(api.u.calls[-1], [release])
            self.assertEqual(len(api.u.calls), 2)

    def test_altered_source_png_is_rejected(self):
        with tempfile.TemporaryDirectory(dir=helper.ROOT / 'debug_output') as folder:
            image = pathlib.Path(folder) / 'source.png'
            image.write_bytes(b'changed')
            record = pathlib.Path(folder) / 'source.png.json'
            record.write_text(helper.json.dumps(dict(image=str(image), sha256='0'*64)), encoding='utf-8')
            with self.assertRaises(helper.GuardError):
                helper.load_snapshot(str(record))

    def test_filename_accepts_only_existing_workspace_cad_fixture(self):
        fixture = helper.ROOT / 'debug_output/tubekit-b02/fixtures/ong25_segments4.step'
        self.assertTrue(callable(getattr(helper, 'fixture_path', None)), 'Scoped filename entry is missing')
        self.assertEqual(helper.fixture_path(str(fixture)), fixture.resolve())
        self.assertEqual(helper.fixture_path(str(fixture.parent)), fixture.parent.resolve())
        for value in [str(helper.ROOT / 'docs/APPROVALS.md'), str(fixture) + '\n',
                      str(fixture.parent / 'missing.step'), r'C:\Windows\notepad.exe']:
            with self.subTest(value=value), self.assertRaises(helper.GuardError):
                helper.fixture_path(value)

    def test_filename_control_requires_pinned_open_edit(self):
        self.assertTrue(callable(getattr(helper, 'validate_filename_control', None)), 'Filename guard missing')
        window = dict(self.window, title='Open')
        control = dict(window, hwnd=55, title='', class_name='Edit', control_id=1148,
                       root=12, enabled=True, rect=[120, 300, 400, 320])
        snapshot = dict(self.snapshot, window=window, filename_control=control)
        helper.validate_filename_control(snapshot, window, control, self.now)
        for change in [dict(hwnd=99), dict(pid=99), dict(class_name='Button'), dict(control_id=1),
                       dict(root=99), dict(enabled=False), dict(rect=[121,300,401,320])]:
            with self.subTest(change=change), self.assertRaises(helper.GuardError):
                helper.validate_filename_control(snapshot, window, dict(control, **change), self.now)
        with self.assertRaises(helper.GuardError):
            helper.validate_filename_control(dict(snapshot, filename_control=None), window, control, self.now)

    def test_export_filename_is_new_epf_or_eedf_inside_b06_scratch_only(self):
        self.assertTrue(callable(getattr(helper, 'export_path', None)), 'Scoped Save As filename entry missing')
        root = helper.ROOT / 'debug_output/tubekit-b06-live-r02/files'
        root.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=root) as folder:
            folder = pathlib.Path(folder)
            for ext in ['.epf', '.eedf']:
                target = folder / ('new' + ext)
                self.assertEqual(helper.export_path(str(target)), target.resolve())
            existing = folder / 'existing.epf'
            existing.write_bytes(b'policy fixture only')
            for target in [existing, folder / 'x.exe', folder / 'missing/x.epf',
                           helper.ROOT / 'docs/APPROVALS.md', root.parent / 'outside.epf']:
                with self.subTest(target=target), self.assertRaises(helper.GuardError):
                    helper.export_path(str(target))
            with self.assertRaises(helper.GuardError):
                helper.export_path(str(folder / 'new.epf') + '\n')

    def test_save_as_filename_guard_is_separate_from_open_guard(self):
        self.assertTrue(callable(getattr(helper, 'validate_export_control', None)), 'Save As guard missing')
        window = dict(self.window, title='Save As')
        parent = dict(window, hwnd=66, title='', class_name='ComboBox', control_id=0,
                      root=12, enabled=True, rect=[118, 298, 420, 325])
        control = dict(window, hwnd=55, title='', class_name='Edit', control_id=1001,
                       root=12, enabled=True, rect=[120, 300, 400, 320], parent=parent)
        snapshot = dict(self.snapshot, window=window, filename_control=control)
        helper.validate_export_control(snapshot, window, control, self.now)
        with self.assertRaises(helper.GuardError):
            helper.validate_filename_control(snapshot, window, control, self.now)
        for change in [dict(hwnd=99), dict(pid=99), dict(root=99), dict(control_id=1148), dict(enabled=False),
                       dict(parent=dict(parent, hwnd=99)), dict(parent=dict(parent, class_name='Button'))]:
            with self.subTest(change=change), self.assertRaises(helper.GuardError):
                helper.validate_export_control(snapshot, window, dict(control, **change), self.now)
        with self.assertRaises(helper.GuardError):
            helper.validate_export_control(dict(snapshot, filename_control=None), window, control, self.now)

    def test_double_left_is_one_bounded_packet_sequence(self):
        try:
            events = helper.mouse_click_events('double-left')
        except helper.GuardError as error:
            self.fail('Guarded double-left missing: ' + str(error))
        self.assertEqual(len(events), 4)
        self.assertEqual([event.mi.dwFlags for event in events], [2, 4, 2, 4])
        self.assertTrue(all(event.type == 0 for event in events))

    def test_open_b06_fixture_is_existing_eedf_only(self):
        root = helper.ROOT / 'debug_output/tubekit-b06-live-r02/files'
        root.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=root) as folder:
            fixture = pathlib.Path(folder) / 'fixture.eedf'
            fixture.write_bytes(b'policy fixture only')
            try:
                resolved = helper.fixture_path(str(fixture))
            except helper.GuardError as error:
                self.fail('B06 eedf fixture is incorrectly refused: ' + str(error))
            self.assertEqual(resolved, fixture.resolve())
            for target in [pathlib.Path(folder), pathlib.Path(folder) / 'missing.eedf']:
                with self.subTest(target=target), self.assertRaises(helper.GuardError):
                    helper.fixture_path(str(target))

    def test_export_keyboard_packets_are_scoped_filename_characters_only(self):
        self.assertTrue(callable(getattr(helper, 'export_filename_events', None)), 'Physical filename entry missing')
        target = helper.ROOT / 'debug_output/tubekit-b06-live-r02/files/keyboard-policy-new.epf'
        events = helper.export_filename_events(str(target))
        self.assertEqual(len(events), len(str(target.resolve())) * 2)
        for index, char in enumerate(str(target.resolve())):
            down, up = events[index * 2:index * 2 + 2]
            self.assertEqual((down.type, down.ki.wVk, down.ki.wScan, down.ki.dwFlags), (1, 0, ord(char), 4))
            self.assertEqual((up.type, up.ki.wScan, up.ki.dwFlags), (1, ord(char), 6))
        with self.assertRaises(helper.GuardError): helper.export_filename_events('arbitrary text')

    def test_export_keyboard_requires_observed_and_current_filename_focus(self):
        self.assertTrue(callable(getattr(helper, 'validate_export_focus', None)), 'Focused export guard missing')
        control = dict(hwnd=55)
        helper.validate_export_focus(dict(filename_focused=True), control, 55)
        for snapshot, focus in [(dict(filename_focused=False), 55), (dict(filename_focused=True), 99)]:
            with self.subTest(snapshot=snapshot, focus=focus), self.assertRaises(helper.GuardError):
                helper.validate_export_focus(snapshot, control, focus)

    def test_partial_keyboard_send_releases_actual_inserted_character(self):
        self.assertTrue(callable(getattr(helper, 'export_filename_events', None)), 'Physical filename entry missing')
        class PartialUser32:
            def __init__(self): self.calls = []
            def SendInput(self, count, pointer, size):
                events = helper.C.cast(pointer, helper.C.POINTER(helper.INPUT))
                self.calls.append([(events[i].type, events[i].ki.wVk, events[i].ki.wScan, events[i].ki.dwFlags) for i in range(count)])
                return 1
        api = object.__new__(helper.Windows)
        api.u = PartialUser32()
        target = helper.ROOT / 'debug_output/tubekit-b06-live-r02/files/keyboard-policy-new.epf'
        with self.assertRaises(helper.GuardError): api.send(helper.export_filename_events(str(target)))
        self.assertEqual(api.u.calls[-1], [(1, 0, ord('C'), 6)])
        self.assertEqual(len(api.u.calls), 2)


def event_tuple(event):
    if event.type == 0:
        return (0, event.mi.dwFlags)
    return (1, event.ki.wVk, event.ki.wScan, event.ki.dwFlags)


class ModifierPolicyTests(unittest.TestCase):
    def setUp(self):
        TargetPolicyTests.setUp(self)

    def packet(self, modifier='shift', button='left'):
        self.assertTrue(callable(getattr(helper, 'modified_click_events', None)),
                        'Approved bounded modified-click packet is missing')
        return helper.modified_click_events(modifier, button)

    def test_modifier_packets_have_one_key_and_one_click(self):
        for modifier, key in [('shift', 0x10), ('ctrl', 0x11)]:
            for button, down, up in [('left', 2, 4), ('right', 8, 16)]:
                with self.subTest(modifier=modifier, button=button):
                    self.assertEqual(list(map(event_tuple, self.packet(modifier, button))),
                                     [(1, key, 0, 0), (0, down), (0, up), (1, key, 0, 2)])

    def test_modifier_packet_rejects_chords_arbitrary_keys_and_double_click(self):
        self.packet()
        for modifier, button in [('alt', 'left'), ('shift+ctrl', 'left'), ('', 'left'),
                                 (None, 'left'), ('shift', 'double-left'), ('ctrl', 'middle')]:
            with self.subTest(modifier=modifier, button=button), self.assertRaises(helper.GuardError):
                helper.modified_click_events(modifier, button)

    def test_every_partial_prefix_releases_all_injected_held_inputs_in_reverse_order(self):
        for modifier, key in [('shift', 0x10), ('ctrl', 0x11)]:
            for button, up in [('left', 4), ('right', 16)]:
                for prefix in range(4):
                    calls = []
                    def send(count, pointer, size):
                        events = helper.C.cast(pointer, helper.C.POINTER(helper.INPUT))
                        calls.append([event_tuple(events[i]) for i in range(count)])
                        return prefix if len(calls) == 1 else count
                    api = object.__new__(helper.Windows)
                    api.u = Namespace(SendInput=send)
                    with self.subTest(modifier=modifier, button=button, prefix=prefix):
                        with self.assertRaises(helper.GuardError) as raised:
                            api.send(self.packet(modifier, button))
                        expected = [] if prefix == 0 else ([(0, up)] if prefix == 2 else []) + [(1, key, 0, 2)]
                        self.assertEqual(calls[1:], [expected] if expected else [])
                        self.assertEqual(raised.exception.input_result['inserted'], prefix)
                        self.assertEqual(raised.exception.input_result['cleanup_inserted'], len(expected))

    def test_cleanup_short_write_is_reported_without_replay(self):
        calls = []
        def send(count, pointer, size):
            calls.append(count)
            return 2 if len(calls) == 1 else 1
        api = object.__new__(helper.Windows)
        api.u = Namespace(SendInput=send)
        with self.assertRaises(helper.GuardError) as raised:
            api.send(self.packet())
        self.assertEqual(calls, [4, 2])
        self.assertEqual(raised.exception.input_result['cleanup_requested'], 2)
        self.assertEqual(raised.exception.input_result['cleanup_inserted'], 1)
        self.assertIn('outcome unknown', str(raised.exception))

    def test_complete_send_has_no_extra_release_packet(self):
        calls = []
        def send(count, pointer, size):
            calls.append(count)
            return count
        api = object.__new__(helper.Windows)
        api.u = Namespace(SendInput=send)
        result = api.send(self.packet())
        self.assertEqual(calls, [4])
        self.assertEqual(result['inserted'], 4)

    def test_cleanup_exception_keeps_original_prefix_outcome(self):
        calls = []
        def send(count, pointer, size):
            calls.append(count)
            if len(calls) == 2:
                raise OSError('cleanup transport failed')
            return 2
        api = object.__new__(helper.Windows)
        api.u = Namespace(SendInput=send)
        with self.assertRaises(helper.GuardError) as raised:
            api.send(self.packet())
        self.assertEqual(raised.exception.input_result['inserted'], 2)
        self.assertEqual(raised.exception.input_result['cleanup_error'], 'cleanup transport failed')
        self.assertEqual(calls, [4, 2])

    def test_modified_click_only_uses_observed_main_or_vector_editor(self):
        self.assertTrue(callable(getattr(helper, 'validate_modified_click', None)),
                        'Modified-click target policy missing')
        for title in ['EmpowerTubekit', 'Edit contour vector']:
            helper.validate_modified_click(dict(self.window, title=title), 'shift', 'left', False)
        for title, modifier, button, popup in [('Standard part', 'shift', 'left', False),
                                              ('Open', 'ctrl', 'left', False),
                                              ('EmpowerTubekit', 'shift', 'left', True),
                                              ('EmpowerTubekit', 'shift', 'double-left', False)]:
            with self.subTest(title=title, popup=popup), self.assertRaises(helper.GuardError):
                helper.validate_modified_click(dict(self.window, title=title), modifier, button, popup)

    def test_held_modifier_is_refused_before_cursor_or_input(self):
        self.packet()
        api = object.__new__(helper.Windows)
        api.identity = lambda hwnd: dict(self.window, title='EmpowerTubekit')
        api.hit = lambda point: 12
        api.foreground = lambda: 12
        api.u = Namespace(GetAsyncKeyState=lambda vk: 0x8000 if vk == 0x10 else 0,
                          SetCursorPos=mock.Mock(), SendInput=mock.Mock())
        source = dict(self.snapshot, window=api.identity(12))
        with self.assertRaises(helper.GuardError):
            api.click(source, (60, 150), modifier='shift')
        api.u.SetCursorPos.assert_not_called()
        api.u.SendInput.assert_not_called()

    def test_modifier_action_receipt_dispatch_and_one_attempt(self):
        self.packet()
        with tempfile.TemporaryDirectory(dir=helper.ROOT / 'debug_output') as folder:
            source = pathlib.Path(folder) / 'source.png.json'
            image = pathlib.Path(folder) / 'source.png'
            image.write_bytes(b'unit fixture, not a screenshot')
            window = dict(self.window, title='EmpowerTubekit')
            snapshot = dict(self.snapshot, window=window, image=str(image),
                            sha256=helper.hashlib.sha256(image.read_bytes()).hexdigest())
            source.write_text(helper.json.dumps(snapshot), encoding='utf-8')
            args = Namespace(command='modifier-click', snapshot=str(source), x=60, y=150,
                             modifier='ctrl', button='right', reviewed=True, after_title=None,
                             after_out=str(pathlib.Path(folder) / 'after.png'))
            api = Namespace(identity=lambda hwnd: window, activate=lambda win: win,
                            click=mock.Mock(return_value={'inserted': 4}), escape=mock.Mock())
            with mock.patch.object(helper, 'capture', return_value={'unit_test': True}), \
                    mock.patch.object(helper.time, 'sleep'):
                record = helper.act(api, args)
                api.click.assert_called_once_with(snapshot, (60, 150), False, 'right', modifier='ctrl')
                api.escape.assert_not_called()
                self.assertEqual(record['modifier'], 'ctrl')
                self.assertEqual(record['input_result']['inserted'], 4)
                with self.assertRaises(FileExistsError):
                    helper.act(api, args)
                self.assertEqual(api.click.call_count, 1)


class HeldCtrlPolicyTests(unittest.TestCase):
    def setUp(self):
        TargetPolicyTests.setUp(self)
        self.window['title'] = 'EmpowerTubekit'
        self.snapshot['window'] = dict(self.window)
        self.assertTrue(callable(getattr(helper.Windows, 'held_ctrl_click', None)),
                        'Fixed held-Ctrl gesture is missing')
        self.events = []
        self.held = set()
        self.cursor = (160, 230)
        self.api = object.__new__(helper.Windows)
        self.api.identity = lambda hwnd: dict(self.window)
        self.api.foreground = lambda: 12
        self.api.hit = lambda point: 12

        def set_cursor(x, y):
            self.cursor = (x, y)
            return True

        def get_cursor(pointer):
            pointer._obj.x, pointer._obj.y = self.cursor
            return True

        def send(count, pointer, size):
            batch = [pointer[i] for i in range(count)]
            self.events.append(list(map(event_tuple, batch)))
            for event in batch:
                if event.type == 1:
                    if event.ki.dwFlags & 2:
                        self.held.discard(event.ki.wVk)
                    else:
                        self.held.add(event.ki.wVk)
            return count

        self.api.u = Namespace(SetCursorPos=set_cursor, GetCursorPos=get_cursor,
                               GetAsyncKeyState=lambda vk: 0x8000 if vk in self.held else 0,
                               SendInput=send)

    def test_fixed_hold_click_order_and_observed_release(self):
        with mock.patch.object(helper.time, 'sleep', side_effect=lambda seconds: self.events.append(seconds)):
            result = self.api.held_ctrl_click(self.snapshot, (60, 150))
        self.assertEqual(self.events, [[(1, 17, 0, 0)], 1.0, [(0, 2), (0, 4)], 1.0, [(1, 17, 0, 2)]])
        self.assertEqual(result['ctrl_before_click'], 'DOWN')
        self.assertEqual(result['release_check'], 'KEY_AND_BUTTON_UP')
        self.assertEqual(self.held, set())

    def test_preheld_key_refuses_before_any_input(self):
        for vk in (1, 2, 16, 17, 18, 91, 92):
            self.held = {vk}
            with self.subTest(vk=vk), self.assertRaises(helper.GuardError):
                self.api.held_ctrl_click(self.snapshot, (60, 150))
        self.assertEqual(self.events, [])

    def test_foreground_change_during_hold_releases_without_click(self):
        def switch(seconds):
            self.api.foreground = lambda: 99
        with mock.patch.object(helper.time, 'sleep', side_effect=switch), self.assertRaises(helper.GuardError):
            self.api.held_ctrl_click(self.snapshot, (60, 150))
        self.assertEqual(self.events, [[(1, 17, 0, 0)], [(1, 17, 0, 2)]])
        self.assertEqual(self.held, set())

    def test_foreign_key_during_hold_releases_own_ctrl_only(self):
        with mock.patch.object(helper.time, 'sleep', side_effect=lambda seconds: self.held.add(16)), \
                self.assertRaises(helper.GuardError):
            self.api.held_ctrl_click(self.snapshot, (60, 150))
        self.assertEqual(self.events, [[(1, 17, 0, 0)], [(1, 17, 0, 2)]])
        self.assertEqual(self.held, {16})

    def test_lost_ctrl_or_moved_cursor_refuses_click_and_releases(self):
        for changed in ('key', 'cursor'):
            self.events.clear()
            self.held.clear()
            def change(seconds):
                if changed == 'key':
                    self.held.clear()
                else:
                    self.cursor = (200, 200)
            with self.subTest(changed=changed), mock.patch.object(helper.time, 'sleep', side_effect=change), \
                    self.assertRaises(helper.GuardError):
                self.api.held_ctrl_click(self.snapshot, (60, 150))
            self.assertEqual(self.events, [[(1, 17, 0, 0)], [(1, 17, 0, 2)]])

    def test_partial_mouse_send_releases_button_and_ctrl_without_replay(self):
        original = self.api.u.SendInput
        def partial(count, pointer, size):
            if pointer[0].type == 0 and count == 2:
                original(1, pointer, size)
                return 1
            return original(count, pointer, size)
        self.api.u.SendInput = partial
        with mock.patch.object(helper.time, 'sleep'), self.assertRaises(helper.GuardError):
            self.api.held_ctrl_click(self.snapshot, (60, 150))
        self.assertEqual(self.events, [[(1, 17, 0, 0)], [(0, 2)], [(0, 4)], [(1, 17, 0, 2)]])
        self.assertEqual(self.held, set())

    def test_wrong_title_or_stale_snapshot_refused_before_keydown(self):
        for title in ('Edit contour vector', 'Standard part'):
            self.window['title'] = title
            self.snapshot['window']['title'] = title
            with self.subTest(title=title), self.assertRaises(helper.GuardError):
                self.api.held_ctrl_click(self.snapshot, (60, 150))
        self.window['title'] = self.snapshot['window']['title'] = 'EmpowerTubekit'
        self.snapshot['captured_at'] -= 130
        with self.assertRaises(helper.GuardError):
            self.api.held_ctrl_click(self.snapshot, (60, 150))
        self.assertEqual(self.events, [])


class OwnedModalCaptureTests(unittest.TestCase):
    """Mock only OS observations/ImageGrab; exercise real scene policy and disk IO."""
    def setUp(self):
        from PIL import Image
        self.folder = tempfile.TemporaryDirectory()
        self.addCleanup(self.folder.cleanup)
        self.base = pathlib.Path(self.folder.name)
        self.root_patch = mock.patch.object(helper, 'ROOT', self.base)
        self.root_patch.start()
        self.addCleanup(self.root_patch.stop)
        self.out = 'debug_output/scene.png'
        self.main = dict(hwnd=12, pid=34, exe=helper.ALLOWED_EXE, title='EmpowerTubekit',
                         rect=[100, 80, 612, 429], visible=True, iconic=False)
        self.modal = dict(self.main, hwnd=13, title='Lead', rect=[220, 180, 480, 330])
        self.records = {12: self.main, 13: self.modal}
        self.owners = {13: 12, 12: 0}
        self.enabled = {12: False, 13: True}
        self.surfaces = [dict(self.modal), dict(self.main)]
        self.foreground = 13
        self.api = Namespace(
            windows=lambda **kwargs: list(self.records.values()),
            identity=lambda hwnd: dict(self.records[hwnd]),
            owner=lambda hwnd: self.owners.get(hwnd, 0),
            enabled=lambda hwnd: self.enabled[hwnd],
            foreground=lambda: self.foreground,
            visible_surfaces=lambda main: list(self.surfaces),
            hit=lambda point: 13 if 220 <= point[0] < 480 and 180 <= point[1] < 330 else 12,
            activate=mock.Mock(side_effect=AssertionError('capture must not activate')),
            click=mock.Mock(side_effect=AssertionError('capture must not click')),
            send=mock.Mock(side_effect=AssertionError('capture must not send input')))
        self.image = Image.new('RGB', (512, 349), 'black')
        self.image.paste('white', (0, 0, 256, 349))

    def capture(self, image=None, side_effect=None, output=None):
        self.assertTrue(callable(getattr(helper, 'capture_owned_modal', None)),
                        'Separate capture-only owned-modal command missing')
        with mock.patch('PIL.ImageGrab.grab', return_value=image or self.image,
                        side_effect=side_effect) as grab:
            result = helper.capture_owned_modal(self.api, 'EmpowerTubekit', 'Lead', output or self.out)
        self.api.activate.assert_not_called()
        self.api.click.assert_not_called()
        self.api.send.assert_not_called()
        return result, grab

    def test_owned_scene_writes_distinct_capture_only_hash_pinned_artifact(self):
        result, grab = self.capture()
        self.assertEqual(result['schema_version'], 'tubekit-owned-modal-scene-v1')
        self.assertIs(result['capture_only'], True)
        self.assertEqual(result['main'], self.main)
        self.assertEqual(result['modal'], self.modal)
        self.assertEqual([w['hwnd'] for w in result['owner_chain']], [13, 12])
        self.assertEqual(result['foreground'], 13)
        self.assertEqual(result['surfaces'], self.surfaces)
        image_path = self.base / result['image']
        self.assertEqual(result['sha256'], helper.hashlib.sha256(image_path.read_bytes()).hexdigest())
        self.assertEqual(helper.json.loads(pathlib.Path(str(image_path)+'.json').read_text()), result)
        grab.assert_called_once_with(bbox=(100, 80, 612, 429), all_screens=True, include_layered_windows=True)

    def test_foreign_executable_or_pid_refused(self):
        for key, value in [('exe', r'C:\Other\TubeKit.exe'), ('pid', 99)]:
            with self.subTest(key=key):
                old = self.modal[key]
                self.modal[key] = value
                with self.assertRaises(helper.GuardError): self.capture()
                self.modal[key] = old

    def test_ambiguous_main_or_modal_and_same_window_refused(self):
        for original in (self.main, self.modal):
            with self.subTest(title=original['title']):
                self.records[99] = dict(original, hwnd=99)
                with self.assertRaises(helper.GuardError): self.capture()
                del self.records[99]
        self.modal['hwnd'] = 12
        with self.assertRaises(helper.GuardError): self.capture()

    def test_hidden_minimized_disabled_modal_or_enabled_main_refused(self):
        for record, key, value in [(self.main, 'visible', False), (self.modal, 'visible', False),
                                   (self.main, 'iconic', True), (self.modal, 'iconic', True)]:
            old = record[key]
            with self.subTest(key=key, hwnd=record['hwnd']):
                record[key] = value
                with self.assertRaises(helper.GuardError): self.capture()
                record[key] = old
        for hwnd, value in [(12, True), (13, False)]:
            old = self.enabled[hwnd]
            self.enabled[hwnd] = value
            with self.assertRaises(helper.GuardError): self.capture()
            self.enabled[hwnd] = old

    def test_missing_unrelated_cyclic_or_foreign_owner_refused(self):
        for owners in ({13: 0}, {13: 13}, {13: 99, 99: 13}):
            with self.subTest(owners=owners):
                self.owners = owners
                self.records[99] = dict(self.main, hwnd=99, title='intermediate')
                self.enabled[99] = False
                with self.assertRaises(helper.GuardError): self.capture()
        self.owners = {13: 99, 99: 12}
        for key, value in [('exe', r'C:\Other\x.exe'), ('pid', 99)]:
            self.records[99] = dict(self.main, hwnd=99, title='owner', **{key: value})
            with self.assertRaises(helper.GuardError): self.capture()

    def test_modal_outside_main_or_empty_bounds_refused(self):
        for rect in ([90, 180, 480, 330], [220, 180, 700, 330], [220, 180, 220, 330]):
            self.modal['rect'] = rect
            with self.subTest(rect=rect), self.assertRaises(helper.GuardError): self.capture()

    def test_foreign_foreground_or_sampled_hit_refused(self):
        self.foreground = 99
        with self.assertRaises(helper.GuardError): self.capture()
        self.foreground = 13
        self.api.hit = lambda point: 99
        with self.assertRaises(helper.GuardError): self.capture()

    def test_title_changed_between_inventory_and_identity_refused(self):
        original = self.api.identity
        self.api.identity = lambda hwnd: dict(original(hwnd), title='unexpected') if hwnd == 13 else original(hwnd)
        with self.assertRaises(helper.GuardError): self.capture()

    def test_surface_inventory_traverses_only_above_main_and_refuses_cycle(self):
        api = object.__new__(helper.Windows)
        api.identity = self.api.identity
        links = {12: 13, 13: 99, 99: 0}
        rects = {13: [220, 180, 480, 330], 99: [800, 0, 900, 100]}
        def rect(hwnd, ptr):
            ptr._obj.left, ptr._obj.top, ptr._obj.right, ptr._obj.bottom = rects[hwnd]
            return True
        api.u = Namespace(GetWindow=lambda hwnd, relation: links[hwnd],
                          IsWindow=lambda hwnd: True, IsWindowVisible=lambda hwnd: True,
                          IsIconic=lambda hwnd: False, GetWindowRect=rect)
        self.assertEqual(api.visible_surfaces(self.main), [self.modal, self.main])
        links[99] = 13
        with self.assertRaises(helper.GuardError): api.visible_surfaces(self.main)
        links[99] = 0
        rects[99] = [110, 90, 200, 200]
        api.identity = lambda hwnd: (_ for _ in ()).throw(helper.GuardError('foreign')) if hwnd == 99 else self.api.identity(hwnd)
        with self.assertRaises(helper.GuardError): api.visible_surfaces(self.main)

    def test_owner_and_enabled_win32_queries_are_read_only(self):
        api = object.__new__(helper.Windows)
        api.u = Namespace(GetWindow=mock.Mock(return_value=12), IsWindowEnabled=mock.Mock(return_value=0))
        self.assertEqual(api.owner(13), 12)
        self.assertFalse(api.enabled(12))
        api.u.GetWindow.assert_called_once_with(13, 4)
        api.u.IsWindowEnabled.assert_called_once_with(12)

    def test_third_surface_even_same_process_refused(self):
        for exe in (helper.ALLOWED_EXE, r'C:\Other\x.exe'):
            self.surfaces = [dict(self.modal, hwnd=99, exe=exe), self.modal, self.main]
            with self.subTest(exe=exe), self.assertRaises(helper.GuardError): self.capture()

    def test_changed_identity_bounds_owner_foreground_or_surface_during_capture_refused(self):
        mutations = [lambda: self.main.update(pid=99),
                     lambda: self.main.update(rect=[101, 80, 613, 429]),
                     lambda: self.modal.update(title='changed'),
                     lambda: self.owners.update({13: 0}),
                     lambda: setattr(self, 'foreground', 99),
                     lambda: self.surfaces.append(dict(self.modal, hwnd=99))]
        for mutation in mutations:
            with self.subTest(mutation=mutation):
                self.setUp()
                def change(*args, **kwargs):
                    mutation()
                    return self.image
                with self.assertRaises(helper.GuardError): self.capture(side_effect=change)
                self.assertFalse((self.base/self.out).exists())

    def test_bad_dimensions_blank_existing_output_and_path_refused(self):
        from PIL import Image
        for img in (Image.new('RGB', (511, 349)), Image.new('RGB', (512, 349))):
            with self.subTest(size=img.size), self.assertRaises(helper.GuardError): self.capture(image=img)
        with self.assertRaises(helper.GuardError): self.capture(output='docs/scene.png')
        destination = self.base / self.out
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes(b'preserve')
        with self.assertRaises(helper.GuardError): self.capture()
        self.assertEqual(destination.read_bytes(), b'preserve')

    def test_scene_is_refused_by_loader_and_direct_input_validators(self):
        # Forged ordinary fields must not turn capture-only evidence into an action source.
        scene = dict(schema_version='tubekit-owned-modal-scene-v1', capture_only=True,
                     window=self.main, captured_at=time.time())
        self.assertTrue(callable(getattr(helper, 'capture_owned_modal', None)), 'Scene feature missing')
        result, _ = self.capture()
        source = self.base / (self.out+'.json')
        scene.update(image=result['image'], sha256=result['sha256'])
        source.write_text(helper.json.dumps(scene), encoding='utf-8')
        with self.assertRaises(helper.GuardError): helper.load_snapshot(str(source))
        with self.assertRaises(helper.GuardError): helper.validate_reference(scene, self.main, time.time())
        with self.assertRaises(helper.GuardError): helper.validate_action(scene, self.main, time.time(), (15, 15), 12, 12)


class ModalDecorationTests(unittest.TestCase):
    def setUp(self):
        OwnedModalCaptureTests.setUp(self)
        self.modal['title'] = ''
        self.shadow = dict(self.modal, hwnd=14, rect=[212, 172, 488, 338])
        self.records[14] = self.shadow
        self.owners[14] = 13
        self.enabled[14] = True
        self.surfaces = [self.modal, self.shadow, self.main]
        self.chrome = {
            13: dict(class_name='WindowsForms10.Window.8.app.0.test', exstyle=0x100, owner=12),
            14: dict(class_name='WindowsForms10.Window.0.app.0.test', exstyle=0x08080000, owner=13)}
        self.api.chrome = lambda hwnd: dict(self.chrome[hwnd])

    def capture(self, side_effect=None, modal_hwnd=13, modal_title=''):
        self.assertIn('modal_hwnd', helper.capture_owned_modal.__code__.co_varnames,
                      'Capture-only native modal HWND selection missing')
        with mock.patch('PIL.ImageGrab.grab', return_value=self.image, side_effect=side_effect):
            result = helper.capture_owned_modal(self.api, 'EmpowerTubekit', modal_title,
                                                 self.out, modal_hwnd=modal_hwnd)
        self.api.activate.assert_not_called()
        self.api.click.assert_not_called()
        self.api.send.assert_not_called()
        return result

    def test_native_listed_untitled_modal_and_owned_decoration_capture_without_input(self):
        scene = self.capture()
        self.assertEqual(scene['modal']['hwnd'], 13)
        self.assertEqual(scene['decoration']['window'], self.shadow)
        self.assertEqual(scene['decoration']['chrome'], self.chrome[14])
        self.assertIs(scene['capture_only'], True)
        source = self.base/(self.out+'.json')
        with self.assertRaises(helper.GuardError): helper.load_snapshot(str(source))

    def test_absent_foreign_or_nonmatching_native_modal_pin_refused(self):
        for hwnd, title in [(99, ''), (12, ''), (14, ''), (13, 'Wrong')]:
            with self.subTest(hwnd=hwnd, title=title), self.assertRaises(helper.GuardError):
                self.capture(modal_hwnd=hwnd, modal_title=title)
        with self.assertRaises(helper.GuardError): self.capture(modal_hwnd=None)

    def test_only_one_direct_owned_class_style_bounded_decoration_accepted(self):
        changes = [('owner', 12), ('class_name', 'Other.Window'), ('class_name', 'WindowsForms10.Window.0.app.0.foreign'),
                   ('exstyle', 0x08000000), ('exstyle', 0x00080000), ('exstyle', 0)]
        for key, value in changes:
            old = self.chrome[14][key]
            self.chrome[14][key] = value
            with self.subTest(key=key, value=value), self.assertRaises(helper.GuardError): self.capture()
            self.chrome[14][key] = old
        for key, value in [('pid', 99), ('exe', r'C:\Other\TubeKit.exe'), ('title', 'popup'),
                           ('rect', [211, 172, 488, 338]), ('visible', False), ('iconic', True)]:
            old = self.shadow[key]
            self.shadow[key] = value
            with self.subTest(key=key, value=value), self.assertRaises(helper.GuardError): self.capture()
            self.shadow[key] = old
        self.surfaces.insert(1, dict(self.shadow, hwnd=15))
        with self.assertRaises(helper.GuardError): self.capture()

    def test_decoration_must_fit_inside_main_and_never_own_sample_hit(self):
        self.main['rect'] = [215, 175, 612, 429]
        with self.assertRaises(helper.GuardError): self.capture()
        self.main['rect'] = [100, 80, 612, 429]
        self.api.hit = lambda point: 14
        with self.assertRaises(helper.GuardError): self.capture()

    def test_changed_decoration_chrome_or_identity_during_grab_refused(self):
        changes = [lambda: self.chrome[14].update(exstyle=0x08080080),
                   lambda: self.chrome[13].update(exstyle=0x200),
                   lambda: self.chrome[14].update(owner=12),
                   lambda: self.shadow.update(pid=99),
                   lambda: self.shadow.update(rect=[211, 172, 488, 338])]
        for change in changes:
            self.setUp()
            def mutate(*args, **kwargs):
                change()
                return self.image
            with self.subTest(change=change), self.assertRaises(helper.GuardError): self.capture(side_effect=mutate)
            self.assertFalse((self.base/self.out).exists())

    def test_read_only_chrome_query_has_no_desktop_parent_lookup(self):
        self.assertTrue(callable(getattr(helper.Windows, 'chrome', None)), 'Read-only chrome query missing')
        api = object.__new__(helper.Windows)
        def class_name(hwnd, buffer, count):
            buffer.value = 'WindowsForms10.Window.0.app.0.test'
            return len(buffer.value)
        api.u = Namespace(GetClassNameW=class_name, GetWindowLongPtrW=mock.Mock(return_value=0x08080000))
        api.identity = mock.Mock(return_value=self.shadow)
        api.owner = mock.Mock(return_value=13)
        chrome = api.chrome(14)
        self.assertEqual(chrome, self.chrome[14])
        api.u.GetWindowLongPtrW.assert_called_once_with(14, -20)
        api.identity.assert_called_once_with(14)


if __name__ == '__main__':
    unittest.main()
