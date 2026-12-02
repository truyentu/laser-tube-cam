"""Assemble verified R50 evidence after inline image review and real desktop QA."""
from pathlib import Path
import datetime
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'docs/reviews/qt-manual-merge'
LIVE = ROOT / 'debug_output/manual-merge-r50-desktop-a01'
EXE = ROOT / 'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r50.exe'
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest().upper()
content = lambda p: p.read_text(encoding='utf-16' if p.read_bytes().startswith((b'\xff\xfe', b'\xfe\xff')) else 'utf-8-sig')
read = lambda p: json.loads(content(p))
write = lambda p, v: p.write_text(json.dumps(v, ensure_ascii=False, indent=2)+'\n', encoding='utf-8')
qa = read(ROOT / 'debug_output/manual-merge-r50-a05/QA.json')
assert qa['status'] == 'CAPTURED' and len(qa['captures']) == 20
assert sha(EXE) == qa['sha256']
assert read(ROOT / 'debug_output/manual-merge-r50-baselines-a12.log')['status'] == 'PASS'
baselines = read(ROOT / 'debug_output/manual-merge-r50-baselines-a12.log')['checked']
assert len(baselines) == 15
ctest = content(ROOT / 'debug_output/manual-merge-r50-ctest-a12.log')
assert '100% tests passed, 0 tests failed out of 725' in ctest
focused = content(ROOT / 'debug_output/manual-merge-r50-tests-a11.log')
assert focused.count('[  PASSED  ] 11 tests.') == 3 and '[  FAILED  ]' not in focused
helpers = content(ROOT / 'debug_output/manual-merge-r50-helpers-combined-a12.log')
assert 'Ran 61 tests' in helpers and helpers.rstrip().endswith('OK')

pair_file = OUT / 'comparisons-r50-a05/PAIRS.json'
pairs = read(pair_file)
for capture, pair in zip(qa['captures'], pairs):
    assert capture['state'] == pair['state']
    for field, hash_field in [('actual', 'actualSha256'), ('target', 'targetSha256'), ('pair', 'pairSha256')]:
        assert sha(ROOT / pair[field]) == pair[hash_field]
    layout = read((ROOT / capture['actual']).parent / 'layout.json')
    assert layout['capture']['width'] == 1366 and layout['capture']['height'] == 768
    assert layout['capture']['devicePixelRatio'] == 1 and layout['capture']['occtFramebuffer']
    pair['reviewedBy'] = 'Codex inline; actual image tool opened every pair on2026-11-15'
    pair['visual'] = 'SCOPED_CONTROLS_REVIEWED; full-state CONTEXT_MISMATCH'
    pair['cosmetic'] = 'Font and equivalent icons ACCEPTED_COSMETIC by user2026-11-12'
    pair['findings'] = [
        'Ribbon groups, panel hierarchy, Results columns and playback preserved.',
        'Actual OCCT/controller fixture retains real layers, stock/remnant, revision and selection semantics; SVG scene is schematic.'
    ]
    if pair['state'] in ['mode-empty', 'first-selected', 'range-selected', 'context-menu', 'invalid-range', 'late-token', 'already-merged']:
        pair['findings'].append('In-place banner/Exit, guidance, occurrence chips, separate blue body range and disabled unrelated controls inspected; no scoped control clipping observed.')
    if pair['state'] == 'export-blocked':
        pair['visual'] = 'INTEGRATION_DELTA_OPEN; rejection behavior VERIFIED'
        pair['findings'].append('Reuses existing approved Result export scope/dialog and its error strip, while MM schematic shows an inline viewport warning. This is an explicit visual/workflow integration delta, not an exact-state visual PASS. Retaining the export scope selector permits other ungrouped Results; no approved PNG was changed. User implementation acceptance remains open.')
    capture['visual'] = pair['visual']
