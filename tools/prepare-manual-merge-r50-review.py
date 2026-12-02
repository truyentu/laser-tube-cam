"""Create unscaled comparison evidence. Does not grant visual acceptance."""
from pathlib import Path
import hashlib
import html
import json
import sys
from PIL import Image

root = Path(__file__).resolve().parents[1]
attempt = sys.argv[1]
assert attempt.isalnum()
qa = json.loads((root / f'debug_output/manual-merge-r50-{attempt}/QA.json').read_text(encoding='utf-8'))
assert qa['status'] == 'CAPTURED' and len(qa['captures']) == 20
out = root / f'docs/reviews/qt-manual-merge/comparisons-r50-{attempt}'
out.mkdir(exist_ok=False)
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest().upper()
rows = []
for capture in qa['captures']:
    target, actual = root / capture['baseline'], root / capture['actual']
    assert sha(target) == capture['baselineSha256'] and sha(actual) == capture['sha256']
    pair = Image.new('RGB', (2732, 768))
    for offset, filename in [(0, target), (1366, actual)]:
        with Image.open(filename) as original:
            assert original.size == (1366, 768)
            pair.paste(original.convert('RGB'), (offset, 0))
    path = out / f'{capture["state"]}.png'
    pair.save(path)
    rows.append(dict(state=capture['state'], actual=capture['actual'],
                     target=capture['baseline'], pair=path.relative_to(root).as_posix(),
                     actualSha256=sha(actual), targetSha256=sha(target), pairSha256=sha(path),
                     visual='UNVERIFIED', fixture='Actual OCCT vs schematic SVG; full scene CONTEXT_MISMATCH'))
(out / 'PAIRS.json').write_text(json.dumps(rows, indent=2)+'\n', encoding='utf-8')
data = json.dumps(rows, ensure_ascii=False).replace('</', '<\\/')
page = '''<!doctype html><html lang="vi"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Qt R50 · Manual Merge</title>
<style>body{margin:20px;font:15px Segoe UI,Arial;background:#eef2f5;color:#233547}p{line-height:1.55;max-width:1200px}a{color:#12618b}nav{display:flex;gap:18px;flex-wrap:wrap;margin:16px 0}select,button{font:inherit;padding:8px}img{display:block;max-width:100%;height:auto;border:1px solid #adb9c1;margin-top:12px}code{overflow-wrap:anywhere}</style>
<h1>Qt R50 · Nest Manual Merge → View Pseudo</h1>
<p>Exact MM-R02-P2 đã APPROVED/FROZEN:20states/MM-01…06. Approved bên trái, actual Qt bên phải; mỗi ảnh gốc1366×768/DPR1, không scale trong pair. So shell/controls/workflow; geometry OCCT và dữ liệu controller khác fixture SVG. Font/icon tương đương ACCEPTED_COSMETIC.</p>
<nav><a href="R50-REVIEW.md">Kết quả / giới hạn</a><a href="R50-EVIDENCE.json">Evidence / hash</a><a href="../../approved/TK-MERGE-014/MM-R02-P2/BASELINE.json">Selected baseline</a><a href="../qt-view/FUNCTION-MATRIX-R02.md">Từng nút View</a></nav>
<p>Executable SHA256 <code>BINARY_HASH</code></p>
<label>State <select id="state"></select></label> <button id="previous">←</button> <button id="next">→</button>
<p id="note"></p><nav><a id="original">Mở pair gốc</a><a id="actual">Actual Qt</a><a id="target">Approved PNG</a></nav>
<img id="comparison" alt="Approved và actual Qt theo state">
<script>const rows=ROW_DATA;const sel=document.querySelector('#state');
for(const row of rows){const o=document.createElement('option');o.textContent=row.state;o.value=row.state;sel.append(o)}
function show(){const r=rows[sel.selectedIndex],prefix='../../../';
document.querySelector('#comparison').src=prefix+r.pair;document.querySelector('#original').href=prefix+r.pair;
document.querySelector('#actual').href=prefix+r.actual;document.querySelector('#target').href=prefix+r.target;
document.querySelector('#note').textContent=r.state+' · '+r.visual+' · '+r.fixture;
history.replaceState(null,'','#'+r.state)}sel.onchange=show;
for(const [id,delta]of[['previous',-1],['next',1]])document.querySelector('#'+id).onclick=()=>{sel.selectedIndex=(sel.selectedIndex+delta+rows.length)%rows.length;show()};
const initial=rows.findIndex(r=>r.state===location.hash.slice(1));sel.selectedIndex=initial>=0?initial:0;show();</script></html>
'''.replace('BINARY_HASH', html.escape(qa['sha256'])).replace('ROW_DATA', data)
(out.parent / f'R50-REVIEW-{attempt}.html').write_text(page, encoding='utf-8')
print(json.dumps({'pairs': len(rows), 'directory': str(out)}, indent=2))
