"""Exclusive actual Qt capture matrix. Integrity/behavior is separate from visual review."""
from pathlib import Path
import hashlib
import json
import subprocess
import sys

ROOT=Path(__file__).resolve().parents[1]
STATES=['workspace','merge-menu','mode-empty','first-selected','range-selected','context-menu',
        'invalid-range','locked','stale','empty-result','part-context','late-token','cancel',
        'merged','pseudo-selected','advanced-pseudo','already-merged','undo','redo','export-blocked']
attempt=sys.argv[1]
states=sys.argv[2:] or STATES
assert all(s in STATES for s in states)
out=ROOT/f'debug_output/manual-merge-r50-{attempt}'
out.mkdir(exist_ok=False)
exe=ROOT/'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r50.exe'
baseline=ROOT/'docs/approved/TK-MERGE-014/MM-R02-P2'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest().upper()
report={'executable':str(exe),'sha256':sha(exe),'baseline':'MM-R02-P2',
        'baselineManifestSha256':sha(baseline/'BASELINE.json'),'captures':[],
        'visual':'UNVERIFIED until originals opened','nativeParity':'NOT_CLAIMED'}
for state in states:
    name=f'mm-r50-{attempt}-{state}'
    result=subprocess.run([sys.executable,str(ROOT/'tools/capture-qt-workspace.py'),name,
        '--state','mm-'+state,'--review-build','r50'],cwd=ROOT,capture_output=True,text=True)
    (out/f'{state}.log').write_text(result.stdout+result.stderr,encoding='utf-8')
    if result.returncode:
        report['failure']={'state':state,'returncode':result.returncode}
        break
    d=ROOT/'debug_output/qt-workspace-r02'/name
    layout=json.loads((d/'layout.json').read_text(encoding='utf-8'))
    receipt=json.loads((d/'manual-merge.json').read_text(encoding='utf-8'))
    assert receipt['seed']['success'] and layout['capture']['width']==1366 and layout['capture']['height']==768
    assert layout['capture']['devicePixelRatio']==1 and layout['capture']['occtFramebuffer']
    assert sha(exe)==report['sha256'], 'Binary changed during QA'
    report['captures'].append({'state':state,'actual':str((d/'client.png').relative_to(ROOT)),
        'sha256':sha(d/'client.png'),'baseline':str((baseline/'qa-a03'/f'{state}.png').relative_to(ROOT)),
        'baselineSha256':sha(baseline/'qa-a03'/f'{state}.png'),'receipt':receipt,
        'visual':'UNVERIFIED'})
    print(f'{state}: captured; mode={receipt["mode"]}, range={len(receipt["range"])}',flush=True)
report['status']='CAPTURED' if len(report['captures'])==len(states) else 'FAILED'
(out/'QA.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n',encoding='utf-8')
raise SystemExit(0 if report['status']=='CAPTURED' else 1)
