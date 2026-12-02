"""One-shot mutable checkpoint update. Never edits prepared or approved packages."""
from pathlib import Path
import json

ROOT = Path(__file__).resolve().parents[1]
D = ROOT / 'docs/drafts/tubekit-manual-merge/R02'
marker = '## Active — Manual Merge MM-R02-P2 review ready; Qt binding pending exact UI decision'

def prepend(path, text):
    p = ROOT / path
    old = p.read_text(encoding='utf-8')
    if marker in old:
        raise RuntimeError('Checkpoint already exists; do not replay')
    at = old.index('\n') + 1
    p.write_text(old[:at] + '\n' + text.strip() + '\n\n' + old[at:].lstrip(), encoding='utf-8')

def main():
    prepend('docs/PROJECT_STATUS.md', marker + '''

2026-11-15. User authorized completing Manual Merge in Nest to close the View
Pseudo authoring dependency. New exact [MM-R02-P2 package](drafts/tubekit-manual-merge/R02/review/MM-R02-P2/REVIEW.html)
is PREPARED / NOT_REVIEWED:20states and6contracts MM-01…06. [Handoff/evidence](HANDOFF-MANUAL-MERGE-R02.md).
Manifest SHA256 `F856EDBDF5AECD6ADE25C6DAAC3993F421ED2847118769C67A7C458C5B4E9D97`.

Manual70/71 text/full PNGs and8fresh native GDI PNGs inspected;7guarded inputs show
native in-place first/last range and Exit. No native Merge Confirm. Target keeps
selected VW shell and MP semantics, adds compact Nest/Merge mode; optional layer
override and Auto Merge visibly deferred. Final HTML116checks/20inspected states;
packaged product116checks; final viewer27checks/2opened PNGs;14selected baseline
integrity PASS. Exact groups/panels/columns geometry retained. Source/native and
target scene fixtures differ; no full-scene/OEM parity claim.

**No new Qt code/build/CTest or real disk workflow run.** R49 engine/consumers
remain verified by prior evidence; normal Manual Merge authoring still NOT_BOUND.
Exact new UI decision is required before binding; proceed after that decision,
not Part correction. No new approval recorded; preparedP1/P2 and approved bytes
unchanged. P1 superseded before presentation due to incorrect proposed Qt class name.
Native runtime os error3 after reset; authorized GDI works. User TubeKit19852
stopped/no modal retained; no Qt or owned QA process remains. Historical R46 was
already absent. No deletion/security/provider/skills/hardware changes.
''')
    prepend('docs/QT_CAPABILITY_STATUS.md', marker + '''

2026-11-15. [Manual Merge MM-R02-P2](drafts/tubekit-manual-merge/R02/review/MM-R02-P2/REVIEW.html)
prepared20states/6MM contracts; NOT_REVIEWED / NOT_BOUND. Native/manual study and
HTML116checks/20inspected states, viewer27checks/2PNGs;14selected baseline hashes
PASS. [Evidence/handoff](HANDOFF-MANUAL-MERGE-R02.md). No new Qt build/test/app run;
R49 remains the last verified product executable. Ordinary user authoring awaits
exact UI decision, Qt binding and same-context final-binary QA. Part correction deferred.
''')
    p = ROOT / 'docs/QT_CAPABILITY_STATUS.md'
    text = p.read_text(encoding='utf-8')
    text = text.replace('Manual Merge authoring UI exact package/review/Qt binding OPEN; normal group creation through user controls not verified.',
        'MM-R02-P2 exact20state/6contract UI package PREPARED/NOT_REVIEWED; Qt binding and normal group creation through user controls not verified.')
    text = text.replace('Exact Manual Merge authoring UI package/review/binding remains; current written handoff is not a prepared package.',
        'MM-R02-P2 exact UI package now prepared; exact design decision, Qt binding and real user workflow QA remain. R01 written handoff is superseded.')
    p.write_text(text, encoding='utf-8')
    (ROOT / 'docs/ui-inspire/CURRENT.md').write_text('''# UI Inspire — checkpoint hiện hành

Updated:2026-11-15, Asia/Bangkok.

''' + marker + '''

User scope: complete Manual Merge in Nest because it produces Pseudo for View.
Part correction remains deferred. No new design approval inferred from “tiến hành”.
Registry keeps VW-R01-P1 and MP-R01 selected; TK-MERGE-014 is pending only.

Exact [MM-R02-P2 review](../drafts/tubekit-manual-merge/R02/review/MM-R02-P2/REVIEW.html)
has20states/6contracts MM-01…06. [Tracked entry](../reviews/qt-manual-merge/REVIEW.html),
[handoff](../HANDOFF-MANUAL-MERGE-R02.md), [capabilities](../QT_CAPABILITY_STATUS.md).
Manifest SHA256 `F856EDBDF5AECD6ADE25C6DAAC3993F421ED2847118769C67A7C458C5B4E9D97`.
PreparedP1 preserved/superseded before presentation; use P2. Never edit either.

Done: manual70/71 text+full images;8native GDI PNGs opened /7guarded inputs;
in-place range/locks/context/Exit observed. Target inherits exact selected shell,
adds compact Nest Merge/range mode, keeps source layers; Auto and optional layer
override unavailable with reason. Draft116checks/20inspected states, packaged
product116checks, final viewer27checks/2opened screenshots,14selected baseline
integrity PASS. Source fixtures differ; full-scene/OEM parity not claimed.

No new Qt/source/build/CTest/disk acceptance. R49 remains prior final verified
binary `81BB685EF485E0D629DA849C99C1C98D65BBA47DD3CE478567330538F239ADBA`.
Existing real Merge producer/IO/Undo/Pseudo consumers verified there; normal
user-created groups through product authoring UI still NOT_BOUND.

Next: exact P2 design decision → freeze reviewed bytes → Qt binding to existing
DocumentController prepare/commit → real user Merge/Pseudo/Advanced/Undo/Save/Open
and final-binary visual QA. Do not reopen View approval or start Part correction.

Tool/process: native initialize os error3, one reset/retry failed; authorized
fixed-app GDI worked. Final source08: Exit/Cancel log, stopped Result, no modal.
User TubeKitPID19852 retained; no Qt process in final inventory (historical R46
already absent), no owned headless QA process. No native Merge confirmation,
save/export/source mutation or security/provider/skills/hardware change.

Evidence: mutable draft `docs/drafts/tubekit-manual-merge/R02/`; source capture
`debug_output/manual-merge-r02-native/`; final viewer `debug_output/manual-merge-r02-review-v04/`.
Older viewer failures were harness scroll/file-origin/readiness issues; final
returned-frame verification passed, no security/package change. Fresh app inventory
and capture required before future input. Exclusive attempts/scripts must not replay.
''', encoding='utf-8')
    p = ROOT / 'docs/plans/qt-cam/30-view-completeness.md'
    text = p.read_text(encoding='utf-8')
    intro = '''
## Manual Merge UI continuation — MM-R02-P2

2026-11-15. User explicitly authorized completing this Nest dependency for View.
Exact source-to-target20state/6contract package is now prepared, HTML QA116checks,
viewer27checks and14selected baselines PASS. No new Qt implementation/build/test.
[Current handoff](../../HANDOFF-MANUAL-MERGE-R02.md) / [exact review](../../drafts/tubekit-manual-merge/R02/review/MM-R02-P2/REVIEW.html).

- [x] Study manual70/71 text/images and fresh native in-place mode/range/Exit.
- [x] Author inherited target; visually inspect20final states; prepare exact package.
- [x] Exercise packaged UI/viewer, pin hashes and register NOT_REVIEWED draft.
- [ ] Exact new UI decision / freeze reviewed P2; existing MP approval unchanged.
- [ ] Bind Qt ordinary authoring; verify real Merge→Pseudo end-to-end and final visuals.

'''
    at = text.index('\n') + 1
    p.write_text(text[:at] + intro + text[at:], encoding='utf-8')
    p = D / 'TASKS.json'
    tasks = json.loads(p.read_text(encoding='utf-8'))
    for item in tasks['steps'][:-1]:
        item['state'] = 'DONE'
    tasks.update(design_status='PREPARED_REVIEW_READY / NOT_REVIEWED', exact_package='review/MM-R02-P2',
                 verification='HTML116 / package product116 / viewer27 checks;20target states and2viewer PNGs inspected;14selected baselines intact')
    p.write_text(json.dumps(tasks, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    p = ROOT / 'OPEN-REVIEW.html'
    text = p.read_text(encoding='utf-8')
    text = text.replace('<title>TubeKit · Part correction R01 review</title>', '<title>TubeKit · Manual Merge MM-R02-P2 review</title>', 1)
    card = '''<section id="manual-merge-current"><span class="badge">CURRENT REVIEW · MM-R02-P2 · NOT_REVIEWED</span>
<h2>Manual Merge — Nest dependency phục vụ View</h2>
<p>Chọn part đầu/cuối trên viewport → chuột phải Merge → View Select/Advanced Pseudo.20states và6contracts MM-01…06, kế thừa VW-R01-P1; Part correction đang deferred.</p>
<div class="actions"><a class="primary" href="docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P2/REVIEW.html">Đối chiếu TubeKit ↔ Manual Merge</a><a href="docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P2/prototype.html?fixture=result">Thử HTML</a><a href="docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P2/FUNCTIONS.json">6contracts</a><a href="docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P2/SPEC.md">Exact SPEC</a></div>
<p class="notice">HTML116checks/20ảnh đã inspect; packaged product116checks; viewer27checks/2ảnh. Đây là bản thiết kế, chưa bind Qt. R49 engine/consumers giữ nguyên. Auto Merge và đổi layer cutoff ngoài scope.</p>
<p><a href="docs/HANDOFF-MANUAL-MERGE-R02.md">Nguồn, evidence và bước tiếp</a> · <a href="docs/ui-inspire/CURRENT.md">Checkpoint hiện hành</a></p></section>'''
    text = text.replace('<main>', '<main>' + card, 1)
    text = text.replace('UI INSPIRE · PART CORRECTION REVIEW', 'UI INSPIRE · MANUAL MERGE REVIEW', 1)
    text = text.replace('<h1>Part correction · PC-R01-P1</h1>', '<h1>Manual Merge · MM-R02-P2</h1>', 1)
    text = text.replace('CURRENT REVIEW · PC-R01-P1 · NOT_REVIEWED', 'DEFERRED REVIEW · PC-R01-P1 · NOT_REVIEWED', 1)
    text = text.replace('PRIOR APPROVED · VW-R01-P1 · R47 IMPLEMENTED', 'PRIOR APPROVED · VW-R01-P1 · R49 PRODUCER/CONSUMERS VERIFIED', 1)
    p.write_text(text, encoding='utf-8')
    print('Mutable checkpoint updated; prepared/approved bytes untouched; Qt binding remains pending exact design decision')

if __name__ == '__main__':
    main()