write(pair_file, pairs)
qa['visual'] = '20pairs opened; scoped controls reviewed; full-state context differs; export integration delta OPEN'
write(ROOT / 'debug_output/manual-merge-r50-a05/QA.json', qa)

stages = {name: read(LIVE / (name+'.json')) for name in [
    '08-range', '10-merged', '15-pseudo-selected', '21-advanced-confirm',
    '23-undo', '25-redo', '29-saved', '32-opened', '33-result-restored',
    '35-export-blocked', '38-reopened-pseudo']}
before, merged = stages['08-range'], stages['10-merged']
assert before['mode'] and len(before['range']) == 2 and before['commitEnabled'] and not before['dirty']
assert before['mergeGroups'] == 0 and merged['mergeGroups'] == 1 and merged['pseudoRefs'] == 2
assert not merged['mode'] and merged['revision'] == before['revision']+1
for key in ['15-pseudo-selected', '21-advanced-confirm']:
    assert len(stages[key]['contourSelection']) == 2 and stages[key]['projectSha256'] == merged['projectSha256']
assert stages['23-undo']['mergeGroups'] == 0 and stages['23-undo']['redoEnabled']
assert stages['25-redo']['mergeGroups'] == 1 and stages['25-redo']['pseudoRefs'] == 2
saved, reopened, final = stages['29-saved'], stages['32-opened'], stages['38-reopened-pseudo']
disk = LIVE / 'editable-fixture.ltcp'
assert sha(disk) == saved['projectSha256'].upper() == reopened['projectSha256'].upper() == final['projectSha256'].upper()
assert all(not stages[k]['dirty'] for k in ['29-saved', '32-opened', '33-result-restored', '35-export-blocked', '38-reopened-pseudo'])
assert final['mergeGroups'] == 1 and final['pseudoRefs'] == 2 and len(final['contourSelection']) == 2
assert 'Grouped Result export is unsupported' in stages['35-export-blocked']['exportError']
document = read(disk)
assert len(document['results']) == 1 and len(document['results'][0]['mergeGroups']) == 1
pngs = sorted(LIVE.glob('*.png'))
assert len(pngs) == 34
desktop = {
    'binarySha256': sha(EXE), 'pid': 2776, 'status': 'REAL_INPUT_WORKFLOW_VERIFIED',
    'launch': 'debug_output/manual-merge-r50-desktop-a01/LAUNCH.json',
    'images': [{'path': p.relative_to(ROOT).as_posix(), 'sha256': sha(p), 'opened': True} for p in pngs],
    'stages': stages, 'disk': {'path': disk.relative_to(ROOT).as_posix(), 'sha256': sha(disk)},
    'viewportBoundary': 'Maximized desktop frame1382x744 including offscreen native borders; supplementary behavior evidence. Exact client1366x768/DPR1 is the separate20state matrix.',
    'failedAttempts': [
        '07chip after-capture refused when CTest changed foreground; click succeeded, fresh08range verified; no replay.',
        '10Merge after-capture could not find old clean title; fresh11 dirty-title capture verified successful commit; no replay.',
        '13Pseudo popup refused before input after menu identity/foreground changed; fresh stable Select window used.',
        '26Files after-capture refused main-window occlusion by centered Files popup; captured exact Files window.',
        'Close click has no after-frame because target exited. Separate fresh inventory confirms PID/window absent.'
    ],
    'process': {'closedNormally': True, 'pidAbsentVerified': True, 'windowAbsentVerified': True, 'retainedUserTubeKitPid': 19852, 'ownedQaProcessesRemaining': []}
}
write(OUT / 'R50-DESKTOP.json', desktop)
sources = [
    'src/ui/MainWindow.cpp', 'src/ui/MainWindow.h', 'src/ui/MainWindowView.cpp',
    'src/ui/MainWindowManualMerge.cpp', 'src/ui/RibbonToolbar.cpp',
    'src/ui/TubeViewerWidget.cpp', 'src/ui/TubeViewerWidget.h',
    'src/ui/PlacementStripWidget.cpp', 'src/ui/PlacementStripWidget.h',
    'src/ui/DocumentController.cpp', 'src/ui/DocumentController.h',
    'src/ui/LayerContextWidget.cpp', 'src/ui/LayoutDiagnostics.cpp',
    'src/ui/ManualMergeDiagnostics.cpp', 'src/ui/ManualMergeDiagnostics.h',
    'src/ui/main.cpp', 'src/ui/CMakeLists.txt', 'tests/test_manual_merge_ui.cpp', 'tests/CMakeLists.txt'
]
write(OUT / 'R50-SOURCE-HASHES.json', [{'path': p, 'sha256': sha(ROOT/p)} for p in sources])
evidence = {
    'date': datetime.datetime.now(datetime.timezone.utc).isoformat(),
    'status': 'APPROVED_MM_SUPPORTED_AUTHORING_WORKFLOW_VERIFIED',
    'fullNativeOrExactSceneParity': False, 'userImplementationAcceptance': 'OPEN',
    'designAuthority': 'TK-MERGE-014/MM-R02-P2;20states/MM-01..06, existing MP-R01 and VW-R01-P1',
    'binary': {'path': EXE.relative_to(ROOT).as_posix(), 'sha256': sha(EXE), 'configuration': 'windows-cam Debug; Machine OFF'},
    'baseline': {'manifestSha256': qa['baselineManifestSha256'], 'selectedCount': 15, 'status': 'PASS'},
    'build': {'allTargets': True, 'exitCode': 0, 'log': 'debug_output/manual-merge-r50-build-final-a12.log'},
    'tests': {
        'ctest': {'passed': 725, 'failed': 0, 'serial': True, 'seconds': 329.30, 'log': 'debug_output/manual-merge-r50-ctest-a12.log'},
        'focused': {'tests': 11, 'repetitions': 3, 'passed': 33, 'log': 'debug_output/manual-merge-r50-tests-a11.log'},
        'helpers': {'passed': 61, 'log': 'debug_output/manual-merge-r50-helpers-combined-a12.log'}
    },
    'visual': {'openedPairs': 20, 'client': [1366,768], 'DPR': 1, 'manifest': 'docs/reviews/qt-manual-merge/comparisons-r50-a05/PAIRS.json',
        'status': 'SCOPED_CONTROLS_REVIEWED; full-state CONTEXT_MISMATCH; export integration delta OPEN; font/icons ACCEPTED_COSMETIC'},
    'desktop': 'docs/reviews/qt-manual-merge/R50-DESKTOP.json',
    'sourceHashes': 'docs/reviews/qt-manual-merge/R50-SOURCE-HASHES.json',
    'remaining': ['Auto Merge and optional layer override excluded from approved scope', 'Grouped job output intentionally unsupported/rejected',
        'Export rejection presentation integration delta requires user implementation review',
        'Native Computer Use runtime os error3; guarded GDI working',
        'Full OEM/arbitrary CAD/full-workspace/Machine/hardware acceptance separate', 'Part correction deferred'],
    'process': desktop['process'], 'viewer': {'status': 'PENDING_FINAL_SMOKE'}
}
write(OUT / 'R50-EVIDENCE.json', evidence)
page = (OUT / 'R50-REVIEW-a05.html').read_text(encoding='utf-8')
page = re.sub(r'const rows=.*?;const sel=', 'const rows='+json.dumps(pairs, ensure_ascii=False).replace('</','<\\/')+';const sel=', page)
page = page.replace('So shell/controls/workflow;', 'Export warning dùng dialog có sẵn: integration delta OPEN trong report. So shell/controls/workflow;')
(OUT / 'R50-REVIEW.html').write_text(page, encoding='utf-8')
print('R50 evidence assembled:725CTest,33focused,61helpers,15baselines,20opened pairs,34opened desktop PNGs; export integration delta OPEN')
