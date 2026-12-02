"""One-shot pending-review publication. Never grants approval or edits snapshots."""
from pathlib import Path
import hashlib,json,re
R=Path(__file__).resolve().parents[1]
reg=R/'docs/APPROVALS.md';text=reg.read_text(encoding='utf-8')
m=re.search(r'<!-- APPROVAL_REGISTRY -->\s*```json\s*([\s\S]*?)\s*```',text)
r=json.loads(m[1]);sid='TK-PART-CORRECTION-013'
assert not any(x['id']==sid for x in r['screens']),'Already published: inspect before editing'
p='drafts/tubekit-part-correction/R01/review/PC-R01-P1'
v=json.loads((R/'debug_output/part-correction-r01-package-a02/VERIFY.json').read_text())
assert v['status']=='PASS' and len(v['checks'])==38
assert hashlib.sha256((R/'docs'/p/'REVIEW_SNAPSHOT.json').read_bytes()).hexdigest().upper()==v['snapshotSha256']
r['screens'].append({'id':sid,'name':'Part correction · Section / Curve / Collision','layout':'NOT_REVIEWED','functions':'NOT_REVIEWED','draft':p+'/REVIEW.html','draft_review':'NOT_REVIEWED','unreviewed_function_ids':[f'PC-{i:02}' for i in range(1,15)]})
block='<!-- APPROVAL_REGISTRY -->\n```json\n'+json.dumps(r,ensure_ascii=False,indent=2)+'\n```'
text=text[:m.start()]+block+text[m.end():]
row='| TK-PART-CORRECTION-013 | Part correction · Section / Curve / Collision | NOT_REVIEWED | NOT_REVIEWED | — |\n'
text=text.replace('<!-- INSPIRE_TABLE_END -->',row+'<!-- INSPIRE_TABLE_END -->')
reg.write_text(text,encoding='utf-8')

latest='''## Latest — Part correction PC-R01-P1 REVIEW_READY; Qt R47 unchanged

2026-11-15, Asia/Bangkok. Authorized Part correction Inspire completed through
exact review packaging: [PC-R01-P1](drafts/tubekit-part-correction/R01/review/PC-R01-P1/REVIEW.html),
27states /14contracts PC-01…14, **NOT_REVIEWED**. Section4/Curve8/Collision2 and
destination forms/modes retain selected VW shell. Source manual51–62 text+12PNG
and31native PNG intake; all27target PNGs inspected. Fresh155/155 browser checks;
final27images equal opened bytes. Exact-package38/38 smoke,199artifacts/5references
and14selected baselines PASS. Two package PNGs and settled live iframe opened.
[Handoff](HANDOFF-PART-CORRECTION-R01.md),
[QA](../debug_output/part-correction-r01-package-a02/VERIFY.json).
Snapshot SHA256 `6B939257C83E69E16353BFA8B2A63D9231A6E9BB9CC6899A8EF477378D1BFF5F`.

No Qt/source edit/build/CTest or new desktop input; R47 hash/capabilities unchanged.
QT-G07 references pending design only. Geometry/topology/font/surface/segmented
path/vector/head-envelope/collision producers remain OPEN; HTML stages intent.
Eligible live rotation and source mutation/persistence untested; native transport
UNVERIFIED. Full workspace/native/Machine/hardware and user implementation
acceptance are separate. Existing approved/prepared bytes preserved.

Package-harness iframe failure diagnosed as file-origin parent-access restriction;
real child editor was ready. Test now reads child frame via CDP, no browser
security change. No agent QA browser/Qt process, job/modal/pending input remains.
Fresh inventory retains user TubeKit19852 / R46preview16104 untouched. No delete,
install, provider/skill change or delegation. Next: user review exact UI/contracts;
after explicit decision, freeze then Qt/producer plan. CURRENT synchronized.

'''
status=R/'docs/PROJECT_STATUS.md';s=status.read_text(encoding='utf-8');assert 'PC-R01-P1 REVIEW_READY' not in s
s=s.replace('# Project Status - laser_asking\n\n','# Project Status - laser_asking\n\n'+latest,1);status.write_text(s,encoding='utf-8')
cap=R/'docs/QT_CAPABILITY_STATUS.md';s=cap.read_text(encoding='utf-8')
intro='''## Latest — Part correction design ready; no Qt capability change

2026-11-15: [PC-R01-P1](drafts/tubekit-part-correction/R01/review/PC-R01-P1/REVIEW.html)
is REVIEW_READY / NOT_REVIEWED:27states/14contracts,155browser checks and38exact
package smoke checks PASS;27final images equal opened bytes,199artifacts/5sources
and14selected baselines verified. [Handoff](HANDOFF-PART-CORRECTION-R01.md).
No Qt code/build/CTest/launch/input; R47 remains current final product at hash
`816378FA6DA28E4EF6330D4475B311893BEF3D588C704C4AAC86B6E0A6686CFA`.
QT-G07 pending design does not supply geometry/collision producers or authorize
Qt implementation. QT-W01/QT-G10 and all existing implementation gaps unchanged.

'''
s=s.replace('\n\n','\n\n'+intro,1)
old='| QT-G07 — Advanced authoring/Craft | CHƯA TRIỂN KHAI trong milestone này: Draw/holes/arrays và các công nghệ nâng cao cần chọn scope riêng | Chọn nhu cầu, source/contract/review rồi plan; không suy từ basic UI approval |'
new='| QT-G07 — Advanced authoring/Craft | CHƯA TRIỂN KHAI: Part correction PC-R01-P1 REVIEW_READY / NOT_REVIEWED,27states/14contracts; HTML intent only | Duyệt exact UI/contracts rồi plan Qt/geometry/vector/collision producers. Draw/holes/arrays ngoài scope vẫn cần source/contract riêng; không suy từ basic approval | [Handoff/QA](HANDOFF-PART-CORRECTION-R01.md) |'
assert old in s;s=s.replace(old,new);cap.write_text(s,encoding='utf-8')

