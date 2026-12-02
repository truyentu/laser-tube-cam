"""Read-only inspection of the current TubeKit Save As child controls."""
import importlib.util
from pathlib import Path
import json

spec = importlib.util.spec_from_file_location('tubekit_desktop', Path(__file__).with_name('tubekit_desktop.py'))
helper = importlib.util.module_from_spec(spec)
spec.loader.exec_module(helper)
Windows, select_window = helper.Windows, helper.select_window
api = Windows()
window = select_window(api.windows(), 'Save As')
records = []
def visit(hwnd, _):
    try:
        record = api.control(hwnd)
        if record['visible'] and record['class_name'] in ('Edit', 'ComboBox', 'Button'):
            parent = int(api.u.GetAncestor(hwnd, 1) or 0)
            if parent:
                parent_record = api.control(parent)
                record['parent'] = {key: parent_record[key] for key in ('hwnd', 'class_name', 'control_id', 'rect')}
            records.append(record)
    except (OSError, RuntimeError):
        pass
    return True
callback = api.callback(visit)
api.u.EnumChildWindows(window['hwnd'], callback, 0)
print(json.dumps(dict(window=window, controls=records), indent=2))
