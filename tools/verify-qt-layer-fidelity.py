"""Read-only checks of one Qt fidelity evidence manifest and its review links.

Does not build, rerun tests or grant visual acceptance. Stdout is a JSON receipt.
"""
import argparse
import datetime
import hashlib
from html.parser import HTMLParser
import json
from pathlib import Path
import re
from urllib.parse import unquote, urlsplit

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('manifest')
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
manifest = (root / args.manifest).resolve()
if not manifest.is_relative_to(root):
    parser.error('Manifest must be inside the project')
data = json.loads(manifest.read_text(encoding='utf-8-sig'))
errors, checked = [], set()

def inventory(value):
    if isinstance(value, dict):
        if set(('path', 'sha256')).issubset(value):
            path = (root / value['path']).resolve()
            if not path.is_relative_to(root) or not path.is_file():
                errors.append('Missing/outside file: ' + value['path'])
            elif hashlib.sha256(path.read_bytes()).hexdigest() != value['sha256'].lower():
                errors.append('Hash mismatch: ' + value['path'])
            checked.add(value['path'])
        for item in value.values():
            inventory(item)
    elif isinstance(value, list):
        for item in value:
            inventory(item)

class Links(HTMLParser):
    def __init__(self):
        super().__init__()
        self.values = []
    def handle_starttag(self, tag, attrs):
        self.values.extend(value for name, value in attrs if name in ('href', 'src') and value)

inventory(data)
links_checked = 0
for name in ['REVIEW.html', 'FINDINGS.md']:
    source = manifest.parent / name
    if not source.is_file():
        errors.append('Missing review document: ' + name)
        continue
    content = source.read_text(encoding='utf8')
    if source.suffix == '.html':
        parsed = Links()
        parsed.feed(content)
        links = parsed.values
    else:
        links = re.findall(r'\[[^\]]*\]\(([^)]+)\)', content)
    for value in links:
        url = urlsplit(value)
        if url.scheme or not url.path:
            continue
        target = (source.parent / unquote(url.path)).resolve()
        links_checked += 1
        if not target.is_relative_to(root) or not target.is_file():
            errors.append(f'Broken local link in {name}: {value}')

print(json.dumps({'checked_at': datetime.datetime.now(datetime.timezone.utc).isoformat(),
                  'status': 'FAIL' if errors else 'PASS',
                  'scope': 'Current manifest hashes and local review links only; visual/build/test outcomes are separate evidence.',
                  'manifest': str(manifest.relative_to(root)).replace('\\', '/'),
                  'hashed_files': len(checked), 'local_links': links_checked,
                  'selected_states': len(data['states']), 'errors': errors}, indent=2))
raise SystemExit(1 if errors else 0)
