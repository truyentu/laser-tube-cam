"""Data-only checks for Qt-scoped desktop fallback. No Windows input."""
import importlib.util
from pathlib import Path
import unittest

PATH = Path(__file__).resolve().parents[1] / 'qt_desktop.py'
spec = importlib.util.spec_from_file_location('qt_desktop', PATH)
helper = importlib.util.module_from_spec(spec) if PATH.exists() else None
if helper is not None:
    spec.loader.exec_module(helper)


class QtScopeTests(unittest.TestCase):
    def test_r56_selector_is_exact_and_keeps_r55_out_of_scope(self):
        try:
            helper.select_build('r56')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r56.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            for old in ('r51', 'pc-r01', 'r52', 'r53', 'r54', 'r55'):
                self.assertFalse(helper.backend.allowed(str(candidate.with_name(f'laser-tube-cam-ui-{old}.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r56.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build', 'r56', 'list']).review_build, 'r56')
        finally:
            helper.select_build('r02')

    def test_r53_selector_isolates_wave1b_and_preserves_historical_builds(self):
        try:
            helper.select_build('r53')
            candidate=helper.ROOT/'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r53.exe'
            self.assertEqual(helper.EXE,candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            for name in ('r51','pc-r01','r52'):
                self.assertFalse(helper.backend.allowed(str(candidate.with_name(f'laser-tube-cam-ui-{name}.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r53.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r53','list']).review_build,'r53')
        finally:
            helper.select_build('r02')

    def test_r54_selector_is_exact_and_excludes_historical_builds(self):
        try:
            helper.select_build('r54')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r54.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            for old in ('r51', 'r52', 'r53'):
                self.assertFalse(helper.backend.allowed(str(candidate.with_name(f'laser-tube-cam-ui-{old}.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r54.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r54','list']).review_build, 'r54')
        finally:
            helper.select_build('r02')

    def test_r55_selector_is_exact_and_keeps_r54_out_of_scope(self):
        try:
            helper.select_build('r55')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r55.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r54.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r55.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r55','list']).review_build, 'r55')
        finally:
            helper.select_build('r02')

    def test_r52_selector_isolates_wave1a_and_preserves_historical_builds(self):
        try:
            helper.select_build('r52')
            candidate=helper.ROOT/'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r52.exe'
            self.assertEqual(helper.EXE,candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            for name in ('r51','pc-r01'):
                self.assertFalse(helper.backend.allowed(str(candidate.with_name(f'laser-tube-cam-ui-{name}.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r52.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r52','list']).review_build,'r52')
        finally:
            helper.select_build('r02')

    def test_r50_selector_pins_current_binary_and_rejects_older_or_foreign(self):
        try:
            helper.select_build('r50')
            candidate=helper.ROOT/'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r50.exe'
            self.assertEqual(helper.EXE,candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r49.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r50.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r50','list']).review_build,'r50')
        finally:
            helper.select_build('r02')

    def test_r49_selector_keeps_exact_executable_scope(self):
        try:
            helper.select_build('r49')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r49.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r48.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r49.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build', 'r49', 'list']).review_build, 'r49')
        finally:
            helper.select_build('r02')

    def test_r48_selector_rejects_previous_build_and_foreign_path(self):
        try:
            helper.select_build('r48')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r48.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r47.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r48.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build', 'r48', 'list']).review_build, 'r48')
        finally:
            helper.select_build('r02')

    def test_r47_selector_rejects_r46_and_foreign_path(self):
        try:
            helper.select_build('r47')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r47.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r46.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r47.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build', 'r47', 'list']).review_build, 'r47')
        finally:
            helper.select_build('r02')

    def test_r46_selector_rejects_r45_and_foreign_path(self):
        try:
            helper.select_build('r46')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r46.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r45.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r46.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build', 'r46', 'list']).review_build, 'r46')
        finally:
            helper.select_build('r02')

    def test_r45_selector_keeps_exact_executable_scope(self):
        try:
            helper.select_build('r45')
            candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r45.exe'
            self.assertEqual(helper.EXE,candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r44.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r45.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r45','list']).review_build,'r45')
        finally:
            helper.select_build('r02')

    def test_r44_selector_isolated_from_old_and_foreign_executable(self):
        helper.select_build('r44')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r44.exe'
        self.assertEqual(helper.EXE,candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r43.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r44.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r44','list']).review_build,'r44')

    def test_r43_selector_isolated_from_prior_build_and_foreign_executable(self):
        helper.select_build('r43')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r43.exe'
        self.assertEqual(helper.EXE,candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r42.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r43.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r43','list']).review_build,'r43')

    def test_r42_selector_rejects_prior_build_and_foreign_executable(self):
        helper.select_build('r42')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r42.exe'
        self.assertEqual(helper.EXE,candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r41.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r42.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r42','list']).review_build,'r42')

    def test_r41_selector_rejects_old_build_and_foreign_executable(self):
        helper.select_build('r41')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r41.exe'
        self.assertEqual(helper.EXE,candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r40.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r41.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r41','list']).review_build,'r41')

    def test_r40_selector_isolated_from_previous_snapshot_and_foreign_executable(self):
        helper.select_build('r40')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r40.exe'
        self.assertEqual(helper.EXE,candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r39.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r40.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r40','list']).review_build,'r40')

    def test_r39_selector_isolated_from_previous_snapshot_and_foreign_executable(self):
        helper.select_build('r39')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r39.exe'
        self.assertEqual(helper.EXE,candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r38.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r39.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r39','list']).review_build,'r39')

    def test_r38_selector_is_exact_and_excludes_previous_builds(self):
        helper.select_build('r38')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r38.exe'
        self.assertEqual(helper.EXE, candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r37.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r38.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r38','list']).review_build,'r38')

    def test_r37_selector_is_exact_and_excludes_previous_builds(self):
        helper.select_build('r37')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r37.exe'
        self.assertEqual(helper.EXE, candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r36.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r37.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r37','list']).review_build,'r37')

    def test_r36_selector_is_exact_and_excludes_previous_builds(self):
        helper.select_build('r36')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r36.exe'
        self.assertEqual(helper.EXE, candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r35.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r36.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r36','list']).review_build,'r36')

    def test_r35_selector_is_exact_and_excludes_previous_builds(self):
        helper.select_build('r35')
        candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r35.exe'
        self.assertEqual(helper.EXE, candidate)
        self.assertTrue(helper.backend.allowed(str(candidate)))
        self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r34.exe'))))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r35.exe'))
        self.assertEqual(helper.parser().parse_args(['--review-build','r35','list']).review_build,'r35')

    def test_r34_selector_rejects_previous_and_foreign_builds(self):
        try:
            helper.select_build('r34')
            candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r34.exe'
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r33.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r34.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r34','list']).review_build,'r34')
        finally:
            helper.select_build('r02')

    def test_r33_selector_rejects_previous_and_foreign_builds(self):
        try:
            helper.select_build('r33')
            candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r33.exe'
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r32.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r33.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r33','list']).review_build,'r33')
        finally:
            helper.select_build('r02')

    def test_r32_selector_rejects_previous_and_foreign_builds(self):
        try:
            helper.select_build('r32')
            candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r32.exe'
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r31.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r32.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r32','list']).review_build,'r32')
        finally:
            helper.select_build('r02')

    def test_r31_selector_rejects_previous_and_foreign_builds(self):
        try:
            helper.select_build('r31')
            candidate=helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r31.exe'
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r30.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r31.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r31','list']).review_build,'r31')
        finally:
            helper.select_build('r02')

    def test_r30_selector_rejects_r29_and_foreign_paths(self):
        try:
            helper.select_build('r30')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r30.exe'
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r29.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r30.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r30','list']).review_build,'r30')
        finally:
            helper.select_build('r02')
    def test_r29_selector_isolated_from_superseded_r28(self):
        try:
            helper.select_build('r29')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r29.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r28.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r29.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r29','list']).review_build,'r29')
        finally:
            helper.select_build('r02')
    def test_r28_selector_keeps_one_exact_final_binary(self):
        try:
            helper.select_build('r28')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r28.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.with_name('laser-tube-cam-ui-r27.exe'))))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r28.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build','r28','list']).review_build,'r28')
        finally:
            helper.select_build('r02')
    def setUp(self):
        self.assertIsNotNone(helper, 'Qt fallback not implemented')
        self.window = dict(hwnd=12, pid=34, exe=str(helper.EXE), title='Project layers',
                           rect=[100, 40, 1084, 705], visible=True, iconic=False)

    def test_exact_qt_scope_rejects_tubekit_and_same_name_elsewhere(self):
        self.assertTrue(helper.backend.allowed(str(helper.EXE)))
        self.assertFalse(helper.backend.allowed(r'C:\RayToolSoftWare\TubeKit\TubeKit.exe'))
        self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r02.exe'))

    def test_unique_dialog_required(self):
        self.assertEqual(helper.select_window([self.window], 'Project layers'), self.window)
        with self.assertRaises(helper.backend.GuardError):
            helper.select_window([self.window, dict(self.window, hwnd=13)], 'Project layers')

    def test_explicit_capture_handle_disambiguates_without_changing_scope(self):
        sibling = dict(self.window, hwnd=13)
        windows = [self.window, sibling]
        self.assertEqual(helper.select_window(windows, 'Project layers', hwnd=13), sibling)
        for title, hwnd in [('Project layers', 99), ('Wrong title', 13)]:
            with self.assertRaises(helper.backend.GuardError):
                helper.select_window(windows, title, hwnd=hwnd)
        foreign = dict(sibling, exe=r'C:\Other\laser-tube-cam-ui-r02.exe')
        with self.assertRaises(helper.backend.GuardError):
            helper.select_window([foreign], 'Project layers', hwnd=13)
        args = helper.parser().parse_args(['capture', '--title', 'Project layers',
                                          '--hwnd', '13', '--out', 'debug_output/new.png'])
        self.assertEqual(args.hwnd, 13)

    def test_inherited_stale_identity_and_foreign_hit_guards(self):
        snapshot = dict(window=self.window, captured_at=1000)
        self.assertEqual(helper.backend.validate_action(snapshot, self.window, 1001, (10, 20), 12, 12), (110, 60))
        for now, window, foreground, hit in [
            (1121, self.window, 12, 12), (1001, dict(self.window, pid=99), 12, 12),
            (1001, self.window, 99, 12), (1001, self.window, 12, 99)]:
            with self.assertRaises(helper.backend.GuardError):
                helper.backend.validate_action(snapshot, window, now, (10, 20), foreground, hit)

    def test_capture_and_action_paths_cannot_escape_debug_output(self):
        with self.assertRaises(helper.backend.GuardError):
            helper.backend.debug_path('docs/should-not-write.png')

    def test_popup_command_keeps_pinned_same_process_guard(self):
        args = helper.parser().parse_args(['popup-click', '--snapshot', 'debug_output/test.json',
                                          '--x', '50', '--y', '60', '--reviewed',
                                          '--after-out', 'debug_output/after.png'])
        self.assertEqual(args.command, 'popup-click')
        menu = dict(self.window, hwnd=13, title='Laser Tube CAM', rect=[110, 50, 300, 150])
        self.assertTrue(helper.backend.is_pinned_popup(self.window, menu, menu, (120, 60)))
        self.assertFalse(helper.backend.is_pinned_popup(self.window, menu, dict(menu, pid=99), (120, 60)))
        other = dict(menu, title='Unexpected dialog')
        self.assertFalse(helper.backend.is_pinned_popup(self.window, other, other, (120, 60)))

    def test_no_arbitrary_filename_or_key_command(self):
        with self.assertRaises(SystemExit):
            helper.parser().parse_args(['filename'])

    def test_r06_selector_excludes_old_binary_and_old_snapshot_windows(self):
        self.assertTrue(callable(getattr(helper, 'select_build', None)), 'Explicit build isolation is missing')
        old = helper.EXE
        try:
            helper.select_build('r06')
            selected = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r06.exe'
            self.assertEqual(helper.EXE, selected)
            self.assertTrue(helper.backend.allowed(str(selected)))
            self.assertFalse(helper.backend.allowed(str(old)))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r06.exe'))
            with self.assertRaises(helper.backend.GuardError):
                helper.select_window([self.window], 'Project layers')
        finally:
            if hasattr(helper, 'select_build'):
                helper.select_build('r02')

    def test_build_selector_rejects_unknown_and_path_traversal(self):
        self.assertTrue(callable(getattr(helper, 'select_build', None)), 'Explicit build isolation is missing')
        old = helper.EXE
        for value in ('r11', '../r02', r'C:\Other\app.exe', ''):
            with self.assertRaises(ValueError):
                helper.select_build(value)
            self.assertEqual(helper.EXE, old)

    def test_cli_build_selector_is_explicit_and_default_stays_r02(self):
        default = helper.parser().parse_args(['list'])
        self.assertTrue(hasattr(default, 'review_build'), 'CLI build selection is missing')
        self.assertEqual(default.review_build, 'r02')
        self.assertEqual(helper.parser().parse_args(['--review-build', 'r06', 'list']).review_build, 'r06')
        with self.assertRaises(SystemExit):
            helper.parser().parse_args(['--review-build', '../r02', 'list'])

    def test_r07_isolates_both_previous_builds_and_their_snapshots(self):
        try:
            helper.select_build('r07')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r07.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r07.exe'))
            for old in ('r02', 'r06'):
                window = dict(self.window, exe=str(helper.ROOT / f'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-{old}.exe'))
                self.assertFalse(helper.backend.allowed(window['exe']))
                with self.assertRaises(helper.backend.GuardError):
                    helper.select_window([window], 'Project layers')
            helper.select_build('r06')
            self.assertFalse(helper.backend.allowed(str(candidate)))
        finally:
            helper.select_build('r02')

    def test_r07_cli_is_explicit_and_keeps_default_scope(self):
        selected = helper.parser().parse_args(['--review-build', 'r07', 'list'])
        self.assertEqual(selected.review_build, 'r07')
        self.assertEqual(helper.parser().parse_args(['list']).review_build, 'r02')

    def test_r08_selector_is_exact_and_excludes_previous_builds(self):
        try:
            helper.select_build('r08')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r08.exe'
            self.assertEqual(helper.EXE, candidate)
            self.assertTrue(helper.backend.allowed(str(candidate)))
            for old in ('r02', 'r06', 'r07'):
                window = dict(self.window, exe=str(helper.ROOT / f'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-{old}.exe'))
                with self.assertRaises(helper.backend.GuardError):
                    helper.select_window([window], 'Project layers')
            self.assertEqual(helper.parser().parse_args(['--review-build', 'r08', 'list']).review_build, 'r08')
        finally:
            helper.select_build('r02')

    def test_r09_only_accepts_its_own_window_and_cli_scope(self):
        try:
            helper.select_build('r09')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r09.exe'
            window = dict(self.window, exe=str(candidate))
            self.assertEqual(helper.select_window([window], 'Project layers'), window)
            for old in ('r02', 'r06', 'r07', 'r08'):
                other = dict(window, exe=str(helper.ROOT / f'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-{old}.exe'))
                with self.assertRaises(helper.backend.GuardError):
                    helper.select_window([other], 'Project layers')
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r09.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build', 'r09', 'list']).review_build, 'r09')
            self.assertEqual(helper.parser().parse_args(['list']).review_build, 'r02')
        finally:
            helper.select_build('r02')

    def test_r10_remains_exact_and_rejects_old_snapshot_scope(self):
        try:
            helper.select_build('r10')
            candidate = helper.ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r10.exe'
            self.assertTrue(helper.backend.allowed(str(candidate)))
            self.assertFalse(helper.backend.allowed(str(candidate.parent / 'laser-tube-cam-ui-r09.exe')))
            self.assertFalse(helper.backend.allowed(r'C:\Other\laser-tube-cam-ui-r10.exe'))
            self.assertEqual(helper.parser().parse_args(['--review-build', 'r10', 'list']).review_build, 'r10')
        finally:
            helper.select_build('r02')


if __name__ == '__main__':
    unittest.main()
