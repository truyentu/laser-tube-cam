"""Build a read-only review page from fixed-build capture receipts; no approval."""
import argparse
import json
from pathlib import Path

p=argparse.ArgumentParser()
p.add_argument('--attempt',required=True)
p.add_argument('--build',choices=['r48','r49'],default='r48')
args=p.parse_args()
if not args.attempt.isalnum():
    p.error('Use the exact alphanumeric QA attempt')
root=Path(__file__).resolve().parents[1]
directory=root/'docs/reviews/qt-view'
report=json.loads((directory/('comparisons-'+args.attempt)/'PAIRS.json').read_text(encoding='utf-8'))
assert report['binary'].endswith('laser-tube-cam-ui-'+args.build+'.exe')
rows=[{k:v for k,v in row.items() if k in ('state','actual','pair','target','visualStatus')} for row in report['states']]
data=json.dumps(rows,ensure_ascii=False).replace('<','\\u003c')
page='''<!doctype html><html lang="vi"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Qt R48 · View function audit</title>
<style>body{margin:20px;font:15px Segoe UI,Arial;background:#eef2f5;color:#233547}p{line-height:1.55;max-width:1250px}a{color:#12618b}nav{display:flex;gap:18px;flex-wrap:wrap;margin:16px 0}select,button{font:inherit;padding:8px}img{display:block;max-width:100%;height:auto;border:1px solid #adb9c1;margin-top:12px}code{overflow-wrap:anywhere}</style>
<h1>Qt R48 · Select / Display / View / Measure</h1>
<p>Đối chiếu actual Qt với exact approved VW-R01-P1: <b>approved bên trái, Qt bên phải</b>.
Ảnh bổ sung chỉ có Qt, giữ client1366×768/DPR1. Font/icon tương đương ACCEPTED_COSMETIC.
Geometry OCCT được kiểm riêng với SVG minh họa.</p>
<p><b>Full group chưa hoàn tất:</b> Pseudo cần Merge producer/classification thật.
Similar, Section, raw entry markers, Travel và placed Result CAM đã có implementation;
xem kết quả QA và điều kiện dữ liệu ở bảng từng nút. Không có approval mới hay native/Machine acceptance.</p>
<nav><a href="R48-REVIEW.md">Kết quả / giới hạn</a><a href="FUNCTION-MATRIX-R02.md">Từng nút / manual / test</a>
<a href="R48-EVIDENCE.json">Evidence / hash</a><a href="../../ui-reference/tubekit/VIEW-COMPLETE-R01-source/SOURCE-STUDY.md">TubeKit source</a></nav>
<p>Executable SHA256 <code>__HASH__</code></p>
<label>State <select id="state"></select></label> <button id="previous">←</button> <button id="next">→</button>
<p id="note"></p><nav><a id="original">Mở ảnh gốc</a><a id="actual">Actual Qt</a><a id="target">Approved PNG</a></nav>
<img id="comparison" alt="Actual Qt và approved theo state">
<script>const rows=__DATA__;const sel=document.querySelector('#state');
for(const row of rows){const o=document.createElement('option');o.textContent=row.state;o.value=row.state;sel.append(o)}
function show(){const r=rows[sel.selectedIndex];const path='../../../';
const image=path+(r.pair||r.actual);document.querySelector('#comparison').src=image;
document.querySelector('#original').href=image;document.querySelector('#actual').href=path+r.actual;
const target=document.querySelector('#target');target.hidden=!r.target;target.href=r.target?path+r.target:'';
document.querySelector('#note').textContent=(r.pair?'Approved ↔ actual Qt':'Actual Qt bổ sung; không có exact approved fixture')+' · '+r.state+' · '+r.visualStatus;
history.replaceState(null,'','#'+r.state)}sel.onchange=show;
for(const [id,delta]of[['previous',-1],['next',1]])document.querySelector('#'+id).onclick=()=>{sel.selectedIndex=(sel.selectedIndex+delta+rows.length)%rows.length;show()};
const initial=rows.findIndex(r=>r.state===location.hash.slice(1));sel.selectedIndex=initial>=0?initial:0;show();</script></html>'''
if args.build=='r49':
    page=page.replace('R48','R49')
    page=page.replace('<b>Full group chưa hoàn tất:</b> Pseudo cần Merge producer/classification thật.',
        '<b>Pseudo Select/Advanced đã nối producer Merge thật.</b> Màn tạo Manual Merge mới chưa có gói UI được duyệt và chưa được đưa vào Qt; workflow authoring qua UI vẫn OPEN.')
dest=directory/(args.build.upper()+'-REVIEW.html')
with dest.open('x',encoding='utf-8') as stream:
    stream.write(page.replace('__HASH__',report['binarySha256']).replace('__DATA__',data))
print(dest)
