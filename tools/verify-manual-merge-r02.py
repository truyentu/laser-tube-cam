"""Read-only package/status verification; optional exclusive evidence output."""
from pathlib import Path
import hashlib
import json
import re

ROOT = Path(__file__).resolve().parents[1]

def main():
    d = ROOT / 'docs/drafts/tubekit-manual-merge/R02/review/MM-R02-P2'
    sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest().upper()
    manifest = json.loads((d / 'REVIEW_SNAPSHOT.json').read_text(encoding='utf-8'))
    digest = sha(d / 'REVIEW_SNAPSHOT.json')
    assert digest == 'F856EDBDF5AECD6ADE25C6DAAC3993F421ED2847118769C67A7C458C5B4E9D97'
    assert len(manifest['artifacts']) == 72
    assert all(sha(d / a['path']) == a['sha256'] for a in manifest['artifacts'])
    report = json.loads((ROOT / 'debug_output/manual-merge-r02-review-v04/QA.json').read_text(encoding='utf-8'))
    assert report['status'] == 'PASS' and len(report['checks']) == 27 and len(report['captures']) == 2
    for file in ['qa-a03/QA.json', 'qa-p01/QA.json']:
        q = json.loads((d.parents[1] / file).read_text(encoding='utf-8'))
        assert q['status'] == 'PASS' and len(q['checks']) == 116 and len(q['captures']) == 20
    text = (ROOT / 'docs/APPROVALS.md').read_text(encoding='utf-8')
    block = text.partition('<!-- APPROVAL_REGISTRY -->')[2]
    registry, _ = json.JSONDecoder().raw_decode(block[block.index('{'):])
    entry = next(e for e in registry['screens'] if e['id'] == 'TK-MERGE-014')
    assert entry['layout'] == entry['functions'] == 'NOT_REVIEWED' and not entry.get('baseline')
    root = (ROOT / 'OPEN-REVIEW.html').read_text(encoding='utf-8')
    assert root.index('manual-merge-current') < root.index('part-correction-current')
    card = root.partition('<section id="manual-merge-current">')[2].partition('</section>')[0]
    links = re.findall(r'href="([^"]+)"', card)
    assert links and all((ROOT / p.split('?')[0]).is_file() for p in links)
    for filename in ['docs/PROJECT_STATUS.md', 'docs/QT_CAPABILITY_STATUS.md', 'docs/ui-inspire/CURRENT.md']:
        first = (ROOT / filename).read_text(encoding='utf-8').split('## ', 2)[1]
        assert 'MM-R02-P2' in first and ('NOT_REVIEWED' in first or 'NOT_BOUND' in first)
    result = {'status': 'PASS', 'snapshot_sha256': digest, 'pinned_artifacts': 72,
              'HTML_checks': 116, 'package_product_checks': 116, 'target_states': 20,
              'viewer_checks': 27, 'viewer_opened_images': 2, 'primary_entry_links': len(links),
              'pending_UI_approval': True, 'new_Qt_build_test_run': False,
              'product_state': 'R49 retained; new authoring UI NOT_BOUND'}
    destination = ROOT / 'debug_output/manual-merge-r02-final-verification.json'
    if not destination.exists():
        destination.write_text(json.dumps(result, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result, ensure_ascii=False, indent=2))

if __name__ == '__main__':
    main()