current='''# UI Inspire — checkpoint hiện hành

Updated: **2026-11-15, Asia/Bangkok**.

## Part correction — PC-R01-P1 REVIEW_READY / NOT_REVIEWED

User authorized proceeding with Part correction Inspire. Design packaging complete;
no design/Qt approval inferred. [Exact viewer](../drafts/tubekit-part-correction/R01/review/PC-R01-P1/REVIEW.html),
[SPEC](../drafts/tubekit-part-correction/R01/review/PC-R01-P1/SPEC.md),
[handoff](../HANDOFF-PART-CORRECTION-R01.md), [registry](../APPROVALS.md).
27states /14contracts PC-01…14; Section4 / Curve8 / Collision2 menus/destinations.
Selected VW-R01-P1 shell,8layers,English1366×768/DPR1. Seven assets identical;
declared irregular fixture delta only. All27target PNGs opened; fresh155checks
PASS and final27images equal opened a02bytes. Exact-package38checks PASS;
199artifacts/5references verified plus14selected baseline integrity PASS.
Snapshot SHA256 `6B939257C83E69E16353BFA8B2A63D9231A6E9BB9CC6899A8EF477378D1BFF5F`.
[Final QA](../../debug_output/part-correction-r01-package-a02/VERIFY.json).

Source: [manual51–62 + native dossier](../ui-reference/tubekit/PART-CORRECTION-R01-source/SOURCE-STUDY.md).
Prior text+12manual PNG/31native PNG survey retained. Current continuation reopened
selected sources, completed target/package visual QA; no new TubeKit/Qt input.
Native transport UNVERIFIED; prior exact-app GDI source worked. Eligible rotation
uses manual53. Geometry/collision/data producers remain OPEN; demo is local intent.
Font/equivalent icons ACCEPTED_COSMETIC; full OEM workspace CONTEXT_MISMATCH.

No source/product code change/build/CTest/Qt launch. R47 remains final verified
View product, hash `816378FA6DA28E4EF6330D4475B311893BEF3D588C704C4AAC86B6E0A6686CFA`.
[View review](../reviews/qt-view/REVIEW.html), [Plan29](../plans/qt-cam/29-view-group.md)
T01–T06 complete in supported scope; VW-R01-P1 UI/6contracts APPROVED/FROZEN.
QT-G07 now references pending design; QT-W01/QT-G10 remain unchanged.

Fresh inventory retains user TubeKitPID19852 and R46previewPID16104. No owned Qt,
headless QA browser/build/test job/modal/pending input. No app closed or launched
in this closeout beyond isolated browsers, all exited. Do not reuse old handles/
coordinates. File-origin iframe harness failure diagnosed/fixed by child-frame
CDP inspection; no prepared bytes/security settings changed.

Next: user review exact PC-R01-P1 UI/contracts; on explicit decision record/freeze
reviewed scope, then Qt/producer plan and technical gates. No remaining authorized
design packaging work. Do not replay one-shot author/prepare/checkpoint scripts.
Read-only package QA takes a new unique debug_output path; details in handoff.
Prepared/approved bytes unchanged. No delete/install/provider/skill change/agents.
'''
(R/'docs/ui-inspire/CURRENT.md').write_text(current,encoding='utf-8')

