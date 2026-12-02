"""Sequential real-source R02 captures; no desktop input or approval mutation."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys

p=argparse.ArgumentParser()
p.add_argument('--attempt',required=True)
args=p.parse_args()
if not args.attempt.isalnum():
    p.error('Use an alphanumeric unique attempt')
root=Path(__file__).resolve().parents[1]
baseline=root/'docs/approved/QT-CRAFT-VIEWPORT-011/CV-R02-P1'
sha=lambda f:hashlib.sha256(f.read_bytes()).hexdigest().upper()
assert sha(baseline/'BASELINE.json')=='9069E1A76657E2E26A344B999F1F8384CA57690BE0E20EADCDA917DF9F287FE5'
data=json.loads((baseline/'REVIEW_DATA.json').read_text(encoding='utf-8'))
assert len(data['variants'])==18
exe=root/'out/build/windows-cam/bin/Debug/laser-tube-cam-ui-r46.exe'
binary_sha=sha(exe)
output=root/'debug_output'/('craft-viewport-r46-'+args.attempt+'.json')
assert not output.exists(),'Use a new attempt'
report={'status':'RUNNING','binary':str(exe),'binarySha256':binary_sha,
        'baseline':'QT-CRAFT-VIEWPORT-011/CV-R02-P1','states':[]}
states=['error','error-dismissed']+[v['state'] for v in data['variants'] if v['state'] not in ('error','error-dismissed')]
for state in states:
    assert sha(exe)==binary_sha,'Executable changed during capture'
    attempt='cv46-'+state+'-'+args.attempt
    run_path=root/'debug_output/qt-workspace-r02'/attempt/'RUN.json'
    log=root/'debug_output'/('craft-viewport-'+attempt+'.log')
    with log.open('x',encoding='utf-8') as stream:
        run=subprocess.run([sys.executable,str(root/'tools/capture-qt-workspace.py'),attempt,
                            '--state','cv-'+state,'--review-build','r46'],cwd=root,
                           stdout=stream,stderr=subprocess.STDOUT)
    if run.returncode!=0:
        report['status']='FAIL';report['failedState']=state
        output.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
        raise RuntimeError('Capture failed: '+state+'; '+str(log))
    receipt=json.loads(run_path.read_text(encoding='utf-8'))
    assert receipt['sha256'].upper()==binary_sha
    assert receipt['client']==[1366,768] and receipt['DPR']==1
    actual=receipt['craftViewport']
    layout=json.loads((run_path.parent/'layout.json').read_text(encoding='utf-8'))
    assert layout['capture']['devicePixelRatio']==1
    assert layout['resultsHeaders']==['Name','Repeats','Parts / stock','Stock mm','Remnant mm','Utilization','Lock']
    assert actual['resultContext']==(state=='result')
    if state in ('raw','stale','result','empty'):
        assert not actual['sceneAvailable']
        assert actual['viewer']['wireCount']==0 and not actual['viewer'].get('starts')
    else:
        assert actual['sceneAvailable'] and actual['viewer']['wireCount']>0
    if state in ('lead-line','lead-arc','comp','layers','stale','error','error-dismissed','display-menu'):
        assert layout['fixtureState']['diameterMm']==50 and layout['fixtureState']['lengthMm']==200
        contours=actual['parts'][0]['contours']
        assert len(contours)==2 and [x['kind'] for x in contours]==['hole','mark']
        assert [x['layer'] for x in contours]==(['layer-01','layer-01'] if state=='stale' else ['layer-02','layer-08'])
    if state=='layers':
        assert actual['selected']==['1']
        serials=actual['viewer']['serials']
        assert len(serials)==2 and all(s['visible'] for s in serials)
        assert serials[0]['style']!=serials[1]['style'],'Selected serial must be differentiated'
    if state=='transformed':
        assert len(actual['parts'][0]['contours'])==2
        assert all(c['kind']=='hole' and c['layer']=='layer-02' for c in actual['parts'][0]['contours'])
    if state in ('workspace','result'):
        assert layout['fixtureState']['diameterMm']==100 and layout['fixtureState']['lengthMm']==100
        rows=layout['layerModel']['results']
        assert len(rows)==2 and [x['placements'] for x in rows]==[1,2]
        assert [x['locked'] for x in rows]==[True,False]
        assert [x['stock']['remnantMm'] for x in rows]==[5900,5798]
    if state in ('error','error-dismissed'):
        subprocess.run([sys.executable,str(root/'tools/check-craft-viewport-error.py'),str(run_path)],cwd=root,check=True)
    report['states'].append({'state':state,'run':run_path.relative_to(root).as_posix(),
                              'pid':receipt['pid'],'exitCode':receipt['exit_code'],
                              'imageViewed':False})
    output.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(state+': capture PASS; visual inspection pending',flush=True)
report['status']='CAPTURED_VISUAL_INSPECTION_REQUIRED'
output.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
print(str(output),flush=True)
