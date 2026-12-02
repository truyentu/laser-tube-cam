"""Capture closed Reports diagnostics, and pin unscaled reference/actual pairs.

Uses only the existing exact-build app-owned capture helper. Does not send desktop
input, infer visual PASS, or change approved artifacts. Each attempt is unique.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
STATES = ['workspace', 'file-menu', 'simple', 'detailed', 'detailed-summary',
          'simple-list', 'detailed-list', 'totals', 'shared', 'repeats', 'weighted',
          'empty', 'stale', 'no-current', 'checked', 'quotation', 'output',
          'simple-right', 'summary-right', 'list-right', 'busy']


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('attempt')
    parser.add_argument('--states', nargs='+', choices=STATES, default=STATES)
    args = parser.parse_args()
    if not args.attempt.replace('-', '').isalnum():
        parser.error('Attempt must be alphanumeric/hyphen')
    records = []
    for state in args.states:
        attempt = f'r41-reports-{args.attempt}-{state}'
        result = subprocess.run([sys.executable, str(ROOT / 'tools/capture-qt-workspace.py'),
            attempt, '--review-build', 'r41', '--state', 'reports-' + state], cwd=ROOT,
            capture_output=True, text=True)
        if result.returncode:
            raise RuntimeError(f'{state}: {result.stdout}\n{result.stderr}')
        directory = ROOT / 'debug_output/qt-workspace-r02' / attempt
        actual = directory / 'client.png'
        reference = ROOT / 'docs/approved/TK-REPORTS-009/RP-R01-P1/ui' / (
            'native-totals.png' if state == 'totals' else state + '.png')
        run = json.loads((directory / 'RUN.json').read_text(encoding='utf8'))
        layout = json.loads((directory / 'layout.json').read_text(encoding='utf8'))
        left, right = Image.open(reference).convert('RGB'), Image.open(actual).convert('RGB')
        pair = Image.new('RGB', (left.width + right.width, max(left.height, right.height) + 30), '#e4e8ed')
        pair.paste(left, (0, 30)); pair.paste(right, (left.width, 30))
        draw = ImageDraw.Draw(pair)
        draw.text((10, 8), 'APPROVED RP-R01-P1 / ' + state, fill='black')
        draw.text((left.width + 10, 8), 'ACTUAL Qt R41 / unscaled client render', fill='black')
        pair_path = directory / 'comparison.png'
        pair.save(pair_path)
        record = {'state': state, 'executable_sha256': run['sha256'],
                  'reference': str(reference.relative_to(ROOT)), 'reference_sha256': digest(reference),
                  'actual': str(actual.relative_to(ROOT)), 'actual_sha256': digest(actual),
                  'comparison': str(pair_path.relative_to(ROOT)), 'comparison_sha256': digest(pair_path),
                  'client': layout['capture'], 'run': run,
                  'visual': 'NOT_INSPECTED', 'font_icons': 'ACCEPTED_COSMETIC',
                  'context': 'DETACHED_DIAGNOSTIC' if state in ('repeats','weighted') else
                             'REAL_COMMAND_FIXTURE; actual source/result names preserved'}
        (directory / 'COMPARISON.json').write_text(json.dumps(record, indent=2) + '\n', encoding='utf8')
        records.append(record)
        print(f'{state}: captured and paired; visual inspection required', flush=True)
    manifest = ROOT / 'debug_output/reports-v1-20261113' / f'R41-comparisons-{args.attempt}.json'
    with manifest.open('x', encoding='utf8') as output:
        json.dump(records, output, indent=2)


if __name__ == '__main__':
    main()