entry=R/'OPEN-REVIEW.html';s=entry.read_text(encoding='utf-8')
section='''<section id="part-correction-current"><span class="badge">CURRENT REVIEW · PC-R01-P1 · NOT_REVIEWED</span>
<h2>Part correction — Section / Curve / Collision</h2>
<p>27 states · 14 contracts PC-01…14. Kế thừa selected View shell; đủ menu và form, các nhánh Cancel/error/no-op/stale/unavailable.</p>
<div class="actions"><a class="primary" id="pc-review" href="docs/drafts/tubekit-part-correction/R01/review/PC-R01-P1/REVIEW.html">Đối chiếu TubeKit ↔ Part correction</a><a href="docs/drafts/tubekit-part-correction/R01/review/PC-R01-P1/prototype.html">Thử HTML riêng</a><a href="docs/drafts/tubekit-part-correction/R01/review/PC-R01-P1/FUNCTIONS.json">14 contracts</a><a href="docs/drafts/tubekit-part-correction/R01/review/PC-R01-P1/DESIGN.md">Các delta cần review</a></div>
<p class="notice">155 authoring + 38 package checks PASS; 27 ảnh đã kiểm. Đây là local intent/diagram demo. Geometry/collision producers còn OPEN; chưa triển khai Part correction vào Qt. R47 View giữ nguyên.</p>
<p><a href="docs/HANDOFF-PART-CORRECTION-R01.md">Nguồn / QA / giới hạn / bước tiếp</a> · <a href="docs/ui-inspire/CURRENT.md">Checkpoint</a> · <a href="docs/APPROVALS.md">14 selected baselines + 1 pending design</a></p></section>'''
s=s.replace('<title>TubeKit · View R01 review</title>','<title>TubeKit · Part correction R01 review</title>')
s=s.replace('UI INSPIRE · CURRENT VIEW REVIEW','UI INSPIRE · PART CORRECTION REVIEW').replace('<h1>View · VW-R01-P1</h1>','<h1>Part correction · PC-R01-P1</h1>')
s=s.replace('<main>','<main>'+section,1)
s=s.replace('CURRENT REVIEW · VW-R01-P1 · NOT_REVIEWED','PRIOR APPROVED · VW-R01-P1 · R47 IMPLEMENTED')
s=s.replace('Đây là HTML review, chưa tích hợp View mới vào Qt R46. Advanced metric, Section và một số native branches còn OPEN; các hiệu ứng hình học là fixture. Chờ quyết định UI/functions cho exact VW-R01-P1.','VW-R01-P1 UI/6 contracts APPROVED/FROZEN; Plan29 supported scope đã triển khai và QA trên R47. Dependency/OEM/full-workspace và user implementation acceptance vẫn riêng. <a href="docs/reviews/qt-view/REVIEW.html">Actual Qt ↔ approved</a>.')
s=s.replace('Registry: 13 selected baselines','Registry: 14 selected baselines')
entry.write_text(s,encoding='utf-8')
print('Published pending PC-R01-P1; updated registry/index input, root entry, handoff/status/capability/cursor; no approval')
