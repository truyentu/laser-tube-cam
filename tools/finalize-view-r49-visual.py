"""One-shot record of the 29 final R49 images actually opened by the reviewer."""
from pathlib import Path
import hashlib
import json

root = Path(__file__).resolve().parents[1]
base = root / 'docs/reviews/qt-view'
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest().upper()
reports = [json.loads((base / f'comparisons-{a}/PAIRS.json').read_text(encoding='utf-8'))
           for a in ('r49c01', 'r49c02')]
assert len(reports[0]['states']) == 26 and len(reports[1]['states']) == 3
assert reports[0]['binarySha256'] == reports[1]['binarySha256'] == sha(Path(reports[0]['binary']))
assert reports[0]['baselineManifestSha256'] == reports[1]['baselineManifestSha256']
out = base / 'comparisons-r49c03'
out.mkdir(exist_ok=False)
result = dict(reports[0])
result['states'] = reports[0]['states'] + reports[1]['states']
assert len({r['state'] for r in result['states']}) == 29
result.update(status='INSPECTED_PASS_SCOPED_UI',
    inputManifests=['comparisons-r49c01/PAIRS.json', 'comparisons-r49c02/PAIRS.json'],
    inspection='All 14 native-size approved/actual pairs and 15 supplementary actual PNGs opened through view_image in this continuation',
    cosmetic='Font/raster/equivalent icons ACCEPTED_COSMETIC per user 2026-11-12',
    captureCorrection='c01 stopped after 26 states: selected records Part feature IDs, not Result selection. c02 validates Result selectionScope separately; product binary unchanged. Failed c01 supplementary capture is retained and excluded.',
    nativeParity='UNVERIFIED; app-owned capture is independent of native desktop transport',
    newManualMergeAuthoringUI='NOT_APPROVED / NOT_BOUND; real producer invoked only by diagnostic fixture',
    finalWindows=reports[1]['finalWindows'])
for row in result['states']:
    assert sha(root / row['actual']) == row['actualSha256']
    for name in ('target', 'pair'):
        if name in row:
            assert sha(root / row[name]) == row[name+'Sha256']
    row.update(imageViewed=True,
        visualStatus='PASS_SCOPED_UI' if 'target' in row else 'PASS_ACTUAL_SUPPORTED_CONTEXT',
        scope='Controls, menu/dialog geometry, state and readable content; actual OCCT projection/fit assessed separately from SVG fixture')
    findings = ['Selected shell/groups/panels retained; no blocking control clipping or overlap observed']
    if 'target' in row:
        findings.append('Exact selected VW-R01-P1 PNG opened beside actual R49')
    else:
        findings.append('Supplementary context has no exact approved geometry fixture; not full-workspace fidelity acceptance')
    if row['state'].startswith('pseudo-'):
        findings.append('Real Merge first two of three occurrences: scope Selected 2 / 6; internal serials 2/3 selected, third occurrence excluded; technical MP-05 enabled-state delta')
    if row['state'] == 'pseudo-advanced':
        findings.append('Pseudo checkbox + All size shows Matched 2 / Selected 2; eight layer controls and Confirm/Cancel remain readable')
    if row['state'] in ('result', 'result-paths', 'rect-result', 'pseudo-selected', 'pseudo-select', 'pseudo-advanced'):
        findings.append('Actual used-part entry markers above placement/playback; illustrative remnant continues beyond viewport as explicitly captioned')
    if row['state'].startswith('measure-'):
        findings.append('Prompt/tooltip/line/readout remain readable; injected known-mm points are visual diagnostics, real OCCT picking is independently regression-tested')
    row['findings'] = findings
(out / 'PAIRS.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
print(out / 'PAIRS.json')
