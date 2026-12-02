"""Build unscaled evidence pairs. Image inspection/acceptance is recorded separately."""
import argparse
import hashlib
import json
from pathlib import Path
from PIL import Image, ImageDraw

parser = argparse.ArgumentParser()
parser.add_argument('--attempt', required=True)
parser.add_argument('--baseline', choices=['CV-R01-P1','CV-R02-P1'], default='CV-R01-P1')
parser.add_argument('--review-build', choices=['r45','r46'], default='r45')
args = parser.parse_args()
if not args.attempt.isalnum():
    parser.error('Use an alphanumeric capture suffix')
root = Path(__file__).resolve().parents[1]
baseline = root / 'docs/approved/QT-CRAFT-VIEWPORT-011' / args.baseline
review = root / 'docs/reviews/qt-craft-viewport'
out = review / ('comparisons-' + args.attempt)
out.mkdir(exist_ok=False)
data = json.loads((baseline / 'REVIEW_DATA.json').read_text(encoding='utf-8'))
sha = lambda p: hashlib.sha256(p.read_bytes()).hexdigest().upper()
rows = []
for variant in data['variants']:
    state = variant['state']
    capture = root / 'debug_output/qt-workspace-r02' / f'cv{args.review_build[1:]}-{state}-{args.attempt}'
    run = json.loads((capture / 'RUN.json').read_text(encoding='utf-8'))
    if run['exit_code'] != 0 or not run['craftViewport']['success']:
        raise RuntimeError('Capture failed: ' + state)
    target, actual = baseline / variant['draft']['image'], capture / 'client.png'
    left, right = Image.open(target).convert('RGB'), Image.open(actual).convert('RGB')
    if left.size != (1366, 768) or right.size != left.size:
        raise RuntimeError('Unexpected client size: ' + state)
    pair = Image.new('RGB', (2732, 792), '#e8edf2')
    pair.paste(left, (0, 24)); pair.paste(right, (1366, 24))
    draw = ImageDraw.Draw(pair)
    draw.text((8, 5), 'APPROVED ' + args.baseline + ' / ' + state, fill='black')
    draw.text((1374, 5), 'ACTUAL Qt ' + args.review_build.upper() + ' / ' + state + ' / 1366x768 DPR1', fill='black')
    dest = out / (state + '.png'); pair.save(dest)
    rows.append({'state': state, 'variant': variant['id'], 'functions': variant['function_ids'],
        'target': target.relative_to(root).as_posix(), 'targetSha256': sha(target),
        'actual': actual.relative_to(root).as_posix(), 'actualSha256': sha(actual),
        'pair': dest.relative_to(root).as_posix(), 'pairSha256': sha(dest),
        'run': (capture/'RUN.json').relative_to(root).as_posix(),
        'binarySha256': run['sha256'].upper(), 'fixture': run['craftViewport']['fixture'],
        'context': run['craftViewport'].get('contextStatus'),
        'visualStatus': 'UNVERIFIED until explicitly inspected', 'imageViewed': False})
manifest = {'baseline': 'QT-CRAFT-VIEWPORT-011/' + args.baseline,
    'baselineManifestSha256': sha(baseline/'BASELINE.json'),
    'pairLayout': 'Exact unscaled 1366x768 images; approved LEFT / actual RIGHT', 'states': rows}
(out/'PAIRS.json').write_text(json.dumps(manifest, indent=2)+'\n', encoding='utf-8')
print(json.dumps({'pairs': len(rows), 'manifest': str(out/'PAIRS.json')}))
