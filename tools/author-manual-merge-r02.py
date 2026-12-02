"""One-shot authoring bootstrap, not a Qt implementation or approval command."""
from pathlib import Path
import hashlib
import json
import shutil

ROOT = Path(__file__).resolve().parents[1]
D = ROOT / 'docs/drafts/tubekit-manual-merge/R02'
B = ROOT / 'docs/approved/TK-VIEW-012/VW-R01-P1'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()

def dump(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')

def main():
    if D.exists():
        raise SystemExit('Exclusive bootstrap: preserve existing draft; do not replay')
    D.mkdir(parents=True)
    inherited = []
    for name in ['prototype.html', 'prototype.css', 'flow.css', 'ribbon.js', 'layers.css',
                 'viewport.js', 'viewport.css', 'view.js', 'view.css']:
        shutil.copy2(B / name, D / name)
        inherited.append({'path': name, 'selected_sha256': sha(B / name),
                          'copied_sha256': sha(D / name), 'modified': name == 'prototype.html'})
    html = (D / 'prototype.html').read_text(encoding='utf-8')
    html = html.replace('</head>', '<link rel="stylesheet" href="manual-merge.css"><script src="manual-merge.js" defer></script></head>')
    (D / 'prototype.html').write_text(html, encoding='utf-8')
    (D / 'source/native').mkdir(parents=True)
    for p in (ROOT / 'debug_output/manual-merge-r02-native').iterdir():
        if p.is_file():
            shutil.copy2(p, D / 'source/native' / p.name)
    (D / 'source/manual').mkdir()
    for page, source in [(70, 'VIEW-COMPLETE-R01-source/manual-merge'),
                         (71, 'VIEW-PSEUDO-R01-source/manual')]:
        for suffix in ['.png', '.txt', '.png.json']:
            p = ROOT / f'docs/ui-reference/tubekit/{source}/TK-MANUAL-pdf-{page:03}{suffix}'
            if p.exists():
                shutil.copy2(p, D / 'source/manual' / p.name)
    shutil.copy2(B / 'screens-r2/workspace.png', D / 'source/approved-workspace.png')
    shutil.copy2(B / 'BASELINE.json', D / 'source/SELECTED-BASELINE.json')
    dump(D / 'INHERITANCE.json', {'selected_baseline': 'VW-R01-P1',
         'baseline_sha256': sha(B / 'BASELINE.json'), 'files': inherited,
         'unchanged_shell': ['ribbon group boundaries/order', 'library 296px', 'layer strip 27px',
                             'playback', 'Results columns', 'status bar'],
         'new_deltas': ['compact Merge dropdown inside existing Nest group',
                        'in-place Manual Merge mode banner, body/range picking and placement IDs',
                        'context Merge/Exit/Undo/Redo and explicit unavailable optional layer change',
                        'fixture groups feed Pseudo/Advanced/export feedback'],
         'fixture_change': 'Three occurrences of Circle D100 L100, 2mm gaps; scene differs from selected Part fixture.'})
    dump(D / 'TASKS.json', {'scope': 'Manual Merge dependency for View only; Part correction deferred',
         'design_status': 'PROPOSED / NOT_REVIEWED', 'qt_binding': 'NOT_IMPLEMENTED',
         'steps': [{'task': t, 'state': s} for t, s in [
             ('Read authority/current status and MP contracts', 'DONE'),
             ('Read manual text and open pages70/71; inspect native mode/range/Exit', 'DONE'),
             ('Author inherited interactive UI and exact MM contracts', 'IN_PROGRESS'),
             ('Render/inspect all variants; exercise meaningful user paths', 'PENDING'),
             ('Prepare immutable source-to-target snapshot and present', 'PENDING'),
             ('Exact UI decision then Qt binding / final app QA', 'PENDING_EXACT_UI_DECISION')]]})
    print(D.relative_to(ROOT))

if __name__ == '__main__':
    main()
