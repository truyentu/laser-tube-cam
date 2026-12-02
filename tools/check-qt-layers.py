"""Review actual app-owned Qt captures; geometry checks are not visual approval."""
import argparse, hashlib, html, json, pathlib

p = argparse.ArgumentParser()
p.add_argument('prefix')
p.add_argument('--out', required=True)
a = p.parse_args()
root = pathlib.Path(__file__).resolve().parent.parent
out = (root / a.out).resolve()
if not out.is_relative_to(root / 'docs/reviews'):
    raise SystemExit('Evidence belongs under docs/reviews')
out.mkdir(parents=True, exist_ok=True)
baseline = root / 'docs/approved/TK-LAYERS-008/SL-R02-P1'
states = ['editor','invalid','engrave','assign','all','mixed','no-selection',
          'metadata','suggestions','intent','stale','result']
checks, pairs = [], []
def sha(path): return hashlib.sha256(path.read_bytes()).hexdigest()
def link(path):
    import os
    return pathlib.Path(os.path.relpath(path,out)).as_posix()
for state in states:
    directory = root / ('debug_output/qt-workspace-r02/'+a.prefix+'-'+state)
    report = json.loads((directory/'layout.json').read_text(encoding='utf8'))
    run = json.loads((directory/'RUN.json').read_text(encoding='utf8'))
    reference = baseline / ('qa/screens-r02/'+state+'.png')
    actual = directory/'client.png'
    expected = [360,135,646,502] if state in ['assign','all','mixed','no-selection'] else [191,54,984,665]
    modal = report.get('dialogs',[])
    rect = modal[0]['rect'] if modal else None
    check = {'state':state,'client':report['capture']['width']==1366 and report['capture']['height']==768,
             'process':run.get('exit_code')==0,'dialog':state=='stale' or
             bool(rect and [rect[k] for k in ['x','y','width','height']]==expected),
             'visual':'REQUIRES_IMAGE_INSPECTION','fullState':'CONTEXT_MISMATCH',
             'reference':link(reference),'reference_sha256':sha(reference),
             'actual':link(actual),'actual_sha256':sha(actual),'executable_sha256':run['sha256'],
             'model':report.get('layerModel',{}),'dialogs':modal}
    context = next((w for w in report['namedWidgets'] if w['name']=='currentContext'),None)
    check['library_layout'] = bool(context and context['rect']['y']==452 and context['rect']['height']==261)
    checks.append(check)
    pairs.append('<article><h2>'+html.escape(state)+'</h2><p>Approved target / actual Qt. '
                 'Real CAD scene and fixture context differ; inspect dialog and inherited shell separately.</p>'
                 '<div class="pair"><a href="'+link(reference)+'"><img src="'+link(reference)+'"></a>'
                 '<a href="'+link(actual)+'"><img src="'+link(actual)+'"></a></div></article>')
result={'scope':'Actual QWidget + OCCT framebuffer + actual WindowModal QDialog grabs; '
                'OS occlusion/native frame excluded. Seeded core model fixture, no solver.',
        'baseline':'TK-LAYERS-008-SL-R02-P1','baseline_sha256':sha(baseline/'BASELINE.json'),
        'status':'PASS' if all(c['client'] and c['process'] and c['dialog'] and c['library_layout'] for c in checks) else 'FAIL',
        'checks':checks}
(out/'CAPTURE-CHECKS.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf8')
(out/'REVIEW.html').write_text('<!doctype html><meta charset="utf-8"><title>Qt layers comparison</title>'
    '<style>body{font:14px Segoe UI;background:#e8edf1;color:#234;margin:20px}'
    '.pair{display:flex;gap:10px;overflow:auto}.pair img{width:683px;height:384px}'
    'article{background:white;padding:16px;margin-bottom:20px}h2{margin:0}</style>'
    '<h1>Settings / Layers - actual Qt comparison</h1>'
    '<p>Click an image for original 1366 x 768. Build/tests and geometry do not establish visual fidelity. '
    'See FINDINGS.md for inspected outcomes and remaining gates.</p>'+''.join(pairs),encoding='utf8')
print(json.dumps({'status':result['status'],'states':len(checks),'output':str(out)}))
raise SystemExit(0 if result['status']=='PASS' else 1)
