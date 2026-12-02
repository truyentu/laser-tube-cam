"""Capture three real Qt states sequentially and assemble read-only comparison evidence.

One-shot selected attempt names; refuses existing capture/report outputs.
Does not freeze approvals or modify approved files.
"""
from pathlib import Path
import datetime, hashlib, html, json, subprocess, sys
from PIL import Image

root = Path(__file__).resolve().parent.parent
output = root/'docs/reviews/qt-workspace-r02'
output.mkdir(exist_ok=True)
selected = output/'EVIDENCE.json'
if selected.exists():
    raise SystemExit('Selected evidence already exists; choose a new revision, never overwrite it')
node = Path('C:/Program Files/nodejs/node.exe')
exe = root/'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r02.exe'
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest()
binary_hash = sha(exe)
baseline = root/'docs/approved/TK-LAYERS-008/SL-R02-P1'
records = []
for state in ['empty','part','result']:
    attempt = 'final-r01-'+state
    capture = subprocess.run([sys.executable,str(root/'tools/capture-qt-workspace.py'),attempt,'--state',state],cwd=root,capture_output=True,text=True)
    if capture.returncode:
        raise SystemExit(capture.stdout+capture.stderr)
    folder = root/'debug_output/qt-workspace-r02'/attempt
    check = subprocess.run([str(node),str(root/'tools/check-qt-workspace.mjs'),str(folder)],cwd=root,capture_output=True,text=True)
    checks = json.loads((folder/'SHELL-CHECKS.json').read_text(encoding='utf8'))
    run = json.loads((folder/'RUN.json').read_text(encoding='utf8'))
    if check.returncode or run['sha256']!=binary_hash or sha(exe)!=binary_hash:
        raise SystemExit('Failed shell check or executable changed during capture: '+attempt+'\n'+check.stdout)
    image_path=folder/'client.png'
    with Image.open(image_path) as im:
        if im.size!=(1366,768):raise SystemExit('Wrong capture dimensions')
    # SL-result is the editor OPEN in result context, not a closed workspace.
    # Use SL-workspace only for shell comparison; never imply exact state parity.
    reference=baseline/'qa/screens-r02/workspace.png'
    records.append({'state':state,'attempt':attempt,'actual':image_path.relative_to(root).as_posix(),
                    'actual_sha256':sha(image_path),'reference':reference.relative_to(root).as_posix(),
                    'reference_sha256':sha(reference),'run':run,'checks_passed':len(checks['checks']),
                    'geometry_status':checks['status'],'visual_status':'AWAITING_IMAGE_INSPECTION',
                    'full_state':'CONTEXT_MISMATCH','fixture':'Empty normal document; opt-in rows/OCCT tube only for part/result, no solver or document edits'})
report={'created_at':datetime.datetime.now(datetime.timezone.utc).isoformat(),
        'baseline_id':'TK-LAYERS-008-SL-R02-P1','baseline_sha256':sha(baseline/'BASELINE.json'),
        'executable':exe.relative_to(root).as_posix(),'executable_sha256':binary_hash,
        'method':'App-owned QWidget::grab + actual OCCT ToPixMap + Qt child overlays; no native frame/desktop occlusion',
        'visual_gate':'AWAITING_IMAGE_INSPECTION','states':records}
selected.write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
sections=[]
for record in records:
    actual='../../../'+record['actual']; reference='../../../'+record['reference']
    sections.append(f'''<section id="{record['state']}"><h2>{record['state'].title()} · shell geometry {record['geometry_status']} · full state CONTEXT_MISMATCH</h2>
<p>Actual Qt client 1366×768 / DPR1. Part/result rows are an opt-in presentation fixture. Real OCCT scene differs from the reviewed schematic. Empty startup has no exact approved state.</p>
<div class="pair"><figure><figcaption>Selected R02 reference</figcaption><a href="{reference}"><img src="{reference}" alt="Approved R02 reference"></a></figure><figure><figcaption>Actual Qt build</figcaption><a href="{actual}"><img src="{actual}" alt="Actual Qt {record['state']} capture"></a></figure></div>
<details><summary>Overlay at original client coordinates</summary><label>Qt opacity <input type="range" min="0" max="100" value="50" oninput="this.closest('details').querySelector('.actual').style.opacity=this.value/100"></label><div class="scroll"><div class="overlay"><img src="{reference}" alt="Reference"><img class="actual" src="{actual}" alt="Actual overlay"></div></div></details></section>''')
page='''<!doctype html><html lang="vi"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>R02 → Qt workspace comparison</title><style>
*{box-sizing:border-box}body{margin:0;padding:22px;font:14px 'Segoe UI',sans-serif;color:#243746;background:#eef2f5}h1{font-size:24px}h2{font-size:18px}nav{display:flex;gap:18px}section{margin:24px 0;padding:18px;background:white;border:1px solid #bdcbd5}.pair{display:grid;grid-template-columns:1fr 1fr;gap:14px}figure{margin:0;min-width:0}figcaption{padding:7px;background:#dce6ee}figure img{display:block;width:100%;height:auto}details{margin-top:16px}.scroll{overflow:auto;margin-top:10px}.overlay{position:relative;width:1366px;height:768px}.overlay img{position:absolute;width:1366px;height:768px;left:0;top:0}.actual{opacity:.5}a{color:#126c98}p{line-height:1.6}code{word-break:break-all}@media(max-width:900px){.pair{grid-template-columns:1fr}}
</style><h1>R02 đã duyệt → Qt thực tế</h1><p>So sánh ảnh thật của project Qt hiện có. Đây là evidence implementation; không thay approval registry và không xác nhận model/CAM/LTCP đã hoàn tất.</p><nav><a href="#empty">Empty</a><a href="#part">Part</a><a href="#result">Result</a><a href="FINDINGS.md">Findings</a><a href="EVIDENCE.json">Provenance / hashes</a></nav>'''+''.join(sections)+'</html>'
(output/'REVIEW.html').write_text(page,encoding='utf8')
print(json.dumps({'status':'CAPTURED_IMAGE_INSPECTION_REQUIRED','binary_sha256':binary_hash,
                  'states':[{'state':r['state'],'checks':r['checks_passed'],'status':r['geometry_status']} for r in records]},indent=2))
