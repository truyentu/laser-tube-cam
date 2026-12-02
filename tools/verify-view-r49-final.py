"""Read-only final R49 provenance/checkpoint verification; creates only its receipt."""
from pathlib import Path
import hashlib
import json
import re

root=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest().upper()
read=lambda p:json.loads(p.read_bytes().decode('utf-16' if p.read_bytes().startswith(b'\xff\xfe') else 'utf-8-sig'))
review=root/'docs/reviews/qt-view'
e=read(review/'R49-EVIDENCE.json')
assert sha(root/e['binary']['path'])==e['binary']['sha256']
assert e['tests']['ctest']['total']==714 and not e['fullEndToEndManualMergeUiComplete']
assert e['viewer']['checks']==30 and read(root/e['viewer']['report'])['status']=='PASS'
for r in read(review/'R49-SOURCE-HASHES.json'):assert sha(root/r['path'])==r['sha256']
p=read(review/'comparisons-r49c03/PAIRS.json')
assert len(p['states'])==29
for r in p['states']:
    assert r['imageViewed'] and r['projectInvariant'] and r['processExited']
    for k in ('actual','target','pair'):
        if k in r:assert sha(root/r[k])==r[k+'Sha256']
d=read(review/'R49-DESKTOP.json')
assert d['normalClose']['processExited'] and len(d['images'])==14
for r in d['images']:assert r['opened'] and sha(root/r['path'])==r['sha256']
assert sha(root/'docs/reviews/qt-view/PSEUDO-MERGE-CONTRACT.md')=='0FC3E0EF61EE683D87972DCFBF982773A0EFDAEC1B4F50FFE73BC0CA5DEA196F'
assert sha(root/'docs/approved/VIEW-PSEUDO-MP/MP-R01/BASELINE.json')=='9783729203F01ECF6ADFA702B8D04917F3FB6EB78963767D6B26A6433DA4E7A4'
assert sha(root/'docs/approved/VIEW-PSEUDO-MP/MP-R01/CONTRACT.md')=='0FC3E0EF61EE683D87972DCFBF982773A0EFDAEC1B4F50FFE73BC0CA5DEA196F'
assert sha(root/'docs/approved/TK-VIEW-012/VW-R01-P1/BASELINE.json')==p['baselineManifestSha256']
linked=['docs/reviews/qt-view/R49-REVIEW.md','docs/reviews/qt-view/R49-VERIFICATION.md','docs/ui-inspire/CURRENT.md']
links=0
for relative in linked:
    file=root/relative
    for target in re.findall(r'\]\(([^)]+)\)',file.read_text(encoding='utf-8')):
        if target.startswith(('https:','http:','#')):continue
        assert (file.parent/target.split('#')[0]).resolve().exists(),(relative,target)
        links+=1
for name in ('docs/PROJECT_STATUS.md','docs/QT_CAPABILITY_STATUS.md','docs/ui-inspire/CURRENT.md'):
    text=(root/name).read_text(encoding='utf-8')[:3500]
    assert e['binary']['sha256'] in text and '714/714' in text
report={'status':'PASS','binarySha256':e['binary']['sha256'],'actualImages':29,'desktopImages':14,
        'sourceHashes':len(read(review/'R49-SOURCE-HASHES.json')),'checkedLocalLinks':links,
        'technicalContractFrozenBytes':'PASS','selectedBaselineBytes':'PASS',
        'authoringUi':'OPEN; no new exact package/approval/binding',
        'boundary':'Read-only provenance/links/status check; no new build/test/app run'}
with (root/'debug_output/view-pseudo-r49-final-verification.json').open('x',encoding='utf-8') as f:json.dump(report,f,indent=2)
print(json.dumps(report,indent=2))
